///////////////////////////////////////////////////////////////////////////////
// terrain_material/terrain_material_placement.h
// =============================================
//
// Declares discrete terrain material classification based on world
// elevation, surface orientation, and procedural variation.
//
///////////////////////////////////////////////////////////////////////////////

#pragma once

#include "spatial/spatial_coordinates.h"
#include "terrain_render/terrain_tile_atlas.h"

#include <glm/fwd.hpp>

/***********************************************************
* Terrain Material Placement Interface
************************************************************/

TerrainTile classifyTerrainMaterial(
	const WorldPosition& worldPosition,
	const glm::vec3& normal);;
