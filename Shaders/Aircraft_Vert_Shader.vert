#version 430

layout(location = 0) in vec3 inputObjectSpacePosition;
layout(location = 1) in vec3 inputObjectSpaceNormal;
layout(location = 2) in vec2 inputTextureCoords;

struct AircraftData {
	float lat;
	float lon;
	float baroAlt;
	float velocity;
	float track;
};

layout(std430, binding = 0) readonly buffer AircraftBuffer {
    AircraftData instances[];
};

out vec3 worldNormal;
out vec2 textureCoords;
flat out float aircraftVelocity;

uniform float uBaseRadius;
uniform float uAltScale;
uniform float uPlaneScale;

uniform mat4 uWorld;
uniform mat4 uWorldInvTransp;
uniform mat4 uViewProj;

vec3 LatLonToWorld(float lat, float lon){
	lat = radians(lat);
	lon = radians(lon);
	float cos_lat = cos(lat);
	return vec3(
		cos_lat * cos(lon),
		sin(lat),
		cos_lat * sin(lon)
	);

}

void main() {
	vec3 pos = LatLonToWorld(instances[gl_InstanceID].lat, instances[gl_InstanceID].lon);
	vec3 up = normalize(pos);
	pos = pos * (uBaseRadius + instances[gl_InstanceID].baroAlt/10000.0 * uAltScale);
	vec3 forward = normalize(cross(up, vec3(0.0f, 1.0f, 0.0f)));
	vec3 right = normalize(cross(forward, up));
	mat3 rotationMatrix = mat3(right, up, forward);
	mat4 translationMatrix = mat4(1.0);
	translationMatrix[3] = vec4(pos, 1.0);
	mat4 scaleMatrix = mat4(mat3(1.0) * uPlaneScale);
	float rad = radians(instances[gl_InstanceID].track);
	mat3 trackRotMatrix = mat3(cos(rad), 0.0, sin(rad), 0.0, 1.0, 0.0, -sin(rad), 0.0, cos(rad));

	mat4 model = uWorld
           * translationMatrix
           * mat4(rotationMatrix)
           * mat4(trackRotMatrix)
           * scaleMatrix;
	vec4 worldPos =  model * vec4(inputObjectSpacePosition, 1.0);
	worldNormal = (uWorldInvTransp * vec4(inputObjectSpaceNormal, 0.0)).xyz;
	//worldNormal = normalize(mat3(transpose(inverse(model))) * inputObjectSpaceNormal);
	textureCoords = inputTextureCoords;
	aircraftVelocity = instances[gl_InstanceID].velocity;
	gl_Position = uViewProj * worldPos;
}
