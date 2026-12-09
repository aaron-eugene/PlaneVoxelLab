
#version 450 core

uniform float uTimeSeconds;

layout(location = 0) out vec4 outColor;

void main()
{
	const float TWO_PI = 6.2831853;
	const float PULSE_FREQUENCY = 1.0;

	float pulse =
		0.5 + 0.5 *
		sin(
			uTimeSeconds *
			TWO_PI *
			PULSE_FREQUENCY);

	float brightness =
		mix(0.25, 1.0, pulse);

	outColor =
		vec4(vec3(brightness), 1.0);
}
