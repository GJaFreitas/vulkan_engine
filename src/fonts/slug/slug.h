#ifndef SLUG_H
#define SLUG_H

typedef struct SlugFont
{
	String8    name;
	String8    ttf_data;      // owned by the font arena
	f32        inv_em;        // 1.0f / (ascent - descent)
	f32        ascent;
	f32        descent;
	f32        line_gap;

	SlugCurve *curves;        // flat CPU mirror of the curve SSBO
	u32        curve_count;
	u32        curve_cap;

	SlugGlyph *glyphs;        // indexed by glyph_id (or codepoint for now)
	u32        glyph_count;
	u32        glyph_cap;
} SlugFont;

typedef struct SlugState
{
	Arena    *arena;
	SlugFont *fonts;
	u32       font_count;
	u32       font_cap;

	// GPU handles
	R_Handle  curve_buffer;   // SSBO binding 0
	R_Handle  glyph_buffer;   // SSBO binding 1 (optional while testing 1 glyph)
} SlugState;

global SlugState *g_slug_state = 0;

#endif /* SLUG_H */
