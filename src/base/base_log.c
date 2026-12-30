#include "base_log.h"
#include "base_arena.h"
#include "base_core.h"
#include "base_file.h"
#include "base_thread_ctx.h"
#include "base_str.h"
#include "base_vec.h"
#include <stdarg.h>
#include <unistd.h>

// The idea is: Each thread has its own internal log storage and then they write to a file when the scope ends

thread_static	Log	*log_active;
String8			g_log_folder;

Log	*log_start(void)
{
	Arena	*arena = arena_alloc();
	Log	*log = push_array(arena, Log, 1);
	log->arena = arena;
	return log;
}

void	log_release(Log *log)
{
	arena_release(log->arena);
}

void	log_select(Log *log)
{
	log_active = log;
}


////////////////////////
// Log Building/Clearing

void	log_msg(LogKind kind, String8 string)
{
	if(log_active != 0 && log_active->top_scope != 0)
	{
		String8 string_copy = push_str8_copy(log_active->arena, string);
		str8_list_push(log_active->arena, &log_active->top_scope->strings[kind], string_copy);
	}
}

void	log_msgf(LogKind kind, char *fmt, ...)
{
	if(log_active != 0)
	{
		Temp scratch = scratch_begin(0, 0);
		va_list args;
		va_start(args, fmt);
		String8Node *msg = str8_node(scratch.arena, str8fv(scratch.arena, fmt, args));
		String8List	list = {.first = msg, .last = msg, .node_count = 1, .combined_size = msg->string.size};
		String8	string = {0};
		switch (kind)
		{
			case LogKind_Info: string = str8_list_join(scratch.arena, &list, &(StringJoin){.pre = str8_lit("[INFO] ")}); break;
			case LogKind_Error: string = str8_list_join(scratch.arena, &list, &(StringJoin){.pre = str8_lit("[ERROR] ")}); break;
			case LogKind_Debug:
				string = str8_list_join(scratch.arena, &list, &(StringJoin){.pre = str8_lit("[DEBUG] ")});
				// Write to file immediately for debug purposes
				write_data_to_file_path(str8_lit("log_info_dump.txt"), string);
				break;
			default: AssertAlways(0);
		}
		log_msg(kind, string);
		va_end(args);
		scratch_end(scratch);
	}
}

/////////////
// Log Scopes

void	log_scope_begin(void)
{
	if(log_active != 0)
	{
		u64 pos = arena_pos(log_active->arena);
		LogScope *scope = push_array(log_active->arena, LogScope, 1);
		scope->pos = pos;
		SLLStackPush(log_active->top_scope, scope);
	}
}

LogScopeResult	log_scope_end(Arena *arena)
{
	LogScopeResult result = {0};
	if(log_active != 0)
	{
		LogScope *scope = log_active->top_scope;
		if(scope != 0)
		{
			SLLStackPop(log_active->top_scope);
			if(arena != 0)
			{
				for (u32 kind = 0; kind < LogKind_Count; kind++)
				{
					result.strings[kind] = str8_list_join(arena, &scope->strings[kind], 0);
				}
			}
			arena_pop_to(log_active->arena, scope->pos);
		}
	}
	return result;
}
