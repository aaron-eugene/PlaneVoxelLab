///////////////////////////////////////////////////////////////////////////////
// lab.h
// =====
//
// Top-level lab module.
//
// The lab owns the terrain experiment workbench state. It coordinates the shared
// lab world, the marching tetrahedra surface reference, and the compile-time
// selected active experiment.
//
///////////////////////////////////////////////////////////////////////////////

#pragma once

#include "effective_terrain/effective_terrain_map.h"
#include "lab/active_experiment.h"
#include "lab_debug/chunk_wireframes.h"
#include "lab_debug/voxel_highlight.h"
#include "lab_debug/voxel_selection.h"
#include "lab_world/lab_world.h"
#include "renderer/standard_render_settings.h"
#include "surface_ref/surface_ref.h"
#include "terrain_edit/terrain_edit.h"
#include "terrain_render/terrain_render_resources.h"

#include <glm/mat4x4.hpp>

struct InputState;
struct Renderer;

/***********************************************************
* Lab Requests
************************************************************/

struct LabRequests
{
	bool rebuildDensityData = false;
	bool rebuildActiveExperiment = false;
};

/***********************************************************
* Lab State
************************************************************/

struct Lab
{
	LabWorld world = {};

	TerrainEdits terrainEdits = {};
	EffectiveTerrainMap effectiveTerrainMap = {};

	SurfaceRef surfaceRef = {};

	ChunkWireframes chunkWireframes = {};
	VoxelSelection voxelSelection = {};
	VoxelHighlight voxelHighlight = {};

	ActiveExperiment activeExperiment = {};

	StandardRenderSettings standardRenderSettings = {};
	TerrainRenderResources terrainRenderResources = {};

	LabRequests requests = {};

	bool showSurfaceReference = true;
	bool showActiveExperiment = true;
	bool showChunkWireframes = false;
};

/***********************************************************
* Lab Terrain Editing
************************************************************/

bool excavateLabTargetedVoxel(
	Lab& lab);

/***********************************************************
* Lab Lifecycle
************************************************************/

bool initializeLab(Lab& lab);

void shutdownLab(Lab& lab);

/***********************************************************
* Lab Update
************************************************************/

bool updateLab(
	Lab& lab,
	const InputState& input,
	float deltaTime);

/***********************************************************
* Lab Rendering
************************************************************/

void renderLab(
	const Lab& lab,
	const Renderer& renderer,
	const ChunkCoord& renderOriginChunk,
	const glm::mat4& viewProjection,
	float timeSeconds);

/***********************************************************
* Debug UI
************************************************************/

void renderLabDebugUiContent(Lab& lab);

void renderLabExperimentDebugUiContent(Lab& lab);
