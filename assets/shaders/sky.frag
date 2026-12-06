
///////////////////////////////////////////////////////////////////////////////
// assets/shaders/sky.frag
// =======================
//
// Renders a camera-oriented procedural sky gradient.
//
///////////////////////////////////////////////////////////////////////////////

#version 450 core

/***********************************************************
* Fragment Inputs
************************************************************/

in vec2 screenUv;

/***********************************************************
* Uniforms
************************************************************/

uniform mat4 uInverseSkyViewProjection;

uniform vec3 uHorizonColor;
uniform vec3 uMiddleColor;
uniform vec3 uZenithColor;

/***********************************************************
* Sky Constants
************************************************************/

const float MIDDLE_ELEVATION = 0.30;
const float ZENITH_ELEVATION = 0.85;

/***********************************************************
* Fragment Output
************************************************************/

layout(location = 0) out vec4 outColor;

/***********************************************************
* Sky Color Helpers
************************************************************/

vec3 getSkyColor(
	float elevation)
{
	float lowerBlend =
		smoothstep(
			0.0,
			MIDDLE_ELEVATION,
			elevation);

	float upperBlend =
		smoothstep(
			MIDDLE_ELEVATION,
			ZENITH_ELEVATION,
			elevation);

	vec3 color =
		mix(
			uHorizonColor,
			uMiddleColor,
			lowerBlend);

	return mix(
		color,
		uZenithColor,
		upperBlend);
}

/***********************************************************
* Fragment Shader
************************************************************/

void main()
{
	vec2 ndc =
		screenUv * 2.0 - 1.0;

	vec4 worldPosition =
		uInverseSkyViewProjection *
		vec4(ndc, 1.0, 1.0);

	vec3 viewDirection =
		normalize(
			worldPosition.xyz /
			worldPosition.w);

	vec3 skyColor =
		getSkyColor(
			viewDirection.y);

	outColor = vec4(
		skyColor,
		1.0);
}
