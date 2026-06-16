#version 330 core

in vec4 vPosition; // 정점 위치
in vec4 vNormal;   // 정점 법선 벡터

uniform mat4 uMat;    // 변환 행렬
uniform vec3 uCamera; // 카메라 위치
uniform vec4 uEPos; // 카메라 위치

out vec2 TexCoords; // 출력 텍스처 좌표

void main() {

    vec3 I = normalize((vPosition - uEPos).xyz); 
    vec3 N = normalize(vNormal.xyz); 

    // 반사 벡터 계산
    vec3 reflectVec = reflect(I, N);

    float u = 0.5 + atan(reflectVec.z, reflectVec.x) / (2.0 * 3.141592);
    float v = 0.5 - asin(reflectVec.y) / 3.141592;

    u = fract(u);
    v = clamp(v, 0.0, 1.0); // V와 u를 왜 다르게 처리해야하는지 보고서에 작성

    TexCoords = vec2(u, v); 
    gl_Position = uMat * vPosition;
}
