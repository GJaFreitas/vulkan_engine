#include "ui_core.h"
#include "ui_theme.h"

void draw_editor_ui(void)
{
	UI_Theme	theme;
	ui_theme_load(&theme, str8_lit_const("data/themes/theme_data.toml"));
	UI_PrefWidth(ui_px(400.0f, 1.0f))
	UI_PrefHeight(ui_px(60.0f, 1.0f))
	UI_CornerRadius(theme.corner_radius)
	UI_BorderColor(theme.border)
	UI_BorderThickness(theme.border_width)
	UI_BackgroundColor(theme.bg)
	{
		UI_Box *box = ui_build_box_from_string(
			UI_BoxFlag_MouseClickable |
			UI_BoxFlag_DrawBorder |
			UI_BoxFlag_DrawBackground,
			str8_lit_const("Test_box")
		);
		UI_Signal sig = ui_signal_from_box(box);
		if(ui_clicked(sig))
		{
			printf("Hi there\n");
		}
	}
}
