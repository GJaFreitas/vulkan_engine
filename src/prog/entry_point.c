#include "base_core.h"
#include "base_math.h"
#include "base_str.h"
#include "window_manager.h"
#include <stdio.h>

void	entry_point(int argc, char **argv)
{
	wm_init();
	WM_Window	w = wm_window_open(r2f32p(0, 0, 800, 600), 0, str8_lit_const("yippe"));
	printf("Hello world, how you doin!?\n");
	wm_window_close(w);
}
