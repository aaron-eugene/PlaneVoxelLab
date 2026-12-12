///////////////////////////////////////////////////////////////////////////////
// lab.cpp
// =======
//
// Implements top-level lab lifecycle, update, rendering, and debug UI.
//
///////////////////////////////////////////////////////////////////////////////

#include "lab/lab.h"

#include "effective_terrain/effective_terrain_map.h"
#include "geometry/voxel_topology.h"
#include "input/input.h"
#include "lab/active_experiment.h"
#include "lab_debug/chunk_wireframes.h"
#include "lab_debug/voxel_highlight.h"
#include "lab_debug/voxel_selection.h"
#include "lab_world/lab_world.h"
#include "renderer/renderer.h"
#include "surface_map/surface_map.h"
#include "surface_ref/surface_ref.h"
#include "terrain_edit/terrain_edit.h"

#include <imgui/imgui.h>

#include <cstdint>
#include <cstdio>

/***********************************************************
* Effective Terrain Rebuilding
************************************************************/

static void rebuildLabEffectiveTerrain(
	Lab& lab)
{
	rebuildEffectiveTerrainMap(
		lab.effectiveTerrainMap,
		lab.world.chunks,
		lab.world.surfaceMap,
		lab.terrainEdits);
}

/***********************************************************
* Lab Terrain Editing
************************************************************/

bool excavateLabTargetedVoxel(
	Lab& lab)
{
	const VoxelRaycastHit& target =
		lab.voxelSelection.target;

	if (!target.hit)
	{
		return false;
	}

	TerrainEditChunk& editChunk =
		getOrCreateTerrainEditChunk(
			lab.terrainEdits,
			target.chunk);

	if (!excavateVoxel(
		editChunk,
		target.voxel))
	{
		return false;
	}

	rebuildLabEffectiveTerrain(lab);

	lab.requests.rebuildActiveExperiment = true;

	return true;
}

/***********************************************************
* Lab Lifecycle
************************************************************/

bool initializeLab(
	Lab& lab)
{
	lab = {};
	lab.showSurfaceReference = false;
	lab.showActiveExperiment = true;
	lab.showChunkWireframes = false;

	initializeLabWorld(lab.world);

	rebuildLabEffectiveTerrain(lab);

	if (!initializeSurfaceRef(
		lab.surfaceRef,
		lab.world.chunks,
		lab.world.surfaceMap))
	{
		shutdownLab(lab);
		return false;
	}

	if (!initializeChunkWireframes(
		lab.chunkWireframes,
		lab.world.chunks))
	{
		shutdownLab(lab);
		return false;
	}

	if (!initializeVoxelHighlight(
		lab.voxelHighlight))
	{
		shutdownLab(lab);
		return false;
	}
	
	if (!initializeActiveExperiment(
		lab.activeExperiment,
		lab.world,
		lab.terrainEdits,
		lab.effectiveTerrainMap))
	{
		shutdownLab(lab);
		return false;
	}

	if (!createTerrainRenderResources(
		lab.terrainRenderResources))
	{
		shutdownLab(lab);
		return false;
	}

	return true;
}

void shutdownLab(
	Lab& lab)
{
	destroyTerrainRenderResources(lab.terrainRenderResources);
	shutdownActiveExperiment(lab.activeExperiment);
	shutdownVoxelHighlight(lab.voxelHighlight);
	shutdownChunkWireframes(lab.chunkWireframes);
	shutdownSurfaceRef(lab.surfaceRef);
	shutdownLabWorld(lab.world);

	lab = {};
}

/***********************************************************
* Lab Rebuilding
************************************************************/

static bool rebuildLabDensityData(
	Lab& lab)
{
	clearTerrainEdits(
		lab.terrainEdits);

	rebuildLabWorldDensityData(
		lab.world);

	rebuildLabEffectiveTerrain(lab);

	if (!rebuildSurfaceRef(
		lab.surfaceRef,
		lab.world.chunks,
		lab.world.surfaceMap))
	{
		std::printf(
			"Failed to rebuild surface reference after density change.\n");

		return false;
	}

	if (!rebuildActiveExperiment(
		lab.activeExperiment,
		lab.world,
		lab.terrainEdits,
		lab.effectiveTerrainMap))
	{
		std::printf(
			"Failed to rebuild active experiment after density change.\n");

		return false;
	}

	return true;
}

static bool processLabRequests(
	Lab& lab)
{
	const LabRequests requests = lab.requests;
	lab.requests = {};

	if (requests.rebuildDensityData)
	{
		return rebuildLabDensityData(lab);
	}

	if (requests.rebuildActiveExperiment)
	{
		if (!rebuildActiveExperiment(
			lab.activeExperiment,
			lab.world,
			lab.terrainEdits,
			lab.effectiveTerrainMap))
		{
			std::printf(
				"Failed to rebuild active experiment "
				"after settings change.\n");

			return false;
		}
	}

	return true;
}

/***********************************************************
* Lab Update
************************************************************/

bool updateLab(
	Lab& lab,
	const InputState& input,
	float deltaSeconds)
{
	(void)deltaSeconds;

	if (!processLabRequests(lab))
	{
		return false;
	}

	updateActiveExperiment(
		lab.activeExperiment);

	if (wasActionPressed(
		input,
		InputAction::ToggleSurfaceReference))
	{
		lab.showSurfaceReference =
			!lab.showSurfaceReference;
	}

	if (wasActionPressed(
		input,
		InputAction::ToggleActiveExperiment))
	{
		lab.showActiveExperiment =
			!lab.showActiveExperiment;
	}

	if (wasActionPressed(
		input,
		InputAction::ToggleChunkWireframes))
	{
		lab.showChunkWireframes =
			!lab.showChunkWireframes;
	}

	return true;
}

/***********************************************************
* Lab Rendering
************************************************************/

void renderLab(
	const Lab& lab,
	const Renderer& renderer,
	const ChunkCoord& renderOriginChunk,
	const glm::mat4& viewProjection,
	float timeSeconds)
{
	if (lab.showSurfaceReference)
	{
		renderSurfaceRef(
			lab.surfaceRef,
			renderer,
			renderOriginChunk,
			viewProjection);
	}

	if (lab.showActiveExperiment)
	{
		renderActiveExperiment(
			lab.activeExperiment,
			renderer,
			lab.standardRenderSettings,
			lab.terrainRenderResources,
			renderOriginChunk,
			viewProjection);
	}

	if (lab.showChunkWireframes)
	{
		renderChunkWireframes(
			lab.chunkWireframes,
			renderer,
			renderOriginChunk,
			viewProjection);
	}

	if (lab.voxelSelection.showHighlight)
	{
		renderVoxelHighlight(
			lab.voxelHighlight,
			renderer,
			lab.voxelSelection.target,
			renderOriginChunk,
			viewProjection,
			timeSeconds);
	}
}

/***********************************************************
* Debug UI Helpers
************************************************************/

static const char* getDensityFieldTypeName(
	LabWorldDensityFieldType fieldType)
{
	switch (fieldType)
	{
	case LabWorldDensityFieldType::Sphere:
		return "Sphere";

	case LabWorldDensityFieldType::Heightmap:
		return "Heightmap";

	default:
		return "Unknown";
	}
}

static bool renderDensityFieldSelection(
	LabWorldDensityFieldType& selectedFieldType)
{
	const LabWorldDensityFieldType originalFieldType =
		selectedFieldType;

	const char* selectedFieldName =
		getDensityFieldTypeName(
			selectedFieldType);

	if (ImGui::BeginCombo(
		"Density Field",
		selectedFieldName))
	{
		if (ImGui::Selectable(
			"Sphere",
			selectedFieldType ==
			LabWorldDensityFieldType::Sphere))
		{
			selectedFieldType =
				LabWorldDensityFieldType::Sphere;
		}

		if (ImGui::Selectable(
			"Heightmap",
			selectedFieldType ==
			LabWorldDensityFieldType::Heightmap))
		{
			selectedFieldType =
				LabWorldDensityFieldType::Heightmap;
		}

		ImGui::EndCombo();
	}

	return
		selectedFieldType !=
		originalFieldType;
}

static void renderLabComponentToggles(
	Lab& lab)
{
	ImGui::SeparatorText(
		"Visibility");

	ImGui::Checkbox(
		"Surface Reference",
		&lab.showSurfaceReference);

	ImGui::Checkbox(
		"Active Experiment",
		&lab.showActiveExperiment);

	ImGui::Checkbox(
		"Chunk Wireframes",
		&lab.showChunkWireframes);
}

static void renderVoxelSelectionDebugUi(
	VoxelSelection& selection)
{
	ImGui::SeparatorText(
		"Voxel Target");

	ImGui::Checkbox(
		"Show Voxel Highlight",
		&selection.showHighlight);

	ImGui::SliderFloat(
		"Selection Range",
		&selection.maxDistanceMeters,
		1.0f,
		128.0f,
		"%.0f m");

	const VoxelRaycastHit& target =
		selection.target;

	if (!target.hit)
	{
		ImGui::TextDisabled(
			"No surface voxel targeted");

		return;
	}

	ImGui::Text(
		"Chunk: %d, %d, %d",
		target.chunk.x,
		target.chunk.y,
		target.chunk.z);

	ImGui::Text(
		"Voxel: %u, %u, %u",
		target.voxel.x,
		target.voxel.y,
		target.voxel.z);

	ImGui::Text(
		"Distance: %.2f m",
		target.distanceMeters);
}

/***********************************************************
* Debug Statistics
************************************************************/

static uint64_t getSurfaceVoxelCount(
	const SurfaceMap& surfaceMap)
{
	uint64_t surfaceVoxelCount = 0;

	for (const DiscoveredSurfaceChunk& surfaceChunk :
		surfaceMap.chunks)
	{
		surfaceVoxelCount +=
			surfaceChunk.voxels.size();
	}

	return surfaceVoxelCount;
}

static void getSurfaceRefMeshCounts(
	const SurfaceRef& surfaceRef,
	uint64_t& vertexCount,
	uint64_t& indexCount)
{
	vertexCount = 0;
	indexCount = 0;

	for (const SurfaceRefChunk& surfaceRefChunk : surfaceRef.chunks)
	{
		vertexCount += surfaceRefChunk.cpuMesh.vertices.size();
		indexCount += surfaceRefChunk.cpuMesh.indices.size();
	}
}

static void renderLabWorldStatistics(
	const LabWorld& world)
{
	ImGui::SeparatorText(
		"Lab World");

	ImGui::Text(
		"Total chunks: %zu",
		world.chunks.size());

	ImGui::Text(
		"Surface columns: %zu",
		world.surfaceMap.columns.size());

	ImGui::Text(
		"Surface chunks: %zu",
		world.surfaceMap.chunks.size());

	ImGui::Text(
		"Surface voxels: %llu",
		static_cast<unsigned long long>(
			getSurfaceVoxelCount(
				world.surfaceMap)));
}

static void renderSurfaceReferenceStatistics(
	const SurfaceRef& surfaceRef)
{
	uint64_t vertexCount = 0;
	uint64_t indexCount = 0;

	getSurfaceRefMeshCounts(
		surfaceRef,
		vertexCount,
		indexCount);

	ImGui::SeparatorText(
		"Surface Reference");

	ImGui::Text(
		"Reference chunks: %zu",
		surfaceRef.chunks.size());

	ImGui::Text(
		"Reference vertices: %llu",
		static_cast<unsigned long long>(
			vertexCount));

	ImGui::Text(
		"Reference indices: %llu",
		static_cast<unsigned long long>(
			indexCount));
}

/***********************************************************
* Effective Terrain Statistics
************************************************************/

static void renderEffectiveTerrainStatistics(
	const EffectiveTerrainMap& terrainMap)
{
	uint64_t voxelCount = 0;
	uint64_t densityCrossingCount = 0;
	uint64_t excavationFaceCount = 0;

	for (const EffectiveTerrainChunk& chunk :
		terrainMap.chunks)
	{
		for (const EffectiveTerrainVoxel& voxel :
			chunk.voxels)
		{
			++voxelCount;

			if (voxel.hasDensityCrossing)
			{
				++densityCrossingCount;
			}

			for (uint32_t faceIndex = 0;
				faceIndex < VOXEL_FACE_COUNT;
				++faceIndex)
			{
				if ((voxel.excavationFaceMask &
					(1u << faceIndex)) != 0)
				{
					++excavationFaceCount;
				}
			}
		}
	}

	ImGui::SeparatorText(
		"Effective Terrain");

	ImGui::Text(
		"Effective chunks: %zu",
		terrainMap.chunks.size());

	ImGui::Text(
		"Effective voxels: %llu",
		static_cast<unsigned long long>(
			voxelCount));

	ImGui::Text(
		"Density crossings: %llu",
		static_cast<unsigned long long>(
			densityCrossingCount));

	ImGui::Text(
		"Excavation faces: %llu",
		static_cast<unsigned long long>(
			excavationFaceCount));
}

/***********************************************************
* Debug UI
************************************************************/

void renderLabDebugUiContent(
	Lab& lab)
{
	renderLabComponentToggles(
		lab);

	//--------------------------------------------------
	// Density Field
	//--------------------------------------------------

	ImGui::SeparatorText(
		"Density Field");

	bool densityChanged = false;

	LabWorldDensityFieldType selectedFieldType =
		lab.world.activeDensityFieldType;

	if (renderDensityFieldSelection(
		selectedFieldType))
	{
		setLabWorldDensityFieldType(
			lab.world,
			selectedFieldType);

		densityChanged = true;
	}

	if (lab.world.activeDensityFieldType ==
		LabWorldDensityFieldType::Sphere)
	{
		densityChanged |= ImGui::SliderFloat(
			"Sphere Radius",
			&lab.world.sphereField.radius,
			1.0f,
			60.0f);
	}

	if (densityChanged)
	{
		lab.requests.rebuildDensityData = true;
	}

	//--------------------------------------------------
	// Statistics
	//--------------------------------------------------

	renderLabWorldStatistics(
		lab.world);

	renderSurfaceReferenceStatistics(
		lab.surfaceRef);

	//--------------------------------------------------
	// Effective Terrain Stats
	//--------------------------------------------------

	renderEffectiveTerrainStatistics(
		lab.effectiveTerrainMap);

	//--------------------------------------------------
	// Voxel Selection
	//--------------------------------------------------

	renderVoxelSelectionDebugUi(
		lab.voxelSelection);
}

void renderLabExperimentDebugUiContent(
	Lab& lab)
{
	bool rebuildRequested = false;

	renderActiveExperimentDebugUiContent(
		lab.activeExperiment,
		lab.world,
		rebuildRequested);

	if (rebuildRequested)
	{
		lab.requests.rebuildActiveExperiment = true;
	}
}
