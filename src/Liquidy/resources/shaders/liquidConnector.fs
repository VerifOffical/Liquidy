#version 330
in vec2 fragTexCoord;
uniform sampler2D texture0;
out vec4 finalColor;

void main() {
    vec4 res = texture(texture0, fragTexCoord);
    float brR = (res.r) / 1.0;
    float brG = (res.g) / 1.0;
    float brB = (res.b) / 1.0;
    
    float edgeR = step(0.1, brR) * 10.0;
    float edgeG = step(0.1, brG) * 10.0;
    float edgeB = step(0.1, brB) * 10.0;
    
    finalColor = vec4(edgeR, edgeG, edgeB, 1.0);
}
