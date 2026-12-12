#version 330
in vec2 fragTexCoord;
uniform vec2 size;
uniform sampler2D texture0;
uniform float time;
out vec4 finalColor;

vec4 hsv2rgb(vec4 c) {
    vec4 K = vec4(1.0, 2.0 / 3.0, 1.0 / 3.0, 3.0);
    vec3 p = abs(fract(c.xxx + K.xyz) * 6.0 - K.www);
    return vec4(c.z * mix(K.xxx, clamp(p - K.xxx, 0.0, 1.0), c.y), c.w);
}

void main() {
    vec4 res = texture(texture0, fragTexCoord);
    vec4 p = vec4(1.0);
    p.r = mod(time + fragTexCoord.x + fragTexCoord.y, 1.0);
    p = hsv2rgb(p);
    finalColor = res * p;
}
