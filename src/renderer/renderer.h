///////////////////////////////////////////////////////////////////////////////
// renderer/renderer.h
// ===================
//
// Declares renderer state and basic colored mesh rendering functions.
//
///////////////////////////////////////////////////////////////////////////////

#pragma once

#include "renderer/gpu_mesh.h"
#include "renderer/shader.h"
#include "renderer/sky_shader.h"
#include "renderer/surface_shader.h"
#include "renderer/texture_2d.h"

#include <glm/ext/matrix_float4x4.hpp>

#include <cstdint>

struct StandardRenderSettings;

/***********************************************************
* Renderer Shader Types
************************************************************/

struct ColorShader
{
	ShaderProgram program = {};

	int modelLocation = -1;
	int viewProjectionLocation = -1;
};

struct VoxelHighlightShader
{
	ShaderProgram program = {};

	int modelLocation = -1;
	int viewProjectionLocation = -1;
	int timeSecondsLocation = -1;
};

struct StandardShader
{
	ShaderProgram program = {};

	int modelLocation = -1;
	int viewProjectionLocation = -1;

	int shadingModeLocation = -1;
	int lightDirectionLocation = -1;
	int ambientStrengthLocation = -1;
	int diffuseStrengthLocation = -1;

	int32_t textureLocation = -1;
};

/***********************************************************
* Renderer
************************************************************/

struct Renderer
{
	ColorShader colorShader = {};
	VoxelHighlightShader voxelHighlightShader = {};

	StandardShader standardShader = {};
	
	SurfaceShader surfaceShader = {};
	
	SkyShader skyShader = {};
	SkyRenderSettings skySettings = {};
};

/***********************************************************
* Renderer Lifecycle
************************************************************/

bool initializeRenderer(Renderer& renderer);

void shutdownRenderer(Renderer& renderer);

/***********************************************************
* Renderer Frame
************************************************************/

void beginRenderFrame(
	int framebufferWidth,
	int framebufferHeight);

/***********************************************************
* Renderer Drawing
************************************************************/

void renderColoredMesh(
	const Renderer& renderer,
	const GpuMesh& mesh,
	const glm::mat4& model,
	const glm::mat4& viewProjection);

void renderStandardMesh(
	const Renderer& renderer,
	const GpuMesh& mesh,
	const StandardRenderSettings& settings,
	const Texture2D& texture,
	const glm::mat4& model,
	const glm::mat4& viewProjection);

void renderSurfaceMesh(
	const Renderer& renderer,
	const GpuMesh& mesh,
	const SurfaceRenderSettings& surfaceSettings,
	const StandardRenderSettings& renderSettings,
	const Texture2D& texture,
	const glm::mat4& model,
	const glm::mat4& viewProjection);

void renderSky(
	const Renderer& renderer,
	const glm::mat4& inverseSkyViewProjection);

void renderVoxelHighlightMesh(
	const Renderer& renderer,
	const GpuMesh& mesh,
	const glm::mat4& model,
	const glm::mat4& viewProjection,
	float timeSeconds);