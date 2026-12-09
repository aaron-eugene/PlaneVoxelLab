///////////////////////////////////////////////////////////////////////////////
// surface_map/surface_map.h
// =========================
//
// Defines surface-crossing lookup data built from sampled chunk density data.
//
// A surface map identifies which loaded chunks contain surface-crossing voxels,
// and which voxels inside those chunks contain a density sign crossing.
//
// Surface chunks are stored contiguously by X/Z chunk column. Surface column
// records describe the corresponding ranges in SurfaceMap::chunks.
//
// This module does not own chunks, density fields, render resources, or active
// experiment state.
// 
// The lookup depends on two invariants:
//	1. SurfaceMap::chunks is sorted by X → Z → Y, with unique chunk coordinates.
//	2. Each chunk's voxels vector is sorted by Z → X → Y, with unique voxel coordinates.
//
///////////////////////////////////////////////////////////////////////////////

#pragma once

#include "spatial/spatial_coordinates.h"
#include "surface_discovery/surface_discovery.h"

#include <cstdint>
#include <vector>

/***********************************************************
* Surface Map Types
************************************************************/

struct SurfaceChunkColumn
{
	int32_t chunkX = 0;
	int32_t chunkZ = 0;

	uint32_t firstSurfaceChunkIndex = 0;
	uint32_t surfaceChunkCount = 0;
};

struct SurfaceMap
{
	std::vector<DiscoveredSurfaceChunk> chunks = {};
	std::vector<SurfaceChunkColumn> columns = {};
};

/***********************************************************
* Surface Map Lookup
************************************************************/

const DiscoveredSurfaceChunk* findSurfaceChunk(
	const SurfaceMap& surfaceMap,
	const ChunkCoord& coord);

bool containsSurfaceVoxel(
	const SurfaceMap& surfaceMap,
	const ChunkCoord& chunkCoord,
	const VoxelCoord& voxelCoord);

/***********************************************************
* Surface Map Lifecycle
************************************************************/

void clearSurfaceMap(
	SurfaceMap& surfaceMap);

/***********************************************************
* Surface Map Rebuild
************************************************************/

void rebuildSurfaceMap(
	SurfaceMap& surfaceMap,
	std::vector<DiscoveredSurfaceChunk>&& discoveredChunks);
