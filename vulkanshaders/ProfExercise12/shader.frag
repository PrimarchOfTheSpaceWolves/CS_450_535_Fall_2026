#version 450

layout(location = 0) out vec4 out_color;

layout(location = 0) in vec4 interColor;
layout(location = 1) in vec3 interNormal;
layout(location = 2) in vec4 interPos;

struct PointLight {
    vec4 pos;
    vec4 color;
};

layout(set = 0, binding = 1) uniform UBOFragment {
    vec4 cameraPos;
    uint lightCnt;
} ubo;

layout(set = 0, binding = 2, std430) readonly buffer SSBOLights {
    PointLight allLights[];
};


void main() {
    vec3 N = normalize(interNormal);

    //out_color = vec4(abs(N), 1);
    //out_color = interColor;

    vec3 finalColor = vec3(0,0,0);
    for(int i = 0; i < ubo.lightCnt; i++) {
        vec3 L = vec3(allLights[i].pos - interPos);
        float d = length(L);
        float at = 0.05 / (d*d + 0.05);
        finalColor += vec3(at,at,at);
    }

    //out_color = vec4(finalColor, 1.0f);

    vec3 sN = (N + 1.0)/2.0;
    out_color = vec4(sN, 1.0);
}