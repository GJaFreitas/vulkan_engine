#ifndef BASE_STRING_H
#define BASE_STRING_H

#include <stdarg.h>
#include "base_types.h"
#include "base_core.h"
#include "base_arena.h"

typedef u32	StringMatchFlags;
enum
{
	StringMatchFlags_CaseInsensitive = (1 << 0),
};

typedef enum PathStyle
{
	PathStyle_Null,
	PathStyle_Relative,
	PathStyle_WindowsAbsolute,
	PathStyle_UnixAbsolute,

#if OS_WINDOWS
	PathStyle_SystemAbsolute = PathStyle_WindowsAbsolute
#elif OS_LINUX
	PathStyle_SystemAbsolute = PathStyle_UnixAbsolute
#else
	# error Absolute path style is undefined for this OS.
	#endif
}	PathStyle;

typedef struct String8
{
	u8	*str;
	u64	size;
}	String8;

typedef struct String16
{
	u16	*str;
	u64	size;
}	String16;

typedef struct String32
{
	u32	*str;
	u64	size;
}	String32;

/////////////////
// String structs

typedef struct StringJoin
{
	String8 pre;
	String8 sep;
	String8 post;
}	StringJoin;

typedef struct String8Node String8Node;
struct String8Node
{
	String8Node	*next;
	String8		string;
};

typedef struct String8List
{
	String8Node	*first;
	String8Node	*last;
	u64		node_count;
	u64		combined_size;
}	String8List;

typedef struct String8Array
{
	String8	*arr;
	u64	count;
	u64	combined_size;
}	String8Array;

#define str8_lit(s) str8((u8*)(s), sizeof((s)) - 1)
#define str8_lit_const(s) (String8){(u8 *)(s), sizeof((s)) - 1}

//////////////////////////////////////////////////
// Character Classification & Conversion Functions

bool char_is_space(u8 c);
bool char_is_upper(u8 c);
bool char_is_lower(u8 c);
bool char_is_alpha(u8 c);
bool char_is_slash(u8 c);
bool char_is_digit(u8 c, u32 base);
u8 lower_from_char(u8 c);
u8 upper_from_char(u8 c);
// Windows thing
u8 correct_slash_from_char(u8 c);

///////////////////////
// C-String Measurement

u64 cstring8_length(const char *c);
u64 cstring16_length(u16 *c);
u64 cstring32_length(u32 *c);

//////////////////////
// String construction
String8		str8(u8 *str, u64 size);
String16	str16(u16 *str, u64 size);
String32	str32(u32 *str, u64 size);

String8		str8_range(u8 *first, u8* last);
String16	str16_range(u16 *first, u16* last);
String32	str32_range(u32 *first, u32* last);

String8		str8_cstring(char *str);
String16	str16_cstring(u16 *str);
String32	str32_cstring(u32 *str);

String8		str8_zero(void);

/////////////////////
// String stylization
String8		str8_to_lower(String8 str);
String8		str8_to_upper(String8 str);

//////////////////
// String matching
bool		str8_match(String8 a, String8 b, StringMatchFlags flags);
#define		str8_match_lit(str, lit, flags) str8_match(str, str8_lit(lit), flags)
#define		str8_match_cstring(str, lit, flags) str8_match(str, str8_cstring(lit), flags)
bool		str8_match_pattern(String8 str, String8 pattern, StringMatchFlags flags);
bool		str8_starts_with(String8 str, String8 pattern, StringMatchFlags flags);
bool		str8_ends_with(String8 str, String8 pattern, StringMatchFlags flags);
u64		str8_find_needle(String8 str, u64 start_pos, String8 needle, StringMatchFlags flags);
u64		str8_find_needle_reverse(String8 str, u64 start_pos, String8 needle, StringMatchFlags flags);
u8		*str8_find_chr(String8 str, u64 start_pos, char ch, StringMatchFlags flags);

/////////////////
// String slicing
String8		str8_substr(String8 str, Rng1U64 range);
String8		str8_skip(String8 str, u64 amount);
String8		str8_chop(String8 str, u64 amount);
String8		str8_prefix(String8 str, u64 size);
String8		str8_chop_line(String8 *str);
String8		str8_skip_chop_whitespace(String8 string);
String8		str8_skip_chop_slashes(String8 string);

////////////////////
// String formatting
String8		str8_copy(Arena *arena, String8 str);
#define		push_str8_copy(arena, s) str8_copy((arena), (s))
String8		str8_cat(Arena *arena, String8 str1, String8 str2);
String8		str8f(Arena *arena, const char *fmt, ...);
String8		str8fv(Arena *arena, const char *fmt, va_list args);
u64		str8fsn(u8 *buffer, u64 total_size, const char *fmt, ...);
String8		str8timefmt(Arena *arena, DateTime dt, const char *fmt);

/////////////////////
// String conversions
String8		str8_from_signed(Arena *arena, i64 num);
i64		str8_to_signed(String8 str);
String8		str8_from_unsigned(Arena *arena, u64 num);
u64		str8_to_unsigned(String8 str);

String8		str8_from_float(Arena *arena, f32 num);
f64		str8_to_float(String8 str);

/////////////////////////////
// String splitting / joining
String8List	*str8_split(Arena *arena, String8 str, String8 separators);
#define		str8_split_from_lit(arena, str, lit) str8_split((arena), (str), str8((lit)))
String8		str8_list_join(Arena *arena, String8List *list, StringJoin *optional_params);

//////////////////////
// String path helpers
PathStyle	path_style_from_str8(String8 str);

// Keep the path
String8		str8_chop_to_last_slash(String8 str);
String8		str8_chop_to_last_dot(String8 str);

// Keep the final piece
String8		str8_skip_to_last_slash(String8 str);
String8		str8_skip_to_last_dot(String8 str);

////////////////////////
// String list functions

String8Node		*str8_node(Arena *arena, String8 str);
String8Node		*str8_list_push(Arena *arena, String8List *list, String8 string);
String8Node		*str8_list_push_node(String8List *list, String8Node *node);
String8Node		*str8_list_push_front_node(String8List *list, String8Node *node);
String8Node		*str8_list_pop(String8List *list);
String8List		*str8_list_from_argv(Arena *arena, int argc, char **argv);

//////////
// Unicode

typedef struct UnicodeDecode
{
	u32 inc;
	u32 codepoint;
}	UnicodeDecode;

UnicodeDecode	utf8_decode(u8 *str, u64 max);
UnicodeDecode	utf16_decode(u16 *str, u64 max);
u32	utf8_encode(u8 *str, u32 codepoint);
u32	utf16_encode(u16 *str, u32 codepoint);

/////////////////////////////////
// String <=> Integer conversions

i64 sign_from_str8(String8 string, String8 *string_tail);
bool str8_is_integer(String8 string, u32 radix);
bool str8_is_integer_signed(String8 string, u32 radix);
u64 u64_from_str8(String8 string, u32 radix);
i64 i64_from_str8(String8 string, u32 radix);
u32 u32_from_str8(String8 string, u32 radix);
i32 i32_from_str8(String8 string, u32 radix);
bool try_u64_from_str8_c_rules(String8 string, u64 *x);
bool try_i64_from_str8_c_rules(String8 string, i64 *x);

u32	str8_rgb_from_hex(String8 string);

#endif // !BASE_STRING_H
