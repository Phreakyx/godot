/**************************************************************************/
/*  test_fork_canvas_cull.cpp                                             */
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

#include "tests/test_macros.h"

TEST_FORCE_LINK(test_fork_canvas_cull)

#include "core/object/worker_thread_pool.h"
#include "core/templates/fork_backends.h"
#include "core/templates/hash_set.h"
#include "core/templates/local_vector.h"
#include "core/templates/rb_map.h"
#include "servers/rendering/renderer_canvas_cull.h"
#include "servers/rendering/rendering_server.h"
#include "servers/rendering/rendering_server_globals.h"

// Fork: contract tests for RendererCanvasCull's walk (Phase 5.1 gap plan 05.1-08, FORK_BACKEND_CANVAS_CULL_SPLIT,
// see kb/project/threading-and-frame-pacing.md). The test's own walk is the oracle: behind children, the item,
// the other children, one list per z joined in z order. The engine's draw list, each drawn item's z_final,
// final_transform, final_modulate and global_rect_cache, and the visibility notifier order must match it with
// the macro at 0 (upstream's serial walk) and at 1 (the split), on trees above and below the split size.
namespace TestForkCanvasCull {

using Item = RendererCanvasCull::Item;

struct Expected {
	const RendererCanvasRender::Item *item = nullptr;
	int z = 0;
	Transform2D xform;
	Color modulate;
	Rect2 rect;
};

struct Oracle {
	Rect2 clip;
	RBMap<int, LocalVector<Expected>> lists;
	LocalVector<const Item::VisibilityNotifierData *> notifiers;

	void walk(const Item *p_item, const Transform2D &p_parent_xform, const Color &p_modulate, int p_z) {
		if (!p_item->visible) {
			return;
		}
		const Color modulate = p_item->modulate * p_modulate;
		Rect2 rect = p_item->get_rect();
		if (p_item->visibility_notifier && p_item->visibility_notifier->area.size != Vector2()) {
			rect = rect.merge(p_item->visibility_notifier->area);
		}
		const Transform2D final_xform = p_parent_xform * p_item->xform_curr;
		Rect2 global_rect = final_xform.xform(rect);
		global_rect.position += clip.position;
		const int z = p_item->z_relative ? CLAMP(p_z + p_item->z_index, RSE::CANVAS_ITEM_Z_MIN, RSE::CANVAS_ITEM_Z_MAX) : p_item->z_index;

		for (const Item *child : p_item->child_items) {
			if (child->behind) {
				walk(child, final_xform, modulate, z);
			}
		}
		if ((p_item->commands != nullptr || p_item->visibility_notifier) && clip.intersects(global_rect, true)) {
			if (p_item->commands != nullptr) {
				Expected e;
				e.item = p_item;
				e.z = z;
				e.xform = final_xform;
				e.modulate = modulate * p_item->self_modulate;
				e.rect = global_rect;
				e.rect.position -= clip.position;
				if (!lists.has(z)) {
					lists.insert(z, LocalVector<Expected>());
				}
				lists[z].push_back(e);
			}
			if (p_item->visibility_notifier) {
				notifiers.push_back(p_item->visibility_notifier);
			}
		}
		for (const Item *child : p_item->child_items) {
			if (!child->behind) {
				walk(child, final_xform, modulate, z);
			}
		}
	}
};

// One canvas with a parent item and p_count children; p_mesh_at puts a mesh command on one child, whose rect needs
// a storage query (a split chunk leaves it to the drawing thread).
static void check_tree(int p_count, int p_mesh_at) {
	RenderingServer *rs = RenderingServer::get_singleton();
	REQUIRE(rs != nullptr);
	REQUIRE(RSG::canvas != nullptr);
	MESSAGE("FORK_BACKEND_CANVAS_CULL_SPLIT=", FORK_BACKEND_CANVAS_CULL_SPLIT, " worker threads=", WorkerThreadPool::get_singleton()->get_thread_count(), " children=", p_count);

	LocalVector<RID> items;
	const RID canvas = rs->canvas_create();
	const RID parent = rs->canvas_item_create();
	items.push_back(parent);
	rs->canvas_item_set_parent(parent, canvas);
	rs->canvas_item_set_transform(parent, Transform2D(0.0, Vector2(10, 20)));
	rs->canvas_item_add_rect(parent, Rect2(0, 0, 8, 8), Color(1, 1, 1));
	RID mesh;
	RID mesh_child;

	for (int i = 0; i < p_count; i++) {
		const RID child = rs->canvas_item_create();
		items.push_back(child);
		rs->canvas_item_set_parent(child, parent);
		rs->canvas_item_set_draw_index(child, i);
		rs->canvas_item_set_transform(child, Transform2D(0.001 * i, Vector2((i % 80) * 31.0, (i / 80) * 17.0 - 40.0)));
		rs->canvas_item_add_rect(child, Rect2(-2, -2, 4, 4), Color(1, 1, 1));
		rs->canvas_item_set_z_index(child, (i % 3) - 1);
		if (i % 5 == 0) {
			rs->canvas_item_set_modulate(child, Color(0.5, 0.75, 1.0, 1.0));
		}
		if (i % 9 == 0) {
			rs->canvas_item_set_self_modulate(child, Color(1.0, 0.25, 0.5, 0.75));
		}
		if (i % 7 == 0) {
			rs->canvas_item_set_draw_behind_parent(child, true);
		}
		if (i % 11 == 0) {
			rs->canvas_item_set_visible(child, false);
		}
		if (i % 13 == 0) {
			const RID grandchild = rs->canvas_item_create();
			items.push_back(grandchild);
			rs->canvas_item_set_parent(grandchild, child);
			rs->canvas_item_set_transform(grandchild, Transform2D(0.5, Vector2(3, 5)));
			rs->canvas_item_add_rect(grandchild, Rect2(0, 0, 2, 2), Color(1, 1, 1));
		}
		if (i % 97 == 0) {
			rs->canvas_item_set_visibility_notifier(child, true, Rect2(-2, -2, 4, 4), Callable(), Callable());
		}
		if (i % 101 == 0) {
			rs->canvas_item_set_update_when_visible(child, true);
		}
		if (i == p_mesh_at) {
			mesh = rs->mesh_create();
			mesh_child = child;
			rs->canvas_item_add_mesh(child, mesh);
		}
	}

	RendererCanvasCull::Canvas *canvas_ptr = RSG::canvas->canvas_owner.get_or_null(canvas);
	REQUIRE(canvas_ptr != nullptr);
	const Item *parent_item = RSG::canvas->canvas_item_owner.get_or_null(parent);
	REQUIRE(parent_item != nullptr);

	const Rect2 clip(0, 0, 1920, 1080);
	for (int pass = 0; pass < 2; pass++) {
		if (pass == 1) {
			// Pass 1 runs the notifier and serial paths again: no viewport takes the notifiers off the list
			// between passes here, and the mesh child's rect is clean after pass 0 (no storage query, no stop).
			while (SelfList<Item::VisibilityNotifierData> *e = RSG::canvas->visibility_notifier_list.first()) {
				e->self()->just_visible = false;
				RSG::canvas->visibility_notifier_list.remove(e);
			}
			if (mesh_child.is_valid()) {
				rs->canvas_item_add_rect(mesh_child, Rect2(-1, -1, 2, 2), Color(1, 1, 1)); // Dirties its rect.
			}
		}
		RSG::canvas->render_canvas(RID(), canvas_ptr, Transform2D(), nullptr, nullptr, clip, RSE::CANVAS_ITEM_TEXTURE_FILTER_LINEAR, RSE::CANVAS_ITEM_TEXTURE_REPEAT_DISABLED, false, false, 0xFFFFFFFF);

		// After the render: the children are sorted by draw index and every rect is computed.
		Oracle oracle;
		oracle.clip = clip;
		oracle.walk(parent_item, Transform2D(), Color(1, 1, 1, 1), 0);
		REQUIRE(!oracle.lists.is_empty());

		const RendererCanvasRender::Item *item = oracle.lists.front()->value()[0].item;
		int expected_count = 0;
		int mismatches = 0;
		bool chain_ok = true;
		for (const KeyValue<int, LocalVector<Expected>> &kv : oracle.lists) {
			for (const Expected &e : kv.value) {
				expected_count++;
				if (item != e.item) {
					chain_ok = false;
					break;
				}
				if (item->z_final != e.z || item->final_transform != e.xform || item->final_modulate != e.modulate || item->global_rect_cache != e.rect) {
					mismatches++;
				}
				item = item->next;
			}
			if (!chain_ok) {
				break;
			}
		}
		CHECK_MESSAGE(chain_ok, "The draw list leaves the oracle's order (pass ", pass, ").");
		CHECK_MESSAGE(item == nullptr, "The draw list does not end after the oracle's last item (pass ", pass, ").");
		CHECK_MESSAGE(mismatches == 0, "Drawn items with a different z, transform, modulate or rect (pass ", pass, ").");
		CHECK(expected_count > p_count / 4); // A sanity floor: the grid puts part of the tree outside the clip.

		// The notifier list adds at the front, so its order is the walk order reversed.
		HashSet<const Item::VisibilityNotifierData *> ours;
		for (const Item::VisibilityNotifierData *n : oracle.notifiers) {
			ours.insert(n);
			CHECK(n->just_visible);
		}
		LocalVector<const Item::VisibilityNotifierData *> listed;
		for (SelfList<Item::VisibilityNotifierData> *e = RSG::canvas->visibility_notifier_list.first(); e; e = e->next()) {
			if (ours.has(e->self())) {
				listed.push_back(e->self());
			}
		}
		REQUIRE(listed.size() == oracle.notifiers.size());
		bool notifier_order = true;
		for (uint32_t i = 0; i < listed.size(); i++) {
			notifier_order = notifier_order && listed[i] == oracle.notifiers[oracle.notifiers.size() - 1 - i];
		}
		CHECK_MESSAGE(notifier_order, "The visibility notifier order differs from the walk (pass ", pass, ").");
	}

	for (int i = int(items.size()) - 1; i >= 0; i--) {
		rs->free_rid(items[i]);
	}
	rs->free_rid(canvas);
	if (mesh.is_valid()) {
		rs->free_rid(mesh);
	}
}

TEST_CASE("[Fork][CanvasCull] A tree above the split size matches the oracle") {
	check_tree(3000, -1);
}

TEST_CASE("[Fork][CanvasCull] A tree below the split size matches the oracle") {
	check_tree(300, -1);
}

TEST_CASE("[Fork][CanvasCull] A chunk with a storage-backed rect matches the oracle") {
	check_tree(3000, 1500);
}

// A child drawn behind a repeat source reads the source's final_transform before the source writes it, so the
// serial walk gives it last frame's value. Child 1,500 is a repeat source that turns every frame, with a child
// drawn behind it; child 1,501 in the same chunk has a mesh that updates when visible, so the chunk falls back to
// the serial walk every frame. The behind child's rect must use the transform from before the render (code
// review WR-02: a chunk that culled the source before falling back handed the re-cull this frame's value).
TEST_CASE("[Fork][CanvasCull] A behind child of a turning repeat source reads last frame's transform") {
	RenderingServer *rs = RenderingServer::get_singleton();
	REQUIRE(rs != nullptr);
	REQUIRE(RSG::canvas != nullptr);
	MESSAGE("FORK_BACKEND_CANVAS_CULL_SPLIT=", FORK_BACKEND_CANVAS_CULL_SPLIT);

	LocalVector<RID> items;
	const RID canvas = rs->canvas_create();
	const RID parent = rs->canvas_item_create();
	items.push_back(parent);
	rs->canvas_item_set_parent(parent, canvas);
	rs->canvas_item_set_transform(parent, Transform2D(0.0, Vector2(10, 20)));
	RID source;
	RID behind;
	const RID mesh = rs->mesh_create();
	for (int i = 0; i < 3000; i++) {
		const RID child = rs->canvas_item_create();
		items.push_back(child);
		rs->canvas_item_set_parent(child, parent);
		rs->canvas_item_set_draw_index(child, i);
		rs->canvas_item_set_transform(child, Transform2D(0.0, Vector2((i % 80) * 31.0, (i / 80) * 17.0)));
		rs->canvas_item_add_rect(child, Rect2(-2, -2, 4, 4), Color(1, 1, 1));
		if (i == 1500) {
			source = child;
			rs->canvas_set_item_repeat(child, Point2(40, 30), 2);
			behind = rs->canvas_item_create();
			items.push_back(behind);
			rs->canvas_item_set_parent(behind, child);
			rs->canvas_item_set_draw_behind_parent(behind, true);
			rs->canvas_item_set_transform(behind, Transform2D(0.0, Vector2(6, 4)));
			rs->canvas_item_add_rect(behind, Rect2(0, 0, 3, 3), Color(1, 1, 1));
		} else if (i == 1501) {
			rs->canvas_item_add_mesh(child, mesh);
			rs->canvas_item_set_update_when_visible(child, true);
		}
	}

	RendererCanvasCull::Canvas *canvas_ptr = RSG::canvas->canvas_owner.get_or_null(canvas);
	REQUIRE(canvas_ptr != nullptr);
	const Item *parent_item = RSG::canvas->canvas_item_owner.get_or_null(parent);
	const Item *source_item = RSG::canvas->canvas_item_owner.get_or_null(source);
	const Item *behind_item = RSG::canvas->canvas_item_owner.get_or_null(behind);
	REQUIRE(parent_item != nullptr);
	REQUIRE(source_item != nullptr);
	REQUIRE(behind_item != nullptr);

	// The rect of _cull_canvas_item() for the behind child, with p_source_xform as the repeat source's transform.
	const Rect2 clip(0, 0, 1920, 1080);
	auto behind_rect = [&](const Transform2D &p_source_xform) {
		const Transform2D final_xform = ((Transform2D() * parent_item->xform_curr) * source_item->xform_curr) * behind_item->xform_curr;
		const Point2 repeat_size = source_item->repeat_size;
		const int repeat_times = source_item->repeat_times;
		Rect2 global_rect = final_xform.xform(behind_item->get_rect());
		Rect2 corner_rect = global_rect;
		corner_rect.position -= p_source_xform.basis_xform((repeat_times / 2) * repeat_size);
		global_rect = corner_rect;
		const Size2 size_x_offset = p_source_xform.basis_xform(repeat_times * Size2(repeat_size.x, 0));
		corner_rect.position += size_x_offset;
		global_rect = global_rect.merge(corner_rect);
		corner_rect.position += p_source_xform.basis_xform(repeat_times * Size2(0, repeat_size.y));
		global_rect = global_rect.merge(corner_rect);
		corner_rect.position -= size_x_offset;
		global_rect = global_rect.merge(corner_rect);
		global_rect.position += clip.position;
		global_rect.position -= clip.position;
		return global_rect;
	};

	for (int pass = 0; pass < 3; pass++) {
		rs->canvas_item_set_transform(source, Transform2D(0.3 * (pass + 1), Vector2(600, 300)));
		const Transform2D last_frame = source_item->final_transform;
		RSG::canvas->render_canvas(RID(), canvas_ptr, Transform2D(), nullptr, nullptr, clip, RSE::CANVAS_ITEM_TEXTURE_FILTER_LINEAR, RSE::CANVAS_ITEM_TEXTURE_REPEAT_DISABLED, false, false, 0xFFFFFFFF);

		const Transform2D this_frame = (Transform2D() * parent_item->xform_curr) * source_item->xform_curr;
		CHECK(source_item->final_transform == this_frame);
		REQUIRE(behind_rect(last_frame) != behind_rect(this_frame)); // The case can tell the two apart.
		CHECK_MESSAGE(behind_item->global_rect_cache == behind_rect(last_frame), "The behind child read this frame's repeat source transform (pass ", pass, ").");
	}

	for (int i = int(items.size()) - 1; i >= 0; i--) {
		rs->free_rid(items[i]);
	}
	rs->free_rid(canvas);
	rs->free_rid(mesh);
}

} // namespace TestForkCanvasCull
