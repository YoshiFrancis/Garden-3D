#version 330

layout(location = 0) in vec3 pos;		// World-space position
layout(location = 1) in vec3 normal;
layout(location = 2) in vec3 color;
layout(location = 3) in vec3 instancePosition;

uniform mat4 xform;			// World-to-clip transform matrix
uniform bool instanced;
out vec3 vertexColor;

void main() {
	// Output clip-space position
	vec3 worldPosition = pos + (instanced ? instancePosition : vec3(0.0));
	gl_Position = xform * vec4(worldPosition, 1.0);
	float shade = instanced
		? 0.55 + 0.45 * max(dot(normal, normalize(vec3(0.4, 1.0, 0.7))), 0.0)
		: 1.0;
	vertexColor = color * shade;
}
