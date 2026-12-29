#version 430

in vec3 vSphereDir;
in vec3 worldNormal;

out vec4 outputColor;

uniform sampler2D uAlbedoMap1;
uniform sampler2D uAlbedoMap2;
uniform vec3 uSunDir;
uniform int Lighting;

const float PI = 3.14159265359;

vec2 dirToEquirectUV(vec3 direction) {
	direction = normalize(direction);
	float lon = atan(direction.z, direction.x);
	float lat = asin(clamp(direction.y, -1.0, 1.0));
	return vec2(lon / (2.0 * PI) + 0.5, 0.5 - lat / PI);
}

void computeSeamlessGrad(vec3 direction, out vec2 uv, out vec2 dPdx, out vec2 dPdy) {
	uv = dirToEquirectUV(direction);

	vec3 upRef = (abs(direction.y) < 0.999) ? vec3(0.0, 1.0, 0.0) : vec3(1.0, 0.0, 0.0);
	vec3 tangent = normalize(cross(upRef, direction));
	vec3 bitangent = cross(direction, tangent);

	const float eps = 0.0005;
	vec2 uvT = dirToEquirectUV(normalize(direction + tangent * eps));
	vec2 uvB = dirToEquirectUV(normalize(direction + bitangent * eps));
	vec2 duvT = uvT - uv;
	vec2 duvB = uvB - uv;

	if (duvT.x > 0.5) duvT.x -= 1.0;
	if (duvT.x < -0.5) duvT.x += 1.0;
	if (duvB.x > 0.5) duvB.x -= 1.0;
	if (duvB.x < -0.5) duvB.x += 1.0;

	vec3 dDirX = dFdx(vSphereDir);
	vec3 dDirY = dFdy(vSphereDir);
	float sx = dot(dDirX, tangent) / eps;
	float sy = dot(dDirY, tangent) / eps;
	float bx = dot(dDirX, bitangent) / eps;
	float by = dot(dDirY, bitangent) / eps;

	dPdx = duvT * sx + duvB * bx;
	dPdy = duvT * sy + duvB * by;
}

void main() {
	vec3 dir = normalize(vSphereDir);
	vec2 uv, dPdx, dPdy;
	computeSeamlessGrad(dir, uv, dPdx, dPdy);

	bool firstSegment = uv.x < 0.5;
	vec2 segmentUV = vec2(firstSegment ? uv.x * 2.0 : (uv.x - 0.5) * 2.0, uv.y);
	segmentUV.x = 1.0 - segmentUV.x;
	dPdx.x *= 2.0;
	dPdy.x *= 2.0;
	vec3 albedo = firstSegment
		? textureGrad(uAlbedoMap1, segmentUV, dPdx, dPdy).rgb
		: textureGrad(uAlbedoMap2, segmentUV, dPdx, dPdy).rgb;

	float lighting = Lighting == 1
		? max(dot(normalize(worldNormal), normalize(uSunDir)), 0.08)
		: 1.0;
	outputColor = vec4(albedo * lighting, 1.0);
}
