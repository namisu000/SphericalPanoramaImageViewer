#version 330 core

in vec2 TexCoords;
out vec4 fColor;

uniform sampler2D uSphere; // ≈ÿΩ∫√≥

void main() {
	vec2 dir = TexCoords;
	fColor = texture(uSphere, dir);
}