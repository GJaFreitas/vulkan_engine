#ifndef RENDER_CORE_H
#define RENDER_CORE_H

#include "base_types.h"

typedef struct R_Batch2DNode R_Batch2DNode;
struct R_Batch2DNode
{
	R_Batch2DNode *next;
	u8            *v;
	u64            byte_count;
	u64            byte_cap;
};

typedef struct R_Batch2DList
{
	R_Batch2DNode *first;
	R_Batch2DNode *last;
	u64            batch_count;
	u64            byte_count;
	u64            bytes_per_inst;
} R_Batch2DList;

typedef struct R_BatchGroup2DParams
{
	Rng2F32 clip;
	u32     tex_id;
	u32     sampler_id;
} R_BatchGroup2DParams;

typedef struct R_BatchGroup2DNode R_BatchGroup2DNode;
struct R_BatchGroup2DNode
{
	R_BatchGroup2DNode  *next;
	R_Batch2DList        batches;
	R_BatchGroup2DParams params;
};

typedef struct R_BatchGroup2DList
{
	R_BatchGroup2DNode *first;
	R_BatchGroup2DNode *last;
	u64                 count;
} R_BatchGroup2DList;

typedef struct R_PassParams_UI
{
	R_BatchGroup2DList rects;
} R_PassParams_UI;

typedef enum R_PassKind
{
	R_PassKind_Null,
	R_PassKind_UI,
	// TODO(render): R_PassKind_World3D, R_PassKind_Shadow, etc.
	R_PassKind_COUNT,
} R_PassKind;

typedef struct R_Pass
{
	R_PassKind kind;
	union
	{
		void            *params;
		R_PassParams_UI *params_ui;
	};
} R_Pass;

typedef struct R_PassNode R_PassNode;
struct R_PassNode
{
	R_PassNode *next;
	R_Pass      v;
};

typedef struct R_PassList
{
	R_PassNode *first;
	R_PassNode *last;
	u64         count;
} R_PassList;

#endif // !RENDER_CORE_H
