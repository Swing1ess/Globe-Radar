#version 430

layout(location = 0) in vec3 inputObjectSpacePosition;
layout(location = 1) in vec3 inputObjectSpaceNormal;
layout(location = 2) in vec2 inputTextureCoords;

out vec3 worldNormal;
out vec2 textureCoords;

uniform float uBaseRadius;
uniform float uAltScale;
uniform float uPlaneScale;

uniform float lat;
uniform float lon;
uniform float alt;
uniform float track;

uniform mat4 uWorld;
uniform mat4 uWorldInvTransp;
uniform mat4 uViewProj;

//		glm::vec3 pos = latLonToWorld(plane.lat, plane.lon) * m_BaseRadius * m_PlaneAltScale;
//		glm::vec3 up = glm::normalize(pos);
//		glm::vec3 forward = glm::normalize(glm::cross(up, glm::vec3(0.0f, 1.0f, 0.0f)));
//		glm::vec3 right = glm::normalize(glm::cross(forward, up));
//		glm::mat3 rotationMatrix = glm::mat3(right, up, forward);
//		DrawObject(m_planeGPU,
//			m_objectWorldTransform *
//			glm::translate(pos)
//			* glm::mat4(rotationMatrix)
//			* glm::rotate(float(glm::radians(plane.track)), glm::vec3(0, 1, 0))
//			* glm::scale(glm::vec3(m_PlaneScale)));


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
	vec3 pos = LatLonToWorld(lat, lon);
	vec3 up = normalize(pos);
	pos = pos * (uBaseRadius + alt/10000.0 * uAltScale);
	vec3 forward = normalize(cross(up, vec3(0.0f, 1.0f, 0.0f)));
	vec3 right = normalize(cross(forward, up));
	mat3 rotationMatrix = mat3(right, up, forward);
	mat4 translationMatrix = mat4(1.0);
	translationMatrix[3] = vec4(pos, 1.0);
	mat4 scaleMatrix = mat4(mat3(1.0) * uPlaneScale);
	float rad = radians(track);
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
	gl_Position = uViewProj * worldPos;
}
