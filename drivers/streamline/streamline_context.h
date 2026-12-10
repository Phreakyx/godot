/**************************************************************************/
/*  streamline_context.h                                                  */
/**************************************************************************/
/*                         This file is part of:                          */
/*                             GODOT ENGINE                               */
/*                        https://godotengine.org                         */
/**************************************************************************/
/* Copyright (c) 2014-present Godot Engine contributors (see AUTHORS.md). */
/* Copyright (c) 2007-2014 Juan Linietsky, Ariel Manzur.                  */
/*                                                                        */
/* Permission is hereby granted, free of charge, to any person obtaining  */
/* a copy of this software and associated documentation files (the        */
/* "Software"), to deal in the Software without restriction, including    */
/* without limitation the rights to use, copy, modify, merge, publish,    */
/* distribute, sublicense, and/or sell copies of the Software, and to     */
/* permit persons to whom the Software is furnished to do so, subject to  */
/* the following conditions:                                              */
/*                                                                        */
/* The above copyright notice and this permission notice shall be         */
/* included in all copies or substantial portions of the Software.        */
/*                                                                        */
/* THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,        */
/* EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF     */
/* MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. */
/* IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY   */
/* CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT,   */
/* TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE      */
/* SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.                 */
/**************************************************************************/

#pragma once

#ifdef STREAMLINE_ENABLED
#include "core/templates/safe_refcount.h"
#include "drivers/streamline/streamline_data.h"
#include "drivers/streamline/streamline_headers.h"
class StreamlineContext {
public:
	// Interposer
	PFun_slInit *slInit = nullptr;
	PFun_slShutdown *slShutdown = nullptr;
	PFun_slIsFeatureSupported *slIsFeatureSupported = nullptr;
	PFun_slGetFeatureFunction *slGetFeatureFunction = nullptr;

	PFun_slGetNewFrameToken *slGetNewFrameToken = nullptr;
	PFun_slAllocateResources *slAllocateResources = nullptr;
	PFun_slFreeResources *slFreeResources = nullptr;
	PFun_slEvaluateFeature *slEvaluateFeature = nullptr;
	// Fork: Streamline 2.14.16 deprecates PFun_slSetTag; NVIDIA's DLSS path keeps slSetTag until NVIDIA moves to slSetTagForFrame.
	GODOT_PUSH_IGNORE_DEPRECATION()
	PFun_slSetTag *slSetTag = nullptr;
	GODOT_POP_IGNORE_DEPRECATION()
	PFun_slSetConstants *slSetConstants = nullptr;
	PFun_slSetFeatureLoaded *slSetFeatureLoaded = nullptr;
	PFun_slSetD3DDevice *slSetD3DDevice = nullptr;

	// Reflex
	// Fork: WR-04. reflex_options is main-thread only. Requests come from other threads too (the
	// DLSS-G requirement from the render thread, set_parameter() from any thread), so they go
	// through this atomic mailbox, which the main thread applies at
	// STREAMLINE_MARKER_BEFORE_MESSAGE_LOOP (reflex_apply_requests()).
	sl::ReflexOptions reflex_options;
	SafeNumeric<uint32_t> reflex_requested_mode{ (uint32_t)sl::ReflexMode::eOff };
	SafeNumeric<uint32_t> reflex_requested_frame_limit_us;
	SafeFlag reflex_required_by_dlssg;
	SafeFlag reflex_requests_changed;
	// Set by the main thread once options with Reflex on are submitted; read on the render thread.
	SafeFlag reflex_running;
	PFun_slReflexGetState *slReflexGetState = nullptr;
	PFun_slReflexSetOptions *slReflexSetOptions = nullptr;
	PFun_slReflexSleep *slReflexSleep = nullptr;

	// PCL
	sl::PCLOptions pcl_options;
	bool pcl_options_dirty = true;
	PFun_slPCLSetMarker *slPCLSetMarker = nullptr;
	PFun_slPCLSetOptions *slPCLSetOptions = nullptr;

	// DLSS Super Resolution
	PFun_slDLSSGetOptimalSettings *slDLSSGetOptimalSettings = nullptr;
	PFun_slDLSSGetState *slDLSSGetState = nullptr;
	PFun_slDLSSSetOptions *slDLSSSetOptions = nullptr;
	char dlss_default_preset = '?';
	char dlss_rr_default_preset = '?';

	// DLSS only accepts render sizes within the ranges its quality modes report, and those ranges
	// have gaps between them, so a size derived from an arbitrary resolution scale often matches no
	// mode at all and makes DLSS drop upscaling entirely. Rounds r_render_* down to the exact size
	// of the nearest mode that is not larger than requested, and returns true if it changed them.
	// Sizes a mode already accepts are left untouched. Queries the Super Resolution table, matching
	// DLSSEffect::create_context.
	bool dlss_clamp_render_size(int p_target_width, int p_target_height, int &r_render_width, int &r_render_height);

	// DLSS Ray Reconstruction (DLSS-D / DLSS-RR)
	PFun_slDLSSDGetOptimalSettings *slDLSSDGetOptimalSettings = nullptr;
	PFun_slDLSSDGetState *slDLSSDGetState = nullptr;
	PFun_slDLSSDSetOptions *slDLSSDSetOptions = nullptr;

	// DLSS Frame Generation
	PFun_slDLSSGGetState *slDLSSGGetState = nullptr;
	PFun_slDLSSGSetOptions *slDLSSGSetOptions = nullptr;

	// NIS
	PFun_slNISSetOptions *slNISSetOptions = nullptr;

	// D3D12
	void *func_D3D12GetInterface = nullptr;
	void *func_D3D12CreateDevice = nullptr;
	void *func_DXGIGetDebugInterface1 = nullptr;
	void *func_CreateDXGIFactory = nullptr;
	void *func_CreateDXGIFactory1 = nullptr;
	void *func_CreateDXGIFactory2 = nullptr;

	void load_functions(bool d3d12);
	void load_functions_post_init();
	static const char *result_to_string(sl::Result result);

	// Main thread only.
	void reflex_set_options(const sl::ReflexOptions &opts);
	// Main thread only: submits the mailbox's requests if any changed.
	void reflex_apply_requests();
	// Any thread.
	void reflex_request_mode(sl::ReflexMode p_mode);
	void reflex_request_frame_limit_us(uint32_t p_frame_limit_us);
	// DLSS-G renders magenta frames when Reflex is not running (DLSSGStatus::eFailReflexNotDetectedAtRuntime),
	// so Reflex is forced on for as long as frame generation is active. Any thread.
	void reflex_set_required_by_dlssg(bool p_required);
	// Main thread only.
	bool reflex_is_active() const { return reflex_options.mode != sl::ReflexMode::eOff; }
	// True once Reflex options with Reflex on have actually been submitted to Streamline, which
	// happens on the main thread. DLSS-G must not be enabled before that. Any thread.
	bool reflex_is_running() const { return reflex_running.is_set(); }
	void reflex_sleep(sl::FrameToken *frameToken);
	void reflex_get_state(sl::ReflexState &reflexState);
	void pcl_set_options(const sl::PCLOptions &opts);
	void pcl_marker(sl::FrameToken *frameToken, sl::PCLMarker marker);
	sl::FrameToken *get_new_frame_token();

	void dlssg_disable();

	static void initialize(bool d3d12);

	static StreamlineContext &get();

	sl::FrameToken *last_token = nullptr; // Main thread only.
	sl::FrameToken *render_token = nullptr; // Token of the draw being rendered; render thread only.
	bool is_game = false;

	sl::ViewportHandle dlssg_viewport;
	int dlssg_delay = 0;
	bool dlssg_active() const { return (uint32_t)dlssg_viewport != UINT_MAX; }
	// Last reported DLSSGStatus bitmask, used to only log status changes.
	uint32_t dlssg_last_status = 0;
	void dlssg_report_status(const sl::ViewportHandle &p_viewport);

#if STREAMLINE_ENABLED_VULKAN
	StreamlineCapabilities enumerate_support_vulkan(void *vk_physical_device);
#endif
#if STREAMLINE_ENABLED_D3D12
	void init_device_d3d12(void *d3d_device);
	StreamlineCapabilities enumerate_support_d3d12(void *d3d_adapter_luid);
#endif

	StreamlineCapabilities streamline_capabilities;
};
#endif
