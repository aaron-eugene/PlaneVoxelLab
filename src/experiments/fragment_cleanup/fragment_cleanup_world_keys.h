///////////////////////////////////////////////////////////////////////////////
// experiments/fragment_cleanup/fragment_cleanup_world_keys.h
// ==========================================================
//
// Declares canonical world-space identities for fragment cleanup
// surface intersections.
//
///////////////////////////////////////////////////////////////////////////////

#pragma once

#include "experiments/fragment_cleanup/fragment_cleanup_builder.h"

#include <cstdint>

/***********************************************************
* World Surface Key Types
************************************************************/

struct WorldSampleKey
{
	int64_t x = 0;
	int64_t y = 0;
	int64_t z = 0;
};

struct WorldIntersectionKey
{
	WorldSampleKey sampleA = {};
	WorldSampleKey sampleB = {};
};

/***********************************************************
* World Surface Key Interface
************************************************************/

bool isWorldIntersectionKeyLess(
	const WorldIntersectionKey& a,
	const WorldIntersectionKey& b);

WorldIntersectionKey makeWorldIntersectionKey(
	const ChunkCoord& chunkCoord,
	const SurfaceIntersectionKey& key);