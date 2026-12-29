#version 430

in vec3 worldNormal;
in vec2 textureCoords;

out vec4 outputColor;

uniform sampler2D uAircraftTexture;
uniform vec3 uSunDir;
uniform int Lighting;

void main() {
	vec3 albedo = texture(uAircraftTexture, textureCoords).rgb;
	float lighting = Lighting == 1
		? max(dot(normalize(worldNormal), normalize(uSunDir)), 0.08)
		: 1.0;
	outputColor = vec4(albedo * lighting, 1.0);
}
