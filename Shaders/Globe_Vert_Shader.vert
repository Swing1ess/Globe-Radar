#version 430

layout(location = 0) in vec3 inputObjectSpacePosition;

out vec3 vSphereDir;
out vec3 worldNormal;

uniform mat4 uWorld;
uniform mat4 uWorldInvTransp;
uniform mat4 uViewProj;
uniform sampler2D uHeightMap1;
uniform sampler2D uHeightMap2;
uniform float uBaseRadius;
uniform float uHeightScale;

const float PI = 3.14159265359;

vec2 dirToEquirectUV(vec3 direction) {
	direction = normalize(direction);
	float lon = atan(direction.z, direction.x);
	float lat = asin(clamp(direction.y, -1.0, 1.0));
	return vec2(lon / (2.0 * PI) + 0.5, 0.5 - lat / PI);
}

void main() {
	vec3 dir = normalize(inputObjectSpacePosition);
	vec2 uv = dirToEquirectUV(dir);
	bool firstSegment = uv.x < 0.5;
	vec2 segmentUV = vec2(firstSegment ? uv.x * 2.0 : (uv.x - 0.5) * 2.0, uv.y);
	segmentUV.x = 1.0 - segmentUV.x;
	float height = firstSegment
		? textureLod(uHeightMap1, segmentUV, 0.0).r
		: textureLod(uHeightMap2, segmentUV, 0.0).r;
	float radius = uBaseRadius + sqrt(height) * uHeightScale;

	vec4 worldPos = uWorld * vec4(dir * radius, 1.0);
	vSphereDir = dir;
	worldNormal = (uWorldInvTransp * vec4(dir, 0.0)).xyz;
	gl_Position = uViewProj * worldPos;
}
