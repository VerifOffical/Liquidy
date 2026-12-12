#version 330
in vec2 fragTexCoord;
uniform sampler2D texture0;
out vec4 finalColor;

void main() {
    vec4 res = texture(texture0, fragTexCoord);
    float brightness = (res.r + res.g + res.b) / 3.0;
    float edge = step(0.1, brightness);
    finalColor = vec4(vec3(edge), 0.1);
}
