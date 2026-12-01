
///////////////////////////////////////////////////////////////////////////////
// terrain_material/terrain_material_placement.h
// =============================================
//
// Declares terrain material classification based on world
// elevation and surface orientation.
// 
// Idea for later:
// ---------------
// World position + surface characteristics
// ↓
// Baseline elevation distribution
// ↓
// Environmental modifications (moisture, temperature, exposure, etc)
// ↓
// Normalized material influences
// ↓
// Biome - specific material palette
// ↓
// Texture blending
//
///////////////////////////////////////////////////////////////////////////////

#pragma once

#include "spatial/spatial_coordinates.h"
#include "terrain_render/terrain_tile_atlas.h"

#include <glm/fwd.hpp>

/***********************************************************
* Terrain Material Placement Types
************************************************************/

struct TerrainMaterialWeights
{
	float grass = 0.0f;
	float sand = 0.0f;
	float rock = 0.0f;
	float snow = 0.0f;
};

/***********************************************************
* Terrain Material Placement Interface
************************************************************/

TerrainTile classifyTerrainMaterial(
	const ChunkCoord& chunkCoord,
	const glm::vec3& position,
	const glm::vec3& normal);

TerrainMaterialWeights calculateTerrainMaterialWeights(
	const ChunkCoord& chunkCoord,
	const glm::vec3& position,
	const glm::vec3& normal,
	float transitionWidthMeters);
