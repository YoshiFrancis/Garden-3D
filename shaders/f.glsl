#version 330

in vec3 vertexColor;
out vec3 outCol;	// Final pixel color

void main() {
	outCol = vertexColor;
}
