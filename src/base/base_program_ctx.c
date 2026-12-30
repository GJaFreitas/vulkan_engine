#include "base_program_ctx.h"

global ProgramInfo	g_program_info = {0};

void	fetchProgramInfo(void)
{
	get_cwd(&g_program_info.cwd, &g_program_info.cwd_size);
}

ProgramInfo	getProgramInfo(void)
{
	return g_program_info;
}
