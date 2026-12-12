#version 330
in vec2 fragTexCoord;
uniform sampler2D texture0;
uniform vec2 size;
uniform float rad;
out vec4 finalColor;

void main() {
    vec4 res = texture(texture0, fragTexCoord);
    vec2 pos = size * fragTexCoord;
    vec4 resn = (res.rgb != vec3(0.0)) ? vec4(0.1, 0.1, 0.1, 1.0) : vec4(0.0, 0.0, 0.0, 1.0);

    int r = int(rad);
    for (int y = -1; y <= 1; y++) {
        if (abs(y) > r) continue;
        for (int x = -1; x <= 1; x++) {
            if (abs(x) > r) continue;
            if (float(x*x + y*y) <= rad*rad) { 
                vec2 uv = (pos + vec2(float(x), float(y))) / size;
                if (texture(texture0, uv).rgb != res.rgb) {
                    resn = vec4(1.0, 1.0, 1.0, 1.0);
                    break;
                }
            }
        }
        if (resn.r == 1.0) break;
    }
    finalColor = resn;
}
