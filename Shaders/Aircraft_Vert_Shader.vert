#version 430

layout(location = 0) in vec3 inputObjectSpacePosition;
layout(location = 1) in vec3 inputObjectSpaceNormal;
layout(location = 2) in vec2 inputTextureCoords;

out vec3 worldNormal;
out vec2 textureCoords;

uniform mat4 uWorld;
uniform mat4 uWorldInvTransp;
uniform mat4 uViewProj;

void main() {
	vec4 worldPos = uWorld * vec4(inputObjectSpacePosition, 1.0);
	worldNormal = (uWorldInvTransp * vec4(inputObjectSpaceNormal, 0.0)).xyz;
	textureCoords = inputTextureCoords;
	gl_Position = uViewProj * worldPos;
}
