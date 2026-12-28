#version 430

layout( location = 0 ) in vec3 inputObjectSpacePosition;
layout( location = 1 ) in vec3 inputObjectSpaceNormal;
layout( location = 2 ) in vec2 inputTextureCoords;

const int DEFAULT_RENDER_STATE = 0;
const int GLOBE_RENDER_STATE = 1;
const int PLANE_RENDER_STATE = 2;
uniform int RENDER_STATE = DEFAULT_RENDER_STATE;


out vec3 worldPosition;
out vec3 worldNormal;
out vec2 textureCoords;
out vec3 vSphereDir;

uniform mat4 uWorld;
uniform mat4 uWorldInvTransp;
uniform mat4 uViewProj;

uniform sampler2D uHeightMap1;
uniform sampler2D uHeightMap2;
uniform float uBaseRadius;
uniform float uHeightScale;
uniform float PlaneAlt;
uniform float PlaneTrack;
uniform float PlaneAltScale;

const float PI = 3.14159265359;

vec2 dirToEquirectUV(vec3 d) {
    d = normalize(d);
    float lon = atan(d.z, d.x);          // [-PI, PI]
    float lat = asin(clamp(d.y, -1.0, 1.0)); // [-PI/2, PI/2]
    float u = lon / (2.0 * PI) + 0.5; // [0,1]
    float v = 0.5 - lat / PI; // [0,1]
    return vec2(u, v);
}

void main()
{
	vec3 objectPosition = inputObjectSpacePosition;
	vec3 objectNormal = inputObjectSpaceNormal;

	if (RENDER_STATE == GLOBE_RENDER_STATE || RENDER_STATE == PLANE_RENDER_STATE) {
		vec3 dir = normalize(inputObjectSpacePosition);
		vec2 uv = dirToEquirectUV(dir);
		bool firstSegment = uv.x < 0.5;
		vec2 segmentUV = vec2(firstSegment ? uv.x * 2.0 : (uv.x - 0.5) * 2.0, uv.y);
		segmentUV.x = 1.0 - segmentUV.x;
		float h = firstSegment
			? textureLod(uHeightMap1, segmentUV, 0.0).r
			: textureLod(uHeightMap2, segmentUV, 0.0).r;
		float r = uBaseRadius + sqrt(h) * uHeightScale;

		if (RENDER_STATE == PLANE_RENDER_STATE) {
			r += PlaneAlt * PlaneAltScale;
		}
		objectPosition = dir * r;
		objectNormal = dir;
		vSphereDir = dir;
	}
	else {
	}

	vec4 worldPos = uWorld * vec4(objectPosition, 1.0);
	worldPosition = worldPos.xyz;
	worldNormal = (uWorldInvTransp * vec4(objectNormal, 0.0)).xyz;
	textureCoords = inputTextureCoords;
	gl_Position = uViewProj * worldPos;
}