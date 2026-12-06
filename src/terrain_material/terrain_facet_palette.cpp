
///////////////////////////////////////////////////////////////////////////////
// terrain_material/terrain_facet_palette.cpp
// =========================================
//
// Implements weighted palette-based coloring for terrain surface facets.
//
///////////////////////////////////////////////////////////////////////////////

#include "terrain_material/terrain_facet_palette.h"

#include <glm/vec3.hpp>

#include <cassert>
#include <cstdint>
#include <random>

/***********************************************************
* Terrain Facet Palette Constants
************************************************************/

static constexpr uint32_t GRASS_COLOR_COUNT = 5;
static constexpr uint32_t ROCK_COLOR_COUNT = 5;

static constexpr uint32_t GRASS_WEIGHTS[GRASS_COLOR_COUNT] =
{
	25, 45, 60, 45, 25
};

static constexpr uint32_t ROCK_WEIGHTS[ROCK_COLOR_COUNT] =
{
	25, 45, 60, 45, 25
};

/***********************************************************
* Grass Facet Palette
************************************************************/

static constexpr uint32_t GRASS_PALETTE[GRASS_COLOR_COUNT] =
{
	0x94BB5B, // -8 Hue
	0x8DBD5F, // -4 Hue
	0x86BE63, // Core
	0x7FBF67, // +4 Hue
	0x77C06C, // +8 Hue
};

/***********************************************************
* Rock Facet Palette
************************************************************/

static constexpr uint32_t ROCK_PALETTE[ROCK_COLOR_COUNT] =
{
	0x727F8D, // -16 Hue
	0x757F8E, // -8 Hue
	0x777E8E, // Core
	0x7A7D8E, // +8 Hue
	0x7C7C8D, // +16 Hue
};

/***********************************************************
* Random Selection Helpers
************************************************************/

static std::mt19937& getFacetPaletteGenerator()
{
	static std::mt19937 generator(
		std::random_device{}());

	return generator;
}

static uint32_t selectWeightedColorIndex(
	const uint32_t* weights,
	uint32_t colorCount)
{
	assert(weights != nullptr);
	assert(colorCount > 0);

	uint32_t totalWeight = 0;

	for (uint32_t i = 0;
		i < colorCount;
		++i)
	{
		totalWeight += weights[i];
	}

	assert(totalWeight > 0);

	std::uniform_int_distribution<uint32_t> distribution(
		0,
		totalWeight - 1);

	const uint32_t value =
		distribution(
			getFacetPaletteGenerator());

	uint32_t cumulativeWeight = 0;

	for (uint32_t i = 0;
		i < colorCount;
		++i)
	{
		cumulativeWeight += weights[i];

		if (value < cumulativeWeight)
		{
			return i;
		}
	}

	assert(false &&
		"Invalid palette weight distribution");

	return 0;
}

/***********************************************************
* Color Helpers
************************************************************/

static glm::vec3 unpackRgbColor(
	uint32_t rgb)
{
	return glm::vec3(
		static_cast<float>((rgb >> 16) & 0xFF),
		static_cast<float>((rgb >> 8) & 0xFF),
		static_cast<float>(rgb & 0xFF)) / 255.0f;
}

/***********************************************************
* Terrain Facet Palette Interface
************************************************************/

glm::vec3 selectTerrainFacetColor(
	TerrainTile material,
	const glm::vec3& normal)
{
	(void)normal;

	switch (material)
	{
	case TerrainTile::Grass:
	{
		const uint32_t colorIndex =
			selectWeightedColorIndex(
				GRASS_WEIGHTS,
				GRASS_COLOR_COUNT);

		return unpackRgbColor(
			GRASS_PALETTE[colorIndex]);
	}

	case TerrainTile::Rock:
	{
		const uint32_t colorIndex =
			selectWeightedColorIndex(
				ROCK_WEIGHTS,
				ROCK_COLOR_COUNT);

		return unpackRgbColor(
			ROCK_PALETTE[colorIndex]);
	}

	default:
		return glm::vec3(1.0f);
	}
}
