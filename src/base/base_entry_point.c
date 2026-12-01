#include "base_core.h"
#include "base_thread.h"
#include "base_thread_ctx.h"
#include "base_program_ctx.h"

// Windows and Linux code both end here after platform specific stuff is done
void	main_thread_base_entry_point(int argc, char **argv)
{
	tctx_set_thread_name(str8_lit("main_thread"));

	fetchProgramInfo();

	entry_point(argc, argv);
}

void	supplement_thread_entry_point(void (*f)(void *), void *ptr)
{
	TCTX	*tctx = tctx_alloc();
	tctx_select(tctx);
	f(ptr);
	tctx_release(tctx);
}
