#include "ui_core.h"

////////////////////////////////
//~ Globals & Nil Sentinels

UI_Box ui_nil_box =
{
	&ui_nil_box,
	&ui_nil_box,
	&ui_nil_box,
	&ui_nil_box,
	&ui_nil_box,
	&ui_nil_box,
	&ui_nil_box,
};

UI_AnimNode ui_nil_anim_node =
{
	&ui_nil_anim_node,
	&ui_nil_anim_node,
	&ui_nil_anim_node,
	&ui_nil_anim_node,
};

static UI_State *ui_state = 0;

////////////////////////////////
//~ Internal Helpers

static u64
ui_hash_from_string(u64 seed, String8 string)
{
	u64 result = seed;
	for(u64 i = 0; i < string.size; i += 1)
	{
		result = ((result << 5) + result) + string.str[i];
	}
	return result;
}

static void
ui_init_stacks(UI_State *state)
{
	#define UI_InitStack(Upper, Lower, Type, Default) \
		state->Lower##_nil_stack_top.next = 0; \
		state->Lower##_nil_stack_top.v = (Default); \
		state->Lower##_stack.top = &state->Lower##_nil_stack_top; \
		state->Lower##_stack.bottom_val = (Default); \
		state->Lower##_stack.free = 0; \
		state->Lower##_stack.auto_pop = 0; \
		state->Lower##_stack.gen = 0;
	UI_StackList(UI_InitStack)
	#undef UI_InitStack
}

static void
ui_auto_pop_stacks(UI_State *state)
{
	#define UI_AutoPopStack(Upper, Lower, Type, Default) \
		if(state->Lower##_stack.auto_pop) \
		{ \
			ui_pop_##Lower(); \
			state->Lower##_stack.auto_pop = 0; \
		}
	UI_StackList(UI_AutoPopStack)
	#undef UI_AutoPopStack
}

static FNT_Metrics
ui_fnt_metrics_stub(FNT_Tag font, f32 size)
{
	(void)font;
	FNT_Metrics m = {0};
	m.ascent = size * 0.8f;
	m.descent = size * 0.2f;
	m.line_gap = size * 0.2f;
	m.capital_height = size * 0.7f;
	return m;
}

static UI_TextRun
ui_text_run_stub(FNT_Tag font, f32 size, f32 tab_size, FNT_RasterFlags flags, String8 string)
{
	(void)font;
	(void)tab_size;
	(void)flags;
	UI_TextRun run = {0};
	run.dim.x = (f32)string.size * (size * 0.55f);
	run.dim.y = size * 1.2f;
	return run;
}

////////////////////////////////
//~ Basic Type Functions

String8
ui_hash_part_from_key_string(String8 string)
{
	String8 result = string;
	u64 delimiter_pos = str8_find_needle(string, 0, str8_lit("###"), 0);
	if(delimiter_pos < string.size)
	{
		result = str8_skip(string, delimiter_pos);
	}
	return result;
}

String8
ui_display_part_from_key_string(String8 string)
{
	String8 result = string;
	u64 delimiter_pos = str8_find_needle(string, 0, str8_lit("##"), 0);
	if(delimiter_pos < string.size)
	{
		result = str8_range(string.str, string.str + delimiter_pos);
	}
	return result;
}

UI_Key
ui_key_zero(void)
{
	UI_Key result = {0};
	return result;
}

UI_Key
ui_key_make(u64 v)
{
	UI_Key result = { v };
	return result;
}

UI_Key
ui_key_from_string(UI_Key seed_key, String8 string)
{
	UI_Key result = {0};
	if(string.size != 0)
	{
		String8 hash_part = ui_hash_part_from_key_string(string);
		result.u64[0] = ui_hash_from_string(seed_key.u64[0], hash_part);
	}
	return result;
}

UI_Key
ui_key_from_stringf(UI_Key seed_key, char *fmt, ...)
{
	Temp scratch = scratch_begin(0, 0);
	va_list args;
	va_start(args, fmt);
	String8 string = str8fv(scratch.arena, fmt, args);
	va_end(args);
	UI_Key result = ui_key_from_string(seed_key, string);
	scratch_end(scratch);
	return result;
}

bool
ui_key_match(UI_Key a, UI_Key b)
{
	return (a.u64[0] == b.u64[0]);
}

////////////////////////////////
//~ Event & Text Operation Functions

UI_EventNode *
ui_event_list_push(Arena *arena, UI_EventList *list, UI_Event *v)
{
	UI_EventNode *node = push_array(arena, UI_EventNode, 1);
	node->v = *v;
	DLLPushBack(list->first, list->last, node);
	list->count += 1;
	return node;
}

void
ui_eat_event_node(UI_EventList *list, UI_EventNode *node)
{
	DLLRemove(list->first, list->last, node);
	list->count -= 1;
}

bool
ui_char_is_scan_boundary(u8 c)
{
	bool is_alnum = ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_');
	return !is_alnum;
}

i64
ui_scanned_column_from_column(String8 string, i64 start_column, Side side)
{
	i64 dir = (side == Side_Max) ? 1 : -1;
	i64 col = start_column;
	i64 max_col = (i64)string.size;

	if(dir > 0)
	{
		while(col < max_col && ui_char_is_scan_boundary(string.str[col])) { col += 1; }
		while(col < max_col && !ui_char_is_scan_boundary(string.str[col])) { col += 1; }
	}
	else
	{
		while(col > 0 && ui_char_is_scan_boundary(string.str[col - 1])) { col -= 1; }
		while(col > 0 && !ui_char_is_scan_boundary(string.str[col - 1])) { col -= 1; }
	}
	return col;
}

UI_TxtOp
ui_single_line_txt_op_from_event(Arena *arena, UI_Event *event, String8 string, Rng1U64 cursor_range, u64 cursor, u64 mark)
{
	UI_TxtOp op = {0};
	op.cursor = cursor;
	op.mark = mark;
	op.range = r1u64(cursor, cursor);

	u64 sel_min = Min(cursor, mark);
	u64 sel_max = Max(cursor, mark);
	bool has_selection = (sel_min != sel_max);

	if(event->kind == UI_EventKind_Text)
	{
		op.replace = str8_copy(arena, event->string);
		op.range = r1u64(sel_min, sel_max);
		op.cursor = sel_min + event->string.size;
		op.mark = op.cursor;
	}
	else if(event->kind == UI_EventKind_Navigate)
	{
		i64 new_cursor = (i64)cursor;
		if(event->delta_unit == UI_EventDeltaUnit_Char)
		{
			new_cursor += event->delta_2i32.x;
		}
		else if(event->delta_unit == UI_EventDeltaUnit_Word)
		{
			Side side = (event->delta_2i32.x > 0) ? Side_Max : Side_Min;
			new_cursor = ui_scanned_column_from_column(string, new_cursor, side);
		}
		else if(event->delta_unit == UI_EventDeltaUnit_Line || event->delta_unit == UI_EventDeltaUnit_Whole)
		{
			new_cursor = (event->delta_2i32.x > 0) ? (i64)cursor_range.max : (i64)cursor_range.min;
		}
		new_cursor = Clamp(new_cursor, (i64)cursor_range.min, (i64)cursor_range.max);
		op.cursor = (u64)new_cursor;
		if(!(event->flags & UI_EventFlag_KeepMark))
		{
			op.mark = op.cursor;
		}
	}
	else if(event->kind == UI_EventKind_Edit)
	{
		if(event->flags & UI_EventFlag_Copy)
		{
			op.copy = str8_substr(string, r1u64(sel_min, sel_max));
		}
		if(event->flags & UI_EventFlag_Delete)
		{
			if(has_selection)
			{
				op.range = r1u64(sel_min, sel_max);
				op.cursor = sel_min;
				op.mark = sel_min;
			}
			else if(event->delta_2i32.x < 0 && cursor > cursor_range.min)
			{
				u64 del_start = (event->delta_unit == UI_EventDeltaUnit_Word)
					? (u64)ui_scanned_column_from_column(string, (i64)cursor, Side_Min)
					: (cursor - 1);
				op.range = r1u64(del_start, cursor);
				op.cursor = del_start;
				op.mark = del_start;
			}
			else if(event->delta_2i32.x > 0 && cursor < cursor_range.max)
			{
				u64 del_end = (event->delta_unit == UI_EventDeltaUnit_Word)
					? (u64)ui_scanned_column_from_column(string, (i64)cursor, Side_Max)
					: (cursor + 1);
				op.range = r1u64(cursor, del_end);
				op.cursor = cursor;
				op.mark = cursor;
			}
		}
	}
	return op;
}

String8
ui_push_string_replace_range(Arena *arena, String8 string, Rng1U64 range, String8 replace)
{
	u64 min_idx = Min(range.min, string.size);
	u64 max_idx = Min(range.max, string.size);
	String8 prefix = str8_prefix(string, min_idx);
	String8 suffix = str8_skip(string, max_idx);
	u64 total_size = prefix.size + replace.size + suffix.size;
	u8 *buf = push_array_no_zero(arena, u8, total_size + 1);
	MemoryCopy(buf, prefix.str, prefix.size);
	MemoryCopy(buf + prefix.size, replace.str, replace.size);
	MemoryCopy(buf + prefix.size + replace.size, suffix.str, suffix.size);
	buf[total_size] = 0;
	return str8(buf, total_size);
}

////////////////////////////////
//~ Size & Scroll Point Functions

UI_Size
ui_size(UI_SizeKind kind, f32 value, f32 strictness)
{
	UI_Size result = { kind, value, strictness };
	return result;
}

UI_ScrollPt
ui_scroll_pt(i64 idx, f32 off)
{
	UI_ScrollPt pt = { idx, off };
	return pt;
}

void
ui_scroll_pt_target_idx(UI_ScrollPt *v, i64 idx)
{
	i64 delta = idx - v->idx;
	v->idx = idx;
	v->off -= (f32)delta;
}

void
ui_scroll_pt_clamp_idx(UI_ScrollPt *v, Rng1I64 range)
{
	if(v->idx < range.min)
	{
		v->idx = range.min;
		v->off = 0.0f;
	}
	else if(v->idx > range.max)
	{
		v->idx = range.max;
		v->off = 0.0f;
	}
}

////////////////////////////////
//~ Box Type Functions

bool
ui_box_is_nil(UI_Box *box)
{
	return (box == 0 || box == &ui_nil_box);
}

UI_BoxRec
ui_box_rec_df(UI_Box *box, UI_Box *root, u64 sib_member_off, u64 child_member_off)
{
	UI_BoxRec result = {0};
	result.next = &ui_nil_box;

	UI_Box *first_child = *(UI_Box **)((u8 *)box + child_member_off);
	if(!ui_box_is_nil(first_child))
	{
		result.next = first_child;
		result.push_count = 1;
	}
	else
	{
		for(UI_Box *p = box; !ui_box_is_nil(p) && p != root; p = p->parent)
		{
			UI_Box *next_sib = *(UI_Box **)((u8 *)p + sib_member_off);
			if(!ui_box_is_nil(next_sib))
			{
				result.next = next_sib;
				break;
			}
			result.pop_count += 1;
		}
	}
	return result;
}

void
ui_box_list_push(Arena *arena, UI_BoxList *list, UI_Box *box)
{
	UI_BoxNode *node = push_array(arena, UI_BoxNode, 1);
	node->box = box;
	SLLQueuePush(list->first, list->last, node);
	list->count += 1;
}

////////////////////////////////
//~ State Allocation & Selection

UI_State *
ui_state_alloc(void)
{
	Arena *arena = arena_alloc();
	UI_State *state = push_array(arena, UI_State, 1);
	state->arena = arena;
	state->build_arenas[0] = arena_alloc();
	state->build_arenas[1] = arena_alloc();
	state->drag_state_arena = arena_alloc();

	state->box_table_size = 4096;
	state->box_table = push_array(arena, UI_BoxHashSlot, state->box_table_size);

	state->anim_slots_count = 1024;
	state->anim_slots = push_array(arena, UI_AnimSlot, state->anim_slots_count);
	state->lru_anim_node = &ui_nil_anim_node;
	state->mru_anim_node = &ui_nil_anim_node;

	state->tags_cache_slots_count = 256;
	state->tags_cache_slots = push_array(arena, UI_TagsCacheSlot, state->tags_cache_slots_count);

	state->theme_pattern_cache_slots_count = 512;
	state->theme_pattern_cache_slots = push_array(arena, UI_ThemePatternCacheSlot, state->theme_pattern_cache_slots_count);

	state->default_animation_rate = 15.0f;
	ui_init_stacks(state);
	return state;
}

void
ui_state_release(UI_State *state)
{
	if(state != 0)
	{
		if(ui_state == state)
		{
			ui_state = 0;
		}
		arena_release(state->drag_state_arena);
		arena_release(state->build_arenas[0]);
		arena_release(state->build_arenas[1]);
		arena_release(state->arena);
	}
}

UI_Box *
ui_root_from_state(UI_State *state)
{
	return state ? state->root : &ui_nil_box;
}

bool
ui_animating_from_state(UI_State *state)
{
	return state ? state->is_animating : 0;
}

void
ui_select_state(UI_State *state)
{
	ui_state = state;
}

UI_State *
ui_get_selected_state(void)
{
	return ui_state;
}

////////////////////////////////
//~ Implicit State Accessors / Mutators

Arena *
ui_build_arena(void)
{
	return ui_state->build_arenas[ui_state->build_index % 2];
}

WM_Window
ui_window(void)
{
	return ui_state->window;
}

Vec2F32
ui_mouse(void)
{
	return ui_state->mouse;
}

FNT_Tag
ui_icon_font(void)
{
	return ui_state->icon_info.icon_font;
}

String8
ui_icon_string_from_kind(UI_IconKind icon_kind)
{
	String8 result = {0};
	if(icon_kind < UI_IconKind_COUNT)
	{
		result = ui_state->icon_info.icon_kind_text_map[icon_kind];
	}
	return result;
}

f32
ui_dt(void)
{
	return ui_state->animation_dt;
}

bool
ui_next_event(UI_Event **ev)
{
	bool found = 0;
	if(ui_state->events != 0)
	{
		UI_EventNode *node = (*ev == 0) ? ui_state->events->first : 0;
		if(*ev != 0)
		{
			for(UI_EventNode *n = ui_state->events->first; n != 0; n = n->next)
			{
				if(&n->v == *ev)
				{
					node = n->next;
					break;
				}
			}
		}
		if(node != 0)
		{
			*ev = &node->v;
			found = 1;
		}
	}
	return found;
}

void
ui_eat_event(UI_Event *ev)
{
	if(ui_state->events != 0 && ev != 0)
	{
		for(UI_EventNode *n = ui_state->events->first; n != 0; n = n->next)
		{
			if(&n->v == ev)
			{
				ui_eat_event_node(ui_state->events, n);
				break;
			}
		}
	}
}

UI_EventList ui_event_list_from_wm_events(Arena *arena, WM_Window window, WM_EventList events)
{
	UI_EventList list = {0};
	for(WM_Event *wm_ev = events.first; wm_ev != 0; wm_ev = wm_ev->next)
	{
		if(wm_ev->window.u64[0] != window.u64[0])
		{
			continue;
		}

		UI_Event ev = {0};
		ev.key          = wm_ev->key;
		ev.modifiers    = wm_ev->modifiers;
		ev.pos          = wm_ev->pos;
		ev.delta_2f32   = wm_ev->delta;
		ev.timestamp_us = wm_ev->timestamp_us;

		switch(wm_ev->kind)
		{
			default: break;
			case WM_EventKind_Press:
			{
				ev.kind = UI_EventKind_Press;
				if(wm_ev->key == WM_Key_Enter || wm_ev->key == WM_Key_Space)
				{
					ev.slot = UI_EventActionSlot_Accept;
				}
				else if(wm_ev->key == WM_Key_Esc)
				{
					ev.slot = UI_EventActionSlot_Cancel;
				}
			} break;
			case WM_EventKind_Release:
			{
				ev.kind = UI_EventKind_Release;
			} break;
			case WM_EventKind_MouseMove:
			{
				ev.kind = UI_EventKind_MouseMove;
			} break;
			case WM_EventKind_Scroll:
			{
				ev.kind = UI_EventKind_Scroll;
			} break;
			case WM_EventKind_Text:
			{
				ev.kind = UI_EventKind_Text;
				if(wm_ev->character != 0)
				{
					u8 *buf = push_array(arena, u8, 4);
					u32 len = utf8_encode(buf, wm_ev->character);
					ev.string = str8(buf, len);
				}
			} break;
			case WM_EventKind_FileDrop:
			{
				ev.kind = UI_EventKind_FileDrop;
				for(String8Node *sn = wm_ev->strings.first; sn != 0; sn = sn->next)
				{
					str8_list_push(arena, &ev.paths, str8_copy(arena, sn->string));
				}
			} break;
		}

		if(ev.kind != UI_EventKind_Null)
		{
			ui_event_list_push(arena, &list, &ev);
		}
	}
	return list;
}

bool
ui_key_press(WM_Modifiers mods, WM_Key key)
{
	bool result = 0;
	UI_Event *ev = 0;
	while(ui_next_event(&ev))
	{
		if(ev->kind == UI_EventKind_Press && ev->key == key && ev->modifiers == mods)
		{
			ui_eat_event(ev);
			result = 1;
			break;
		}
	}
	return result;
}

bool
ui_key_release(WM_Modifiers mods, WM_Key key)
{
	bool result = 0;
	UI_Event *ev = 0;
	while(ui_next_event(&ev))
	{
		if(ev->kind == UI_EventKind_Release && ev->key == key && ev->modifiers == mods)
		{
			ui_eat_event(ev);
			result = 1;
			break;
		}
	}
	return result;
}

bool
ui_text(u32 character)
{
	bool result = 0;
	UI_Event *ev = 0;
	while(ui_next_event(&ev))
	{
		if(ev->kind == UI_EventKind_Text && ev->string.size > 0 && (u32)ev->string.str[0] == character)
		{
			ui_eat_event(ev);
			result = 1;
			break;
		}
	}
	return result;
}

bool
ui_slot_press(UI_EventActionSlot slot)
{
	bool result = 0;
	UI_Event *ev = 0;
	while(ui_next_event(&ev))
	{
		if(ev->kind == UI_EventKind_Press && ev->slot == slot)
		{
			ui_eat_event(ev);
			result = 1;
			break;
		}
	}
	return result;
}

void
ui_set_autocomplete_string(String8 string)
{
	ui_state->autocomplete_string = str8_copy(ui_build_arena(), string);
}

String8
ui_autocomplete_string(void)
{
	return ui_state->autocomplete_string;
}

String8
ui_autocomplete(void)
{
	return ui_state->autocomplete_string;
}

Vec2F32
ui_drag_start_mouse(void)
{
	return ui_state->drag_start_mouse;
}

Vec2F32
ui_drag_delta(void)
{
	return sub_2f32(ui_state->mouse, ui_state->drag_start_mouse);
}

void
ui_store_drag_data(String8 string)
{
	arena_clear(ui_state->drag_state_arena);
	ui_state->drag_state_data = str8_copy(ui_state->drag_state_arena, string);
}

String8
ui_get_drag_data(u64 min_required_size)
{
	String8 result = {0};
	if(ui_state->drag_state_data.size >= min_required_size)
	{
		result = ui_state->drag_state_data;
	}
	return result;
}

UI_Key
ui_hot_key(void)
{
	return ui_state->hot_box_key;
}

UI_Key
ui_active_key(UI_MouseButtonKind button_kind)
{
	return ui_state->active_box_key[button_kind];
}

UI_Key
ui_drop_hot_key(void)
{
	return ui_state->drop_hot_box_key;
}

void
ui_kill_action(void)
{
	for(u32 i = 0; i < UI_MouseButtonKind_COUNT; i += 1)
	{
		ui_state->active_box_key[i] = ui_key_zero();
	}
}

UI_Box *
ui_box_from_key(UI_Key key)
{
	UI_Box *result = &ui_nil_box;
	if(!ui_key_match(key, ui_key_zero()))
	{
		u64 slot_idx = key.u64[0] % ui_state->box_table_size;
		for(UI_Box *box = ui_state->box_table[slot_idx].hash_first; !ui_box_is_nil(box) && box != 0; box = box->hash_next)
		{
			if(ui_key_match(box->key, key))
			{
				result = box;
				break;
			}
		}
	}
	return result;
}

////////////////////////////////
//~ Animation Cache

f32
ui_anim_(UI_Key key, UI_AnimParams *params)
{
	f32 result = params->target;
	if(!ui_key_match(key, ui_key_zero()))
	{
		u64 slot_idx = key.u64[0] % ui_state->anim_slots_count;
		UI_AnimSlot *slot = &ui_state->anim_slots[slot_idx];
		UI_AnimNode *node = 0;

		for(UI_AnimNode *n = slot->first; n != 0 && n != &ui_nil_anim_node; n = n->slot_next)
		{
			if(ui_key_match(n->key, key))
			{
				node = n;
				break;
			}
		}

		if(node == 0)
		{
			node = ui_state->free_anim_node;
			if(node != 0)
			{
				SLLStackPop_N(ui_state->free_anim_node, slot_next);
			}
			else
			{
				node = push_array(ui_state->arena, UI_AnimNode, 1);
			}
			MemoryZeroStruct(node);
			node->key = key;
			node->current = params->initial;
			node->first_touched_build_index = ui_state->build_index;
			DLLPushBack_NP(slot->first, slot->last, node, slot_next, slot_prev);
		}

		if(params->reset)
		{
			node->current = params->initial;
		}
		node->params = *params;
		node->last_touched_build_index = ui_state->build_index;

		f32 rate = (params->rate > 0.0f) ? params->rate : ui_state->default_animation_rate;
		f32 t = 1.0f - powf(2.0f, -rate * ui_state->animation_dt);
		node->current += (params->target - node->current) * t;

		f32 eps = (params->epsilon > 0.0f) ? params->epsilon : 0.001f;
		if(fabsf(params->target - node->current) <= eps)
		{
			node->current = params->target;
		}
		else
		{
			ui_state->is_animating = 1;
		}
		result = node->current;
	}
	return result;
}

////////////////////////////////
//~ Box Building & Hierarchy

UI_Key
ui_active_seed_key(void)
{
	UI_Box *parent = ui_top_parent();
	UI_Key result = ui_key_zero();
	for(UI_Box *p = parent; !ui_box_is_nil(p); p = p->parent)
	{
		if(!ui_key_match(p->key, ui_key_zero()))
		{
			result = p->key;
			break;
		}
	}
	return result;
}

UI_Box *
ui_build_box_from_key(UI_BoxFlags flags, UI_Key key)
{
	ui_state->build_box_count += 1;

	UI_Box *parent = ui_top_parent();
	UI_BoxFlags resolved_flags = (flags | ui_top_flags()) & ~ui_top_omit_flags();

	UI_Box *box = ui_box_from_key(key);
	bool is_transient = ui_key_match(key, ui_key_zero());
	bool is_first_frame = ui_box_is_nil(box);

	if(is_first_frame)
	{
		if(!is_transient && ui_state->first_free_box != 0)
		{
			box = ui_state->first_free_box;
			SLLStackPop(ui_state->first_free_box);
			MemoryZeroStruct(box);
		}
		else
		{
			Arena *alloc_arena = is_transient ? ui_build_arena() : ui_state->arena;
			box = push_array(alloc_arena, UI_Box, 1);
		}
		box->first_touched_build_index = ui_state->build_index;
		box->key = key;

		if(!is_transient)
		{
			u64 slot_idx = key.u64[0] % ui_state->box_table_size;
			DLLPushBack_NP(ui_state->box_table[slot_idx].hash_first, ui_state->box_table[slot_idx].hash_last, box, hash_next, hash_prev);
		}
	}

	// Reset per-build tree links
	box->first = &ui_nil_box;
	box->last = &ui_nil_box;
	box->next = &ui_nil_box;
	box->prev = &ui_nil_box;
	box->parent = parent;
	box->child_count = 0;

	if(!ui_box_is_nil(parent))
	{
		DLLPushBack_NPZ(&ui_nil_box, parent->first, parent->last, box, next, prev);
		parent->child_count += 1;
	}

	// Equip per-build properties from stacks
	box->flags = resolved_flags;
	box->tags_key = ui_top_tags_key();
	box->string = str8_zero();
	box->text_align = ui_top_text_alignment();
	box->fixed_position.x = ui_top_fixed_x();
	box->fixed_position.y = ui_top_fixed_y();
	box->fixed_size.x = ui_top_fixed_width();
	box->fixed_size.y = ui_top_fixed_height();
	box->min_size.x = ui_top_min_width();
	box->min_size.y = ui_top_min_height();
	box->pref_size[Axis2_X] = ui_top_pref_width();
	box->pref_size[Axis2_Y] = ui_top_pref_height();
	box->child_layout_axis = ui_top_child_layout_axis();
	box->hover_cursor = ui_top_hover_cursor();
	box->fastpath_codepoint = ui_top_fastpath_codepoint();
	box->group_key = ui_top_group_key();
	box->custom_draw = 0;
	box->custom_draw_user_data = 0;
	box->background_color = ui_top_background_color();
	box->text_color = ui_top_text_color();
	box->border_color = ui_top_border_color();
	box->overlay_color = v4f32(0, 0, 0, 0);
	box->font = ui_top_font();
	box->font_size = ui_top_font_size();
	box->tab_size = ui_top_tab_size();
	box->text_raster_flags = ui_top_text_raster_flags();
	box->corner_radii[Corner_00] = ui_top_corner_radius_00();
	box->corner_radii[Corner_01] = ui_top_corner_radius_01();
	box->corner_radii[Corner_10] = ui_top_corner_radius_10();
	box->corner_radii[Corner_11] = ui_top_corner_radius_11();
	box->visual_margin.x = ui_top_visual_margin_x();
	box->visual_margin.y = ui_top_visual_margin_y();
	box->blur_size = ui_top_blur_size();
	box->transparency = ui_top_transparency();
	box->squish = ui_top_squish();
	box->text_padding = ui_top_text_padding();
	box->border_thickness = ui_top_border_thickness();
	box->last_touched_build_index = ui_state->build_index;

	// Update per-box animations
	bool is_hot = ui_key_match(ui_state->hot_box_key, key) && !is_transient;
	bool is_active = ui_key_match(ui_state->active_box_key[UI_MouseButtonKind_Left], key) && !is_transient;
	bool is_disabled = !!(box->flags & UI_BoxFlag_Disabled);

	f32 hot_rate = (ui_state->animation_info.hot_animation_rate > 0.0f) ? ui_state->animation_info.hot_animation_rate : 20.0f;
	f32 act_rate = (ui_state->animation_info.active_animation_rate > 0.0f) ? ui_state->animation_info.active_animation_rate : 25.0f;
	f32 dt = ui_state->animation_dt;

	f32 hot_target = is_hot ? 1.0f : 0.0f;
	f32 act_target = is_active ? 1.0f : 0.0f;
	f32 dis_target = is_disabled ? 1.0f : 0.0f;

	box->hot_t += (hot_target - box->hot_t) * (1.0f - powf(2.0f, -hot_rate * dt));
	box->active_t += (act_target - box->active_t) * (1.0f - powf(2.0f, -act_rate * dt));
	box->disabled_t += (dis_target - box->disabled_t) * (1.0f - powf(2.0f, -hot_rate * dt));

	if(fabsf(hot_target - box->hot_t) > 0.001f || fabsf(act_target - box->active_t) > 0.001f)
	{
		ui_state->is_animating = 1;
	}
	else
	{
		box->hot_t = hot_target;
		box->active_t = act_target;
	}

	ui_auto_pop_stacks(ui_state);
	return box;
}

UI_Box *
ui_build_box_from_string(UI_BoxFlags flags, String8 string)
{
	UI_Key seed = (flags & UI_BoxFlag_DisableIDString) ? ui_key_zero() : ui_active_seed_key();
	UI_Key key = (flags & UI_BoxFlag_DisableIDString) ? ui_key_zero() : ui_key_from_string(seed, string);
	UI_Box *box = ui_build_box_from_key(flags, key);
	if(flags & UI_BoxFlag_DrawText)
	{
		ui_box_equip_display_string(box, string);
	}
	return box;
}

UI_Box *
ui_build_box_from_stringf(UI_BoxFlags flags, char *fmt, ...)
{
	Temp scratch = scratch_begin(0, 0);
	va_list args;
	va_start(args, fmt);
	String8 string = str8fv(scratch.arena, fmt, args);
	va_end(args);
	UI_Box *box = ui_build_box_from_string(flags, string);
	scratch_end(scratch);
	return box;
}

void
ui_box_equip_display_string(UI_Box *box, String8 string)
{
	String8 display = ui_display_part_from_key_string(string);
	box->string = str8_copy(ui_build_arena(), display);
	box->flags |= UI_BoxFlag_HasDisplayString;
	box->display_trun = ui_text_run_stub(box->font, box->font_size, box->tab_size, box->text_raster_flags, box->string);
}

void
ui_box_equip_custom_draw(UI_Box *box, UI_BoxCustomDrawFunctionType *custom_draw, void *user_data)
{
	box->custom_draw = custom_draw;
	box->custom_draw_user_data = user_data;
}

String8
ui_box_display_string(UI_Box *box)
{
	return box->string;
}

Vec2F32
ui_box_text_position(UI_Box *box)
{
	Vec2F32 pos = box->rect.min;
	f32 box_w = box->rect.max.x - box->rect.min.x;
	f32 box_h = box->rect.max.y - box->rect.min.y;
	f32 text_w = box->display_trun.dim.x;
	f32 text_h = box->display_trun.dim.y;

	if(box->text_align == UI_TextAlign_Center)
	{
		pos.x += (box_w - text_w) * 0.5f;
	}
	else if(box->text_align == UI_TextAlign_Right)
	{
		pos.x += box_w - text_w - box->text_padding;
	}
	else
	{
		pos.x += box->text_padding;
	}
	pos.y += (box_h - text_h) * 0.5f;
	return pos;
}

////////////////////////////////
//~ Signals & Hit Testing

UI_Signal
ui_signal_from_box(UI_Box *box)
{
	UI_Signal sig = {0};
	sig.box = box;
	if(ui_box_is_nil(box) || (box->flags & UI_BoxFlag_Disabled))
	{
		return sig;
	}

	bool is_transient = ui_key_match(box->key, ui_key_zero());
	Vec2F32 mouse = ui_state->mouse;
	bool mouse_in_rect = contains_2f32(box->rect, mouse);

	// Clip against parent clipping rects
	for(UI_Box *p = box->parent; !ui_box_is_nil(p); p = p->parent)
	{
		if(p->flags & UI_BoxFlag_Clip)
		{
			if(!contains_2f32(p->rect, mouse))
			{
				mouse_in_rect = 0;
				break;
			}
		}
	}

	if(mouse_in_rect)
	{
		sig.f |= UI_SignalFlag_MouseOver;
		if(!is_transient)
		{
			ui_state->hot_box_key = box->key;
			sig.f |= UI_SignalFlag_Hovering;
		}
	}

	// Process mouse button events
	if((box->flags & UI_BoxFlag_MouseClickable) && !is_transient)
	{
		UI_Event *ev = 0;
		while(ui_next_event(&ev))
		{
			if(ev->kind == UI_EventKind_Press && mouse_in_rect)
			{
				UI_MouseButtonKind btn = UI_MouseButtonKind_COUNT;
				UI_SignalFlags press_flag = 0;
				if(ev->key == WM_Key_LeftMouseButton)   { btn = UI_MouseButtonKind_Left;   press_flag = UI_SignalFlag_LeftPressed; }
				if(ev->key == WM_Key_MiddleMouseButton) { btn = UI_MouseButtonKind_Middle; press_flag = UI_SignalFlag_MiddlePressed; }
				if(ev->key == WM_Key_RightMouseButton)  { btn = UI_MouseButtonKind_Right;  press_flag = UI_SignalFlag_RightPressed; }

				if(btn < UI_MouseButtonKind_COUNT)
				{
					ui_state->active_box_key[btn] = box->key;
					ui_state->drag_start_mouse = mouse;
					sig.f |= press_flag;
					sig.event_flags = ev->modifiers;
					ui_eat_event(ev);
				}
			}
			else if(ev->kind == UI_EventKind_Release)
			{
				UI_MouseButtonKind btn = UI_MouseButtonKind_COUNT;
				UI_SignalFlags rel_flag = 0;
				UI_SignalFlags clk_flag = 0;
				if(ev->key == WM_Key_LeftMouseButton)   { btn = UI_MouseButtonKind_Left;   rel_flag = UI_SignalFlag_LeftReleased;   clk_flag = UI_SignalFlag_LeftClicked; }
				if(ev->key == WM_Key_MiddleMouseButton) { btn = UI_MouseButtonKind_Middle; rel_flag = UI_SignalFlag_MiddleReleased; clk_flag = UI_SignalFlag_MiddleClicked; }
				if(ev->key == WM_Key_RightMouseButton)  { btn = UI_MouseButtonKind_Right;  rel_flag = UI_SignalFlag_RightReleased;  clk_flag = UI_SignalFlag_RightClicked; }

				if(btn < UI_MouseButtonKind_COUNT && ui_key_match(ui_state->active_box_key[btn], box->key))
				{
					ui_state->active_box_key[btn] = ui_key_zero();
					sig.f |= rel_flag;
					if(mouse_in_rect)
					{
						sig.f |= clk_flag;
					}
					sig.event_flags = ev->modifiers;
					ui_eat_event(ev);
				}
			}
		}

		if(ui_key_match(ui_state->active_box_key[UI_MouseButtonKind_Left], box->key))   { sig.f |= UI_SignalFlag_LeftDragging; }
		if(ui_key_match(ui_state->active_box_key[UI_MouseButtonKind_Middle], box->key)) { sig.f |= UI_SignalFlag_MiddleDragging; }
		if(ui_key_match(ui_state->active_box_key[UI_MouseButtonKind_Right], box->key))  { sig.f |= UI_SignalFlag_RightDragging; }
	}

	// Process scroll wheel events
	if((box->flags & UI_BoxFlag_Scroll) && mouse_in_rect)
	{
		UI_Event *ev = 0;
		while(ui_next_event(&ev))
		{
			if(ev->kind == UI_EventKind_Scroll)
			{
				sig.scroll.x += (i16)ev->delta_2f32.x;
				sig.scroll.y += (i16)ev->delta_2f32.y;
				ui_eat_event(ev);
			}
		}
	}

	return sig;
}

////////////////////////////////
//~ 5-Pass Layout Solver

void
ui_calc_sizes_standalone__in_place(UI_Box *root, Axis2 axis)
{
	for(UI_Box *b = root; !ui_box_is_nil(b); b = ui_box_rec_df_pre(b, root).next)
	{
		UI_Size size = b->pref_size[axis];
		if(size.kind == UI_SizeKind_Pixels)
		{
			b->fixed_size.v[axis] = size.value;
		}
		else if(size.kind == UI_SizeKind_TextContent)
		{
			f32 text_dim = (axis == Axis2_X) ? b->display_trun.dim.x : b->display_trun.dim.y;
			b->fixed_size.v[axis] = text_dim + size.value * 2.0f + b->text_padding * 2.0f;
		}
		b->fixed_size.v[axis] = Max(b->fixed_size.v[axis], b->min_size.v[axis]);
	}
}

void
ui_calc_sizes_upwards_dependent__in_place(UI_Box *root, Axis2 axis)
{
	for(UI_Box *b = root; !ui_box_is_nil(b); b = ui_box_rec_df_pre(b, root).next)
	{
		UI_Size size = b->pref_size[axis];
		if(size.kind == UI_SizeKind_ParentPct)
		{
			UI_Box *fixed_ancestor = &ui_nil_box;
			for(UI_Box *p = b->parent; !ui_box_is_nil(p); p = p->parent)
			{
				if(p->pref_size[axis].kind == UI_SizeKind_Pixels ||
				   p->pref_size[axis].kind == UI_SizeKind_TextContent ||
				   p->pref_size[axis].kind == UI_SizeKind_ParentPct ||
				   p == root)
				{
					fixed_ancestor = p;
					break;
				}
			}
			if(!ui_box_is_nil(fixed_ancestor))
			{
				b->fixed_size.v[axis] = fixed_ancestor->fixed_size.v[axis] * size.value;
				b->fixed_size.v[axis] = Max(b->fixed_size.v[axis], b->min_size.v[axis]);
			}
		}
	}
}

void
ui_calc_sizes_downwards_dependent__in_place(UI_Box *root, Axis2 axis)
{
	UI_BoxRec rec = {0};
	for(UI_Box *b = root; !ui_box_is_nil(b); b = rec.next)
	{
		rec = ui_box_rec_df_pre(b, root);
		if(rec.pop_count > 0)
		{
			UI_Box *p = b->parent;
			for(i32 i = 0; i < rec.pop_count && !ui_box_is_nil(p); i += 1, p = p->parent)
			{
				if(p->pref_size[axis].kind == UI_SizeKind_ChildrenSum)
				{
					f32 sum = 0.0f;
					for(UI_Box *child = p->first; !ui_box_is_nil(child); child = child->next)
					{
						if(child->flags & (UI_BoxFlag_FloatingX << axis)) { continue; }
						if(p->child_layout_axis == axis)
						{
							sum += child->fixed_size.v[axis];
						}
						else
						{
							sum = Max(sum, child->fixed_size.v[axis]);
						}
					}
					p->fixed_size.v[axis] = Max(sum, p->min_size.v[axis]);
				}
			}
		}
	}

	// Ensure root itself computes ChildrenSum if needed
	if(root->pref_size[axis].kind == UI_SizeKind_ChildrenSum)
	{
		f32 sum = 0.0f;
		for(UI_Box *child = root->first; !ui_box_is_nil(child); child = child->next)
		{
			if(child->flags & (UI_BoxFlag_FloatingX << axis)) { continue; }
			if(root->child_layout_axis == axis)
			{
				sum += child->fixed_size.v[axis];
			}
			else
			{
				sum = Max(sum, child->fixed_size.v[axis]);
			}
		}
		root->fixed_size.v[axis] = Max(sum, root->min_size.v[axis]);
	}
}

void
ui_layout_enforce_constraints__in_place(UI_Box *root, Axis2 axis)
{
	for(UI_Box *b = root; !ui_box_is_nil(b); b = ui_box_rec_df_pre(b, root).next)
	{
		if(b->child_layout_axis == axis && !(b->flags & (UI_BoxFlag_AllowOverflowX << axis)))
		{
			f32 total_allowed = b->fixed_size.v[axis];
			f32 total_size = 0.0f;
			f32 total_weighted_size = 0.0f;

			for(UI_Box *child = b->first; !ui_box_is_nil(child); child = child->next)
			{
				if(child->flags & (UI_BoxFlag_FloatingX << axis)) { continue; }
				total_size += child->fixed_size.v[axis];
				total_weighted_size += child->fixed_size.v[axis] * (1.0f - child->pref_size[axis].strictness);
			}

			f32 violation = total_size - total_allowed;
			if(violation > 0.0f && total_weighted_size > 0.0f)
			{
				for(UI_Box *child = b->first; !ui_box_is_nil(child); child = child->next)
				{
					if(child->flags & (UI_BoxFlag_FloatingX << axis)) { continue; }
					f32 fixup_weight = child->fixed_size.v[axis] * (1.0f - child->pref_size[axis].strictness);
					f32 fixup = violation * (fixup_weight / total_weighted_size);
					child->fixed_size.v[axis] = Max(child->min_size.v[axis], child->fixed_size.v[axis] - fixup);
				}
			}
		}
		else if(b->child_layout_axis != axis && !(b->flags & (UI_BoxFlag_AllowOverflowX << axis)))
		{
			f32 allowed = b->fixed_size.v[axis];
			for(UI_Box *child = b->first; !ui_box_is_nil(child); child = child->next)
			{
				if(child->flags & (UI_BoxFlag_FloatingX << axis)) { continue; }
				if(child->fixed_size.v[axis] > allowed)
				{
					f32 max_shrink = child->fixed_size.v[axis] * (1.0f - child->pref_size[axis].strictness);
					f32 shrink = Min(child->fixed_size.v[axis] - allowed, max_shrink);
					child->fixed_size.v[axis] = Max(child->min_size.v[axis], child->fixed_size.v[axis] - shrink);
				}
			}
		}

		// Re-solve upwards-dependent children after parent constraint fixup
		for(UI_Box *child = b->first; !ui_box_is_nil(child); child = child->next)
		{
			if(child->pref_size[axis].kind == UI_SizeKind_ParentPct)
			{
				child->fixed_size.v[axis] = Max(child->min_size.v[axis], b->fixed_size.v[axis] * child->pref_size[axis].value);
			}
		}
	}
}

void
ui_layout_position__in_place(UI_Box *root, Axis2 axis)
{
	for(UI_Box *b = root; !ui_box_is_nil(b); b = ui_box_rec_df_pre(b, root).next)
	{
		f32 layout_pos = 0.0f;
		f32 bounds = 0.0f;

		for(UI_Box *child = b->first; !ui_box_is_nil(child); child = child->next)
		{
			f32 original_pos = child->fixed_position.v[axis];
			if(!(child->flags & (UI_BoxFlag_FloatingX << axis)))
			{
				child->fixed_position.v[axis] = layout_pos;
				if(b->child_layout_axis == axis)
				{
					layout_pos += child->fixed_size.v[axis];
					bounds += child->fixed_size.v[axis];
				}
				else
				{
					bounds = Max(bounds, child->fixed_size.v[axis]);
				}
			}

			if(child->flags & (UI_BoxFlag_AnimatePosX << axis))
			{
				if(child->first_touched_build_index == child->last_touched_build_index)
				{
					child->fixed_position_animated.v[axis] = child->fixed_position.v[axis];
				}
				else
				{
					f32 rate = (ui_state->animation_info.scroll_animation_rate > 0.0f) ? ui_state->animation_info.scroll_animation_rate : 25.0f;
					child->fixed_position_animated.v[axis] += (child->fixed_position.v[axis] - child->fixed_position_animated.v[axis]) * (1.0f - powf(2.0f, -rate * ui_state->animation_dt));
				}
			}
			else
			{
				child->fixed_position_animated.v[axis] = child->fixed_position.v[axis];
			}

			f32 view_off = (child->flags & (UI_BoxFlag_SkipViewOffX << axis)) ? 0.0f : b->view_off.v[axis];
			child->rect.min.v[axis] = b->rect.min.v[axis] + child->fixed_position_animated.v[axis] - floorf(view_off);
			child->rect.max.v[axis] = child->rect.min.v[axis] + child->fixed_size.v[axis];
			child->position_delta.v[axis] = child->fixed_position.v[axis] - original_pos;
		}

		b->view_bounds.v[axis] = bounds;
	}
}

void
ui_layout_root(UI_Box *root, Axis2 axis)
{
	ui_calc_sizes_standalone__in_place(root, axis);
	ui_calc_sizes_upwards_dependent__in_place(root, axis);
	ui_calc_sizes_downwards_dependent__in_place(root, axis);
	ui_layout_enforce_constraints__in_place(root, axis);
	ui_layout_position__in_place(root, axis);
}

////////////////////////////////
//~ Top-Level Build & Draw Entrypoints

void
ui_begin_build(WM_Window window, Vec2I32 client_size, Vec2F32 mouse, UI_EventList *events, UI_IconInfo *icon_info, UI_Theme *theme, UI_AnimationInfo *animation_info, f32 real_dt, f32 animation_dt)
{
	(void)real_dt;
	ui_state->build_index += 1;
	arena_clear(ui_build_arena());

	ui_state->window = window;
	ui_state->window_client_size = client_size;
	ui_state->mouse = mouse;
	ui_state->events = events;
	if(icon_info != 0)      { ui_state->icon_info = *icon_info; }
	if(animation_info != 0) { ui_state->animation_info = *animation_info; }
	ui_state->theme = theme;
	ui_state->animation_dt = (animation_dt > 0.0f) ? animation_dt : (1.0f / 60.0f);

	ui_state->last_build_box_count = ui_state->build_box_count;
	ui_state->build_box_count = 0;
	ui_state->is_animating = 0;
	ui_state->hot_box_key = ui_key_zero();
	ui_state->drop_hot_box_key = ui_key_zero();

	ui_init_stacks(ui_state);

	// Root container covering window client area
	ui_set_next_fixed_x(0.0f);
	ui_set_next_fixed_y(0.0f);
	ui_set_next_pref_width(ui_px((f32)client_size.x, 1.0f));
	ui_set_next_pref_height(ui_px((f32)client_size.y, 1.0f));
	ui_set_next_child_layout_axis(Axis2_Y);
	UI_Box *root = ui_build_box_from_string(0, str8_lit("ui_root"));
	root->rect = r2f32p(0.0f, 0.0f, (f32)client_size.x, (f32)client_size.y);
	ui_state->root = root;
	ui_push_parent(root);
}

void
ui_end_build(void)
{
	ui_pop_parent();

	// Layout X and Y axes
	ui_layout_root(ui_state->root, Axis2_X);
	ui_layout_root(ui_state->root, Axis2_Y);

	// Prune untouched boxes from hash table to free list
	for(u64 slot_idx = 0; slot_idx < ui_state->box_table_size; slot_idx += 1)
	{
		UI_BoxHashSlot *slot = &ui_state->box_table[slot_idx];
		UI_Box *next_box = 0;
		for(UI_Box *box = slot->hash_first; !ui_box_is_nil(box) && box != 0; box = next_box)
		{
			next_box = box->hash_next;
			if(box->last_touched_build_index < ui_state->build_index)
			{
				DLLRemove_NP(slot->hash_first, slot->hash_last, box, hash_next, hash_prev);
				SLLStackPush(ui_state->first_free_box, box);
			}
		}
	}
}

internal u32
ui_pack_rgba_u32(Vec4F32 c)
{
	u32 r = (u32)(Clamp(0.0f, c.x, 1.0f) * 255.0f + 0.5f);
	u32 g = (u32)(Clamp(0.0f, c.y, 1.0f) * 255.0f + 0.5f);
	u32 b = (u32)(Clamp(0.0f, c.z, 1.0f) * 255.0f + 0.5f);
	u32 a = (u32)(Clamp(0.0f, c.w, 1.0f) * 255.0f + 0.5f);
	return (r << 24) | (g << 16) | (b << 8) | a;
}

void
ui_draw(Arena *arena, R_PassList *passes)
{
	Assert(ui_state != 0);
	if(ui_box_is_nil(ui_state->root))
	{
		return;
	}

	R_Pass *pass = r_pass_from_list(arena, passes, R_PassKind_UI);
	Rng2F32 root_clip = r2f32p(0.0f, 0.0f, (f32)ui_state->window_client_size.x, (f32)ui_state->window_client_size.y);

	for(UI_Box *box = ui_state->root; !ui_box_is_nil(box); box = ui_box_rec_df_pre(box, ui_state->root).next)
	{
		if(box->transparency >= 1.0f)
		{
			continue;
		}
		f32 alpha_mul = 1.0f - box->transparency;

		// Compute active scissor clip from ancestor UI_BoxFlag_Clip boxes
		Rng2F32 clip = root_clip;
		for(UI_Box *p = box->parent; !ui_box_is_nil(p); p = p->parent)
		{
			if(p->flags & UI_BoxFlag_Clip)
			{
				clip = intersect_2f32(clip, p->rect);
			}
		}

		// Background rect
		if(box->flags & UI_BoxFlag_DrawBackground)
		{
			Vec4F32 bg = box->background_color;
			if(box->flags & UI_BoxFlag_DrawHotEffects)
			{
				bg.x += 0.06f * box->hot_t;
				bg.y += 0.06f * box->hot_t;
				bg.z += 0.06f * box->hot_t;
			}
			if(box->flags & UI_BoxFlag_DrawActiveEffects)
			{
				bg.x -= 0.04f * box->active_t;
				bg.y -= 0.04f * box->active_t;
				bg.z -= 0.04f * box->active_t;
			}
			bg.w *= alpha_mul;
			u32 bg_u32 = ui_pack_rgba_u32(bg);

			R_Rect2DInst *inst = r_batch_group_2d_push_rect(
				arena,
				&pass->params_ui->rects,
				clip,
				R_TEX_ID_NONE,
				GLOBAL_SAMPLER_LINEAR_CLAMP
			);
			inst->dst_p0          = box->rect.min;
			inst->dst_p1          = box->rect.max;
			inst->colors[0]       = bg_u32;
			inst->colors[1]       = bg_u32;
			inst->colors[2]       = bg_u32;
			inst->colors[3]       = bg_u32;
			inst->corner_radii[0] = box->corner_radii[Corner_00];
			inst->corner_radii[1] = box->corner_radii[Corner_10];
			inst->corner_radii[2] = box->corner_radii[Corner_01];
			inst->corner_radii[3] = box->corner_radii[Corner_11];
			inst->edge_softness   = 1.0f;
		}

		// Border rect
		if(box->flags & UI_BoxFlag_DrawBorder)
		{
			Vec4F32 border = box->border_color;
			if(box->flags & UI_BoxFlag_DrawHotEffects)
			{
				border = mix_4f32(border, v4f32(0.55f, 0.72f, 0.98f, 1.0f), box->hot_t * 0.6f);
			}
			border.w *= alpha_mul;
			u32 border_u32 = ui_pack_rgba_u32(border);

			R_Rect2DInst *inst = r_batch_group_2d_push_rect(
				arena,
				&pass->params_ui->rects,
				clip,
				R_TEX_ID_NONE,
				GLOBAL_SAMPLER_LINEAR_CLAMP
			);
			inst->dst_p0           = box->rect.min;
			inst->dst_p1           = box->rect.max;
			inst->colors[0]        = border_u32;
			inst->colors[1]        = border_u32;
			inst->colors[2]        = border_u32;
			inst->colors[3]        = border_u32;
			inst->corner_radii[0]  = box->corner_radii[Corner_00];
			inst->corner_radii[1]  = box->corner_radii[Corner_10];
			inst->corner_radii[2]  = box->corner_radii[Corner_01];
			inst->corner_radii[3]  = box->corner_radii[Corner_11];
			inst->border_thickness = box->border_thickness;
			inst->edge_softness    = 1.0f;
		}

		// Custom draw hook
		if(box->custom_draw != 0)
		{
			box->custom_draw(box, box->custom_draw_user_data);
		}
	}
}

////////////////////////////////
//~ Spacer, Tooltip, Context Menu & Focus Helpers

UI_Signal
ui_spacer(UI_Size size)
{
	UI_Box *parent = ui_top_parent();
	if(!ui_box_is_nil(parent))
	{
		ui_set_next_pref_size(parent->child_layout_axis, size);
		ui_set_next_pref_size(axis2_flip(parent->child_layout_axis), ui_px(0.0f, 0.0f));
	}
	UI_Box *box = ui_build_box_from_key(0, ui_key_zero());
	return ui_signal_from_box(box);
}

void ui_tooltip_begin_base(void) {}
void ui_tooltip_end_base(void) {}
void ui_tooltip_begin(void) {}
void ui_tooltip_end(void) {}

void
ui_ctx_menu_open(UI_Key key, UI_Key anchor_box_key, Vec2F32 anchor_off)
{
	ui_state->next_ctx_menu_open = 1;
	ui_state->next_ctx_menu_anchor_key = anchor_box_key;
	ui_state->ctx_menu_anchor_off = anchor_off;
	ui_state->ctx_menu_key = key;
	ui_state->ctx_menu_changed = 1;
}

void
ui_ctx_menu_close(void)
{
	ui_state->next_ctx_menu_open = 0;
	ui_state->ctx_menu_changed = 1;
}

bool
ui_begin_ctx_menu(UI_Key key)
{
	bool is_open = ui_ctx_menu_is_open(key);
	if(is_open)
	{
		ui_state->is_in_open_ctx_menu = 1;
		ui_state->ctx_menu_touched_this_frame = 1;
	}
	return is_open;
}

void
ui_end_ctx_menu(void)
{
	ui_state->is_in_open_ctx_menu = 0;
}

bool
ui_ctx_menu_is_open(UI_Key key)
{
	return (ui_state->ctx_menu_open && ui_key_match(ui_state->ctx_menu_key, key));
}

bool
ui_any_ctx_menu_is_open(void)
{
	return ui_state->ctx_menu_open;
}

bool ui_is_focus_hot(void) { return (ui_top_focus_hot() == UI_FocusKind_On); }
bool ui_is_focus_active(void) { return (ui_top_focus_active() == UI_FocusKind_On); }
bool ui_is_key_auto_focus_active(UI_Key key) { (void)key; return 0; }
bool ui_is_key_auto_focus_hot(UI_Key key) { (void)key; return 0; }
void ui_set_auto_focus_active_key(UI_Key key) { (void)key; }
void ui_set_auto_focus_hot_key(UI_Key key) { (void)key; }

UI_Key
ui_top_tags_key(void)
{
	return ui_state->tags_key_stack_top ? ui_state->tags_key_stack_top->key : ui_key_zero();
}

Vec4F32 ui_color_from_name(String8 name) { (void)name; return ui_top_background_color(); }
Vec4F32 ui_color_from_tags_key_extras(UI_Key key, String8Array extras) { (void)key; (void)extras; return ui_top_background_color(); }
Vec4F32 ui_color_from_tags_key_name(UI_Key key, String8 name) { (void)key; (void)name; return ui_top_background_color(); }

////////////////////////////////
//~ X-Macro Stack Accessors

#define UI_ImplStackFuncs(Upper, Lower, Type, Default) \
	Type ui_top_##Lower(void) { return ui_state->Lower##_stack.top->v; } \
	Type ui_bottom_##Lower(void) { return ui_state->Lower##_stack.bottom_val; } \
	Type ui_push_##Lower(Type v) \
	{ \
		UI_##Upper##Node *node = ui_state->Lower##_stack.free; \
		if(node != 0) { SLLStackPop(ui_state->Lower##_stack.free); } \
		else { node = push_array(ui_build_arena(), UI_##Upper##Node, 1); } \
		Type old = ui_state->Lower##_stack.top->v; \
		node->v = v; \
		SLLStackPush(ui_state->Lower##_stack.top, node); \
		ui_state->Lower##_stack.gen += 1; \
		return old; \
	} \
	Type ui_pop_##Lower(void) \
	{ \
		UI_##Upper##Node *popped = ui_state->Lower##_stack.top; \
		Type old = popped->v; \
		if(popped != &ui_state->Lower##_nil_stack_top) \
		{ \
			SLLStackPop(ui_state->Lower##_stack.top); \
			SLLStackPush(ui_state->Lower##_stack.free, popped); \
			ui_state->Lower##_stack.gen += 1; \
		} \
		return old; \
	} \
	Type ui_set_next_##Lower(Type v) \
	{ \
		Type old = ui_push_##Lower(v); \
		ui_state->Lower##_stack.auto_pop = 1; \
		return old; \
	}

UI_StackList(UI_ImplStackFuncs)
#undef UI_ImplStackFuncs

Rng2F32
ui_push_rect(Rng2F32 rect)
{
	Rng2F32 prev = {0};
	prev.min.x = ui_push_fixed_x(rect.min.x);
	prev.min.y = ui_push_fixed_y(rect.min.y);
	prev.max.x = prev.min.x + ui_push_fixed_width(rect.max.x - rect.min.x);
	prev.max.y = prev.min.y + ui_push_fixed_height(rect.max.y - rect.min.y);
	return prev;
}

Rng2F32
ui_pop_rect(void)
{
	Rng2F32 prev = {0};
	prev.min.x = ui_pop_fixed_x();
	prev.min.y = ui_pop_fixed_y();
	prev.max.x = prev.min.x + ui_pop_fixed_width();
	prev.max.y = prev.min.y + ui_pop_fixed_height();
	return prev;
}

void
ui_set_next_rect(Rng2F32 rect)
{
	ui_set_next_fixed_x(rect.min.x);
	ui_set_next_fixed_y(rect.min.y);
	ui_set_next_fixed_width(rect.max.x - rect.min.x);
	ui_set_next_fixed_height(rect.max.y - rect.min.y);
}

UI_Size
ui_push_pref_size(Axis2 axis, UI_Size v)
{
	return (axis == Axis2_X) ? ui_push_pref_width(v) : ui_push_pref_height(v);
}

UI_Size
ui_pop_pref_size(Axis2 axis)
{
	return (axis == Axis2_X) ? ui_pop_pref_width() : ui_pop_pref_height();
}

UI_Size
ui_set_next_pref_size(Axis2 axis, UI_Size v)
{
	return (axis == Axis2_X) ? ui_set_next_pref_width(v) : ui_set_next_pref_height(v);
}

void
ui_push_corner_radius(f32 v)
{
	ui_push_corner_radius_00(v);
	ui_push_corner_radius_01(v);
	ui_push_corner_radius_10(v);
	ui_push_corner_radius_11(v);
}

void
ui_pop_corner_radius(void)
{
	ui_pop_corner_radius_00();
	ui_pop_corner_radius_01();
	ui_pop_corner_radius_10();
	ui_pop_corner_radius_11();
}

void
ui_push_tagf(char *fmt, ...)
{
	Temp scratch = scratch_begin(0, 0);
	va_list args;
	va_start(args, fmt);
	String8 tag = str8fv(scratch.arena, fmt, args);
	va_end(args);
	ui_push_tag(str8_copy(ui_build_arena(), tag));
	scratch_end(scratch);
}

f32
ui_top_px_height(void)
{
	UI_Size s = ui_top_pref_height();
	return (s.kind == UI_SizeKind_Pixels) ? s.value : 0.0f;
}

