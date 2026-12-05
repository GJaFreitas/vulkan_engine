#include "base_core.h"
#include "base_math.h"
#include "base_str.h"
#include "vk_core.h"
#include "window_manager.h"
#include <stdio.h>

void	entry_point(int argc, char **argv)
{
	wm_init();
	r_init();
	WM_Window	w = wm_window_open(r2f32p(0, 0, 800, 600), 0, str8_lit_const("yippe"));
	R_Handle	r_handle = r_window_equip(w);


	bool	first_paint = false;
	while (1) {
		Temp	scratch = scratch_begin(0, 0);
		wm_get_events(scratch.arena, 0);

		r_begin_frame();
		r_window_begin_frame(w, r_handle);
		r_window_submit(w, r_handle, 0);
		r_window_end_frame(w, r_handle);
		r_end_frame();
		scratch_end(scratch);
		if (first_paint == false) {
			wm_window_first_paint(w);
			first_paint = true;
		}
	}

	printf("Hello world, vulkan is cool!\n");


	r_window_unequip(w, r_handle);
	wm_window_close(w);
}
