#pragma once

#include "base_core.h"
#include "base_arena.h"
#include "base_str.h"
#include "base_vec.h"
#include "base_math.h"
#include "window_manager.h"
#include "render_core.h"
#include "ui_theme.h"

////////////////////////////////
//~ Placeholder Font / Draw Types (until kb_text_shape + Slug are wired up)

typedef u64 FNT_Tag;
typedef u32 FNT_RasterFlags;

typedef struct FNT_Metrics FNT_Metrics;
struct FNT_Metrics
{
	f32 line_gap;
	f32 ascent;
	f32 descent;
	f32 capital_height;
};

typedef struct UI_TextRun UI_TextRun;
struct UI_TextRun
{
	Vec2F32 dim;
};

////////////////////////////////
//~ Icon Info

typedef enum UI_IconKind
{
	UI_IconKind_Null,
	UI_IconKind_RightArrow,
	UI_IconKind_DownArrow,
	UI_IconKind_LeftArrow,
	UI_IconKind_UpArrow,
	UI_IconKind_RightCaret,
	UI_IconKind_DownCaret,
	UI_IconKind_LeftCaret,
	UI_IconKind_UpCaret,
	UI_IconKind_CheckHollow,
	UI_IconKind_CheckFilled,
	UI_IconKind_COUNT
} UI_IconKind;

typedef struct UI_IconInfo UI_IconInfo;
struct UI_IconInfo
{
	FNT_Tag icon_font;
	String8 icon_kind_text_map[UI_IconKind_COUNT];
};

////////////////////////////////
//~ Mouse Button Kinds

typedef enum UI_MouseButtonKind
{
	UI_MouseButtonKind_Left,
	UI_MouseButtonKind_Middle,
	UI_MouseButtonKind_Right,
	UI_MouseButtonKind_COUNT
} UI_MouseButtonKind;

////////////////////////////////
//~ Codepath Permissions

typedef u32 UI_PermissionFlags;
enum
{
	UI_PermissionFlag_ClicksLeft        = (1 << 0),
	UI_PermissionFlag_ClicksMiddle      = (1 << 1),
	UI_PermissionFlag_ClicksRight       = (1 << 2),
	UI_PermissionFlag_ScrollX           = (1 << 3),
	UI_PermissionFlag_ScrollY           = (1 << 4),
	UI_PermissionFlag_KeyboardPrimary   = (1 << 5),
	UI_PermissionFlag_KeyboardSecondary = (1 << 6),
	UI_PermissionFlag_Text              = (1 << 7),

	UI_PermissionFlag_Keyboard = (UI_PermissionFlag_KeyboardPrimary | UI_PermissionFlag_KeyboardSecondary),
	UI_PermissionFlag_Clicks   = (UI_PermissionFlag_ClicksLeft | UI_PermissionFlag_ClicksMiddle | UI_PermissionFlag_ClicksRight),
	UI_PermissionFlag_All      = 0xffffffffu,
};

////////////////////////////////
//~ Focus Types

typedef enum UI_FocusKind
{
	UI_FocusKind_Null,
	UI_FocusKind_Off,
	UI_FocusKind_On,
	UI_FocusKind_Root,
	UI_FocusKind_COUNT
} UI_FocusKind;

////////////////////////////////
//~ Events

typedef enum UI_EventKind
{
	UI_EventKind_Null,
	UI_EventKind_Press,
	UI_EventKind_Release,
	UI_EventKind_Text,
	UI_EventKind_Navigate,
	UI_EventKind_Edit,
	UI_EventKind_MouseMove,
	UI_EventKind_Scroll,
	UI_EventKind_FileDrop,
	UI_EventKind_COUNT
} UI_EventKind;

typedef enum UI_EventActionSlot
{
	UI_EventActionSlot_Null,
	UI_EventActionSlot_Accept,
	UI_EventActionSlot_Cancel,
	UI_EventActionSlot_Edit,
	UI_EventActionSlot_FocusMenu,
	UI_EventActionSlot_Lock,
	UI_EventActionSlot_Unlock,
	UI_EventActionSlot_ToggleLock,
	UI_EventActionSlot_COUNT
} UI_EventActionSlot;

typedef u32 UI_EventFlags;
enum
{
	UI_EventFlag_KeepMark            = (1 << 0),
	UI_EventFlag_Delete              = (1 << 1),
	UI_EventFlag_Copy                = (1 << 2),
	UI_EventFlag_Paste               = (1 << 3),
	UI_EventFlag_ZeroDeltaOnSelect   = (1 << 4),
	UI_EventFlag_PickSelectSide      = (1 << 5),
	UI_EventFlag_CapAtLine           = (1 << 6),
	UI_EventFlag_ExplicitDirectional = (1 << 7),
	UI_EventFlag_Reorder             = (1 << 8),
	UI_EventFlag_Secondary           = (1 << 9),
};

typedef enum UI_EventDeltaUnit
{
	UI_EventDeltaUnit_Null,
	UI_EventDeltaUnit_Char,
	UI_EventDeltaUnit_Word,
	UI_EventDeltaUnit_Line,
	UI_EventDeltaUnit_Page,
	UI_EventDeltaUnit_Whole,
	UI_EventDeltaUnit_COUNT
} UI_EventDeltaUnit;

typedef struct UI_Event UI_Event;
struct UI_Event
{
	UI_EventKind       kind;
	UI_EventActionSlot slot;
	UI_EventFlags      flags;
	UI_EventDeltaUnit  delta_unit;
	WM_Key             key;
	WM_Modifiers       modifiers;
	String8            string;
	String8List        paths;
	Vec2F32            pos;
	Vec2F32            delta_2f32;
	Vec2I32            delta_2i32;
	u64                timestamp_us;
};

typedef struct UI_EventNode UI_EventNode;
struct UI_EventNode
{
	UI_EventNode *next;
	UI_EventNode *prev;
	UI_Event      v;
};

typedef struct UI_EventList UI_EventList;
struct UI_EventList
{
	UI_EventNode *first;
	UI_EventNode *last;
	u64           count;
};

////////////////////////////////
//~ Textual Operations

typedef struct UI_TxtOp UI_TxtOp;
struct UI_TxtOp
{
	String8 replace;
	String8 copy;
	Rng1U64 range;
	u64     cursor;
	u64     mark;
};

////////////////////////////////
//~ Keys & Sizes

typedef struct UI_Key UI_Key;
struct UI_Key
{
	u64 u64[1];
};

typedef enum UI_SizeKind
{
	UI_SizeKind_Null,
	UI_SizeKind_Pixels,
	UI_SizeKind_TextContent,
	UI_SizeKind_ParentPct,
	UI_SizeKind_ChildrenSum,
} UI_SizeKind;

typedef struct UI_Size UI_Size;
struct UI_Size
{
	UI_SizeKind kind;
	f32         value;
	f32         strictness;
};

////////////////////////////////
//~ Themes & Animation Info

typedef struct UI_AnimationInfo UI_AnimationInfo;
struct UI_AnimationInfo
{
	f32 hot_animation_rate;
	f32 active_animation_rate;
	f32 focus_animation_rate;
	f32 tooltip_animation_rate;
	f32 menu_animation_rate;
	f32 scroll_animation_rate;
};

////////////////////////////////
//~ Scroll Positions

typedef struct UI_ScrollPt UI_ScrollPt;
struct UI_ScrollPt
{
	i64 idx;
	f32 off;
};

typedef union UI_ScrollPt2 UI_ScrollPt2;
union UI_ScrollPt2
{
	UI_ScrollPt v[2];
	struct
	{
		UI_ScrollPt x;
		UI_ScrollPt y;
	};
};

////////////////////////////////
//~ Box Types

typedef enum UI_TextAlign
{
	UI_TextAlign_Left,
	UI_TextAlign_Center,
	UI_TextAlign_Right,
	UI_TextAlign_COUNT
} UI_TextAlign;

struct UI_Box;
#define UI_BOX_CUSTOM_DRAW(name) void name(struct UI_Box *box, void *user_data)
typedef UI_BOX_CUSTOM_DRAW(UI_BoxCustomDrawFunctionType);

typedef u64 UI_BoxFlags;
enum
{
	// Interaction
	UI_BoxFlag_MouseClickable            = (UI_BoxFlags)(1ull << 0),
	UI_BoxFlag_KeyboardClickable         = (UI_BoxFlags)(1ull << 1),
	UI_BoxFlag_DropSite                  = (UI_BoxFlags)(1ull << 2),
	UI_BoxFlag_ClickToFocus              = (UI_BoxFlags)(1ull << 3),
	UI_BoxFlag_Scroll                    = (UI_BoxFlags)(1ull << 4),
	UI_BoxFlag_ViewScrollX               = (UI_BoxFlags)(1ull << 5),
	UI_BoxFlag_ViewScrollY               = (UI_BoxFlags)(1ull << 6),
	UI_BoxFlag_ViewClampX                = (UI_BoxFlags)(1ull << 7),
	UI_BoxFlag_ViewClampY                = (UI_BoxFlags)(1ull << 8),
	UI_BoxFlag_FocusHot                  = (UI_BoxFlags)(1ull << 9),
	UI_BoxFlag_FocusActive               = (UI_BoxFlags)(1ull << 10),
	UI_BoxFlag_FocusHotDisabled          = (UI_BoxFlags)(1ull << 11),
	UI_BoxFlag_FocusActiveDisabled       = (UI_BoxFlags)(1ull << 12),
	UI_BoxFlag_DefaultFocusNavX          = (UI_BoxFlags)(1ull << 13),
	UI_BoxFlag_DefaultFocusNavY          = (UI_BoxFlags)(1ull << 14),
	UI_BoxFlag_DefaultFocusEdit          = (UI_BoxFlags)(1ull << 15),
	UI_BoxFlag_FocusNavSkip              = (UI_BoxFlags)(1ull << 16),
	UI_BoxFlag_DisableTruncatedHover     = (UI_BoxFlags)(1ull << 17),
	UI_BoxFlag_Disabled                  = (UI_BoxFlags)(1ull << 18),

	// Layout
	UI_BoxFlag_FloatingX                 = (UI_BoxFlags)(1ull << 19),
	UI_BoxFlag_FloatingY                 = (UI_BoxFlags)(1ull << 20),
	UI_BoxFlag_FixedWidth                = (UI_BoxFlags)(1ull << 21),
	UI_BoxFlag_FixedHeight               = (UI_BoxFlags)(1ull << 22),
	UI_BoxFlag_AllowOverflowX            = (UI_BoxFlags)(1ull << 23),
	UI_BoxFlag_AllowOverflowY            = (UI_BoxFlags)(1ull << 24),
	UI_BoxFlag_SkipViewOffX              = (UI_BoxFlags)(1ull << 25),
	UI_BoxFlag_SkipViewOffY              = (UI_BoxFlags)(1ull << 26),

	// Appearance / Animation
	UI_BoxFlag_DrawDropShadow            = (UI_BoxFlags)(1ull << 27),
	UI_BoxFlag_DrawBackgroundBlur        = (UI_BoxFlags)(1ull << 28),
	UI_BoxFlag_DrawBackground            = (UI_BoxFlags)(1ull << 29),
	UI_BoxFlag_DrawBorder                = (UI_BoxFlags)(1ull << 30),
	UI_BoxFlag_DrawSideTop               = (UI_BoxFlags)(1ull << 31),
	UI_BoxFlag_DrawSideBottom            = (UI_BoxFlags)(1ull << 32),
	UI_BoxFlag_DrawSideLeft              = (UI_BoxFlags)(1ull << 33),
	UI_BoxFlag_DrawSideRight             = (UI_BoxFlags)(1ull << 34),
	UI_BoxFlag_DrawText                  = (UI_BoxFlags)(1ull << 35),
	UI_BoxFlag_DrawTextFastpathCodepoint = (UI_BoxFlags)(1ull << 36),
	UI_BoxFlag_DrawTextWeak              = (UI_BoxFlags)(1ull << 37),
	UI_BoxFlag_DrawHotEffects            = (UI_BoxFlags)(1ull << 38),
	UI_BoxFlag_DrawActiveEffects         = (UI_BoxFlags)(1ull << 39),
	UI_BoxFlag_DrawOverlay               = (UI_BoxFlags)(1ull << 40),
	UI_BoxFlag_DrawBucket                = (UI_BoxFlags)(1ull << 41),
	UI_BoxFlag_DrawFadeTop               = (UI_BoxFlags)(1ull << 42),
	UI_BoxFlag_DrawFadeBottom            = (UI_BoxFlags)(1ull << 43),
	UI_BoxFlag_DrawFadeLeft              = (UI_BoxFlags)(1ull << 44),
	UI_BoxFlag_DrawFadeRight             = (UI_BoxFlags)(1ull << 45),
	UI_BoxFlag_Clip                      = (UI_BoxFlags)(1ull << 46),
	UI_BoxFlag_AnimatePosX               = (UI_BoxFlags)(1ull << 47),
	UI_BoxFlag_AnimatePosY               = (UI_BoxFlags)(1ull << 48),
	UI_BoxFlag_DisableTextTrunc          = (UI_BoxFlags)(1ull << 49),
	UI_BoxFlag_DisableIDString           = (UI_BoxFlags)(1ull << 50),
	UI_BoxFlag_DisableFocusBorder        = (UI_BoxFlags)(1ull << 51),
	UI_BoxFlag_DisableFocusOverlay       = (UI_BoxFlags)(1ull << 52),
	UI_BoxFlag_HasDisplayString          = (UI_BoxFlags)(1ull << 53),
	UI_BoxFlag_HasFuzzyMatchRanges       = (UI_BoxFlags)(1ull << 54),
	UI_BoxFlag_RoundChildrenByParent     = (UI_BoxFlags)(1ull << 55),
	UI_BoxFlag_SquishAnchored            = (UI_BoxFlags)(1ull << 56),

	// Debug
	UI_BoxFlag_Debug                     = (UI_BoxFlags)(1ull << 63),

	// Bundles
	UI_BoxFlag_Clickable           = (UI_BoxFlag_MouseClickable | UI_BoxFlag_KeyboardClickable),
	UI_BoxFlag_DefaultFocusNav     = (UI_BoxFlag_DefaultFocusNavX | UI_BoxFlag_DefaultFocusNavY | UI_BoxFlag_DefaultFocusEdit),
	UI_BoxFlag_Floating            = (UI_BoxFlag_FloatingX | UI_BoxFlag_FloatingY),
	UI_BoxFlag_FixedSize           = (UI_BoxFlag_FixedWidth | UI_BoxFlag_FixedHeight),
	UI_BoxFlag_AllowOverflow       = (UI_BoxFlag_AllowOverflowX | UI_BoxFlag_AllowOverflowY),
	UI_BoxFlag_AnimatePos          = (UI_BoxFlag_AnimatePosX | UI_BoxFlag_AnimatePosY),
	UI_BoxFlag_ViewScroll          = (UI_BoxFlag_ViewScrollX | UI_BoxFlag_ViewScrollY),
	UI_BoxFlag_ViewClamp           = (UI_BoxFlag_ViewClampX | UI_BoxFlag_ViewClampY),
	UI_BoxFlag_DisableFocusEffects = (UI_BoxFlag_DisableFocusBorder | UI_BoxFlag_DisableFocusOverlay),
};

typedef struct UI_Box UI_Box;
struct UI_Box
{
	// Persistent links
	UI_Box *hash_next;
	UI_Box *hash_prev;

	// Per-build links/data
	UI_Box *first;
	UI_Box *last;
	UI_Box *next;
	UI_Box *prev;
	UI_Box *parent;
	u64     child_count;

	// Per-build equipment
	UI_Key                        key;
	UI_BoxFlags                   flags;
	UI_Key                        tags_key;
	String8                       string;
	UI_TextAlign                  text_align;
	Vec2F32                       fixed_position;
	Vec2F32                       fixed_size;
	Vec2F32                       min_size;
	UI_Size                       pref_size[Axis2_COUNT];
	Axis2                         child_layout_axis;
	WM_Cursor                     hover_cursor;
	u32                           fastpath_codepoint;
	UI_Key                        group_key;
	UI_BoxCustomDrawFunctionType *custom_draw;
	void                         *custom_draw_user_data;
	Vec4F32                       background_color;
	Vec4F32                       text_color;
	Vec4F32                       border_color;
	Vec4F32                       overlay_color;
	FNT_Tag                       font;
	f32                           font_size;
	f32                           tab_size;
	FNT_RasterFlags               text_raster_flags;
	f32                           corner_radii[Corner_COUNT];
	Vec2F32                       visual_margin;
	f32                           blur_size;
	f32                           transparency;
	f32                           squish;
	f32                           text_padding;
	f32                           border_thickness;

	// Per-build artifacts
	UI_TextRun display_trun;
	Rng2F32    rect;
	Vec2F32    fixed_position_animated;
	Vec2F32    position_delta;

	// Persistent data
	u64     first_touched_build_index;
	u64     last_touched_build_index;
	u64     first_disabled_build_index;
	f32     hot_t;
	f32     active_t;
	f32     disabled_t;
	f32     focus_hot_t;
	f32     focus_active_t;
	f32     focus_active_disabled_t;
	Vec2F32 view_off;
	Vec2F32 view_off_target;
	Vec2F32 view_bounds;
	UI_Key  default_nav_focus_hot_key;
	UI_Key  default_nav_focus_active_key;
	UI_Key  default_nav_focus_next_hot_key;
	UI_Key  default_nav_focus_next_active_key;
};

typedef struct UI_BoxRec UI_BoxRec;
struct UI_BoxRec
{
	UI_Box *next;
	i32     push_count;
	i32     pop_count;
};

typedef struct UI_BoxNode UI_BoxNode;
struct UI_BoxNode
{
	UI_BoxNode *next;
	UI_Box     *box;
};

typedef struct UI_BoxList UI_BoxList;
struct UI_BoxList
{
	UI_BoxNode *first;
	UI_BoxNode *last;
	u64         count;
};

////////////////////////////////
//~ Signals

typedef u32 UI_SignalFlags;
enum
{
	UI_SignalFlag_LeftPressed          = (1 << 0),
	UI_SignalFlag_MiddlePressed        = (1 << 1),
	UI_SignalFlag_RightPressed         = (1 << 2),
	UI_SignalFlag_LeftDragging         = (1 << 3),
	UI_SignalFlag_MiddleDragging       = (1 << 4),
	UI_SignalFlag_RightDragging        = (1 << 5),
	UI_SignalFlag_LeftDoubleDragging   = (1 << 6),
	UI_SignalFlag_MiddleDoubleDragging = (1 << 7),
	UI_SignalFlag_RightDoubleDragging  = (1 << 8),
	UI_SignalFlag_LeftTripleDragging   = (1 << 9),
	UI_SignalFlag_MiddleTripleDragging = (1 << 10),
	UI_SignalFlag_RightTripleDragging  = (1 << 11),
	UI_SignalFlag_LeftReleased         = (1 << 12),
	UI_SignalFlag_MiddleReleased       = (1 << 13),
	UI_SignalFlag_RightReleased        = (1 << 14),
	UI_SignalFlag_LeftClicked          = (1 << 15),
	UI_SignalFlag_MiddleClicked        = (1 << 16),
	UI_SignalFlag_RightClicked         = (1 << 17),
	UI_SignalFlag_LeftDoubleClicked    = (1 << 18),
	UI_SignalFlag_MiddleDoubleClicked  = (1 << 19),
	UI_SignalFlag_RightDoubleClicked   = (1 << 20),
	UI_SignalFlag_LeftTripleClicked    = (1 << 21),
	UI_SignalFlag_MiddleTripleClicked  = (1 << 22),
	UI_SignalFlag_RightTripleClicked   = (1 << 23),
	UI_SignalFlag_KeyboardPressed      = (1 << 24),
	UI_SignalFlag_Hovering             = (1 << 25),
	UI_SignalFlag_MouseOver            = (1 << 26),
	UI_SignalFlag_Commit               = (1 << 27),

	UI_SignalFlag_Pressed       = UI_SignalFlag_LeftPressed | UI_SignalFlag_KeyboardPressed,
	UI_SignalFlag_Released      = UI_SignalFlag_LeftReleased,
	UI_SignalFlag_Clicked       = UI_SignalFlag_LeftClicked | UI_SignalFlag_KeyboardPressed,
	UI_SignalFlag_DoubleClicked = UI_SignalFlag_LeftDoubleClicked,
	UI_SignalFlag_TripleClicked = UI_SignalFlag_LeftTripleClicked,
	UI_SignalFlag_Dragging      = UI_SignalFlag_LeftDragging,
};

typedef struct UI_Signal UI_Signal;
struct UI_Signal
{
	UI_Box        *box;
	WM_Modifiers   event_flags;
	Vec2I16        scroll;
	UI_SignalFlags f;
};

#define ui_pressed(s)        !!((s).f & UI_SignalFlag_Pressed)
#define ui_clicked(s)        !!((s).f & UI_SignalFlag_Clicked)
#define ui_released(s)       !!((s).f & UI_SignalFlag_Released)
#define ui_double_clicked(s) !!((s).f & UI_SignalFlag_DoubleClicked)
#define ui_triple_clicked(s) !!((s).f & UI_SignalFlag_TripleClicked)
#define ui_middle_clicked(s) !!((s).f & UI_SignalFlag_MiddleClicked)
#define ui_right_clicked(s)  !!((s).f & UI_SignalFlag_RightClicked)
#define ui_dragging(s)       !!((s).f & UI_SignalFlag_Dragging)
#define ui_hovering(s)       !!((s).f & UI_SignalFlag_Hovering)
#define ui_mouse_over(s)     !!((s).f & UI_SignalFlag_MouseOver)
#define ui_committed(s)      !!((s).f & UI_SignalFlag_Commit)

////////////////////////////////
//~ Animation Cache Types

typedef struct UI_AnimParams UI_AnimParams;
struct UI_AnimParams
{
	f32 initial;
	f32 target;
	f32 rate;
	f32 epsilon;
	bool reset;
};

typedef struct UI_AnimNode UI_AnimNode;
struct UI_AnimNode
{
	UI_AnimNode  *slot_next;
	UI_AnimNode  *slot_prev;
	UI_AnimNode  *lru_next;
	UI_AnimNode  *lru_prev;
	u64           first_touched_build_index;
	u64           last_touched_build_index;
	UI_Key        key;
	UI_AnimParams params;
	f32           current;
};

typedef struct UI_AnimSlot UI_AnimSlot;
struct UI_AnimSlot
{
	UI_AnimNode *first;
	UI_AnimNode *last;
};

////////////////////////////////
//~ X-Macro Stack Definitions (replaces generated/ui.meta.h)

#define UI_StackList(X) \
	X(Parent,            parent,            UI_Box *,           &ui_nil_box) \
	X(ChildLayoutAxis,   child_layout_axis, Axis2,              Axis2_X) \
	X(FixedX,            fixed_x,           f32,                0.0f) \
	X(FixedY,            fixed_y,           f32,                0.0f) \
	X(FixedWidth,        fixed_width,       f32,                0.0f) \
	X(FixedHeight,       fixed_height,      f32,                0.0f) \
	X(PrefWidth,         pref_width,        UI_Size,            ui_px(250.0f, 1.0f)) \
	X(PrefHeight,        pref_height,       UI_Size,            ui_px(30.0f, 1.0f)) \
	X(MinWidth,          min_width,         f32,                0.0f) \
	X(MinHeight,         min_height,        f32,                0.0f) \
	X(PermissionFlags,   permission_flags,  UI_PermissionFlags, UI_PermissionFlag_All) \
	X(Flags,             flags,             UI_BoxFlags,        0) \
	X(OmitFlags,         omit_flags,        UI_BoxFlags,        0) \
	X(FocusHot,          focus_hot,         UI_FocusKind,       UI_FocusKind_Null) \
	X(FocusActive,       focus_active,      UI_FocusKind,       UI_FocusKind_Null) \
	X(FastpathCodepoint, fastpath_codepoint,u32,                0) \
	X(GroupKey,          group_key,         UI_Key,             ui_key_zero()) \
	X(Transparency,      transparency,      f32,                0.0f) \
	X(Tag,               tag,               String8,            str8_zero()) \
	X(BackgroundColor,   background_color,  Vec4F32,            v4f32(0.15f, 0.16f, 0.20f, 1.0f)) \
	X(TextColor,         text_color,        Vec4F32,            v4f32(0.92f, 0.94f, 0.98f, 1.0f)) \
	X(BorderColor,       border_color,      Vec4F32,            v4f32(0.30f, 0.34f, 0.42f, 1.0f)) \
	X(Squish,            squish,            f32,                0.0f) \
	X(HoverCursor,       hover_cursor,      WM_Cursor,          WM_Cursor_Pointer) \
	X(Font,              font,              FNT_Tag,            0) \
	X(FontSize,          font_size,         f32,                16.0f) \
	X(TextRasterFlags,   text_raster_flags, FNT_RasterFlags,    0) \
	X(TabSize,           tab_size,          f32,                40.0f) \
	X(CornerRadius00,    corner_radius_00,  f32,                0.0f) \
	X(CornerRadius01,    corner_radius_01,  f32,                0.0f) \
	X(CornerRadius10,    corner_radius_10,  f32,                0.0f) \
	X(CornerRadius11,    corner_radius_11,  f32,                0.0f) \
	X(VisualMarginX,     visual_margin_x,   f32,                0.0f) \
	X(VisualMarginY,     visual_margin_y,   f32,                0.0f) \
	X(BlurSize,          blur_size,         f32,                0.0f) \
	X(TextPadding,       text_padding,      f32,                4.0f) \
	X(BorderThickness,   border_thickness,  f32,                1.0f) \
	X(TextAlignment,     text_alignment,    UI_TextAlign,       UI_TextAlign_Left)

#define UI_DeclareStackNode(Upper, Lower, Type, Default) \
	typedef struct UI_##Upper##Node UI_##Upper##Node; \
	struct UI_##Upper##Node { UI_##Upper##Node *next; Type v; }; \
	typedef struct UI_##Upper##Stack UI_##Upper##Stack; \
	struct UI_##Upper##Stack { UI_##Upper##Node *top; Type bottom_val; UI_##Upper##Node *free; bool auto_pop; u64 gen; };

UI_StackList(UI_DeclareStackNode)
#undef UI_DeclareStackNode

////////////////////////////////
//~ State Types

typedef struct UI_TagsCacheNode UI_TagsCacheNode;
struct UI_TagsCacheNode
{
	UI_TagsCacheNode *next;
	UI_Key            key;
	String8Array      tags;
};

typedef struct UI_TagsCacheSlot UI_TagsCacheSlot;
struct UI_TagsCacheSlot
{
	UI_TagsCacheNode *first;
	UI_TagsCacheNode *last;
};

typedef struct UI_TagsKeyStackNode UI_TagsKeyStackNode;
struct UI_TagsKeyStackNode
{
	UI_TagsKeyStackNode *next;
	UI_Key               key;
};

typedef struct UI_ThemePatternCacheNode UI_ThemePatternCacheNode;
struct UI_ThemePatternCacheNode
{
	UI_ThemePatternCacheNode *slot_next;
	UI_ThemePatternCacheNode *slot_prev;
	UI_ThemePatternCacheNode *lru_next;
	UI_ThemePatternCacheNode *lru_prev;
	u64                       last_build_index_accessed;
	UI_Key                    key;
	Vec4F32                   target_rgba;
	Vec4F32                   current_rgba;
};

typedef struct UI_ThemePatternCacheSlot UI_ThemePatternCacheSlot;
struct UI_ThemePatternCacheSlot
{
	UI_ThemePatternCacheNode *first;
	UI_ThemePatternCacheNode *last;
};

typedef struct UI_BoxHashSlot UI_BoxHashSlot;
struct UI_BoxHashSlot
{
	UI_Box *hash_first;
	UI_Box *hash_last;
};

typedef struct UI_State UI_State;
struct UI_State
{
	// Main arena & fixed keys
	Arena *arena;
	UI_Key external_key;

	// Build arenas
	Arena *build_arenas[2];
	u64    build_index;

	// Box cache
	UI_Box         *first_free_box;
	u64             box_table_size;
	UI_BoxHashSlot *box_table;

	// Anim cache
	UI_AnimNode *free_anim_node;
	UI_AnimNode *lru_anim_node;
	UI_AnimNode *mru_anim_node;
	u64          anim_slots_count;
	UI_AnimSlot *anim_slots;

	// Build state machine
	bool                  is_in_open_ctx_menu;
	String8              autocomplete_string;
	bool                  tooltip_can_overflow_window;
	UI_Key               tooltip_anchor_key;
	UI_TagsKeyStackNode *tags_key_stack_top;
	UI_TagsKeyStackNode *tags_key_stack_free;
	u64                  tags_cache_slots_count;
	UI_TagsCacheSlot    *tags_cache_slots;

	// Theme pattern cache
	u64                       theme_pattern_cache_slots_count;
	UI_ThemePatternCacheSlot *theme_pattern_cache_slots;
	UI_ThemePatternCacheNode *theme_pattern_cache_node_free;
	UI_ThemePatternCacheNode *lru_theme_pattern_cache_node;
	UI_ThemePatternCacheNode *mru_theme_pattern_cache_node;

	// Build phase output
	UI_Box *root;
	UI_Box *tooltip_root;
	UI_Box *ctx_menu_root;
	UI_Key  default_nav_root_key;
	u64     build_box_count;
	u64     last_build_box_count;
	bool     ctx_menu_touched_this_frame;
	bool     is_animating;

	// Build parameters
	UI_IconInfo      icon_info;
	UI_Theme        *theme;
	UI_AnimationInfo animation_info;
	WM_Window        window;
	Vec2I32          window_client_size;
	UI_EventList    *events;
	Vec2F32          mouse;
	f32              animation_dt;
	f32              default_animation_rate;

	// User interaction state
	UI_Key  hot_box_key;
	UI_Key  active_box_key[UI_MouseButtonKind_COUNT];
	UI_Key  drop_hot_box_key;
	UI_Key  clipboard_copy_key;
	u64     press_timestamp_history_us[UI_MouseButtonKind_COUNT][3];
	UI_Key  press_key_history[UI_MouseButtonKind_COUNT][3];
	Vec2F32 press_pos_history[UI_MouseButtonKind_COUNT][3];
	Vec2F32 drag_start_mouse;
	Arena  *drag_state_arena;
	String8 drag_state_data;
	u64     last_time_mousemoved_us;

	// Tooltip & Context Menu state
	f32     tooltip_open_t;
	bool     tooltip_open;
	UI_Key  ctx_menu_anchor_key;
	UI_Key  next_ctx_menu_anchor_key;
	Vec2F32 ctx_menu_anchor_box_last_pos;
	Vec2F32 ctx_menu_anchor_off;
	bool     ctx_menu_open;
	bool     next_ctx_menu_open;
	f32     ctx_menu_open_t;
	UI_Key  ctx_menu_key;
	bool     ctx_menu_changed;

	// Build phase stacks
	#define UI_DeclStackField(Upper, Lower, Type, Default) UI_##Upper##Node Lower##_nil_stack_top; UI_##Upper##Stack Lower##_stack;
	UI_StackList(UI_DeclStackField)
	#undef UI_DeclStackField
};

////////////////////////////////
//~ Basic Type Functions (Single-Line Declarations)

String8 ui_hash_part_from_key_string(String8 string);
String8 ui_display_part_from_key_string(String8 string);
UI_Key  ui_key_zero(void);
UI_Key  ui_key_make(u64 v);
UI_Key  ui_key_from_string(UI_Key seed_key, String8 string);
UI_Key  ui_key_from_stringf(UI_Key seed_key, char *fmt, ...);
bool     ui_key_match(UI_Key a, UI_Key b);

////////////////////////////////
//~ Event & Text Operation Functions

UI_EventNode *ui_event_list_push(Arena *arena, UI_EventList *list, UI_Event *v);
void          ui_eat_event_node(UI_EventList *list, UI_EventNode *node);
bool           ui_char_is_scan_boundary(u8 c);
i64           ui_scanned_column_from_column(String8 string, i64 start_column, Side side);
UI_TxtOp      ui_single_line_txt_op_from_event(Arena *arena, UI_Event *event, String8 string, Rng1U64 cursor_range, u64 cursor, u64 mark);
String8       ui_push_string_replace_range(Arena *arena, String8 string, Rng1U64 range, String8 replace);

////////////////////////////////
//~ Size & Scroll Point Functions

UI_Size ui_size(UI_SizeKind kind, f32 value, f32 strictness);
#define ui_px(value, strictness)         ui_size(UI_SizeKind_Pixels, (value), (strictness))
#define ui_em(value, strictness)         ui_size(UI_SizeKind_Pixels, (value) * ui_top_font_size(), (strictness))
#define ui_text_dim(padding, strictness) ui_size(UI_SizeKind_TextContent, (padding), (strictness))
#define ui_pct(value, strictness)        ui_size(UI_SizeKind_ParentPct, (value), (strictness))
#define ui_children_sum(strictness)      ui_size(UI_SizeKind_ChildrenSum, 0.0f, (strictness))

UI_ScrollPt ui_scroll_pt(i64 idx, f32 off);
void        ui_scroll_pt_target_idx(UI_ScrollPt *v, i64 idx);
void        ui_scroll_pt_clamp_idx(UI_ScrollPt *v, Rng1I64 range);

////////////////////////////////
//~ Box Type Functions

extern UI_Box ui_nil_box;
bool       ui_box_is_nil(UI_Box *box);
UI_BoxRec ui_box_rec_df(UI_Box *box, UI_Box *root, u64 sib_member_off, u64 child_member_off);
#define ui_box_rec_df_pre(box, root)  ui_box_rec_df((box), (root), OffsetOf(UI_Box, next), OffsetOf(UI_Box, first))
#define ui_box_rec_df_post(box, root) ui_box_rec_df((box), (root), OffsetOf(UI_Box, prev), OffsetOf(UI_Box, last))
void      ui_box_list_push(Arena *arena, UI_BoxList *list, UI_Box *box);

////////////////////////////////
//~ State Allocation & Selection

UI_State *ui_state_alloc(void);
void      ui_state_release(UI_State *state);
UI_Box   *ui_root_from_state(UI_State *state);
bool       ui_animating_from_state(UI_State *state);
void      ui_select_state(UI_State *state);
UI_State *ui_get_selected_state(void);

////////////////////////////////
//~ Implicit State Accessors / Mutators

Arena    *ui_build_arena(void);
WM_Window ui_window(void);
Vec2F32   ui_mouse(void);
FNT_Tag   ui_icon_font(void);
String8   ui_icon_string_from_kind(UI_IconKind icon_kind);
f32       ui_dt(void);

UI_EventList ui_event_list_from_wm_events(Arena *arena, WM_Window window, WM_EventList events);
bool  ui_next_event(UI_Event **ev);
void ui_eat_event(UI_Event *ev);
bool  ui_key_press(WM_Modifiers mods, WM_Key key);
bool  ui_key_release(WM_Modifiers mods, WM_Key key);
bool  ui_text(u32 character);
bool  ui_slot_press(UI_EventActionSlot slot);

void    ui_set_autocomplete_string(String8 string);
String8 ui_autocomplete_string(void);
String8 ui_autocomplete(void);

Vec2F32 ui_drag_start_mouse(void);
Vec2F32 ui_drag_delta(void);
void    ui_store_drag_data(String8 string);
String8 ui_get_drag_data(u64 min_required_size);
#define ui_store_drag_struct(ptr) ui_store_drag_data(str8_struct(ptr))
#define ui_get_drag_struct(type)  ((type *)ui_get_drag_data(sizeof(type)).str)

UI_Key  ui_hot_key(void);
UI_Key  ui_active_key(UI_MouseButtonKind button_kind);
UI_Key  ui_drop_hot_key(void);
void    ui_kill_action(void);
UI_Box *ui_box_from_key(UI_Key key);

////////////////////////////////
//~ Top-Level Building, Layout & Rendering API

void ui_begin_build(WM_Window window, Vec2I32 client_size, Vec2F32 mouse, UI_EventList *events, UI_IconInfo *icon_info, UI_Theme *theme, UI_AnimationInfo *animation_info, f32 real_dt, f32 animation_dt);
void ui_end_build(void);
void ui_draw(Arena *arena, R_PassList *passes);
void ui_calc_sizes_standalone__in_place(UI_Box *root, Axis2 axis);
void ui_calc_sizes_upwards_dependent__in_place(UI_Box *root, Axis2 axis);
void ui_calc_sizes_downwards_dependent__in_place(UI_Box *root, Axis2 axis);
void ui_layout_enforce_constraints__in_place(UI_Box *root, Axis2 axis);
void ui_layout_position__in_place(UI_Box *root, Axis2 axis);
void ui_layout_root(UI_Box *root, Axis2 axis);

////////////////////////////////
//~ Box Tree Building & Interaction API

UI_Signal ui_spacer(UI_Size size);
void      ui_tooltip_begin_base(void);
void      ui_tooltip_end_base(void);
void      ui_tooltip_begin(void);
void      ui_tooltip_end(void);
void      ui_ctx_menu_open(UI_Key key, UI_Key anchor_box_key, Vec2F32 anchor_off);
void      ui_ctx_menu_close(void);
bool       ui_begin_ctx_menu(UI_Key key);
void      ui_end_ctx_menu(void);
bool       ui_ctx_menu_is_open(UI_Key key);
bool       ui_any_ctx_menu_is_open(void);
bool       ui_is_focus_hot(void);
bool       ui_is_focus_active(void);
bool       ui_is_key_auto_focus_active(UI_Key key);
bool       ui_is_key_auto_focus_hot(UI_Key key);
void      ui_set_auto_focus_active_key(UI_Key key);
void      ui_set_auto_focus_hot_key(UI_Key key);
UI_Key    ui_top_tags_key(void);
Vec4F32   ui_color_from_name(String8 name);
Vec4F32   ui_color_from_tags_key_extras(UI_Key key, String8Array extras);
Vec4F32   ui_color_from_tags_key_name(UI_Key key, String8 name);
UI_Box   *ui_build_box_from_key(UI_BoxFlags flags, UI_Key key);
UI_Key    ui_active_seed_key(void);
UI_Box   *ui_build_box_from_string(UI_BoxFlags flags, String8 string);
UI_Box   *ui_build_box_from_stringf(UI_BoxFlags flags, char *fmt, ...);
void      ui_box_equip_display_string(UI_Box *box, String8 string);
void      ui_box_equip_custom_draw(UI_Box *box, UI_BoxCustomDrawFunctionType *custom_draw, void *user_data);
String8   ui_box_display_string(UI_Box *box);
Vec2F32   ui_box_text_position(UI_Box *box);
UI_Signal ui_signal_from_box(UI_Box *box);

extern UI_AnimNode ui_nil_anim_node;
f32 ui_anim_(UI_Key key, UI_AnimParams *params);
#define ui_anim(key, target_val, ...) ui_anim_((key), &(UI_AnimParams){ .target = (target_val), .rate = (ui_state->default_animation_rate), __VA_ARGS__ })

////////////////////////////////
//~ Stack Accessor Declarations (X-Macro Generated)

#define UI_DeclStackFuncs(Upper, Lower, Type, Default) \
	Type ui_top_##Lower(void); \
	Type ui_bottom_##Lower(void); \
	Type ui_push_##Lower(Type v); \
	Type ui_pop_##Lower(void); \
	Type ui_set_next_##Lower(Type v);

UI_StackList(UI_DeclStackFuncs)
#undef UI_DeclStackFuncs

Rng2F32 ui_push_rect(Rng2F32 rect);
Rng2F32 ui_pop_rect(void);
void    ui_set_next_rect(Rng2F32 rect);
UI_Size ui_push_pref_size(Axis2 axis, UI_Size v);
UI_Size ui_pop_pref_size(Axis2 axis);
UI_Size ui_set_next_pref_size(Axis2 axis, UI_Size v);
void    ui_push_corner_radius(f32 v);
void    ui_pop_corner_radius(void);
void    ui_push_tagf(char *fmt, ...);
f32     ui_top_px_height(void);

////////////////////////////////
//~ Macro Loop Wrappers

#define UI_Parent(v)            DeferLoop(ui_push_parent(v), ui_pop_parent())
#define UI_ChildLayoutAxis(v)   DeferLoop(ui_push_child_layout_axis(v), ui_pop_child_layout_axis())
#define UI_FixedX(v)            DeferLoop(ui_push_fixed_x(v), ui_pop_fixed_x())
#define UI_FixedY(v)            DeferLoop(ui_push_fixed_y(v), ui_pop_fixed_y())
#define UI_FixedWidth(v)        DeferLoop(ui_push_fixed_width(v), ui_pop_fixed_width())
#define UI_FixedHeight(v)       DeferLoop(ui_push_fixed_height(v), ui_pop_fixed_height())
#define UI_PrefWidth(v)         DeferLoop(ui_push_pref_width(v), ui_pop_pref_width())
#define UI_PrefHeight(v)        DeferLoop(ui_push_pref_height(v), ui_pop_pref_height())
#define UI_MinWidth(v)          DeferLoop(ui_push_min_width(v), ui_pop_min_width())
#define UI_MinHeight(v)         DeferLoop(ui_push_min_height(v), ui_pop_min_height())
#define UI_PermissionFlags(v)   DeferLoop(ui_push_permission_flags(v), ui_pop_permission_flags())
#define UI_Flags(v)             DeferLoop(ui_push_flags(v), ui_pop_flags())
#define UI_OmitFlags(v)         DeferLoop(ui_push_omit_flags(v), ui_pop_omit_flags())
#define UI_FocusHot(v)          DeferLoop(ui_push_focus_hot(v), ui_pop_focus_hot())
#define UI_FocusActive(v)       DeferLoop(ui_push_focus_active(v), ui_pop_focus_active())
#define UI_FastpathCodepoint(v) DeferLoop(ui_push_fastpath_codepoint(v), ui_pop_fastpath_codepoint())
#define UI_GroupKey(v)          DeferLoop(ui_push_group_key(v), ui_pop_group_key())
#define UI_Transparency(v)      DeferLoop(ui_push_transparency(v), ui_pop_transparency())
#define UI_Tag(v)               DeferLoop(ui_push_tag(v), ui_pop_tag())
#define UI_BackgroundColor(v)   DeferLoop(ui_push_background_color(v), ui_pop_background_color())
#define UI_TextColor(v)         DeferLoop(ui_push_text_color(v), ui_pop_text_color())
#define UI_BorderColor(v)       DeferLoop(ui_push_border_color(v), ui_pop_border_color())
#define UI_Squish(v)            DeferLoop(ui_push_squish(v), ui_pop_squish())
#define UI_HoverCursor(v)       DeferLoop(ui_push_hover_cursor(v), ui_pop_hover_cursor())
#define UI_Font(v)              DeferLoop(ui_push_font(v), ui_pop_font())
#define UI_FontSize(v)          DeferLoop(ui_push_font_size(v), ui_pop_font_size())
#define UI_TextRasterFlags(v)   DeferLoop(ui_push_text_raster_flags(v), ui_pop_text_raster_flags())
#define UI_TabSize(v)           DeferLoop(ui_push_tab_size(v), ui_pop_tab_size())
#define UI_CornerRadius00(v)    DeferLoop(ui_push_corner_radius_00(v), ui_pop_corner_radius_00())
#define UI_CornerRadius01(v)    DeferLoop(ui_push_corner_radius_01(v), ui_pop_corner_radius_01())
#define UI_CornerRadius10(v)    DeferLoop(ui_push_corner_radius_10(v), ui_pop_corner_radius_10())
#define UI_CornerRadius11(v)    DeferLoop(ui_push_corner_radius_11(v), ui_pop_corner_radius_11())
#define UI_VisualMarginX(v)     DeferLoop(ui_push_visual_margin_x(v), ui_pop_visual_margin_x())
#define UI_VisualMarginY(v)     DeferLoop(ui_push_visual_margin_y(v), ui_pop_visual_margin_y())
#define UI_BlurSize(v)          DeferLoop(ui_push_blur_size(v), ui_pop_blur_size())
#define UI_TextPadding(v)       DeferLoop(ui_push_text_padding(v), ui_pop_text_padding())
#define UI_BorderThickness(v)   DeferLoop(ui_push_border_thickness(v), ui_pop_border_thickness())
#define UI_TextAlignment(v)     DeferLoop(ui_push_text_alignment(v), ui_pop_text_alignment())

#define UI_FixedPos(v)       DeferLoop((ui_push_fixed_x((v).x), ui_push_fixed_y((v).y)), (ui_pop_fixed_x(), ui_pop_fixed_y()))
#define UI_FixedSize(v)      DeferLoop((ui_push_fixed_width((v).x), ui_push_fixed_height((v).y)), (ui_pop_fixed_width(), ui_pop_fixed_height()))
#define UI_WidthFill         UI_PrefWidth(ui_pct(1.0f, 0.0f))
#define UI_HeightFill        UI_PrefHeight(ui_pct(1.0f, 0.0f))
#define UI_Rect(r)           DeferLoop(ui_push_rect(r), ui_pop_rect())
#define UI_PrefSize(axis, v) DeferLoop(ui_push_pref_size((axis), (v)), ui_pop_pref_size(axis))
#define UI_CornerRadius(v)   DeferLoop(ui_push_corner_radius(v), ui_pop_corner_radius())
#define UI_Focus(kind)       DeferLoop((ui_push_focus_hot(kind), ui_push_focus_active(kind)), (ui_pop_focus_hot(), ui_pop_focus_active()))
#define UI_FlagsAdd(v)       DeferLoop(ui_push_flags(ui_top_flags() | (v)), ui_pop_flags())
#define UI_TagF(...)         DeferLoop(ui_push_tagf(__VA_ARGS__), ui_pop_tag())
#define UI_VisualMargin(v)   DeferLoop((ui_push_visual_margin_x(v), ui_push_visual_margin_y(v)), (ui_pop_visual_margin_x(), ui_pop_visual_margin_y()))

#define UI_TooltipBase DeferLoop(ui_tooltip_begin_base(), ui_tooltip_end_base())
#define UI_Tooltip     DeferLoop(ui_tooltip_begin(), ui_tooltip_end())
#define UI_CtxMenu(key) DeferLoopChecked(ui_begin_ctx_menu(key), ui_end_ctx_menu())
#define UI_Debug       UI_FlagsAdd(UI_BoxFlag_Debug)
