#ifndef BASE_MATH_H
#define BASE_MATH_H

#include "base_types.h"
#include "base_core.h"

Rng1U64	rng_1u64(u64 min, u64 max);
u64	dim_1u64(Rng1U64 rng);

Rng1U64	range_from_n_idx_n_count_m_count(u64 n_idx, u64 n_count, u64 m_count);

#endif // !BASE_MATH_H
