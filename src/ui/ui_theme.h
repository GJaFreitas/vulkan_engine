#ifndef UI_THEME_H
#define UI_THEME_H

#include "base_str.h"
#include "base_math.h"
#include "base_thread_ctx.h"
#include "base_file.h"

#define UI_THEME_COLORS(X) \
	X(bg,           0x18181BFF) \
	X(bg_elevated,  0x242429FF) \
	X(fg,           0xE4E4E7FF) \
	X(fg_muted,     0xA1A1AAFF) \
	X(border,       0x3F3F46FF) \
	X(accent,       0x3B82F6FF) \
	X(accent_hover, 0x60A5FAFF) \
	X(accent_press, 0x2563EBFF) \
	X(danger,       0xEF4444FF)

#define UI_THEME_FLOATS(X) \
	X(border_width,  1.0f) \
	X(corner_radius, 6.0f) \
	X(padding,       8.0f)

typedef struct UI_Theme
{
#define X(name, default_hex) Vec4F32 name;
	UI_THEME_COLORS(X)
#undef X
#define X(name, default_float) f32 name;
	UI_THEME_FLOATS(X)
#undef X
} UI_Theme;

UI_Theme	ui_theme_zero(void);
bool		ui_theme_match(UI_Theme a, UI_Theme b);
UI_Theme	ui_theme_default(void);
bool		ui_theme_load(UI_Theme *theme, String8 path);
bool		ui_theme_dump(const UI_Theme *theme, String8 path);

#endif // !UI_THEME_H
