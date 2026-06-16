#version 330

in vec3 N3; 
in vec3 L3; 
in vec3 V3; 
in vec3 wV;
in vec3 wP;
in vec3 wN;

out vec4 fColor;

uniform vec4 uAmb;
uniform vec4 uDif;
uniform vec4 uSpc;
uniform float uShininess;

uniform sampler2D uSphere;
uniform sampler2D uDiffuseMap;

uniform bool uUseDiffuseMap;
uniform float uFresnelPower;

void main()
{
    vec3 N = normalize(N3); 
    vec3 L = normalize(L3); 
    vec3 V = normalize(V3); 
    vec3 H = normalize(V + L); 

    vec3 reflect_dir = reflect(wV - wP, wN);
    reflect_dir = normalize(reflect_dir);
    float u = 0.5 + atan(reflect_dir.z, reflect_dir.x) / (2.0 * 3.141592);
    float v = 0.5 - asin(reflect_dir.y) / 3.141592;

    u = fract(u);
    v = clamp(v, 0.0, 1.0); // V와 u를 왜 다르게 처리해야하는지 보고서에 작성

    // 프레넬 반사 계산
    float F = 0.0;
    float ratio = F + (1.0 - F) * pow((1.0 - dot(normalize(wV - wP), normalize(wN))), uFresnelPower);
    if(uFresnelPower > 10) ratio = 0;
    
    float NL = max(dot(N, L), 0.0); 
    float VR = pow(max(dot(H, N), 0.0), uShininess); 

    vec4 diffuseColor;
    if (uUseDiffuseMap) {
        float du = 0.5 + atan(-wN.z, -wN.x) / (2.0 * 3.141592);
        float dv = 0.5 - asin(-wN.y) / 3.141592;

        du = fract(du); // u 좌표를 0~1 범위로 조정
        dv = clamp(dv, 0.0, 1.0); // v 좌표를 0~1로 클램핑

        diffuseColor = texture(uDiffuseMap, vec2(du, dv));
    } else {
        diffuseColor = uDif * NL + uSpc * VR;
    }

    vec4 phong_color = uAmb + diffuseColor;
    vec2 TexCoords = vec2(u, v); 
    vec4 reflect_color = texture(uSphere, TexCoords);
    fColor = mix(phong_color, reflect_color, ratio);
}
