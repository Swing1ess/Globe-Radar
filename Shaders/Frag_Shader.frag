#version 430

in vec3 worldPosition;
in vec3 worldNormal;
in vec2 textureCoords;
in vec3 vSphereDir;

out vec4 outputColor;

//uniform sampler2D uAlbedoMap;
uniform sampler2D uAlbedoMap1;
uniform sampler2D uAlbedoMap2;
uniform sampler2D uHeightMap1;
uniform sampler2D uHeightMap2;
uniform vec3 uSunDir;
uniform int Lighting;

const int DEFAULT_RENDER_STATE = 0;
const int GLOBE_RENDER_STATE = 1;
const int PLANE_RENDER_STATE = 2;
uniform int RENDER_STATE = DEFAULT_RENDER_STATE;

const float PI = 3.14159265359;

vec2 dirToEquirectUV(vec3 d) {
    d = normalize(d);
    float lon = atan(d.z, d.x);
    float lat = asin(clamp(d.y, -1.0, 1.0));
    return vec2(lon / (2.0 * PI) + 0.5, 0.5 - lat / PI);
}

void computeSeamlessGrad(vec3 dir, out vec2 uv, out vec2 dPdx, out vec2 dPdy) {
    uv = dirToEquirectUV(dir);

    vec3 upRef = (abs(dir.y) < 0.999) ? vec3(0.0, 1.0, 0.0) : vec3(1.0, 0.0, 0.0);
    vec3 tangent = normalize(cross(upRef, dir));
    vec3 bitangent = cross(dir, tangent);

    const float eps = 0.0005;
    vec2 uvT = dirToEquirectUV(normalize(dir + tangent * eps));
    vec2 uvB = dirToEquirectUV(normalize(dir + bitangent * eps));

    vec2 duvT = uvT - uv;
    vec2 duvB = uvB - uv;

    //Wrap-correction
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


void main()
{
	vec3 albedo;
	vec3 normal;
    vec3 height; 

	if (RENDER_STATE == GLOBE_RENDER_STATE) {
		vec3 dir = normalize(vSphereDir);
		vec2 uv, dPdx, dPdy;
		computeSeamlessGrad(dir, uv, dPdx, dPdy);
		bool firstSegment = uv.x < 0.5;
		vec2 segmentUV = vec2(firstSegment ? uv.x * 2.0 : (uv.x - 0.5) * 2.0, uv.y);
        segmentUV.x = 1.0 - segmentUV.x;
		dPdx.x *= 2.0;
		dPdy.x *= 2.0;
		albedo = firstSegment
			? textureGrad(uAlbedoMap1, segmentUV, dPdx, dPdy).rgb
			: textureGrad(uAlbedoMap2, segmentUV, dPdx, dPdy).rgb;
		normal = dir;
	}
    else if (RENDER_STATE == PLANE_RENDER_STATE) {
        albedo = texture(uAlbedoMap1, textureCoords).rgb;
		normal = normalize(worldNormal);
    }
	else {
		albedo = texture(uAlbedoMap1, textureCoords).rgb;
		normal = normalize(worldNormal);
	}
    float ndotl;
    if (Lighting == 1){
	    ndotl = max(dot(normalize(normal), normalize(uSunDir)), 0.08);
    }
    else{
        ndotl = 1.0;
    }
	outputColor = vec4(albedo * ndotl, 1.0);
}