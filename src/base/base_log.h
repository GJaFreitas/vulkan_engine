#pragma once

#include <unistd.h>
#include <stdarg.h>
#include "base_arena.h"
#include "base_types.h"
#include "base_str.h"

typedef enum LogKind
{
	LogKind_Info,
	LogKind_Error,
	LogKind_Debug,
	LogKind_Count,
}	LogKind;

typedef struct LogScope	LogScope;
struct LogScope
{
	LogScope	*next;
	u64		pos;
	String8List	strings[LogKind_Count];
};

// To aggregate scopes
typedef struct LogScopeResult
{
	String8	strings[LogKind_Count];
}	LogScopeResult;

typedef struct Log
{
	Arena		*arena;
	LogScope	*top_scope;
}	Log;

extern thread_static	Log	*log_active;
extern String8			g_log_folder;

///////////////
// Log creation

Log	*log_start(void);
void	log_release(Log *log);
void	log_select(Log *log);
void	log_msgf(LogKind kind, char *fmt, ...);
void	log_msg(LogKind kind, String8 string);
void	log_scope_begin(void);
LogScopeResult	log_scope_end(Arena *arena);

#define log_info(fmt, ...)	log_msgf(LogKind_Info, fmt, __VA_ARGS__);
#define log_error(fmt, ...)	log_msgf(LogKind_Error, fmt, __VA_ARGS__);
#define log_debug(fmt, ...)	log_msgf(LogKind_Debug, fmt, __VA_ARGS__);
