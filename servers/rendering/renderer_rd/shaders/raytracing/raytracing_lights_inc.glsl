// Light sampling and Next Event Estimation (NEE) for raytracing.
// Requires: raytracing_inc.glsl, brdf_inc.glsl, tlas at binding 1, payload at location 0, bindless_textures[].
// Note: raytracing_shadow_query_inc.glsl requires GL_EXT_ray_query.

// ============================================================================
// Light Types and Constants
// ============================================================================

#define RT_LIGHT_TYPE_OMNI 0 // Point light with radius (soft shadows)
#define RT_LIGHT_TYPE_DIRECTIONAL 1 // Sun/moon with angular size
#define RT_LIGHT_TYPE_SPOT 3 // Spot light with cone falloff

// Reservoir sampling batch size for stochastic light selection.
#ifndef RT_LIGHT_RESERVOIR_SIZE
#define RT_LIGHT_RESERVOIR_SIZE 16
#endif

// ============================================================================
// Light Data (matches C++ RT_LightData, 64 bytes, std430)
// ============================================================================

#define RT_LIGHT_NO_PROJECTOR 0u // Bindless default white texture.

// Bitfield words of C++ RT_LightData; see it for the layout. Positional-only fields are zero for directional lights.
struct RTLightPacked {
	vec3 position; // World pos (omni/spot) or normalized direction (directional).
	float range; // Omni/spot range, 0 = infinite.
	uint emission_rg; // fp16 r, g.
	uint emission_b_radius; // fp16 b, radius.
	uint energy; // fp16 specular, indirect.
	uint masks; // cull_mask : 20, type : 2, unused : 2, shadow_ray_mask : 8.
	uint attenuation_shadow; // fp16 attenuation, shadow opacity.
	uint spot; // fp16 1 - cos(spot angle), 1 / spot attenuation.
	uint orientation_xy; // snorm16 quaternion x, y.
	uint orientation_zw; // snorm16 quaternion z, w.
	uint projector_texture; // index : 24, unused : 8.
	uint reserved0; // Free for future fields, keeps the 64-byte stride.
	uint reserved1;
	uint reserved2;
};

struct RTLightData {
	vec3 position; // World pos (omni/spot) or direction (directional).
	uint type; // RT_LIGHT_TYPE_*.
	vec3 emission; // HDR emission color (color * energy).
	float radius; // Light size (omni/spot) or angular radius (directional).
	float attenuation; // Attenuation exponent (2=inverse-square, 1=linear).
	float inv_max_range; // 1/range (-1 = infinite).
	float max_range_squared; // range^2 (0 = infinite).
	float specular_amount; // Godot specular multiplier [0..1].
	float indirect_energy; // Godot indirect energy multiplier.
	float shadow_opacity; // 0 skips the shadow ray; otherwise blends traced transmittance towards 1.
	float one_minus_cos_spot; // 1 - cosine of the spot cone half-angle.
	float inv_spot_attenuation; // Spot cone softness.
	uint light_masks; // Bits 0-19: light_cull_mask (lighting test). Bits 24-31: TLAS shadow-ray mask.
	uint projector_texture; // Bindless sRGB index, RT_LIGHT_NO_PROJECTOR when unset.
	vec4 orientation; // Unit rotation quaternion (omni/spot); the spot cone points along local -Z.
};

// Light buffer SSBO (binding provided by the including shader via RT_LIGHT_BUFFER_BINDING).
#ifndef RT_LIGHT_BUFFER_BINDING
#define RT_LIGHT_BUFFER_BINDING 13
#endif

layout(set = 0, binding = RT_LIGHT_BUFFER_BINDING, std430) readonly buffer LightBuffer {
	RTLightPacked rt_light_buffer[];
};

layout(set = 0, binding = 40) uniform sampler rt_light_projector_sampler;

uint lights_get_type(uint idx) {
	return bitfieldExtract(rt_light_buffer[idx].masks, 20, 2);
}

RTLightData lights_get(uint idx) {
	RTLightPacked p = rt_light_buffer[idx];
	RTLightData light;
	light.position = p.position;
	light.type = bitfieldExtract(p.masks, 20, 2);
	vec2 emission_b_radius = unpackHalf2x16(p.emission_b_radius);
	light.emission = vec3(unpackHalf2x16(p.emission_rg), emission_b_radius.x);
	light.radius = emission_b_radius.y;
	vec2 energy = unpackHalf2x16(p.energy);
	light.specular_amount = energy.x;
	light.indirect_energy = energy.y;
	vec2 attenuation_shadow = unpackHalf2x16(p.attenuation_shadow);
	light.attenuation = attenuation_shadow.x;
	light.shadow_opacity = attenuation_shadow.y;
	light.inv_max_range = p.range > 0.0 ? 1.0 / p.range : -1.0;
	light.max_range_squared = p.range * p.range;
	vec2 spot = unpackHalf2x16(p.spot);
	light.one_minus_cos_spot = spot.x;
	light.inv_spot_attenuation = spot.y;
	light.light_masks = p.masks;
	light.projector_texture = bitfieldExtract(p.projector_texture, 0, 24);
	vec4 q = vec4(unpackSnorm2x16(p.orientation_xy), unpackSnorm2x16(p.orientation_zw));
	light.orientation = q * inversesqrt(max(dot(q, q), 1e-8));
	return light;
}

// Rotates p_v by the unit quaternion p_q.
vec3 lights_rotate(vec4 p_q, vec3 p_v) {
	return p_v + 2.0 * cross(p_q.xyz, cross(p_q.xyz, p_v) + p_q.w * p_v);
}

// ============================================================================
// Emissive meshes sampled as lights (matches C++ RT_EmissiveMeshData, 96 bytes)
// Fork: PATHTRACER_TESTING.md step 6, also DDGI's emissive lights (DDGI.md).
// ============================================================================

struct EmissiveMeshData {
	vec4 object_to_world[3]; // Rows of the object-to-world 3x4 (includes the compression AABB).
	vec3 center; // World-space bounds center.
	float radius; // World-space bounds radius.
	uint geometry_idx; // Index into geometries[]; its material is rt_entry_material(geometry_idx).
	uint primitive_count; // Triangle count.
	float power; // Emission luminance times surface area estimate.
	float _pad;
	vec3 half_extents; // World-space bounds half size (AABB around center).
	float _pad2;
};

// Fork: binding 50, after the fork's DDGI (was 33, then 42; NVIDIA's screen sky and texture streaming feedback took those).
layout(set = 0, binding = 50, std430) readonly buffer EmissiveMeshBuffer {
	EmissiveMeshData rt_emissive_meshes[];
};

// Below this roughness, emissive meshes are left to BRDF sampling (sharp
// reflections of emitters); at or above it, NEE samples them.
#define RT_MESH_LIGHT_MIN_ROUGHNESS 0.3

// ============================================================================
// Unified Cone Sampling (for sphere, directional, spot lights)
// ============================================================================

struct LightSample {
	vec3 cone_axis; // Direction to sample around (normalized).
	float cos_theta_max; // Cone half-angle cosine (1.0 = point, 0.0 = hemisphere).
	vec3 emission; // Light radiance.
	float distance_sq; // Squared distance to light (0 = directional).
	float max_distance; // Max shadow ray distance.
};

// Build orthonormal basis from a single direction.
void lights_build_basis(vec3 dir, out vec3 tangent, out vec3 bitangent) {
	vec3 up = abs(dir.z) < 0.999 ? vec3(0.0, 0.0, 1.0) : vec3(1.0, 0.0, 0.0);
	tangent = normalize(cross(up, dir));
	bitangent = cross(dir, tangent);
}

// Transform local direction to world space around axis.
vec3 lights_local_to_world(vec3 local_dir, vec3 axis) {
	vec3 tangent, bitangent;
	lights_build_basis(axis, tangent, bitangent);
	return local_dir.x * tangent + local_dir.y * bitangent + local_dir.z * axis;
}

// Prepare unified cone sample from any light type.
LightSample lights_prepare_sample(vec3 hit_pos, RTLightData light) {
	LightSample s;

	vec3 to_light = light.position - hit_pos;
	float dist_sq = dot(to_light, to_light);
	float inv_dist = inversesqrt(dist_sq + 1e-10);
	float dist = dist_sq * inv_dist;

	float is_directional = (light.type == RT_LIGHT_TYPE_DIRECTIONAL) ? 1.0 : 0.0;

	// Cone axis.
	vec3 sphere_axis = to_light * inv_dist;
	vec3 dir_axis = -normalize(light.position);
	s.cone_axis = mix(sphere_axis, dir_axis, is_directional);

	// Distance (0 for directional = no falloff).
	s.distance_sq = mix(dist_sq, 0.0, is_directional);

	// Cone angle from subtended solid angle.
	float sin_theta_sphere = clamp(light.radius * inv_dist, 0.0, 1.0);
	float cos_theta_sphere = sqrt(max(0.0, 1.0 - sin_theta_sphere * sin_theta_sphere));
	float cos_theta_dir = cos(light.radius);
	s.cos_theta_max = mix(cos_theta_sphere, cos_theta_dir, is_directional);
	s.cos_theta_max = min(s.cos_theta_max, 0.999999);

	s.emission = light.emission;

	// Max shadow ray distance.
	float sphere_max = dist + light.radius;
	float dir_max = 10000.0;
	s.max_distance = mix(sphere_max, dir_max, is_directional);

	return s;
}

// Sample a direction within the light's cone.
vec3 lights_sample_cone(LightSample ls, vec2 u, out float pdf) {
	float cos_theta = 1.0 - u.x * (1.0 - ls.cos_theta_max);
	float sin_theta = sqrt(max(0.0, 1.0 - cos_theta * cos_theta));
	float phi = 2.0 * PI * u.y;

	vec3 local_dir = vec3(sin_theta * cos(phi), sin_theta * sin(phi), cos_theta);
	vec3 L = lights_local_to_world(local_dir, ls.cone_axis);

	float solid_angle = 2.0 * PI * (1.0 - ls.cos_theta_max);
	pdf = 1.0 / max(solid_angle, 1e-10);

	return L;
}

// ============================================================================
// Attenuation
// ============================================================================

// Godot-style windowed distance attenuation, identical to the rasterizer's get_omni_attenuation().
// window = (1 - (d/range)^4)^2, combined with pow(d, -decay). Not clamped: lights closer than
// 1 unit must brighten past 1.0, which small-range fixture lights rely on.
float lights_get_attenuation(LightSample ls, float inv_max_range, float decay) {
	if (ls.distance_sq <= 0.0) {
		return 1.0; // Directional: no distance attenuation.
	}

	float distance = sqrt(ls.distance_sq);
	float atten = pow(max(distance, 0.0001), -decay);

	// Windowed falloff if range is finite (inv_max_range >= 0).
	if (inv_max_range >= 0.0) {
		float nd = distance * inv_max_range;
		nd *= nd;
		nd *= nd; // nd^4
		nd = max(1.0 - nd, 0.0);
		nd *= nd; // nd^2 window
		return atten * nd;
	}

	return atten;
}

// Per-light specular multiplier.
float lights_get_specular_multiplier(float specular_amount, float roughness) {
	if (specular_amount >= 0.0) {
		return specular_amount;
	} else {
		float r3 = roughness * roughness * roughness;
		return mix(0.0, r3, -specular_amount);
	}
}

// Projector tint for light-to-surface direction p_dir, using the rasterizer's mapping. 1.0 without a projector.
vec3 lights_projector_color(RTLightData light, vec3 p_dir) {
	if (light.projector_texture == RT_LIGHT_NO_PROJECTOR) {
		return vec3(1.0);
	}
	vec3 local = lights_rotate(vec4(-light.orientation.xyz, light.orientation.w), p_dir);
	vec2 uv;
	if (light.type == RT_LIGHT_TYPE_SPOT) {
		// Perspective onto [-1, 1] along -Z with the rasterizer's fov = 2 * spot angle, clamped below 90 degrees.
		// The texture's V axis points down.
		float omc = light.one_minus_cos_spot;
		float cot_spot = max(1.0 - omc, 0.0017453) * inversesqrt(max(omc * (2.0 - omc), 1e-8));
		vec2 ndc = local.xy * cot_spot / max(-local.z, 1e-4);
		uv = vec2(ndc.x, -ndc.y) * 0.5 + 0.5;
	} else {
		// Equirectangular panorama, as the rasterizer's decal atlas converts it to dual paraboloid: -Z at u = 0, down at v = 0.
		uv = vec2(fract(atan(-local.x, -local.z) * (0.5 / PI)), acos(clamp(-local.y, -1.0, 1.0)) * (1.0 / PI));
	}
	vec4 projector = textureLod(sampler2D(bindless_textures[nonuniformEXT(light.projector_texture)], rt_light_projector_sampler), uv, 0.0);
	return projector.rgb * projector.a;
}

#include "raytracing_shadow_query_inc.glsl"

// ============================================================================
// Shadow Ray (traceRayEXT pipeline)
// ============================================================================

// Returns colored light transmittance.
// Uses SkipClosestHitShader so only any_hit (alpha test) and miss are invoked.
// TerminateOnFirstHit exits on the first opaque or stochastic alpha blocker.
// p_shadow_mask is the light's 8-bit shadow-caster group mask.
vec3 lights_trace_shadow_ray(vec3 origin, vec3 direction, float max_dist, uint p_shadow_mask, inout uint rng_state) {
#ifdef USE_RAY_QUERY_SHADOWS
	// Ray queries are faster but approximate custom or animated material outputs
	// with a direct albedo texture sample.
	return ray_query_shadow_transmittance(origin, direction, 0.001, max_dist - 0.001, p_shadow_mask, 0.0, rng_state);
#else
	// Fork: with no shadow caster whose any-hit evaluates a material in the TLAS (no transparent, alpha scissor or
	// procedural caster), a ray query returns the same visibility for less; uniform per dispatch, so no pipeline change.
	if (get_rt_param(RT_PARAM_SHADOW_MATERIAL_CASTERS) <= 0.0) {
		return ray_query_shadow_transmittance(origin, direction, 0.001, max_dist - 0.001, p_shadow_mask, 0.0, rng_state);
	}
#ifdef USE_SER
	PathPayload saved_payload = payload;
	PathState shadow_ps;
	shadow_ps.radiance = vec3(0.0);
	shadow_ps.throughput = vec3(1.0);
	shadow_ps.packed_bounces_flags = set_shadow_ray(0u);
	shadow_ps.rng_state = rng_state;
	shadow_ps.hit_t = 0.0;
	shadow_ps.offset_normal = vec3(0.0, 0.0, 1.0);
	shadow_ps.next_ray_dir = vec3(0.0, 0.0, 1.0);
	path_pack(payload, shadow_ps);

	hitObjectEXT hitObject;
	hitObjectTraceRayEXT(hitObject, tlas,
			gl_RayFlagsTerminateOnFirstHitEXT | gl_RayFlagsSkipClosestHitShaderEXT | gl_RayFlagsNoOpaqueEXT,
			p_shadow_mask, 0, 0, 0,
			origin, 0.001, direction, max_dist - 0.001, 0);

	shadow_ps = path_unpack(payload);
	rng_state = shadow_ps.rng_state;
	payload = saved_payload;
	return hitObjectIsHitEXT(hitObject) ? vec3(0.0) : shadow_ps.throughput;
#else
	// The miss shader copies accumulated transmittance to radiance.
	// If an opaque hit occurs, miss is never called and radiance stays vec3(0.0).
	// Save full payload, set up shadow ray, then restore after trace.
	PathPayload saved_payload = payload;

	PathState shadow_ps;
	shadow_ps.radiance = vec3(0.0);
	shadow_ps.throughput = vec3(1.0);
	shadow_ps.packed_bounces_flags = set_shadow_ray(0u);
	shadow_ps.rng_state = rng_state;
	shadow_ps.hit_t = 0.0;
	shadow_ps.offset_normal = vec3(0.0, 0.0, 1.0);
	shadow_ps.next_ray_dir = vec3(0.0, 0.0, 1.0);
	path_pack(payload, shadow_ps);

	traceRayEXT(tlas,
			gl_RayFlagsTerminateOnFirstHitEXT | gl_RayFlagsSkipClosestHitShaderEXT | gl_RayFlagsNoOpaqueEXT,
			p_shadow_mask, 0, 0, 0,
			origin, 0.001, direction, max_dist - 0.001, 0);

	// Unpack the colored visibility written by the miss shader.
	shadow_ps = path_unpack(payload);
	vec3 transmittance = shadow_ps.radiance;
	rng_state = shadow_ps.rng_state;

	payload = saved_payload;

	return transmittance;
#endif // USE_SER
#endif // USE_RAY_QUERY_SHADOWS
}

// Shadow transmittance from origin towards the light, blended towards 1 by the light's shadow opacity.
// Skips the trace when the path tracer draws no shadow for this light. p_receiver_shadow_mask filters the light's caster groups.
vec3 lights_shadow_transmittance(RTLightData light, vec3 origin, vec3 direction, float max_dist, uint p_receiver_shadow_mask, inout uint rng_state) {
	if (light.shadow_opacity <= 0.001) {
		return vec3(1.0);
	}
	vec3 traced = lights_trace_shadow_ray(origin, direction, max_dist, (light.light_masks >> 24u) & p_receiver_shadow_mask, rng_state);
	return mix(vec3(1.0), traced, light.shadow_opacity);
}

// ============================================================================
// Next Event Estimation (NEE) - Direct Light Sampling
// ============================================================================

// Fork: resampled importance sampling (PATHTRACER_TESTING.md B3). Estimated unshadowed contribution of a
// light at a surface, used only to choose which light to sample. It must be > 0 wherever the light can add
// light, or the estimate becomes biased; it doesn't have to be exact. p_two_sided: the material is lit from
// behind too (godotShadesBackfacingLight()).
float lights_selection_weight(RTLightData light, vec3 hit_pos, vec3 N, bool p_two_sided) {
	float power = luminance(light.emission);
	if (power <= 0.0) {
		return 0.0;
	}

	if (light.type == RT_LIGHT_TYPE_DIRECTIONAL) {
		// A sun disk of angular radius r still reaches N while cos > -sin(r).
		float cos_l = dot(N, -normalize(light.position));
		return p_two_sided ? power : power * max(cos_l + sin(light.radius), 0.0);
	}

	vec3 to_light = light.position - hit_pos;
	float dist_sq = dot(to_light, to_light);
	if (light.max_range_squared != 0.0 && dist_sq > light.max_range_squared) {
		return 0.0;
	}
	float inv_dist = inversesqrt(max(dist_sq, 1e-10));
	vec3 L = to_light * inv_dist;

	LightSample ls_atten;
	ls_atten.distance_sq = dist_sq;
	float atten = lights_get_attenuation(ls_atten, light.inv_max_range, light.attenuation);

	// A sphere light of angular radius a still reaches N while cos > -sin(a).
	float sin_a = clamp(light.radius * inv_dist, 0.0, 1.0);
	float w = power * atten * (p_two_sided ? 1.0 : max(dot(N, L) + sin_a, 0.0));

	if (light.type == RT_LIGHT_TYPE_SPOT && 1.0 + dot(L, lights_rotate(light.orientation, vec3(0.0, 0.0, -1.0))) >= light.one_minus_cos_spot) {
		// Center outside the cone. Part of a large light can still be inside, so
		// keep a small weight instead of zero.
		w *= 0.01;
	}
	return w;
}

// Fork: emissive mesh lights (PATHTRACER_TESTING.md step 6). Selection weight for an emissive mesh, from
// its bounding sphere. Like lights_selection_weight(), it is > 0 wherever the mesh can add light.
float lights_mesh_selection_weight(EmissiveMeshData em, vec3 hit_pos, vec3 N) {
	vec3 to_center = em.center - hit_pos;
	// No point of the mesh lies in front of the surface when every corner of
	// its bounds is behind it (the dot product is linear, so this is exact).
	// The sphere bound below can't tell: a wide panel just under a roof pokes
	// through the roof plane, and the roof would waste samples on it.
	if (dot(N, to_center) + dot(abs(N), em.half_extents) <= 0.0) {
		return 0.0;
	}
	float dist_sq = dot(to_center, to_center);
	float radius_sq = em.radius * em.radius;
	float cos_w = 1.0; // Inside the bounds the mesh can be in any direction.
	if (dist_sq > radius_sq) {
		float inv_dist = inversesqrt(dist_sq);
		float sin_a = clamp(em.radius * inv_dist, 0.0, 1.0);
		cos_w = max(dot(N, to_center * inv_dist) + sin_a, 0.0);
	}
	return em.power * scene_data_block.data.emissive_exposure_normalization * cos_w / max(dist_sq, max(radius_sq, 1e-4));
}

// Object-space vertex position (normalized to the compression AABB for compressed meshes).
vec3 lights_fetch_object_position(in GeometryData geom, uint idx) {
	if ((geom.flags & FLAG_COMPRESSED) != 0u) {
		Uint32Buffer vb = Uint32Buffer(geom.vertex_address);
		uint w0 = vb.v[idx * 2u];
		uint w1 = vb.v[idx * 2u + 1u];
		return vec3(float(w0 & 0xFFFFu), float(w0 >> 16u), float(w1 & 0xFFFFu)) / 65535.0;
	}
	FloatBuffer fb = FloatBuffer(geom.vertex_address);
	uint base = idx * (geom.position_stride >> 2u);
	return vec3(fb.v[base], fb.v[base + 1u], fb.v[base + 2u]);
}

vec3 lights_mesh_to_world(EmissiveMeshData em, vec3 p) {
	vec4 p4 = vec4(p, 1.0);
	return vec3(dot(em.object_to_world[0], p4), dot(em.object_to_world[1], p4), dot(em.object_to_world[2], p4));
}

// Fork: direct light from one emissive mesh: picks a triangle uniformly and a point uniformly on it.
// Returns the contribution before dividing by the light selection PDF.
vec3 lights_sample_emissive_mesh(uint mesh_idx, vec3 hit_pos, vec3 N, vec3 V, MaterialProperties material, uint p_receiver_shadow_mask, inout uint rng_state) {
	EmissiveMeshData em = rt_emissive_meshes[mesh_idx];
	GeometryData geom = geometries[em.geometry_idx];
	if (geom.vertex_address == 0ul || em.primitive_count == 0u) {
		return vec3(0.0);
	}

	uint triangle = min(uint(rand(rng_state) * float(em.primitive_count)), em.primitive_count - 1u);
	uint i0, i1, i2;
	get_triangle_indices_ex(geom, triangle, i0, i1, i2);
	vec3 p0 = lights_mesh_to_world(em, lights_fetch_object_position(geom, i0));
	vec3 p1 = lights_mesh_to_world(em, lights_fetch_object_position(geom, i1));
	vec3 p2 = lights_mesh_to_world(em, lights_fetch_object_position(geom, i2));

	vec3 cross_e = cross(p1 - p0, p2 - p0);
	float twice_area = length(cross_e);
	if (twice_area < 1e-12) {
		return vec3(0.0);
	}

	// Uniform point on the triangle.
	vec2 u = rand2(rng_state);
	float su = sqrt(u.x);
	vec3 bary = vec3(1.0 - su, su * (1.0 - u.y), su * u.y);
	vec3 P = p0 * bary.x + p1 * bary.y + p2 * bary.z;

	vec3 to_light = P - hit_pos;
	float dist_sq = dot(to_light, to_light);
	if (dist_sq < 1e-8) {
		return vec3(0.0);
	}
	float dist = sqrt(dist_sq);
	vec3 L = to_light / dist;
	if (dot(N, L) <= 0.0) {
		return vec3(0.0);
	}
	// Two-sided, like emission seen by a ray hit.
	float cos_light = abs(dot(cross_e / twice_area, L));
	if (cos_light < 1e-4) {
		return vec3(0.0);
	}

	// Emitted radiance at the point, as material_emission() gives it for the HG0 closest hit (UV1 only).
	MaterialData mat = rt_entry_material(em.geometry_idx);
	vec3 emission_tex = vec3(0.0);
	if ((mat.flags & RT_MAT_FLAG_HAS_EMISSION_TEX) != 0u) {
		vec2 uv = fetch_uv(geom, i0, i1, i2, bary) * mat.uv1_scale.xy + mat.uv1_offset.xy;
		emission_tex = textureLod(sampler2D(bindless_textures[nonuniformEXT(rt_texture_index(mat.emission_texture))], SAMPLER_LINEAR_WITH_MIPMAPS_REPEAT), uv, 0.0).rgb;
	}
	vec3 Le = (mat.flags & RT_MAT_FLAG_EMISSION_ADD) != 0u ? mat.emission_color + emission_tex : mat.emission_color * emission_tex;
	Le *= mat.emission_strength * scene_data_block.data.emissive_exposure_normalization;
	if (max(Le.r, max(Le.g, Le.b)) <= 0.0) {
		return vec3(0.0);
	}

	// Stop the shadow ray just short of the emitter so it doesn't hit itself.
	vec3 shadow = lights_trace_shadow_ray(hit_pos, L, dist * 0.999, RT_SHADOW_GROUPS_MASK & p_receiver_shadow_mask, rng_state);
	if (all(lessThanEqual(shadow, vec3(0.0)))) {
		return vec3(0.0);
	}

	vec3 brdf_diffuse, brdf_specular;
	evalCombinedBRDFSeparate(N, L, V, material, brdf_diffuse, brdf_specular);

	// Area PDF is 1 / (triangle_count * area); converting to solid angle
	// multiplies by dist^2 / cos_light.
	float area = 0.5 * twice_area;
	return (brdf_diffuse + brdf_specular) * Le * shadow * (cos_light * float(em.primitive_count) * area / dist_sq);
}

// gather_lights() packs every directional light before the positional ones.
uint lights_directional_count(uint light_count) {
	uint count = 0u;
	while (count < light_count && lights_get_type(count) == RT_LIGHT_TYPE_DIRECTIONAL) {
		count++;
	}
	return count;
}

// Selects one light of rt_light_buffer[first, first + count) or, with p_mesh_count > 0, of those and the
// emissive meshes (r_idx >= first + count picks mesh r_idx - first - count). Returns false if none can add light.
// Fork: by resampled importance sampling over lights_selection_weight() (PATHTRACER_TESTING.md B3: uniform
// selection picked a far spot light as often as the sun and left directly lit pixels black), keeping
// NVIDIA's light_cull_mask test. With few candidates every one is weighed; with many, RT_LIGHT_RESERVOIR_SIZE
// random ones. Emissive meshes join the candidates (step 6).
bool lights_select(vec3 hit_pos, vec3 N, bool p_two_sided, uint first, uint count, uint p_mesh_count, uint instance_layers,
		inout uint rng_state, out uint r_idx, out float r_select_pdf) {
	r_idx = first;
	r_select_pdf = 1.0;
	const uint total_count = count + p_mesh_count;
	if (total_count == 0u) {
		return false;
	}

	const bool enumerate_all = total_count <= uint(RT_LIGHT_RESERVOIR_SIZE);
	const uint candidate_count = enumerate_all ? total_count : uint(RT_LIGHT_RESERVOIR_SIZE);
	float weight_sum = 0.0;
	float selected_weight = 0.0;

	for (uint i = 0u; i < candidate_count; i++) {
		uint c = enumerate_all ? i : min(uint(rand(rng_state) * float(total_count)), total_count - 1u);
		float w = 0.0;
		if (c < count) {
			RTLightData light = lights_get(first + c);
			// light_cull_mask: the light only affects intersecting layers.
			if ((light.light_masks & instance_layers & 0xFFFFFu) != 0u) {
				w = lights_selection_weight(light, hit_pos, N, p_two_sided);
			}
		} else {
			w = lights_mesh_selection_weight(rt_emissive_meshes[c - count], hit_pos, N);
		}
		if (w <= 0.0) {
			continue;
		}
		weight_sum += w;
		if (rand(rng_state) * weight_sum < w) {
			r_idx = first + c;
			selected_weight = w;
		}
	}

	if (weight_sum <= 0.0) {
		return false;
	}

	// RIS with uniformly drawn candidates: the effective selection PDF is
	// w / (total_count / candidate_count * weight_sum). With enumerate_all this
	// is exactly w / weight_sum.
	r_select_pdf = selected_weight * float(candidate_count) / (float(total_count) * weight_sum);
	return true;
}

// Unweighted contribution of one omni or spot light, one shadow ray.
vec3 lights_evaluate_positional(RTLightData light, vec3 hit_pos, vec3 N, vec3 V, MaterialProperties material,
		inout uint rng_state, bool is_indirect_bounce, uint p_receiver_shadow_mask) {
	vec3 to_light = light.position - hit_pos;
	float dist_sq = dot(to_light, to_light);

	// Early out: outside max range.
	if (light.max_range_squared != 0.0 && dist_sq > light.max_range_squared) {
		return vec3(0.0);
	}

	float dist = sqrt(dist_sq);
	vec3 L;
	float shadow_dist;

	if (light.radius <= 0.01) {
		// True point light: exact direction.
		L = to_light / max(dist, 0.0001);
		shadow_dist = dist;
	} else {
		// Sphere light: cone sampling for soft shadows.
		LightSample ls = lights_prepare_sample(hit_pos, light);
		float light_pdf;
		L = lights_sample_cone(ls, rand2(rng_state), light_pdf);
		float t_center = dot(to_light, L);
		vec3 perp = to_light - t_center * L;
		float perp_sq = dot(perp, perp);
		float dt = sqrt(max(0.0, light.radius * light.radius - perp_sq));
		shadow_dist = max(0.0, t_center - dt);
	}

	// Spot cone early-out.
	float spot_atten = 1.0;
	if (light.type == RT_LIGHT_TYPE_SPOT) {
		float one_minus_scos = 1.0 + dot(L, lights_rotate(light.orientation, vec3(0.0, 0.0, -1.0)));
		if (one_minus_scos >= light.one_minus_cos_spot) {
			return vec3(0.0);
		}
		float spot_rim = max(1e-4, one_minus_scos / light.one_minus_cos_spot);
		spot_atten = 1.0 - pow(spot_rim, light.inv_spot_attenuation);
	}

	// From the light center, as in raster, so area lights keep a sharp projection.
	vec3 projector_color = lights_projector_color(light, -to_light / max(dist, 0.0001));
	if (all(lessThanEqual(projector_color, vec3(0.0)))) {
		return vec3(0.0);
	}

	vec3 shadow_transmittance = lights_shadow_transmittance(light, hit_pos, L, shadow_dist, p_receiver_shadow_mask, rng_state);

	// Evaluate BRDF (diffuse incl. backlight, specular separately for specular_amount control).
	vec3 brdf_diffuse, brdf_specular;
	evalCombinedBRDFSeparate(N, L, V, material, brdf_diffuse, brdf_specular);

	// Distance attenuation.
	LightSample ls_atten;
	ls_atten.distance_sq = dist_sq;
	float atten = lights_get_attenuation(ls_atten, light.inv_max_range, light.attenuation) * spot_atten;

	float spec_mul = lights_get_specular_multiplier(light.specular_amount, material.roughness);
	vec3 brdf_value = brdf_diffuse + brdf_specular * spec_mul;

	float indirect_mul = is_indirect_bounce ? light.indirect_energy : 1.0;

	// NdotL is already included in brdf_value.
	return brdf_value * light.emission * projector_color * shadow_transmittance * atten * indirect_mul;
}

// Unweighted contribution of one directional light, one shadow ray.
vec3 lights_evaluate_directional(RTLightData light, vec3 hit_pos, vec3 N, vec3 V, MaterialProperties material,
		inout uint rng_state, bool is_indirect_bounce, uint p_receiver_shadow_mask) {
	LightSample ls = lights_prepare_sample(hit_pos, light);
	float light_pdf;
	vec3 L = lights_sample_cone(ls, rand2(rng_state), light_pdf);

	if (dot(N, L) <= 0.0 && !godotShadesBackfacingLight(material)) {
		return vec3(0.0);
	}

	vec3 shadow_transmittance = lights_shadow_transmittance(light, hit_pos, L, ls.max_distance, p_receiver_shadow_mask, rng_state);

	vec3 brdf_diffuse, brdf_specular;
	evalCombinedBRDFSeparate(N, L, V, material, brdf_diffuse, brdf_specular);

	float spec_mul = lights_get_specular_multiplier(light.specular_amount, material.roughness);
	vec3 brdf_value = brdf_diffuse + brdf_specular * spec_mul;

	float indirect_mul = is_indirect_bounce ? light.indirect_energy : 1.0;

	return brdf_value * light.emission * shadow_transmittance * indirect_mul;
}

// NEE with one shadow ray to a single light selected among all lights.
// Fork: and among p_mesh_count emissive meshes (PATHTRACER_TESTING.md step 6).
vec3 lights_evaluate_direct_lighting(
		vec3 hit_pos,
		vec3 N,
		vec3 V,
		MaterialProperties material,
		inout uint rng_state,
		bool is_indirect_bounce,
		uint light_count,
		uint instance_layers,
		uint p_receiver_shadow_mask,
		uint p_mesh_count) {
	uint idx;
	float select_pdf;
	if (!lights_select(hit_pos, N, godotShadesBackfacingLight(material), 0u, light_count, p_mesh_count, instance_layers, rng_state, idx, select_pdf)) {
		return vec3(0.0);
	}

	if (idx >= light_count) {
		return lights_sample_emissive_mesh(idx - light_count, hit_pos, N, V, material, p_receiver_shadow_mask, rng_state) / max(select_pdf, 1e-10);
	}

	RTLightData light = lights_get(idx);
	vec3 contribution;
	if (light.type == RT_LIGHT_TYPE_DIRECTIONAL) {
		contribution = lights_evaluate_directional(light, hit_pos, N, V, material,
				rng_state, is_indirect_bounce, p_receiver_shadow_mask);
	} else {
		contribution = lights_evaluate_positional(light, hit_pos, N, V, material,
				rng_state, is_indirect_bounce, p_receiver_shadow_mask);
	}
	return contribution / max(select_pdf, 1e-10);
}

// NEE with up to two shadow rays: one to a directional light and one to a
// positional light, each selected within its own group.
vec3 lights_evaluate_direct_lighting_per_group(
		vec3 hit_pos,
		vec3 N,
		vec3 V,
		MaterialProperties material,
		inout uint rng_state,
		bool is_indirect_bounce,
		uint light_count,
		uint instance_layers,
		uint p_receiver_shadow_mask) {
	vec3 result = vec3(0.0);
	uint directional_count = lights_directional_count(light_count);

	uint idx;
	float select_pdf;
	bool two_sided = godotShadesBackfacingLight(material);
	if (lights_select(hit_pos, N, two_sided, 0u, directional_count, 0u, instance_layers, rng_state, idx, select_pdf)) {
		vec3 contribution = lights_evaluate_directional(lights_get(idx), hit_pos, N, V, material,
				rng_state, is_indirect_bounce, p_receiver_shadow_mask);
		result += contribution / max(select_pdf, 1e-10);
	}
	if (lights_select(hit_pos, N, two_sided, directional_count, light_count - directional_count, 0u, instance_layers, rng_state, idx, select_pdf)) {
		vec3 contribution = lights_evaluate_positional(lights_get(idx), hit_pos, N, V, material,
				rng_state, is_indirect_bounce, p_receiver_shadow_mask);
		result += contribution / max(select_pdf, 1e-10);
	}
	return result;
}
