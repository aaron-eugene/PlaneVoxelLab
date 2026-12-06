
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
static constexpr uint32_t SAND_COLOR_COUNT = 5;
static constexpr uint32_t SNOW_COLOR_COUNT = 5;

static constexpr uint32_t GRASS_WEIGHTS[GRASS_COLOR_COUNT] =
{
	25, 45, 60, 45, 25
};

static constexpr uint32_t ROCK_WEIGHTS[ROCK_COLOR_COUNT] =
{
	25, 45, 60, 45, 25
};

static constexpr uint32_t SAND_WEIGHTS[SAND_COLOR_COUNT] =
{
	25, 45, 60, 45, 25
};

static constexpr uint32_t SNOW_WEIGHTS[SNOW_COLOR_COUNT] =
{
	25, 45, 60, 45, 25
};

/***********************************************************
* Grass Facet Palette
************************************************************/

static constexpr uint32_t GRASS_PALETTE[GRASS_COLOR_COUNT] =
{
	0x95C074, // +6 Red
	0x8EC074, // +3 Red
	0x86C074, // Core
	0x86C07C, // +3 Blue
	0x86C083, // +6 Blue
};

/***********************************************************
* Rock Facet Palette
************************************************************/

static constexpr uint32_t ROCK_PALETTE[ROCK_COLOR_COUNT] =
{
	0x817E8E, // +4 Red
	0x7C7E8E, // -2 Red
	0x777E8E, // Core
	0x777E93, // +2 Blue
	0x777E98, // +4 Blue
};

/***********************************************************
* Sand Facet Palette
************************************************************/

static constexpr uint32_t SAND_PALETTE[SAND_COLOR_COUNT] =
{
	0xDDB575, // Warm
	0xD9B575, // Slight warm
	0xD5B575, // Core
	0xD5B57B, // Slight cool
	0xD5B582, // Cool
};

/***********************************************************
* Snow Facet Palette
************************************************************/

static constexpr uint32_t SNOW_PALETTE[SNOW_COLOR_COUNT] =
{
	0xEBE9E6, // Warm
	0xE8E9E6, // Slight warm
	0xE5E9E6, // Core
	0xE5E9EC, // Slight cool
	0xE5E9F2, // Cool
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

	case TerrainTile::Sand:
	{
		const uint32_t colorIndex =
			selectWeightedColorIndex(
				SAND_WEIGHTS,
				SAND_COLOR_COUNT);

		return unpackRgbColor(
			SAND_PALETTE[colorIndex]);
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

	case TerrainTile::Snow:
	{
		const uint32_t colorIndex =
			selectWeightedColorIndex(
				SNOW_WEIGHTS,
				SNOW_COLOR_COUNT);

		return unpackRgbColor(
			SNOW_PALETTE[colorIndex]);
	}

	default:
		assert(false && "Unsupported terrain material");
		return glm::vec3(1.0f);
	}
}
