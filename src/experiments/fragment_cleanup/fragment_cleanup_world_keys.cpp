///////////////////////////////////////////////////////////////////////////////
// experiments/fragment_cleanup/fragment_cleanup_world_keys.cpp
// ============================================================
//
// Implements canonical world-space surface intersection identities.
//
///////////////////////////////////////////////////////////////////////////////

#include "experiments/fragment_cleanup/fragment_cleanup_world_keys.h"

#include "spatial/spatial_constants.h"

#include <algorithm>
#include <cstdint>
#include <tuple>

/***********************************************************
* World Key Comparison Helpers
************************************************************/

static bool isWorldSampleKeyLess(
	const WorldSampleKey& a,
	const WorldSampleKey& b)
{
	return
		std::tie(a.x, a.y, a.z) <
		std::tie(b.x, b.y, b.z);
}

/***********************************************************
* World Intersection Key Interface
************************************************************/

bool isWorldIntersectionKeyLess(
	const WorldIntersectionKey& a,
	const WorldIntersectionKey& b)
{
	if (isWorldSampleKeyLess(a.sampleA, b.sampleA))
	{
		return true;
	}

	if (isWorldSampleKeyLess(b.sampleA, a.sampleA))
	{
		return false;
	}

	return isWorldSampleKeyLess(a.sampleB, b.sampleB);
}

WorldIntersectionKey makeWorldIntersectionKey(
	const ChunkCoord& chunkCoord,
	const SurfaceIntersectionKey& key)
{
	WorldIntersectionKey result = {};

	result.sampleA =
	{
		static_cast<int64_t>(chunkCoord.x) * CHUNK_SIZE +
			key.sampleA.x,

		static_cast<int64_t>(chunkCoord.y) * CHUNK_SIZE +
			key.sampleA.y,

		static_cast<int64_t>(chunkCoord.z) * CHUNK_SIZE +
			key.sampleA.z
	};

	result.sampleB =
	{
		static_cast<int64_t>(chunkCoord.x) * CHUNK_SIZE +
			key.sampleB.x,

		static_cast<int64_t>(chunkCoord.y) * CHUNK_SIZE +
			key.sampleB.y,

		static_cast<int64_t>(chunkCoord.z) * CHUNK_SIZE +
			key.sampleB.z
	};

	if (isWorldSampleKeyLess(
		result.sampleB,
		result.sampleA))
	{
		std::swap(
			result.sampleA,
			result.sampleB);
	}

	return result;
}