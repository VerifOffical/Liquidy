#include <iostream>
#include <clocale>
#include <vector>
#include "raylib.h"
#include "raymath.h"
#include "Box2D/Box2D.h"
#include <string>
#include <iomanip>
#include <sstream>
#include <chrono>
#include <thread>
#include <format>
extern "C" __declspec(dllimport) unsigned short __stdcall GetUserDefaultUILanguage();

bool IsSystemRussian() {
	unsigned short langId = GetUserDefaultUILanguage();
	return (langId & 0x03FF) == 0x19;
}

using namespace std;
float scale = 30.0f;
int screenWidth = 0;
int screenHeight = 0;
bool shaders = true;
int brad = 15;
float fps = 60.0f;
float prad = 0.3;
std::vector<b2Body*> bodies;
class MyQueryCallback : public b2QueryCallback {
public:
	b2Vec2 center;
	float radius;
	MyQueryCallback(const b2Vec2& c, float r) : center(c), radius(r) {}
	bool ReportFixture(b2Fixture* fixture) override {
		b2Body* body = fixture->GetBody();
		if (body->GetType() != b2_dynamicBody) {
			return true;
		}
		b2CircleShape circle;
		circle.m_p = center;
		circle.m_radius = radius;
		b2Transform xfIdentity;
		xfIdentity.SetIdentity();
		if (b2TestOverlap(fixture->GetShape(), 0, &circle, 0, body->GetTransform(), xfIdentity)) {
			b2Vec2 d = body->GetWorldCenter() - center;
			float distSq = d.LengthSquared();
			if (distSq > 0.0001f) {
				float dist = sqrtf(distSq);
				float pushPower = 10.5f;
				b2Vec2 dir(d.x / dist, d.y / dist);
				b2Vec2 impulse = body->GetMass() * pushPower * dir;
				body->ApplyLinearImpulse(impulse, body->GetWorldCenter(), true);
			}
		}
		return true;
	}
	bool ReportParticle(const b2ParticleSystem* particleSystem, int32 index) override {
		b2Vec2* velocities = const_cast<b2ParticleSystem*>(particleSystem)->GetVelocityBuffer();
		b2Vec2* positions = const_cast<b2ParticleSystem*>(particleSystem)->GetPositionBuffer();
		b2Vec2 d = positions[index] - center;
		float distSq = d.LengthSquared();
		if (distSq < radius * radius && distSq > 0.0001f) {
			float dist = sqrtf(distSq);
			float pushPower = 25.5f;
			velocities[index].x += (d.x / dist) * pushPower;
			velocities[index].y += (d.y / dist) * pushPower;
		}
		return true;
	}

};
class DeleteQueryCallback : public b2QueryCallback {
public:
	b2Vec2 center;
	float radius;
	DeleteQueryCallback(const b2Vec2& c, float r) : center(c), radius(r) {}
	bool ReportFixture(b2Fixture* fixture) override { return true; }
	bool ReportParticle(const b2ParticleSystem* particleSystem, int32 index) override {
		b2Vec2 p = particleSystem->GetPositionBuffer()[index];
		b2Vec2 d = p - center;
		if (d.LengthSquared() < radius * radius) {
			const_cast<b2ParticleSystem*>(particleSystem)->DestroyParticle(index);
		}
		return true;
	}
};
class RDeleteQueryCallback : public b2QueryCallback {
public:
	b2Vec2 center;
	float radius;
	RDeleteQueryCallback(const b2Vec2& c, float r) : center(c), radius(r) {}
	bool ReportFixture(b2Fixture* fixture) override { return true; }
	bool ReportParticle(const b2ParticleSystem* particleSystem, int32 index) override {
		b2Vec2 p = particleSystem->GetPositionBuffer()[index];
		b2Vec2 d = p - center;
	    const_cast<b2ParticleSystem*>(particleSystem)->DestroyParticle(index);
		return true;
	}
};

static float md(float a, float b) {
	while (a > b)a -= b;
	return a;
}
void DrawAllBoxes(b2World& world) {
	for (b2Body* b = world.GetBodyList(); b; b = b->GetNext()) {
		for (b2Fixture* f = b->GetFixtureList(); f; f = f->GetNext()) {
			if (f->GetType() == b2Shape::e_polygon) {
				b2PolygonShape* shape = (b2PolygonShape*)f->GetShape();
				float width = (shape->m_vertices[2].x - shape->m_vertices[0].x) * scale;
				float height = (shape->m_vertices[2].y - shape->m_vertices[0].y) * scale;
				b2Vec2 pos = b->GetPosition();
				float angle = b->GetAngle();
				Rectangle rec = { pos.x * scale, pos.y * scale, width, height };
				Vector2 origin = { width / 2.0f, height / 2.0f };
				DrawRectanglePro(rec, origin, angle * RAD2DEG, (width != height) ? WHITE : MAGENTA);
			}
		}
	}
}
bool restart = true;
static b2Vec2 V2B(Vector2 a, Vector2 b) {
	return b2Vec2((a.x + b.x) / 2.0 / scale, (a.y + b.y) / 2.0 / scale);
}
static void createBox(b2World& world, b2Vec2 u, bool isstatic, b2Vec2 size = b2Vec2(10.0 / scale, 10.0 / scale)) {
	b2BodyDef wd;
	wd.position.Set(u.x, u.y);
	if (!isstatic) {
		wd.type = b2_dynamicBody;
	}
	else {
		wd.type = b2_staticBody;
	}
	b2Body* lb = world.CreateBody(&wd);
	b2PolygonShape wb; wb.SetAsBox(size.x, size.y);
	lb->CreateFixture(&wb, 0.7f);
	bodies.push_back(lb);
}
int main() {
	TraceLog(LOG_INFO, "Liquidy beta");
	const char* helpPath = IsSystemRussian() ? "./resources/help.txt" : "./resources/help_en.txt";
	char* helpctr = LoadFileText(helpPath);
	std::string helpstr = "";
	if (helpctr != NULL) {
		helpstr = helpctr;
		UnloadFileText(helpctr);
	}
	std::string val = "S";
	std::cout << "Window width(0 - fullscreen, S - SKIP, base values) = ";//auto"; << "\n";
	std::this_thread::sleep_for(std::chrono::milliseconds(1000));
	std::cin >> val;
	if (val.c_str()[0] != 'S') {
		screenWidth = std::stof(val);
		std::cout << "Window height(0 - fullscreen) = ";
		std::cin >> screenHeight;
		std::cout << "Window FPS(0 - vsync) = ";
		std::cin >> fps;
		std::cout << "Particle radius(base - 0.3) = ";
		std::cin >> prad;
		std::cout << "Scale modifier(base - 30) = ";
		std::cin >> scale;
		char input;
		std::cout << "Turn on shaders(Y/N) ";
		std::cin >> input;
		shaders = (input == 'y' || input == 'Y');
	}
	else {
		TraceLog(LOG_INFO, "BASE VALUES");
	}
	TraceLog(LOG_INFO, "STARTING");
	Color liquid_colors[] = {
		{ 255, 0, 0, 255 },
		{ 0, 255, 0, 255 },
		{ 0, 0, 255, 255 }
	};
	while (restart) {
		bool step = false;
		bool helpo = false;
		int shape = 0;
		bool ui = true;
		restart = false;
		//SetTraceLogLevel(LOG_NONE);
		setlocale(LC_ALL, "Russian");
		int r = 0;
		if (fps == 0)SetConfigFlags(FLAG_VSYNC_HINT);
		if (screenWidth == 0 && screenHeight == 0)SetConfigFlags(FLAG_FULLSCREEN_MODE);
		TraceLog(LOG_INFO, "INIT WINDOW");
		InitWindow(screenWidth, screenHeight, "Liquidy");
		int codepoints[256] = { 0 };
		int count = 0;
		for (int i = 0; i < 95; i++) codepoints[count++] = 32 + i;
		for (int i = 0; i < 80; i++) codepoints[count++] = 1024 + i;
		codepoints[count++] = 1025;
		codepoints[count++] = 1105;
		Font arial = LoadFontEx("C:/Windows/Fonts/arial.ttf", 25, codepoints, count);
		if (arial.texture.id == 0) {
			arial = LoadFontEx("arial.ttf", 32, codepoints, count);
		}
		SetTextureFilter(arial.texture, TEXTURE_FILTER_POINT);
		if (fps != 0)SetTargetFPS(fps);
		screenHeight = GetScreenHeight();
		screenWidth = GetScreenWidth();
		TraceLog(LOG_INFO, "INIT SHADERS");
		Shader liquidConnector = LoadShader(0, "./resources/shaders/liquidConnector.fs");
		Shader liquidBorder = LoadShader(0, "./resources/shaders/liquidBorder.fs");
		Shader liquidRainbow = LoadShader(0, "./resources/shaders/liquidRainbow.fs");
		int sizeLoc = GetShaderLocation(liquidBorder, "size");
		int sizedLoc = GetShaderLocation(liquidRainbow, "size");
		int timeLoc = GetShaderLocation(liquidRainbow, "time");
		int radLoc = GetShaderLocation(liquidBorder, "rad");
		SetShaderValue(liquidBorder, sizeLoc, new float[2] {(float)screenWidth, (float)screenHeight}, SHADER_UNIFORM_VEC2);
		SetShaderValue(liquidRainbow, sizedLoc, new float[2] {(float)screenWidth, (float)screenHeight}, SHADER_UNIFORM_VEC2);
		SetShaderValue(liquidBorder, radLoc, new float(1.0f), SHADER_UNIFORM_FLOAT);
		TraceLog(LOG_INFO, "INIT RTEX BUFFERS");
		RenderTexture2D target = LoadRenderTexture(screenWidth, screenHeight);
		RenderTexture2D target2 = LoadRenderTexture(screenWidth, screenHeight);
		RenderTexture2D liquid_r = LoadRenderTexture(screenWidth, screenHeight);
		RenderTexture2D liquid_g = LoadRenderTexture(screenWidth, screenHeight);
		RenderTexture2D liquid_b = LoadRenderTexture(screenWidth, screenHeight);
		RenderTexture2D target_ui = LoadRenderTexture(screenWidth, screenHeight);
		SetTextureFilter(target.texture, TEXTURE_FILTER_POINT);
		SetTextureFilter(target2.texture, TEXTURE_FILTER_POINT);
		TraceLog(LOG_INFO, "INIT PHYSICS");
		b2Vec2 gravity(0.0f, 30.0f);
		b2World world(gravity);
		float rdg = -0.2f;
		b2BodyDef groundDef;
		groundDef.position.Set(screenWidth / 2 / scale, screenHeight / scale + rdg);
		b2Body* groundBody = world.CreateBody(&groundDef);
		b2PolygonShape groundBox;
		groundBox.SetAsBox(screenWidth / scale + 1.0f, 1.0f);
		groundBody->CreateFixture(&groundBox, 0.0f);
		int mode = 0;
		b2BodyDef wallDef;
		wallDef.position.Set(-rdg, screenHeight / 2 / scale);
		b2Body* leftWall = world.CreateBody(&wallDef);
		b2PolygonShape wallBox; wallBox.SetAsBox(1.0f, screenHeight / scale + 1.0f);
		leftWall->CreateFixture(&wallBox, 0.0f);
		Vector2 dmouse;
		Vector2 mouse;
		Vector2 jellyPosA;
		Vector2 jellyPosB;
		wallDef.position.Set(screenWidth / scale / 2, -rdg);
		b2Body* upWall = world.CreateBody(&wallDef);
		upWall->CreateFixture(&groundBox, 0.0f);
		wallDef.position.Set(screenWidth / scale + rdg, screenHeight / 2 / scale);
		b2Body* rightWall = world.CreateBody(&wallDef);
		rightWall->CreateFixture(&wallBox, 0.0f);
		b2ParticleSystemDef systemDef;
		systemDef.radius = prad;
		systemDef.viscousStrength = 0.4f;
		b2ParticleSystem* particleSystem = world.CreateParticleSystem(&systemDef);
		b2ParticleGroupDef groupDef;
		b2PolygonShape waterShape;
		waterShape.SetAsBox(3.0f, 3.0f, b2Vec2((screenWidth / 2 / scale), (screenHeight / 2 / scale)), 0);
		groupDef.shape = &waterShape;
		groupDef.flags = b2_waterParticle;
		groupDef.color.Set(liquid_colors[0].r, liquid_colors[0].g, liquid_colors[0].b, 255);
		particleSystem->CreateParticleGroup(groupDef);
		TraceLog(LOG_INFO, "RUN");
		bool rtg = true;
		float pscale = 2 + (prad * scale * 1.85);
		float m = 1.0f;
		float radius = pscale * m;
		int size = (int)(radius * 2);
		Image gradImg = GenImageGradientRadial(size, size, 0.05f, WHITE, BLANK);
		Texture2D stamp = LoadTextureFromImage(gradImg);
		UnloadImage(gradImg);
		while (!WindowShouldClose()) {
			if (rtg) {
				TraceLog(LOG_INFO, "RUNTIME");
				rtg = false;
			}
			if (step && !helpo)world.Step(GetFrameTime(), 8, 3, 1);
			float time = md((float)GetTime(), 5.0) / 5.0;
			SetShaderValue(liquidRainbow, timeLoc, &time, SHADER_UNIFORM_FLOAT);
			BeginTextureMode(target_ui);
			ClearBackground(BLANK);
			if (IsKeyPressed(KEY_F1)) {
				TraceLog(LOG_INFO, "HELP SWITCH");
				helpo = !helpo;
			}
			if (!helpo) {
				if (IsKeyPressed(KEY_BACKSPACE)) {
					TraceLog(LOG_INFO, "MODE SWITCH");
					mode = ((mode + 1) % 2);
				}
				if (IsKeyPressed(KEY_LEFT_SHIFT)) {
					TraceLog(LOG_INFO, "UI SWITCH");
					ui = !ui;
				}
				if (IsKeyPressed(KEY_ENTER)) {
					TraceLog(LOG_INFO, "LIQUID TYPE SWITCH");
					r = ((r + 1) % 3);
				}
				if (IsKeyPressed(KEY_C)) {
					TraceLog(LOG_INFO, "LIQUID CLEAR");
					for (b2ParticleSystem* ps = world.GetParticleSystemList(); ps != nullptr; ps = ps->GetNext()) {
						int32 count = ps->GetParticleCount();
						for (int32 i = 0; i < count; ++i) {
							ps->DestroyParticle(i);
						}
					}
				}
				if (IsKeyPressed(KEY_SPACE)) {
					TraceLog(LOG_INFO, "STEP SWITCH");
					step = !step;
				}
				if (IsKeyPressed(KEY_R)) {
					TraceLog(LOG_INFO, "------========!!RESTART!!========------");
					restart = true;
					break;
				}
				if (IsKeyPressed(KEY_RIGHT_SHIFT)) {
					TraceLog(LOG_INFO, "SHAPE SWITCH");
					shape = ((shape + 1) % 2);
				}
				brad += int(GetMouseWheelMove());
				if ((float(brad) / 10.0) < 0.2)brad = int(0.2 * 10.0);
				Vector2 m = GetMousePosition();
				if (mode == 0) {
					float spawnRadius = float(brad) / 10.0;
					if (r != 2 && ui && shape != 1)DrawCircleLines(m.x, m.y, spawnRadius * scale, float(brad) / 10.0 < 12.0 ? WHITE : ORANGE);
					float eraseRadius = float(brad) / 10.0;
					if(shape == 1 && ui)DrawRectangleLines(m.x - eraseRadius * scale, m.y - eraseRadius * scale, eraseRadius * scale * 2, eraseRadius * scale * 2, float(brad) / 10.0 < 12.0 ? WHITE : ORANGE);
					if (IsMouseButtonDown(MOUSE_MIDDLE_BUTTON)) {
						b2Vec2 mousePos(m.x / scale, m.y / scale);
						float touchRadius = float(brad) / 10.0;
						b2AABB aabb;
						aabb.lowerBound = mousePos - b2Vec2(touchRadius, touchRadius);
						aabb.upperBound = mousePos + b2Vec2(touchRadius, touchRadius);
						MyQueryCallback callback(mousePos, touchRadius);
						world.QueryAABB(&callback, aabb);
						if (ui) {
							if (shape == 0)DrawCircleLines(m.x, m.y, touchRadius * scale, BLUE);
							else DrawRectangleLines(m.x - touchRadius * scale, m.y - touchRadius * scale, touchRadius * scale * 2, touchRadius * scale * 2, BLUE);
						}
					}
					if (IsMouseButtonDown(MOUSE_RIGHT_BUTTON)) {
						b2Vec2 mousePos(m.x / scale, m.y / scale);
						float eraseRadius = float(brad) / 10.0;
						b2AABB aabb;
						aabb.lowerBound = mousePos - b2Vec2(eraseRadius, eraseRadius);
						aabb.upperBound = mousePos + b2Vec2(eraseRadius, eraseRadius);
						if (shape == 0) {
							DeleteQueryCallback delCallback(mousePos, eraseRadius);
							world.QueryAABB(&delCallback, aabb);
							if (ui)DrawCircleLines(m.x, m.y, eraseRadius * scale, RED);
						}
						else {
							RDeleteQueryCallback delCallback(mousePos, eraseRadius);
							world.QueryAABB(&delCallback, aabb);
							if (ui)DrawRectangleLines(m.x - eraseRadius * scale, m.y - eraseRadius * scale, eraseRadius * scale * 2, eraseRadius * scale * 2, RED);
						}
					}
					if (r != 2 & IsMouseButtonDown(MOUSE_LEFT_BUTTON)) {
						b2ParticleGroupDef gDef;
						b2CircleShape circle;
						b2PolygonShape boxShape;
						float spawnRadius = float(brad) / 10.0;
						circle.m_radius = spawnRadius;
						b2Vec2 mousePos(m.x / scale, m.y / scale);
						boxShape.SetAsBox(spawnRadius, spawnRadius, mousePos, 0);
						circle.m_p.Set(m.x / scale, m.y / scale);
						if(shape == 0)gDef.shape = &circle;
						else gDef.shape = &boxShape;
						if (r == 0) {
							gDef.flags = b2_waterParticle;
						}
						if (r == 1) {
							gDef.flags = b2_viscousParticle;
						}
						if (r == 2) {
							gDef.flags = b2_elasticParticle;
						}
						gDef.color.Set(liquid_colors[r].r, liquid_colors[r].g, liquid_colors[r].b, 255);

						particleSystem->CreateParticleGroup(gDef);
						if (ui) {
							if (shape == 0)DrawCircleLines(m.x, m.y, spawnRadius * scale, GREEN);
							else DrawRectangleLines(m.x - spawnRadius * scale, m.y - spawnRadius * scale, spawnRadius * scale * 2, spawnRadius * scale * 2, GREEN);
						}
					}
					if (r == 2 & IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
						jellyPosA = m;
						TraceLog(LOG_INFO, "JELLY_START");
					}
					if (r == 2 & IsMouseButtonDown(MOUSE_LEFT_BUTTON)) {
						jellyPosB = m;
						float spawnRadius = Vector2Distance(jellyPosA, jellyPosB);
						if (shape == 0)DrawCircleLines(jellyPosA.x, jellyPosA.y, spawnRadius, GREEN);
						else DrawRectangleLines(jellyPosA.x - spawnRadius, jellyPosA.y - spawnRadius, spawnRadius * 2.0, spawnRadius * 2.0, GREEN);
					}
					if (r == 2 & IsMouseButtonReleased(MOUSE_LEFT_BUTTON)) {
						if (shape == 0) {
							b2ParticleGroupDef gDef;
							b2CircleShape circle;
							float spawnRadius = Vector2Distance(jellyPosA, jellyPosB) / scale;
							circle.m_radius = spawnRadius;
							circle.m_p.Set(jellyPosA.x / scale, jellyPosA.y / scale);
							gDef.shape = &circle;
							if (r == 0) {
								gDef.flags = b2_waterParticle;
							}
							if (r == 1) {
								gDef.flags = b2_viscousParticle;
							}
							if (r == 2) {
								gDef.flags = b2_elasticParticle;
							}
							gDef.color.Set(liquid_colors[r].r, liquid_colors[r].g, liquid_colors[r].b, 255);
							TraceLog(LOG_INFO, "JELLY_OK");
							particleSystem->CreateParticleGroup(gDef);
						}
						else if (shape == 1) {
							b2ParticleGroupDef gDef;
							b2PolygonShape box;
							float spawnRadius = Vector2Distance(jellyPosA, jellyPosB) / scale;
							box.SetAsBox(spawnRadius, spawnRadius, b2Vec2(jellyPosA.x / scale, jellyPosA.y / scale), 0);
							gDef.shape = &box;
							if (r == 0) {
								gDef.flags = b2_waterParticle;
							}
							if (r == 1) {
								gDef.flags = b2_viscousParticle;
							}
							if (r == 2) {
								gDef.flags = b2_elasticParticle;
							}
							gDef.color.Set(liquid_colors[r].r, liquid_colors[r].g, liquid_colors[r].b, 255);
							particleSystem->CreateParticleGroup(gDef);
							TraceLog(LOG_INFO, "JELLY_OK");
						}
					}
				}
				else {
					if (ui && IsMouseButtonDown(MOUSE_MIDDLE_BUTTON))DrawRectangleLines(m.x - (float(brad / 10.0) * scale), m.y - (float(brad / 10.0) * scale), float(brad / 10.0) * scale * 2.0, float(brad / 10.0) * scale * 2.0, WHITE);
					if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
						dmouse = GetMousePosition();
						TraceLog(LOG_INFO, "PLANK");
						createBox(world, b2Vec2(dmouse.x / scale, dmouse.y / scale), true);
					}
					if (IsMouseButtonReleased(MOUSE_MIDDLE_BUTTON)) {
						TraceLog(LOG_INFO, "BOX OK");
						dmouse = GetMousePosition();
						createBox(world, b2Vec2(dmouse.x / scale, dmouse.y / scale), false, b2Vec2((float(brad) / 10.0), (float(brad) / 10.0)));
					}
					if (IsMouseButtonDown(MOUSE_LEFT_BUTTON)) {
						mouse = GetMousePosition();
						b2Body* lb = bodies.back();
						if (lb->GetType() == b2_staticBody) {
							b2Vec2 dlmouse = V2B(dmouse, mouse);
							lb->SetTransform(dlmouse, -atan2(mouse.x - dmouse.x, mouse.y - dmouse.y) + PI / 2);
							b2Fixture* fixture = lb->GetFixtureList();
							if (fixture) {
								lb->DestroyFixture(fixture);
							}
							b2PolygonShape newShape;
							float s = Vector2Distance(mouse, dmouse);
							newShape.SetAsBox(s / 2 / scale, 10 / 2 / scale);
							lb->CreateFixture(&newShape, 1.0f);
						}
					}
					if (IsMouseButtonDown(MOUSE_RIGHT_BUTTON)) {
						Vector2 mouse = GetMousePosition();
						b2Vec2 mPos(mouse.x / scale, mouse.y / scale);

						for (int i = 0; i < bodies.size(); i++) {
							b2Body* b = bodies[i];
							for (b2Fixture* f = b->GetFixtureList(); f; f = f->GetNext()) {
								if (f->TestPoint(mPos)) {
									world.DestroyBody(b);
									bodies.erase(bodies.begin() + i);
									i--;
									break;
								}
							}
						}
						TraceLog(LOG_INFO, "WALL_REMOVE");
					}

				}
			}
			
			EndTextureMode();
			if (helpo) {
				BeginTextureMode(target);
				ClearBackground(BLACK);
				DrawTextEx(arial, helpstr.c_str(), { 5.0f, 5.0f }, 25, 0.0f, WHITE);
				EndTextureMode();
				BeginTextureMode(target_ui);
				BeginShaderMode(liquidRainbow);
				DrawTextureRec(target.texture, { 0, 0, (float)target.texture.width, (float)-target.texture.height }, { 0, 0 }, WHITE);
				EndShaderMode();
				EndTextureMode();
			}
			BeginTextureMode(liquid_r);
			ClearBackground(BLANK);
			BeginBlendMode(BLEND_ADDITIVE);
			{
				b2Vec2* positions = particleSystem->GetPositionBuffer();
				b2ParticleColor* particleColors = particleSystem->GetColorBuffer();
				int particleCount = particleSystem->GetParticleCount();
				for (int i = 0; i < particleCount; i++) {
					if (particleColors[i].r == 255) {
						float posX = positions[i].x * scale;
						float posY = positions[i].y * scale;
						Color pColor = {
							particleColors[i].r,
							particleColors[i].g,
							particleColors[i].b,
							particleColors[i].a
						};
						DrawTexture(stamp, (int)(posX - radius), (int)(posY - radius), pColor);
					}
				}
			}
			EndTextureMode();
			BeginTextureMode(liquid_g);
			ClearBackground(BLANK);
			BeginBlendMode(BLEND_ADDITIVE);
			{
				b2Vec2* positions = particleSystem->GetPositionBuffer();
				b2ParticleColor* particleColors = particleSystem->GetColorBuffer();
				int particleCount = particleSystem->GetParticleCount();
				for (int i = 0; i < particleCount; i++) {
					if (particleColors[i].g == 255) {
						float posX = positions[i].x * scale;
						float posY = positions[i].y * scale;
						Color pColor = {
							particleColors[i].r,
							particleColors[i].g,
							particleColors[i].b,
							particleColors[i].a
						};
						DrawTexture(stamp, (int)(posX - radius), (int)(posY - radius), pColor);
					}
				}
			}
			EndTextureMode();
			BeginTextureMode(liquid_b);
			ClearBackground(BLANK);
			BeginBlendMode(BLEND_ADDITIVE);
			{
				b2Vec2* positions = particleSystem->GetPositionBuffer();
				b2ParticleColor* particleColors = particleSystem->GetColorBuffer();
				int particleCount = particleSystem->GetParticleCount();
				for (int i = 0; i < particleCount; i++) {
					if (particleColors[i].b == 255) {
						float posX = positions[i].x * scale;
						float posY = positions[i].y * scale;
						Color pColor = {
							particleColors[i].r,
							particleColors[i].g,
							particleColors[i].b,
							particleColors[i].a
						};
						DrawTexture(stamp, (int)(posX - radius), (int)(posY - radius), pColor);
					}
				}
			}
			int particleCount = particleSystem->GetParticleCount();
			EndTextureMode();
			EndBlendMode();
			BeginTextureMode(target);
			ClearBackground(BLANK);
			BeginBlendMode(BLEND_ALPHA);
			DrawTextureRec(liquid_r.texture, { 0, 0, (float)target.texture.width, (float)-target.texture.height }, { 0, 0 }, WHITE);
			DrawTextureRec(liquid_g.texture, { 0, 0, (float)target.texture.width, (float)-target.texture.height }, { 0, 0 }, WHITE);
			DrawTextureRec(liquid_b.texture, { 0, 0, (float)target.texture.width, (float)-target.texture.height }, { 0, 0 }, WHITE);
			EndBlendMode();
			DrawAllBoxes(world);
			if (shaders) {
				BeginTextureMode(target2);
				ClearBackground(BLANK);
				BeginShaderMode(liquidConnector);
				DrawTextureRec(target.texture, { 0, 0, (float)target.texture.width, (float)-target.texture.height }, { 0, 0 }, WHITE);
				EndShaderMode();
				EndTextureMode();
				BeginTextureMode(target);
				ClearBackground(BLANK);
				BeginShaderMode(liquidBorder);
				DrawTextureRec(target2.texture, { 0, 0, (float)target2.texture.width, (float)-target2.texture.height }, { 0, 0 }, WHITE);
				EndShaderMode();
				EndTextureMode();
				BeginTextureMode(target2);
				ClearBackground(BLANK);
				BeginShaderMode(liquidRainbow);
				DrawTextureRec(target.texture, { 0, 0, (float)target.texture.width, (float)-target.texture.height }, { 0, 0 }, WHITE);
				EndShaderMode();
			}
			EndTextureMode();
			BeginDrawing();
			ClearBackground(BLACK);
			if(shaders)DrawTextureRec(target2.texture, { 0, 0, (float)target2.texture.width, (float)-target2.texture.height }, { 0, 0 }, WHITE);
			else DrawTextureRec(target.texture, { 0, 0, (float)target2.texture.width, (float)-target2.texture.height }, { 0, 0 }, WHITE);
			int count = world.GetBodyCount();
			if (ui || helpo)DrawTextureRec(target_ui.texture, { 0, 0, (float)target.texture.width, (float)-target.texture.height }, { 0, 0 }, WHITE);
			std::string rstr = "";
			if (r == 0) {
				rstr = "water";
			}
			if (r == 1) {
				rstr = "honey";
			}
			if (r == 2) {
				rstr = "jelly";
			}
			std::string strshape = "";
			if (shape == 0) {
				strshape = "circle";
			}
			if (shape == 1) {
				strshape = "rect";
			}
			std::stringstream srt;
			srt << std::fixed << std::setprecision(1) << 1.0f / GetFrameTime();
			std::string stf = srt.str();
			std::stringstream sfrt;
			sfrt << std::fixed << std::setprecision(1) << fps;
			std::string fpsr = sfrt.str();
			if (fps == 0) {
				fpsr = "VSYNC";
			}
			int sz = 20;
			std::string text = std::format("help - F1; Particles: {}; Bodies: {}; Mode: {}; Liquid type: {}; ", particleCount, count - 4, mode ? "build" : "liquid", rstr);
			if (ui && !helpo)DrawText(text.c_str(), 8, 8, sz, WHITE);
			text = std::format("FPS: {}/{};", stf, fpsr);
			if (ui && !helpo)DrawText(text.c_str(), MeasureText("help - F1; Particles: 66666; Bodies: 88; Mode: liquid; Liquid type: honey; ", sz) + 8, 8, sz, WHITE);
			text = std::format("Status: {}; Radius: {}; Shape: {};", step ? "run" : "paused", float(brad) / 10.0, strshape);
			if (ui && !helpo)DrawText(text.c_str(), MeasureText("help - F1; Particles: 66666; Bodies: 88; Mode: liquid; Liquid type: honey; ", sz) + MeasureText("FPS: 240.0/VSYNC;", sz) + 8, 8, sz, WHITE);
			EndDrawing();
		}
		UnloadShader(liquidConnector);
		UnloadShader(liquidBorder);
		UnloadShader(liquidRainbow);

		UnloadRenderTexture(target);
		UnloadRenderTexture(target2);
		UnloadRenderTexture(liquid_r);
		UnloadRenderTexture(liquid_g);
		UnloadRenderTexture(liquid_b);
		UnloadRenderTexture(target_ui);

		UnloadTexture(stamp);
		UnloadFont(arial);

		bodies.clear();
		CloseWindow();
	}
	return 0;
}