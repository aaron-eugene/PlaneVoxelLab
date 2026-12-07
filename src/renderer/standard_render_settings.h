///////////////////////////////////////////////////////////////////////////////
// renderer/standard_render_settings.h
// ==================================
//
// Declares shared settings used by the renderer's standard shading path.
//
///////////////////////////////////////////////////////////////////////////////

#pragma once

#include <glm/vec3.hpp>

/***********************************************************
* Standard Shading Modes
************************************************************/

enum class StandardShadingMode
{
	TexturedUnlit = 0,
	TexturedLit = 1,
	VertexColor = 2,
	NormalVisualization = 3,
};

/***********************************************************
* Standard Render Settings
************************************************************/

struct StandardRenderSettings
{
	glm::vec3 viewForward =
		glm::vec3(0.0f, 0.0f, -1.0f);
	
	StandardShadingMode shadingMode =
		StandardShadingMode::TexturedLit;

	// World-space direction in which the directional light rays travel.
	// glm::normalize(glm::vec3(-0.5f, -1.0f, -0.35f))
	glm::vec3 lightDirection =
		glm::vec3(
			-0.431934f,
			-0.863868f,
			-0.302354f);

	// RGB colors of ambient and directional illumination.
	glm::vec3 ambientColor =
		glm::vec3(1.0f);

	glm::vec3 lightColor =
		glm::vec3(
			1.0f,
			0.953f,
			0.875f);

	float ambientStrength = 0.3f;
	float diffuseStrength = 0.7f;
};
