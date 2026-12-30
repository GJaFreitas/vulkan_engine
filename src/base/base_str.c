#include "base_str.h"
#include "base_arena.h"
#include "base_core.h"
#include "base_math.h"
#include "base_thread_ctx.h"
#include "base_types.h"
#include "stb_sprintf.h"
#include "memfun.h"
#include <stdarg.h>
#include <stdint.h>

// Taken from ryan fleury
read_only global u8 integer_symbols[16] =
	{
		'0','1','2','3','4','5','6','7','8','9','A','B','C','D','E','F',
	};

// Taken from ryan fleury
read_only global u8 integer_symbol_reverse[128] =
	{
		0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,
		0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,
		0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,
		0x00,0x01,0x02,0x03,0x04,0x05,0x06,0x07,0x08,0x09,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,
		0xFF,0x0A,0x0B,0x0C,0x0D,0x0E,0x0F,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,
		0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,
		0xFF,0x0A,0x0B,0x0C,0x0D,0x0E,0x0F,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,
		0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,
	};

//////////////////////////////////////////////////
// Character Classification & Conversion Functions

bool char_is_space(u8 c)
{
	return (c == ' ' || c == '\n' || c == '\t' || c == '\r' || c == '\f' || c == '\v');
}

bool char_is_upper(u8 c)
{
	return ('A' <= c && c <= 'Z');
}

bool char_is_lower(u8 c)
{
	return ('a' <= c && c <= 'z');
}

bool char_is_alpha(u8 c)
{
	return (char_is_upper(c) || char_is_lower(c));
}

bool char_is_slash(u8 c)
{
	return (c == '/' || c == '\\');
}

bool char_is_digit(u8 c, u32 base)
{
	bool result = 0;
	if(0 < base && base <= 16)
	{
		u8 val = integer_symbol_reverse[c];
		if(val < base)
		{
			result = 1;
		}
	}
	return result;
}

u8 lower_from_char(u8 c)
{
	if(char_is_upper(c))
	{
		c += ('a' - 'A');
	}
	return c;
}

u8 upper_from_char(u8 c)
{
	if(char_is_lower(c))
	{
		c += ('A' - 'a');
	}
	return c;
}

u8 correct_slash_from_char(u8 c)
{
	if(char_is_slash(c))
	{
		c = '/';
	}
	return c;
}

///////////////////////
// C-String Measurement

u64 cstring8_length(const char *c)
{
	u64 length = 0;
	while (c[length] != 0) length++;
	return length;
}

u64 cstring16_length(u16 *c)
{
	u64 length = 0;
	if(c)
	{
		u16 *p = c;
		for (;*p != 0; p += 1);
		length = (u64)(p - c);
	}
	return length;
}

u64	cstring32_length(u32 *c)
{
	u64 length = 0;
	if(c)
	{
		u32 *p = c;
		for (;*p != 0; p += 1);
		length = (u64)(p - c);
	}
	return length;
}


//////////////////////
// String construction
String8		str8(u8 *str, u64 size)
{
	String8 result = {.str = str, .size = size};
	return result;
}

String16	str16(u16 *str, u64 size)
{
	String16 result = {.str = str, .size = size};
	return result;
}

String32	str32(u32 *str, u64 size)
{
	String32 result = {.str = str, .size = size};
	return result;
}

String8		str8_zero(void)
{
	String8	result = {0};
	return result;
}

String8		str8_range(u8 *first, u8* opl)
{
	String8 result = {.str = first, .size = (u64)(opl - first)};
	return result;
}

String16	str16_range(u16 *first, u16* last);
String32	str32_range(u32 *first, u32* last);

String8		str8_cstring(char *str)
{
	String8	result = {.str = (u8 *)str, .size = cstring8_length(str)};
	return result;
}

String16	str16_cstring(u16 *str);
String32	str32_cstring(u32 *str);

/////////////////////
// String stylization
String8		str8_to_lower(String8 str)
{
	for (u64 i = 0; i < str.size; i++) {
		str.str[i] = lower_from_char(str.str[i]);
	}
	return str;
}

String8		str8_to_upper(String8 str)
{
	for (u64 i = 0; i < str.size; i++) {
		str.str[i] = upper_from_char(str.str[i]);
	}
	return str;
}

//////////////////
// String matching
bool		str8_match(String8 a, String8 b, StringMatchFlags flags)
{
	if (a.size != b.size) return false;
	else if (flags & StringMatchFlags_CaseInsensitive) {
		return MemCompareI(a.str, b.str, a.size) == 0;
	} else {
		return MemIsEqual(a.str, b.str, a.size);
	}
}

bool		str8_match_pattern(String8 str, String8 pattern, StringMatchFlags flags)
{
	const bool	case_insensitive = flags & StringMatchFlags_CaseInsensitive;

	const u64	max_cursor = str.size >= pattern.size ? str.size - pattern.size : pattern.size - str.size;

	if (case_insensitive) {
		for (u64 cursor = 0; cursor < max_cursor; cursor++) {
			if (lower_from_char(str.str[cursor]) == lower_from_char(pattern.str[0])) {
				if (MemCompareI(&str.str[cursor], pattern.str, pattern.size) == 0) {
					return true;
				}
			}
		}
	} else {
		for (u64 cursor = 0; cursor < max_cursor; cursor++) {
			if (str.str[cursor] == pattern.str[0]) {
				if (MemIsEqual(&str.str[cursor], pattern.str, pattern.size)) {
					return true;
				}
			}
		}
	}
	return false;
}

bool		str8_starts_with(String8 str, String8 pattern, StringMatchFlags flags)
{

	if (Unlikely(str.size < pattern.size)) {
		return false;
	}

	const bool	case_insensitive = flags & StringMatchFlags_CaseInsensitive;

	if (case_insensitive) {
		return MemCompareI(str.str, pattern.str, pattern.size) == 0;
	} else {
		return MemIsEqual(str.str, pattern.str, pattern.size);
	}
}

bool		str8_ends_with(String8 str, String8 pattern, StringMatchFlags flags)
{

	if (Unlikely(str.size < pattern.size)) {
		return false;
	}

	const bool	case_insensitive = flags & StringMatchFlags_CaseInsensitive;
	u64	start_pos = str.size - pattern.size;

	if (case_insensitive) {
		return MemCompareI(&str.str[start_pos], pattern.str, pattern.size) == 0;
	} else {
		return MemIsEqual(&str.str[start_pos], pattern.str, pattern.size);
	}
}

u64		str8_find_needle(String8 str, u64 start_pos, String8 needle, StringMatchFlags flags)
{
	Assert(str.size >= needle.size);
	const bool	case_insensitive = flags & StringMatchFlags_CaseInsensitive;
	const u64	max_cursor = str.size - needle.size;

	if (case_insensitive) {
		for (u64 cursor = start_pos; cursor < max_cursor; cursor++) {
			if (lower_from_char(str.str[cursor]) == lower_from_char(needle.str[0])) {
				if (MemCompareI(&str.str[cursor], needle.str, needle.size) == 0) {
					return cursor;
				}
			}
		}
	} else {
		for (u64 cursor = start_pos; cursor < max_cursor; cursor++) {
			if (str.str[cursor] == needle.str[0]) {
				if (MemIsEqual(&str.str[cursor], needle.str, needle.size)) {
					return cursor;
				}
			}
		}
	}
	return str.size;
}

u64		str8_find_needle_reverse(String8 str, u64 start_pos, String8 needle, StringMatchFlags flags)
{
	Assert(str.size >= needle.size);
	const bool	case_insensitive = flags & StringMatchFlags_CaseInsensitive;
	const u64	min_cursor = needle.size;

	if (case_insensitive) {
		for (u64 cursor = start_pos; cursor >= min_cursor; cursor--) {
			u64	check_idx = cursor - needle.size;
			if (lower_from_char(str.str[check_idx]) == lower_from_char(needle.str[0])) {
				if (MemCompareI(&str.str[check_idx], needle.str, needle.size) == 0) {
					return check_idx;
				}
			}
		}
	} else {
		for (u64 cursor = start_pos; cursor >= min_cursor; cursor--) {
			u64	check_idx = cursor - needle.size;
			if (str.str[check_idx] == needle.str[0]) {
				if (MemIsEqual(&str.str[check_idx], needle.str, needle.size)) {
					return check_idx;
				}
			}
		}
	}
	return str.size;
}

u8		*str8_find_chr(String8 str, u64 start_pos, char ch, StringMatchFlags flags)
{
	const bool	case_insensitive = flags & StringMatchFlags_CaseInsensitive;

	if (case_insensitive) {
		for (u64 cursor = start_pos; cursor < str.size; cursor++) {
			if (lower_from_char(str.str[cursor]) == lower_from_char(ch))
				return &str.str[cursor];
		}
	} else {
		for (u64 cursor = start_pos; cursor < str.size; cursor++) {
			if (str.str[cursor] == ch)
				return &str.str[cursor];
		}
	}
	return 0;
}

/////////////////
// String slicing
String8		str8_substr(String8 str, Rng1U64 range)
{
	String8 result = {.str = str.str + range.min, .size = range.max - range.min};
	return result;
}

String8	str8_prefix(String8 str, u64 size)
{
	str.size = ClampTop(size, str.size);
	return str;
}

String8		str8_skip(String8 str, u64 amount)
{
	String8 result = {.str = str.str + amount, .size = str.size - amount};
	return result;
}

String8		str8_chop(String8 str, u64 amount)
{
	String8 result = {.str = str.str, .size = str.size - amount};
	return result;
}

String8		str8_chop_line(String8 *str)
{
	u64     new_line_pos = str8_find_needle(*str, 0, str8_lit("\n"), 0);
	String8 line         = str8_prefix(*str, new_line_pos);
	if (str8_ends_with(line, str8_lit("\r"), 0)) {
		line = str8_chop(line, 1);
	}
	*str = str8_skip(*str, new_line_pos + 1);
	return line;
}

String8		str8_skip_chop_whitespace(String8 string)
{
	u8 *first = string.str;
	u8 *opl = first + string.size;
	for(;first < opl; first += 1)
	{
		if(!char_is_space(*first))
		{
			break;
		}
	}
	for(;opl > first;)
	{
		opl -= 1;
		if(!char_is_space(*opl))
		{
			opl += 1;
			break;
		}
	}
	String8 result = str8_range(first, opl);
	return result;
}

String8 str8_skip_chop_slashes(String8 string)
{
	u8 *first = string.str;
	u8 *opl = first + string.size;
	for(;first < opl; first += 1)
	{
		if(!char_is_slash(*first))
		{
			break;
		}
	}
	for(;opl > first;)
	{
		opl -= 1;
		if(!char_is_slash(*opl))
		{
			opl += 1;
			break;
		}
	}
	String8 result = str8_range(first, opl);
	return result;
}

////////////////////
// String formatting
String8		str8_copy(Arena *arena, String8 str)
{
	String8 result;
	result.size = str.size;
	result.str = push_array_no_zero(arena, u8, result.size + 1);
	MemoryCopy(result.str, str.str, str.size);
	result.str[result.size] = 0;
	return result;
}

String8		str8_cat(Arena *arena, String8 str1, String8 str2)
{
	u64	total_size = str1.size + str2.size;
	String8 result;
	result.size = total_size;
	result.str = push_array_no_zero(arena, u8, result.size);
	memcpy(result.str, str1.str, str1.size);
	memcpy(result.str + str1.size, str2.str, str2.size);
	return result;
}

u64		str8fsn(u8 *buffer, u64 total_size, const char *fmt, ...)
{
	va_list	args;
	va_start(args, fmt);
	u64 written = stbsp_vsnprintf((char *)buffer, total_size, fmt, args);
	va_end(args);
	return written;
}

String8		str8fv(Arena *arena, const char *fmt, va_list args)
{
	va_list	args2;
	va_copy(args2, args);
	u32	total_bytes = stbsp_vsnprintf(0, 0, fmt, args);
	String8 result;
	result.str = push_array_no_zero(arena, u8, total_bytes + 1);
	result.size = stbsp_vsnprintf((char *)result.str, total_bytes + 1, fmt, args2);
	va_end(args2);
	return result;
}

String8		str8f(Arena *arena, const char *fmt, ...)
{
	va_list	args;
	va_start(args, fmt);
	String8 result = str8fv(arena, fmt, args);
	va_end(args);
	return result;
}

#define APP_FMT(str) do { const char *s = (str); while (*s) new_fmt[j++] = *s++; } while(0)

 // %Y = Year, %M = Month, %D = Day// %h = Hour, %m = Minute, %s = Second// %l = Millisecond, %u = Microsecond
String8		str8timefmt(Arena *arena, DateTime dt, const char *fmt)
{
	String8	result;
	int	args[16] = {0};
	u32	args_count = 0;
	char	*new_fmt;
	u64	fmt_len = cstring8_length(fmt);
	new_fmt = (char *)push_array_no_zero(arena, u8, fmt_len * 4);

	for (u32 i = 0; i < fmt_len + 1; i++) {
		if (fmt[i] == '%') {
			new_fmt[i] = fmt[i];
			i++;
			switch (new_fmt[i]) {
				case 'Y': args[args_count++] = dt.year; break;
				case 'M': args[args_count++] = dt.month; break;
				case 'D': args[args_count++] = dt.day; break;
				case 'h': args[args_count++] = dt.hour; break;
				case 'm': args[args_count++] = dt.min; break;
				case 's': args[args_count++] = dt.sec; break;
				case 'l': args[args_count++] = dt.ms; break;
				case 'u': args[args_count++] = dt.us; break;
				default: new_fmt[i] = fmt[i]; continue;
			}
			new_fmt[i] = 'u';
		} else {
			new_fmt[i] = fmt[i];
		}
	}

	result = str8f(arena, new_fmt, args[0], args[1], args[2], args[3], args[4], args[5], args[6], args[7], args[8], args[9], args[10], args[11], args[12], args[13], args[14], args[15]);
	return result;
}

/////////////////////////////
// String splitting / joining

String8List	*str8_split(Arena *arena, String8 str, String8 separators)
{
	String8List	*result = push_array(arena, String8List, 1);
	u8	*ptr = str.str;
	u8	*opl = str.str + str.size;
	bool	is_split = false;

	for (;ptr < opl;) {
		u8	*first = ptr;
		for (; ptr < opl; ptr += 1) {
			for (u64 i = 0; i < separators.size; i++) {
				if (*ptr == separators.str[i]) {
					is_split = true;
					break;
				}
			}
			if (is_split) {
				is_split = false;
				break;
			};
		}
		String8	string = str8_range(first, ptr);
		str8_list_push(arena, result, string);
		ptr++;
	}
	return result;
}

String8		str8_list_join(Arena *arena, String8List *list, StringJoin *optional_params)
{
	StringJoin join = {0};
	if(optional_params != 0)
	{
		MemoryCopyStruct(&join, optional_params);
	}
	u64 sep_count = 0;
	if(list->node_count > 0)
	{
		sep_count = list->node_count - 1;
	}
	String8 result;
	result.size = join.pre.size + join.post.size + sep_count*join.sep.size + list->combined_size;
	u8 *ptr = result.str = push_array_no_zero(arena, u8, result.size + 1);
	MemoryCopy(ptr, join.pre.str, join.pre.size);
	ptr += join.pre.size;
	for EachNode(node, String8Node, list->first)
	{
		MemoryCopy(ptr, node->string.str, node->string.size);
		ptr += node->string.size;
		if(node->next != 0)
		{
			MemoryCopy(ptr, join.sep.str, join.sep.size);
			ptr += join.sep.size;
		}
	}
	MemoryCopy(ptr, join.post.str, join.post.size);
	ptr += join.post.size;
	*ptr = 0;
	return result;
}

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

String8Node		*str8_node(Arena *arena, String8 str)
{
	String8Node	*node = push_array_no_zero(arena, String8Node, 1);
	node->string = str;
	node->next = 0;
	return node;
}

String8Node		*str8_list_push(Arena *arena, String8List *list, String8 string)
{
	String8Node	*node = str8_node(arena, string);
	return str8_list_push_node(list, node);
}

String8Node		*str8_list_push_node(String8List *list, String8Node *node)
{
	SLLQueuePush(list->first, list->last, node);
	list->node_count += 1;
	list->combined_size += node->string.size;
	return node;
}

String8Node		*str8_list_push_front_node(String8List *list, String8Node *node)
{
	SLLQueuePushFront(list->first, list->last, node);
	list->node_count += 1;
	list->combined_size += node->string.size;
	return node;
}

String8Node		*str8_list_pop(String8List *list)
{
	String8Node	*node = 0;
	if (list->node_count) {
		node = list->first;
		list->node_count--;
		list->combined_size -= node->string.size;
		SLLQueuePop(list->first, list->last);
	}
	return node;
}

String8List		*str8_list_from_argv(Arena *arena, int argc, char **argv)
{
	String8List	*result = push_array(arena, String8List, 1);
	for (u64 i = 0; i < (u64)argc; i += 1) {
		String8	arg_string = str8_cstring(argv[i]);
		str8_list_push(arena, result, arg_string);
	}
	return result;
}
///////////////////////////////////
// UTF-8 & UTF-16 Decoding/Encoding

read_only global u8 utf8_class[32] =
	{
		1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,2,2,2,2,3,3,4,5,
	};

UnicodeDecode	utf8_decode(u8 *str, u64 max)
{
	UnicodeDecode result = {1, UINT32_MAX};
	u8 byte = str[0];
	u8 byte_class = utf8_class[byte >> 3];
	switch(byte_class)
	{
		case 1:
			{
				result.codepoint = byte;
			}break;
		case 2:
			{
				if(1 < max)
				{
					u8 cont_byte = str[1];
					if(utf8_class[cont_byte >> 3] == 0)
					{
						result.codepoint = (byte & bitmask5) << 6;
						result.codepoint |=  (cont_byte & bitmask6);
						result.inc = 2;
					}
				}
			}break;
		case 3:
			{
				if(2 < max)
				{
					u8 cont_byte[2] = {str[1], str[2]};
					if(utf8_class[cont_byte[0] >> 3] == 0 &&
						utf8_class[cont_byte[1] >> 3] == 0)
					{
						result.codepoint = (byte & bitmask4) << 12;
						result.codepoint |= ((cont_byte[0] & bitmask6) << 6);
						result.codepoint |=  (cont_byte[1] & bitmask6);
						result.inc = 3;
					}
				}
			}break;
		case 4:
			{
				if(3 < max)
				{
					u8 cont_byte[3] = {str[1], str[2], str[3]};
					if(utf8_class[cont_byte[0] >> 3] == 0 &&
						utf8_class[cont_byte[1] >> 3] == 0 &&
						utf8_class[cont_byte[2] >> 3] == 0)
					{
						result.codepoint = (byte & bitmask3) << 18;
						result.codepoint |= ((cont_byte[0] & bitmask6) << 12);
						result.codepoint |= ((cont_byte[1] & bitmask6) <<  6);
						result.codepoint |=  (cont_byte[2] & bitmask6);
						result.inc = 4;
					}
				}
			}
	}
	return result;
}

UnicodeDecode	utf16_decode(u16 *str, u64 max)
{
	UnicodeDecode result = {1, UINT32_MAX};
	result.codepoint = str[0];
	result.inc = 1;
	if(max > 1 && 0xD800 <= str[0] && str[0] < 0xDC00 && 0xDC00 <= str[1] && str[1] < 0xE000)
	{
		result.codepoint = ((str[0] - 0xD800) << 10) | ((str[1] - 0xDC00) + 0x10000);
		result.inc = 2;
	}
	return result;
}

u32	utf8_encode(u8 *str, u32 codepoint)
{
	u32 inc = 0;
	if(codepoint <= 0x7F)
	{
		str[0] = (u8)codepoint;
		inc = 1;
	}
	else if(codepoint <= 0x7FF)
	{
		str[0] = (bitmask2 << 6) | ((codepoint >> 6) & bitmask5);
		str[1] = bit8 | (codepoint & bitmask6);
		inc = 2;
	}
	else if(codepoint <= 0xFFFF)
	{
		str[0] = (bitmask3 << 5) | ((codepoint >> 12) & bitmask4);
		str[1] = bit8 | ((codepoint >> 6) & bitmask6);
		str[2] = bit8 | ( codepoint       & bitmask6);
		inc = 3;
	}
	else if(codepoint <= 0x10FFFF)
	{
		str[0] = (bitmask4 << 4) | ((codepoint >> 18) & bitmask3);
		str[1] = bit8 | ((codepoint >> 12) & bitmask6);
		str[2] = bit8 | ((codepoint >>  6) & bitmask6);
		str[3] = bit8 | ( codepoint        & bitmask6);
		inc = 4;
	}
	else
{
		str[0] = '?';
		inc = 1;
	}
	return inc;
}

u32	utf16_encode(u16 *str, u32 codepoint)
{
	u32 inc = 1;
	if(codepoint == UINT32_MAX)
	{
		str[0] = (u16)'?';
	}
	else if(codepoint < 0x10000)
	{
		str[0] = (u16)codepoint;
	}
	else
{
		u32 v = codepoint - 0x10000;
		str[0] = safe_cast_u16(0xD800 + (v >> 10));
		str[1] = safe_cast_u16(0xDC00 + (v & bitmask10));
		inc = 2;
	}
	return inc;
}

/////////////////////////////////
// String <=> Integer conversions

i64 sign_from_str8(String8 string, String8 *string_tail)
{
	// count negative signs
	u64 neg_count = 0;
	u64 i = 0;
	for(; i < string.size; i += 1)
	{
		if (string.str[i] == '-'){
			neg_count += 1;
		}
		else if (string.str[i] != '+'){
			break;
		}
	}
	// output part of string after signs
	*string_tail = str8_skip(string, i);
	// output integer sign
	i64 sign = (neg_count & 1)?-1:+1;
	return sign;
}

bool str8_is_integer(String8 string, u32 radix)
{
	bool result = 0;
	if(string.size > 0)
	{
		if(1 < radix && radix <= 16)
		{
			result = 1;
			for(u64 i = 0; i < string.size; i += 1)
			{
				u8 c = string.str[i];
				if(!(c < 0x80) || integer_symbol_reverse[c] >= radix)
				{
					result = 0;
					break;
				}
			}
		}
	}
	return result;
}

bool str8_is_integer_signed(String8 string, u32 radix)
{
	bool result = 0;
	String8 sign = str8_prefix(string, 1);
	if(str8_match(sign, str8_lit("-"), 0))
	{
		result = str8_is_integer(str8_skip(string, 1), radix);
	}
	else
{
		result = str8_is_integer(string, radix);
	}
	return result;
}


u64 u64_from_str8(String8 string, u32 radix)
{
	u64 x = 0;
	if(1 < radix && radix <= 16)
	{
		for(u64 i = 0; i < string.size; i += 1)
		{
			x *= radix;
			x += integer_symbol_reverse[string.str[i]&0x7F];
		}
	}
	return x;
}

i64 i64_from_str8(String8 string, u32 radix)
{
	i64 sign = sign_from_str8(string, &string);
	i64 x = (i64)u64_from_str8(string, radix) * sign;
	return x;
}

u32 u32_from_str8(String8 string, u32 radix)
{
	u64 x64 = u64_from_str8(string, radix);
	u32 x32 = safe_cast_u32(x64);
	return x32;
}

i32 i32_from_str8(String8 string, u32 radix)
{
	i64 x64 = i64_from_str8(string, radix);
	i32 x32 = safe_cast_s32(x64);
	return x32;
}

bool try_u64_from_str8_c_rules(String8 string, u64 *x)
{
	u64 radix = 0;
	u64 prefix_size = 0;
	{
		// hex
		if(str8_match(str8_prefix(string, 2), str8_lit("0x"), StringMatchFlags_CaseInsensitive))
		{
			radix = 0x10, prefix_size = 2;
		}
		// binary
		else if(str8_match(str8_prefix(string, 2), str8_lit("0b"), StringMatchFlags_CaseInsensitive))
		{
			radix = 2, prefix_size = 2;
		}
		// octal
		else if(str8_match(str8_prefix(string, 1), str8_lit("0"), StringMatchFlags_CaseInsensitive) && string.size > 1)
		{
			radix = 010, prefix_size = 1;
		}
		// decimal
		else
		{
			radix = 10, prefix_size = 0;
		}
	}
	// convert if we can
	String8 integer = str8_skip(string, prefix_size);
	bool is_integer = str8_is_integer(integer, radix);
	if(is_integer)
	{
		*x = u64_from_str8(integer, radix);
	}
	return is_integer;
}

bool try_i64_from_str8_c_rules(String8 string, i64 *x)
{
	String8 string_tail = {0};
	i64 sign = sign_from_str8(string, &string_tail);
	u64 x_u64 = 0;
	bool is_integer = try_u64_from_str8_c_rules(string_tail, &x_u64);
	*x = x_u64*sign;
	return is_integer;
}

u32	str8_rgb_from_hex(String8 string)
{
	return u32_from_str8(string, 0x10);
}

String8		str8_from_signed(Arena *arena, i64 num);
String8		str8_from_unsigned(Arena *arena, u64 num);
String8		str8_from_float(Arena *arena, f32 num);

f64		str8_to_float(String8 str)
{
	f64	result = 0;
	if (str.size != 0) {
		f64 sign = +1.0;
		u32 i = 0;
		if(str.str[0] == '-') {
			sign = -1.0;
			i++;
		} else if (str.str[0] == '+') {
			sign = 1.0;
			i++;
		}
		u64 digits = 0;
		i32 exp10  = 0;
		u32 sig_digits = 0;
		// Integer part
		while (i < str.size && str.str[i] >= '0' && str.str[i] <= '9')
		{
			if (sig_digits < 19) {
				digits = digits * 10 + (u64)(str.str[i] - '0');
				sig_digits += (digits > 0);
			} else {
				exp10 += 1;
			}
			i += 1;
		}
		// Fractional part
		if (i < str.size && str.str[i] == '.')
		{
			i += 1;
			while (i < str.size && str.str[i] >= '0' && str.str[i] <= '9')
			{
				if (sig_digits < 19)
				{
					digits = digits * 10 + (u64)(str.str[i] - '0');
					sig_digits += (digits > 0);
					exp10 -= 1;
				}
				i += 1;
			}
		}
		// Exponent
		if (i < str.size && (str.str[i] == 'e' || str.str[i] == 'E'))
		{
			i += 1;
			i32 exp_sign = 1;
			if (i < str.size)
			{
				if (str.str[i] == '-') { exp_sign = -1; i += 1; }
				else if (str.str[i] == '+') { i += 1; }
			}
			i32 exp = 0;
			while (i < str.size && str.str[i] >= '0' && str.str[i] <= '9')
			{
				exp = exp * 10 + (i32)(str.str[i] - '0');
				i += 1;
			}
			exp10 += exp_sign * exp;
		}

		static const f64 pow10_table[23] = {
			1e0,  1e1,  1e2,  1e3,  1e4,  1e5,  1e6,  1e7,
			1e8,  1e9,  1e10, 1e11, 1e12, 1e13, 1e14, 1e15,
			1e16, 1e17, 1e18, 1e19, 1e20, 1e21, 1e22
		};
		f64 result = (f64)digits;
		if (exp10 > 0)
		{
			while (exp10 > 22) { result *= 1e22; exp10 -= 22; }
			result *= pow10_table[exp10];
		}
		else if (exp10 < 0)
		{
			i32 e = -exp10;
			while (e > 22) { result /= 1e22; e -= 22; }
			result /= pow10_table[e];
		}
		result = sign * result;
	}
	return result;
}
