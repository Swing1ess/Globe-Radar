#version 430

in vec3 worldNormal;
in vec2 textureCoords;
flat in float aircraftVelocity;

out vec4 outputColor;

uniform sampler2D uAircraftTexture;
uniform vec3 uSunDir;
uniform int Lighting;
uniform float uSaturation = 1.0;
uniform float uLightness = 0.5;
uniform float uVelocityScale = 1000.0;

float HueToRgb(float p, float q, float t) {
  if (t < 0.0) t += 1;
  if (t > 1.0) t -= 1;
  if (t < 1.0/6.0) return p + (q - p) * 6 * t;
  if (t < 1.0/2.0) return q;
  if (t < 2.0/3.0) return p + (q - p) * (2.0/3.0 - t) * 6;
  return p;
}

vec3 HslToRgb(float h, float s, float l) {
  float r, g, b;

  if (s == 0.0) {
    r = g = b = l;
  }
  else {
    float q = l < 0.5 ? l * (1.0 + s) : l + s - l * s;
    float p = 2.0 * l - q;
    r = HueToRgb(p, q, h + 1.0 / 3.0);
    g = HueToRgb(p, q, h);
    b = HueToRgb(p, q, h - 1.0 / 3.0);
  }

  return vec3(r, g, b);
}

void main() {
	vec3 albedo = texture(uAircraftTexture, textureCoords).rgb * HslToRgb(aircraftVelocity / uVelocityScale, uSaturation, uLightness);
	float lighting = Lighting == 1
		? max(dot(normalize(worldNormal), normalize(uSunDir)), 0.08)
		: 1.0;
	outputColor = vec4(albedo * lighting, 1.0);
}
