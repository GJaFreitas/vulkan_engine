#ifndef ENGINE_CORE_H
#define ENGINE_CORE_H

#include "base_core.h"
#include "ui_theme.h"
#include "base_math.h"
#include "base_str.h"
#include "vk_core.h"
#include "render_core.h"
#include "window_manager.h"
#include "ui_core.h"
#include "base_file.h"
#include "dl_core.h"
#include <stdio.h>
#include <unistd.h>

typedef struct
{
	Barrier		sim_barrier;
	LaneCtx		lctx;
	R_FrameRing	*ring;
} ThreadParams;

typedef struct RenderLoopCtx
{
	R_FrameRing *ring;
	WM_Window    windows[R_MAX_WINDOWS];
	R_Handle     equips[R_MAX_WINDOWS];
	u32          window_count;
} RenderLoopCtx;

typedef struct SimLoopCtx
{
	R_FrameRing *ring;
	UI_State    *ui_states[R_MAX_WINDOWS];
	WM_Window    ui_windows[R_MAX_WINDOWS];
	u32          ui_count;
	u64          prev_us;
} SimLoopCtx;

typedef struct EngineState	EngineState;
struct EngineState
{
	// Basics
	Arena		*arena;
	bool		quit;
	bool		editor_active;

	// UI
	UI_Theme	ui_theme;
};

//////////
// Globals

global EngineState	*engine_state;

///////////////
// File storage

// Engine files
typedef struct
{
	Arena		*arena;

	////////////////////////
	// Hot reloadable files
	String8		hotreloadable_module_filename;
	DL_FileHandle	hotreload_module_handle;
	String8		compile_command;

	// Editor UI
	String8		hl_editor_ui_filename;
	String8		hl_editor_ui_function_name;
	void		(*editor_ui_func)(void);

	// Filenames
	String8		themes_foldername;
	String8		editor_theme_filename;
}	E_Files;
global E_Files		*g_engine_files;

#endif // !ENGINE_CORE_H
