#include "base_math.h"
#include "base_types.h"

Rng1U64	rng_1u64(u64 min, u64 max)
{
	Rng1U64 r = {.min = min, .max = max};
	if(r.min > r.max) {
		Swap(u64, r.min, r.max);
	}
	return r;
}

u64	dim_1u64(Rng1U64 rng)
{
	u64	result = rng.max - rng.min;
	return result;
}

Rng1U64	range_from_n_idx_n_count_m_count(u64 n_idx, u64 n_count, u64 m_count)
{
	u64	portion_for_each_idx = m_count / n_count;
	u64	left_over_portion = m_count % n_count;

	// Workers before this idx were given portions before which shifts the
	// idx forward 
	u64	left_over_amount_before_n_idx = Min(n_idx, left_over_portion);
	u64	lane_base_idx = n_idx * portion_for_each_idx + left_over_amount_before_n_idx;
	u64	lane_base_idx_clamped = Min(lane_base_idx, m_count);

	u64	left_over_for_n_idx = (n_idx < left_over_portion) ? 1 : 0;
	u64	lane_base_end_idx = lane_base_idx_clamped + portion_for_each_idx + left_over_for_n_idx;
	u64	lane_base_end_idx_clamped = Max(lane_base_end_idx, m_count);

	Rng1U64	result = rng_1u64(lane_base_idx_clamped, lane_base_end_idx_clamped);
	return result;
}
