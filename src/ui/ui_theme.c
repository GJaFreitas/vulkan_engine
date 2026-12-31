#include "ui_theme.h"

UI_Theme	ui_theme_zero(void)
{
	UI_Theme t = (UI_Theme){0};
	return t;
}

bool		ui_theme_match(UI_Theme a, UI_Theme b)
{
	bool result = MemoryMatchStruct(&a, &b);
	return result;
}

UI_Theme	ui_theme_default(void)
{
	UI_Theme t = {0};
	#define X(name, default_hex) t.name = rgba_from_u32(default_hex);
	UI_THEME_COLORS(X)
	#undef X
	#define X(name, default_float) t.name = default_float;
	UI_THEME_FLOATS(X)
	#undef X
	return t;
}

bool		ui_theme_load(UI_Theme *theme, String8 path)
{
	Assert(theme != 0);
	Temp	scratch = scratch_begin(0, 0);
	String8 file_content = data_from_file_path(scratch.arena, path);
	*theme = ui_theme_default();
	if (file_content.size == 0) {
		scratch_end(scratch);
		return false;
	}
	for (;file_content.size > 0;) {
		String8	line = str8_skip_chop_whitespace(str8_chop_line(&file_content));
		if (line.size == 0 || str8_starts_with(line, str8_lit_const("#"), 0)) continue;
		u8 *eq = str8_find_chr(line, 0, '=', 0);
		if (eq == 0) {
			fprintf(stderr, "Theme file error: Missing '=' on line '%.*s'.\n", (int)line.size, line.str);
			continue;
		}
		u64 eq_idx           = (u64)(eq - line.str);
		String8 key          = str8_skip_chop_whitespace(str8_substr(line, rng_1u64(0, eq_idx)));
		String8 value_string = str8_skip_chop_whitespace(str8_substr(line, rng_1u64(eq_idx + 1, line.size)));
		#define X(name, default_hex) \
		if (str8_match(key, str8_lit(#name), 0)) { theme->name = rgba_from_u32(str8_rgb_from_hex(value_string));  continue; }
			UI_THEME_COLORS(X)
		#undef X
		#define X(name, default_float) \
		if (str8_match(key, str8_lit(#name), 0)) { theme->name = (f32)str8_to_float(value_string); continue; }
			UI_THEME_FLOATS(X)
		#undef X
		// The file name is incorrect since continue wasnt reached
		fprintf(stderr, "Theme file error: Unknown element name '%.*s'.\n", (int)key.size, key.str);
	}
	scratch_end(scratch);
	return true;
}

bool ui_theme_dump(const UI_Theme *theme, String8 path)
{
	Assert(theme != 0);
	Temp scratch = scratch_begin(0, 0);
	String8List list = {0};
	str8_list_push(scratch.arena, &list, str8_lit_const("# Colors (#RRGGBB or #RRGGBBAA)\n"));
	#define X(name, default_hex) \
		str8_list_push(scratch.arena, &list, str8f(scratch.arena, "%-14s = #%08X\n", #name, u32_from_rgba(theme->name)));
		UI_THEME_COLORS(X)
	#undef X
	str8_list_push(scratch.arena, &list, str8_lit_const("\n# Metrics (floats)\n"));
	#define X(name, default_val) \
		str8_list_push(scratch.arena, &list, str8f(scratch.arena, "%-14s = %.2f\n", #name, theme->name));
		UI_THEME_FLOATS(X)
	#undef X
	bool result = write_data_list_to_file_path(path, list);
	scratch_end(scratch);
	return result;
}
