#pragma once
//
// #include "base_core.h"
// #include "base_str.h"
// #include <sys/stat.h>
//
// // The -1 is because the String type doesnt account for the \0 while sizeof() does
// #define RegisterField(var_name, var_type, settings_type) \
// 	{(String8){(u8 *)(#var_name), sizeof(#var_name) - 1}, var_type, offsetof(settings_type, var_name)}
//
// ConfigField	audio_fields[] = {
// 	RegisterField(mix_all, CONFIG_FLOAT, Audio),
// };
//
// ConfigField	dev_fields[] = {
// 	RegisterField(profiling, CONFIG_BOOL, Dev),
// 	RegisterField(grid_size, CONFIG_FLOAT, Dev),
// 	RegisterField(line_width, CONFIG_FLOAT, Dev),
// 	RegisterField(major_line_every, CONFIG_FLOAT, Dev),
// 	RegisterField(fade_distance, CONFIG_FLOAT, Dev),
// };
//
// ConfigField	display_fields[] = {
// 	RegisterField(vsync, CONFIG_BOOL, Display),
// };
//
//
// void	init_vars();
// void	check_var_modify();
// void	vars_callback(void *udata);
//
// enum ConfigType
// {
// 	CONFIG_BOOL,
// 	CONFIG_FLOAT,
// 	CONFIG_INT,
// 	CONFIG_STR,
// };
//
// typedef struct
// {
// 	String8			name;
// 	const enum ConfigType	type;
// 	u64			offset;
// }	ConfigField;
//
// typedef struct Audio
// {
// 	float	mix_all;
// 	float	mix_sfx;
// }	Audio;
//
// typedef struct Dev
// {
// 	bool	profiling;
// 	float	grid_size;
// 	float	line_width;
// 	float	major_line_every;
// 	float	fade_distance;
// }	Dev;
//
// typedef struct Display
// {
// 	bool	vsync;
// }	Display;
//
// typedef struct Settings
// {
// 	Audio	audio;
// 	Dev	dev;
// 	Display	display;
// }	Settings;
//
// extern Settings	g_settings;
//
// void	updateGridProperties(void *udata);
