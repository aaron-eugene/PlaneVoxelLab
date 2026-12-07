///////////////////////////////////////////////////////////////////////////////
// assets/shaders/surface.frag
// ===========================
//
// Renders textured surfaces with configurable geometric/continuous
// normal blending and directional lighting.
//
// Supports unlit visualization of surface normals and vertex colors.
//
///////////////////////////////////////////////////////////////////////////////

#version 450 core

/***********************************************************
* Fragment Inputs
************************************************************/

flat in vec3 flatNormal;
in vec3 smoothNormal;
in vec3 vertexColor;
in vec2 tileUv;
in vec3 voxelGridPosition;

/***********************************************************
* Uniforms
************************************************************/

uniform sampler2D uTexture;

uniform vec3 uLightDirection;
uniform vec3 uAmbientColor;
uniform vec3 uLightColor;
uniform float uAmbientStrength;
uniform float uDiffuseStrength;

uniform float uNormalBlend;

uniform bool uVisualizeNormals;
uniform bool uVisualizeDebugColors;

uniform float uVoxelSizeMeters;
uniform float uVoxelBevelWidth;
uniform float uVoxelBevelStrength;

uniform vec3 uViewForward;

/***********************************************************
* Fragment Output
************************************************************/

layout(location = 0) out vec4 outColor;

/***********************************************************
* Voxel Plane Contour Mask
************************************************************/

float calculateViewFavorability(float component)
{
    float alignment =
        abs(component);

    // 0.0 at diagonal-ish views,
    // 1.0 when strongly aligned to the useful axis.
	// 0.70 = still basically diagonal, don't boost much yet
	// 0.95 = nearly axis-aligned, restore fully
    return smoothstep(
        0.70,
        0.95,
        alignment);
}

float calculateVoxelAxisMask(
	float axisPosition,
	float normalComponent)
{
	float voxelAxis =
		fract(
			axisPosition /
			uVoxelSizeMeters);

	float boundaryDistance =
		min(
			voxelAxis,
			1.0 - voxelAxis);

	float slope =
		sqrt(
			max(
				0.0,
				1.0 -
				normalComponent * normalComponent));

	if (slope < 0.01)
	{
		return 0.0;
	}

	float surfaceDistance =
		boundaryDistance / slope;

	return 1.0 -
		smoothstep(
			0.0,
			uVoxelBevelWidth,
			surfaceDistance);
}

float calculateVoxelBevelMask(
    vec3 position,
    vec3 triangleNormal)
{
    vec3 normal =
        abs(normalize(triangleNormal));

    float yMask =
        calculateVoxelAxisMask(
            position.y,
            normal.y);

    float xMask =
        calculateVoxelAxisMask(
            position.x,
            normal.x);

    float zMask =
        calculateVoxelAxisMask(
            position.z,
            normal.z);

    //--------------------------------------------------
    // Normal-based weights
    //--------------------------------------------------

    float xNormalWeight =
        pow(
            1.0 - normal.x,
            2.0);

    float zNormalWeight =
        pow(
            1.0 - normal.z,
            2.0);

    //--------------------------------------------------
    // View-based recovery
    //--------------------------------------------------

    vec3 viewForward =
        normalize(uViewForward);

    float xViewFavor =
        calculateViewFavorability(
            viewForward.z);

    float zViewFavor =
        calculateViewFavorability(
            viewForward.x);

    //--------------------------------------------------
    // Hybrid weights
    //--------------------------------------------------

    float xWeight =
        mix(
            xNormalWeight,
            1.0,
            xViewFavor);

    float zWeight =
        mix(
            zNormalWeight,
            1.0,
            zViewFavor);

    float xContribution =
        xMask *
        xWeight;

    float zContribution =
        zMask *
        zWeight;

    return max(
        yMask,
        max(
            xContribution,
            zContribution));
}

/***********************************************************
* Fragment Shader
************************************************************/

void main()
{
	vec3 normal = normalize(
        mix(
            normalize(flatNormal),
            normalize(smoothNormal),
            clamp(uNormalBlend, 0.0, 1.0)));

    if (uVisualizeNormals)
    {
        outColor = vec4(
            normal * 0.5 + 0.5,
            1.0);

        return;
    }

    if (uVisualizeDebugColors)
    {
        outColor = vec4(vertexColor, 1.0);
        return;
    }

    vec3 lightDirection =
        normalize(-uLightDirection);

    float diffuse =
        max(
            dot(normal, lightDirection),
            0.0);

    vec3 ambientLighting =
        uAmbientColor *
        uAmbientStrength;

    vec3 directLighting =
        uLightColor *
        uDiffuseStrength *
        diffuse;

    vec3 lighting =
        clamp(
            ambientLighting + directLighting,
            vec3(0.0),
            vec3(1.0));

    vec3 texelColor =
        texture(uTexture, tileUv).rgb;

    vec3 finalColor =
        texelColor *
        vertexColor *
        lighting;

    vec3 contourColor =
    finalColor * 0.7;

    if (uVoxelBevelStrength > 0.0)
    {
        float bevelMask =
	        calculateVoxelBevelMask(
		        voxelGridPosition,
		        flatNormal);

    finalColor = mix(
        finalColor,
        contourColor,
        bevelMask * uVoxelBevelStrength);
    }

    outColor = vec4(finalColor, 1.0);
}
