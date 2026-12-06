
///////////////////////////////////////////////////////////////////////////////
// terrain_material/terrain_facet_palette.h
// =======================================
//
// Declares palette-based artistic coloring for terrain surface facets.
//
///////////////////////////////////////////////////////////////////////////////

#pragma once

#include "terrain_render/terrain_tile_atlas.h"

#include <glm/fwd.hpp>

/***********************************************************
* Terrain Facet Palette Interface
************************************************************/

glm::vec3 selectTerrainFacetColor(
	TerrainTile material,
	const glm::vec3& normal);
