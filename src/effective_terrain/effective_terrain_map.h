///////////////////////////////////////////////////////////////////////////////
// effective_terrain/effective_terrain_map.h
// =========================================
//
// Defines the current terrain surface representation derived from
// base surface discovery and terrain edits.
//
// Each entry identifies a surviving voxel requiring terrain surface
// representation, including density crossings and excavation exposure.
//
// This module does not own density samples, terrain edits,
// experiment geometry, or GPU resources.
//
///////////////////////////////////////////////////////////////////////////////

#pragma once

#include "spatial/spatial_coordinates.h"

#include <cstdint>
#include <vector>

struct Chunk;
struct SurfaceMap;
struct TerrainEdits;

/***********************************************************
* Effective Terrain Types
************************************************************/

struct EffectiveTerrainVoxel
{
	VoxelCoord coord = {};

	bool hasDensityCrossing = false;
	uint8_t excavationFaceMask = 0;
};

struct EffectiveTerrainChunk
{
	ChunkCoord coord = {};

	std::vector<EffectiveTerrainVoxel> voxels = {};
};

struct EffectiveTerrainMap
{
	std::vector<EffectiveTerrainChunk> chunks = {};
};

/***********************************************************
* Effective Terrain Lifecycle
************************************************************/

void clearEffectiveTerrainMap(
	EffectiveTerrainMap& terrainMap);

/***********************************************************
* Effective Terrain Rebuild
************************************************************/

void rebuildEffectiveTerrainMap(
	EffectiveTerrainMap& terrainMap,
	const std::vector<Chunk>& chunks,
	const SurfaceMap& surfaceMap,
	const TerrainEdits& edits);
