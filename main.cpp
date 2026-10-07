#include <vgl.h>
#include <InitShader.h>
#include "MyCube.h"
#include "MySphere.h"
#include "Targa.h"
#include "MyObject.h"
#include <string>
#include <iostream>

#include <vec.h>
#include <mat.h>
#include <string.h>
#include "PortfolioCapture.h"


typedef struct MyPoint {
	int x, y;
} MyPoint;

MyCube cube;
MySphere sphere_map;
MySphere sphere_obj;
MyObject object;
 
GLuint program;
GLuint phong_prog;
GLuint sphere_prog;

mat4 g_Mat = mat4(1.0f);

float g_time = 0;
float g_aspect = 1;

float radius = 3.5f; // 물체에서 카메라까지의 거리
vec3 eye = vec3(0.0, 0.0, 5.0); // 초기 카메라 위치
vec3 at = vec3(0.0, 0.0, 0.0);  // 초기 바라보는 점
vec3 up = vec3(0.0, 1.0, 0.0);  // 업 벡터

float yaw = 0.0f, pitch = 0.0f; // 카메라 회전 값 (yaw: 좌우, pitch: 상하)
float sensitivity = 0.005;
MyPoint prev = {0, 0};

bool RButton = false; // 우클릭 상태를 추적하는 변수

float p_angle = 60.0f;
float p_near = 0.01f;
float p_far = 100.0f;

float fresnelPower = 9.0f;

bool play = false;
bool useDiffuseMap = false;

int objectFlag = 1;

std::string sphere_tga;
std::string diffuse_tga;

mat4 myLookAt(vec3 eye, vec3 at, vec3 up)
{
	mat4 V = mat4(1.0f);
	
	up = normalize(up);
	vec3 n = normalize(at - eye);
	float a = dot(up, n);
	vec3 v = normalize(up-a*n);
	vec3 w = cross(n, v);

	V[0] = vec4(w, dot(-w, eye));
	V[1] = vec4(v, dot(-v, eye));
	V[2] = vec4(-n, dot(n, eye));
	
	return V;
}

mat4 myOrtho(float l, float r, float b, float t, float zNear, float zFar)
{
	vec3 center = vec3((l+r)/2, (b+t)/2, -(zNear)/2);
	mat4 T = Translate(-center);
	mat4 S = Scale(2/(r-l), 2/(t-b), -1/(-zNear+zFar));
	mat4 V = S*T;

	return V;
}

mat4 myPerspective(float angle, float aspect, float zNear, float zFar)
{
	float rad = angle*3.141592/180.0f;
	mat4 V(1.0f);
	float h = 2*zFar*tan(rad/2);
	float w = aspect*h;
	mat4 S = Scale(2/w, 2/h, 1/zFar);

	float c = -zNear/zFar;
	
	mat4 Mpt(1.0f);
	Mpt[2] = vec4(0, 0, 1/(c+1), -c/(c+1));
	Mpt[3] = vec4(0, 0, -1, 0);
	

	V = Mpt*S;

	return V;

}

int fileExists(const char* filename) {
	STGA img;
	if (!img.loadTGA(filename)) {
		return 0;     // 파일 존재
	}
	img.destroy();
	return 1;         // 파일 없음
}

void myTextureInit()
{
	GLuint sphereMapTex, diffuseMapTex;
	STGA img;

	glGenTextures(1, &sphereMapTex);
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, sphereMapTex);
	img.loadTGA(sphere_tga.c_str());
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, img.width, img.height, 0, GL_BGR, GL_UNSIGNED_BYTE, img.data);
	img.destroy();

	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glGenerateMipmap(GL_TEXTURE_2D);

	
	glGenTextures(1, &diffuseMapTex);
	glActiveTexture(GL_TEXTURE1); // 텍스처 유닛 1 사용
	glBindTexture(GL_TEXTURE_2D, diffuseMapTex);

	img.loadTGA(diffuse_tga.c_str());
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, img.width, img.height, 0, GL_BGR, GL_UNSIGNED_BYTE, img.data);
	img.destroy();
	
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glGenerateMipmap(GL_TEXTURE_2D);
}

void myInit()
{
	// 초기 yaw와 pitch 설정
	yaw = 0.0f;    // 초기 방위각
	pitch = 0.0f;  // 초기 고도각

	// 초기 카메라 위치 계산
	float r = 5.0f; // 물체에서 카메라까지의 거리

	eye.x = at.x + r * cos(pitch) * sin(yaw);
	eye.y = at.y + r * sin(pitch);
	eye.z = at.z + r * cos(pitch) * cos(yaw);
	cube.Init();
	sphere_map.Init(100, 100);
	sphere_obj.Init(100, 100);
	object.Init("bunny.obj");

	program = InitShader("vshader.glsl", "fshader.glsl");
	glUseProgram(program);
	
	phong_prog = InitShader("vPhong.glsl", "fPhong.glsl");
	glUseProgram(phong_prog);

	sphere_prog = InitShader("vsphere.glsl", "fsphere.glsl");

	myTextureInit();	
}

void DrawAxis()
{
	glUseProgram(program);
	GLuint uMat = glGetUniformLocation(program, "uMat");
	GLuint uColor = glGetUniformLocation(program, "uColor");

	mat4 x_a= Translate(0.5,0,0)*Scale(1,0.05,0.05);
	glUniformMatrix4fv(uMat, 1, GL_TRUE, g_Mat*x_a);
	glUniform4f(uColor, 1, 0, 0, 1);
	cube.Draw(program);

	mat4 y_a= Translate(0,0.5,0)*Scale(0.05,1,0.05);
	glUniformMatrix4fv(uMat, 1, GL_TRUE, g_Mat*y_a);
	glUniform4f(uColor, 0, 1, 0, 1);
	cube.Draw(program);

	mat4 z_a= Translate(0,0,0.5)*Scale(0.05,0.05,1);
	glUniformMatrix4fv(uMat, 1, GL_TRUE, g_Mat*z_a);
	glUniform4f(uColor, 0, 0, 1, 1);
	cube.Draw(program);
}

void updateCameraPosition() {
	// 구면 좌표계 기반으로 카메라 위치 계산
	eye.x = at.x + radius * cos(pitch) * sin(yaw);
	eye.y = at.y + radius * sin(pitch);
	eye.z = at.z + radius * cos(pitch) * cos(yaw);

	up.y = cos(pitch); // << 왜 up벡터 갱신해줘야하는지 보고서 작성
}

void mouseMove(int x, int y) {
	int dx = x - prev.x;
	int dy = y - prev.y;

	if (RButton) {
		radius -= dy * 0.01f; // y 방향 이동에 따라 반비례로 거리 변경
		if (radius < 2.5f) radius = 2.5f;   // 최소 거리 제한
		if (radius > 25.0f) radius = 25.0f; // 최대 거리 제한
	}
	else {
		// 기존 카메라 회전 처리
		yaw += dx * sensitivity;
		pitch += dy * sensitivity;
	}

	// 구면 좌표계 기반으로 카메라 위치 계산
	updateCameraPosition();
	prev = { x, y };

	if (dx != 0 || dy != 0) { // 마우스 이동이 있을 때만 갱신
		glutPostRedisplay();
	}
}

void mouseButton(int button, int state, int x, int y) {
	if (button == GLUT_LEFT_BUTTON && state == GLUT_DOWN) {
		prev = { x, y };
	}

	if (button == GLUT_RIGHT_BUTTON) {
		if (state == GLUT_DOWN) {
			RButton = true; // 우클릭 눌림 상태
			prev = { x, y };
		}
		else if (state == GLUT_UP) {
			RButton = false; // 우클릭 뗀 상태
		}
	}
}

void keyboard(unsigned char key, int x, int y) {
	vec3 forward = normalize(at - eye); // 카메라가 바라보는 방향
	float moveSpeed = 0.5f;             // 이동 속도 조절

	switch (key) {
	case 27: // ESC 키
		exit(0); // 프로그램 종료
		break;
	case 32: // ESC 키
		play = !play;
		break;
	case '1': // 카메라 앞으로 이동
		fresnelPower -= 0.5f;
		if (fresnelPower <= 0.5) fresnelPower = 0.5;
		break;
	case '2': // 카메라 앞으로 이동
		fresnelPower += 0.5f;
		if (fresnelPower >= 11.0) fresnelPower = 11.0;
		break;
	case '3': // 카메라 앞으로 이동
		useDiffuseMap = !useDiffuseMap;
		break;
	case 'q': // 카메라 앞으로 이동
		objectFlag++;
		if (objectFlag > 3) objectFlag = 1;
		updateCameraPosition();
		break;
	case 's': // 카메라 뒤로 이동
		radius -= 0.3f;
		updateCameraPosition();
		break;
	case 'a': // 카메라 왼쪽 이동
		at.y -= 0.1f;
		break;
	case 'd': // 카메라 오른쪽 이동
		at.y += 0.1f;
		break;
	}
	glutPostRedisplay(); // 화면 갱신
}

void reshape(int w, int h)
{
	glViewport(0, 0, w, h);

	g_aspect = w / float(h);
	glutPostRedisplay();
}


void display()
{
	updateCameraPosition();


	glClearColor(0,0,0,1);
	glClear(GL_DEPTH_BUFFER_BIT|GL_COLOR_BUFFER_BIT);
	glEnable(GL_DEPTH_TEST);

	mat4 mViewMat = myLookAt(eye, at, up);
	mat4 mProjMat = myPerspective(p_angle, g_aspect, p_near, p_far);

	g_Mat = mProjMat * mViewMat;

	DrawAxis();

	glUseProgram(sphere_prog);
	GLuint uMat = glGetUniformLocation(sphere_prog, "uMat");
	GLuint uSphere = glGetUniformLocation(sphere_prog, "uSphere");
	GLuint uDiffuseMap = glGetUniformLocation(sphere_prog, "uDiffuseMap");

	mat4 SphereMat = mProjMat * mViewMat * Scale(10, 10, 10);
	glUniformMatrix4fv(uMat, 1, GL_TRUE, SphereMat);
	glUniform1i(uSphere, 0);

	sphere_map.Draw(sphere_prog);

	glClear(GL_DEPTH_BUFFER_BIT);
	glUseProgram(phong_prog);
	
	// 1. Light Properties
	vec4 lPos = vec4(2, 2, 0, 1);       // 광원의 위치
	vec4 lAmb = vec4(0.5, 0.5, 0.5, 1); // 주변광 색상
	vec4 lDif = vec4(1.0, 1.0, 1.0, 1); // 난반사광 색상
	vec4 lSpc = vec4(1.0, 1.0, 1.0, 1); // 반사광 색상
	
	// 2. Material Properties
	vec4 mAmb = vec4(0.4, 0.4, 0.4, 1); // 재질의 주변광 반사율 
	vec4 mDif = vec4(0.5, 0.5, 0.5, 1); // 재질의 난반사광 반사율 
	vec4 mSpc = vec4(0.1, 0.1, 0.1, 1); // 재질의 반사광 반사율 
	float mShiny = 5.0;                // 광택 //1~100;

	// I = lAmb*mAmb + lDif*mDif*(N·L) + lSpc*mSpc*(V·R)^n; 
	vec4 amb = lAmb*mAmb;					
	vec4 dif = lDif*mDif;					
	vec4 spc = lSpc*mSpc; 

	// 3. Send Uniform Variables to the shader
	//
	vec3 ePos = vec3(4 * cos(g_time * 3.141562 / 5), 0, 4 * sin(g_time * 3.141562 / 5));

	mat4 oModelMat = RotateY(g_time);
	mat4 oViewMat = myLookAt(vec3(0, 0, 5), vec3(0, 0, 0), vec3(0, 1, 0));
	mat4 oProjMat = myPerspective(p_angle, g_aspect, 0.01, 100.0f);

	GLuint uModelMat = glGetUniformLocation(phong_prog, "uModelMat");
	GLuint uViewMat = glGetUniformLocation(phong_prog, "uViewMat");
	GLuint uProjMat = glGetUniformLocation(phong_prog, "uProjMat"); 
	GLuint uLPos = glGetUniformLocation(phong_prog, "uLPos");
	GLuint uCPos = glGetUniformLocation(phong_prog, "uCPos");
	GLuint uAmb = glGetUniformLocation(phong_prog, "uAmb"); 
	GLuint uDif = glGetUniformLocation(phong_prog, "uDif"); 
	GLuint uSpc = glGetUniformLocation(phong_prog, "uSpc"); 
	GLuint uShininess = glGetUniformLocation(phong_prog, "uShininess"); 
	GLuint uFresnelPower = glGetUniformLocation(phong_prog, "uFresnelPower");
	GLuint uUseDiffuseMap = glGetUniformLocation(phong_prog, "uUseDiffuseMap");
	uSphere = glGetUniformLocation(phong_prog, "uSphere");
	uDiffuseMap = glGetUniformLocation(phong_prog, "uDiffuseMap");
	GLuint uEPos = glGetUniformLocation(phong_prog, "uEPos");

	glUniformMatrix4fv(uModelMat, 1, true, oModelMat);
	glUniformMatrix4fv(uViewMat, 1, true, mViewMat);
	glUniformMatrix4fv(uProjMat, 1, true, oProjMat);
	glUniform4f(uLPos, lPos[0], lPos[1], lPos[2], lPos[3]);
	glUniform4f(uAmb, amb[0], amb[1], amb[2], amb[3]); 
	glUniform4f(uDif, dif[0], dif[1], dif[2], dif[3]); 
	glUniform4f(uSpc, spc[0], spc[1], spc[2], spc[3]); 
	glUniform1f(uShininess, mShiny); 
	glUniform1f(uFresnelPower, fresnelPower);
	glUniform1i(uSphere, 0);
	glUniform1i(uDiffuseMap, 1);
	glUniform1i(uUseDiffuseMap, useDiffuseMap ? 1 : 0);
	glUniform4f(uEPos, eye[0], eye[1], eye[2], 1); 

	
	//sphere_obj.Draw(phong_prog);
	if (objectFlag == 2)
		sphere_obj.Draw(phong_prog);
	else if(objectFlag == 3)
		object.Draw(phong_prog);

	glutSwapBuffers();
}


void idle()
{
	if (play)
	{
		g_time += 0.5;
		Sleep(16);					// for vSync
		glutPostRedisplay();
	}
}


float captureSec = 12.0f;

// 포트폴리오 데모 영상 촬영: 카메라가 bunny 주위를 한 바퀴 돌며 렌더링
int runCapture(const char* outPath)
{
	const int W = 1920, H = 1080, FPS = 60;
	const float orbitSec = captureSec;
	const int frames = (int)(orbitSec * FPS);

	OfflineCapture cap;
	if (!cap.begin(outPath, W, H, 2, FPS))
		return 1;

	g_aspect = W / float(H);
	objectFlag = 3;		// bunny
	pitch = 0.15f;

	for (int i = 0; i < frames; i++) {
		yaw = 2.0f * 3.141592f * i / frames;
		cap.bind();
		display();
		cap.write();
	}
	return cap.end();
}

int main(int argc, char ** argv)
{
	printf("SIMPLE SPHERICAL MAP VIEWER\n");
	printf("Programming Assignment #5 for Computer Graphics\n");
	printf("Department of Software, Sejong University\n");
	printf("\n");
	printf("----------------------------------------------------------------\n");
	printf("\n");
	printf("Left Mouse Button Dragging: rotating the viewpoint\n");
	printf("Right Mouse Button Dragging: zoom-in/out\n");
	printf("\n");
	printf("'1' key: Decreasing Fresnel power parameter for shading\n");
	printf("'2' key: Increasing Fresnel power parameter for shading\n");
	printf("'3' key: Turn on/off the diffuse map\n");
	printf("'q' key: toggling between Sphere Model and Bunny Model\n");
	printf("Spacebar: start/stop rotating the model\n");
	printf("----------------------------------------------------------------\n");
	printf("\n");

	// 촬영 모드: main.exe --capture out.mp4 --group ny
	const char* capturePath = NULL;
	const char* group = NULL;
	for (int i = 1; i + 1 < argc; i++) {
		if (strcmp(argv[i], "--capture") == 0) capturePath = argv[++i];
		else if (strcmp(argv[i], "--group") == 0) group = argv[++i];
		else if (strcmp(argv[i], "--fresnel") == 0) fresnelPower = (float)atof(argv[++i]);
		else if (strcmp(argv[i], "--diffusemap") == 0) useDiffuseMap = atoi(argv[++i]) != 0;
		else if (strcmp(argv[i], "--seconds") == 0) captureSec = (float)atof(argv[++i]);
	}
	if (group) {
		sphere_tga = std::string(group) + "_spheremap.tga";
		diffuse_tga = std::string(group) + "_diffusemap.tga";
		if (!fileExists(sphere_tga.c_str()) || !fileExists(diffuse_tga.c_str())) {
			printf("Image group not found: %s\n", group);
			return 1;
		}
	}

	while (!group) {
		printf("Input Image Group Name(ex: class1 / class2 / ny / ice etc.): ");
		std::string u;
		std::cin >> u;
		sphere_tga = u + "_spheremap.tga";
		diffuse_tga = u + "_diffusemap.tga";
		if (fileExists(sphere_tga.c_str()) && fileExists(diffuse_tga.c_str())) {
			break;
		}
		else {
			continue;
		}
	}

	glutInit(&argc, argv);

	glutInitDisplayMode(GLUT_DOUBLE|GLUT_RGBA|GLUT_DEPTH);
	glutInitWindowSize(800,500);

	glutCreateWindow("Shader Test");

	glewExperimental = true;
	glewInit();

	printf("\nOpenGL %s, GLSL %s\n",	glGetString(GL_VERSION),
									glGetString(GL_SHADING_LANGUAGE_VERSION));

	
	myInit();

	if (capturePath)
		return runCapture(capturePath);

	glutDisplayFunc(display);
	glutKeyboardFunc(keyboard);
	glutMotionFunc(mouseMove); // 마우스 이동 콜백
	glutMouseFunc(mouseButton); // 마우스 버튼 콜백

	glutIdleFunc(idle);
	glutReshapeFunc(reshape);
	glutMainLoop();

	return 0;
}
