#include "RayWindow.h"

RayWindow::RayWindow() {}

RayWindow::~RayWindow() {
	if (m_textureLoaded && m_texture.id != 0) {
		UnloadTexture(m_texture);
		m_textureLoaded = false;
	}
}

void RayWindow::CreateWindow(void) {
	SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_WINDOW_UNDECORATED);
	InitWindow(m_WINDOW_WIDTH, m_WINDOW_HEIGHT, m_WINDOW_TITLE);
	SetTargetFPS(m_TARGET_FPS);

	std::srand(static_cast<unsigned int>(std::time(nullptr)));

	m_texture = LoadTexture(m_IMAGE_PATH);
	m_textureLoaded = (m_texture.id != 0);

	m_rewindTimer = 0.0f;
	m_rewindCooldown = 10.0f + static_cast<float>(std::rand() % 11);
	m_isRewinding = false;
	m_rewindTimeLeft = 0.0f;
	m_rewindDuration = 0.5f + (static_cast<float>(std::rand() % 50) / 10000.0f) * 1.0f;
	m_distortionCount = 1;

	std::snprintf(m_lastCpuText, sizeof(m_lastCpuText), "CPU Usage: %.1f%%", m_lastCPU);
	std::snprintf(m_lastRamText, sizeof(m_lastRamText), "RAM: -- / -- GB");
	std::snprintf(m_lastDiskText, sizeof(m_lastDiskText), "Disk %s: -- / -- GB (free -- GB)", m_diskPath);

	return;
}

void RayWindow::DrawLabel(int screenW, int screenH, Rectangle destRec, const char* title, const char* subtitle) {
	const float padding{ 200.0f };
	float textX{ ((screenW - destRec.width) * 0.5f) + (destRec.width - padding) };
	float textY{ (screenH - destRec.height) * 0.5f };
	int titleSize{ 24 };
	int subSize{ 16 };
	int titleW{ MeasureText(title, titleSize) };
	int subW{ MeasureText(subtitle, subSize) };
	float underlineWidth{ static_cast<float>(std::max(titleW, subW)) };
	const float marginX = 8.0f;
	float maxTextX = static_cast<float>(screenW) - underlineWidth - marginX;

	if (maxTextX < marginX) {
		textX = marginX;
	} else {
		textX = std::clamp(textX, marginX, maxTextX);
	}

	const float usedHeight = static_cast<float>(titleSize + 6 + subSize + 8 + 4);
	const float marginY = 8.0f;
	float maxTextY = static_cast<float>(screenH) - usedHeight - marginY;

	textY = std::clamp(textY, marginY, std::max(marginY, maxTextY));

	DrawText(title, static_cast<int>(textX), static_cast<int>(textY), titleSize, RAYWHITE);
	textY += titleSize + 6;
	DrawText(subtitle, static_cast<int>(textX), static_cast<int>(textY), subSize, Color{ 200, 220, 180, 220 });

	float underlineX{ textX };
	float underlineY{ textY + subSize + 8.0f };
	DrawLineEx(Vector2{ underlineX, underlineY }, Vector2{ underlineX + underlineWidth, underlineY }, 2.0f, Fade(RAYWHITE, 0.2f));

	Vector2 connectorStart{ underlineX + underlineWidth * 0.0f, underlineY };
	Vector2 connectorEnd{ destRec.x + destRec.width * 0.6f, destRec.y + destRec.height * 0.5f };

	connectorEnd.x = std::clamp(connectorEnd.x, 0.0f, static_cast<float>(screenW));
	connectorEnd.y = std::clamp(connectorEnd.y, 0.0f, static_cast<float>(screenH));

	DrawLineEx(connectorStart, connectorEnd, 2.0f, Fade(RAYWHITE, 0.2f));
	DrawCircle(static_cast<int>(connectorEnd.x), static_cast<int>(connectorEnd.y), 4.0f, Fade(RAYWHITE, 0.95f));

	return;
}

void RayWindow::Play(void) {
	Rectangle sourceRec{ 0.0f, 0.0f, (m_textureLoaded ? static_cast<float>(m_texture.width) : 0.0f), (m_textureLoaded ? static_cast<float>(m_texture.height) : 0.0f) };

	while (!WindowShouldClose()) {
		const float dt{ GetFrameTime() };

		m_cpuPollTimer += dt;
		if (m_cpuPollTimer >= m_cpuPollInterval) {
			m_lastCPU = stat.GetCPUUsage();
			std::snprintf(m_lastCpuText, sizeof(m_lastCpuText), "CPU Usage: %.1f%%", m_lastCPU);

			Stats::RamInfo ri = stat.GetRAMInfo();
			std::snprintf(m_lastRamText, sizeof(m_lastRamText), "RAM: %.2f / %.2f GB", ri.usedGB, ri.totalGB);

			Stats::DiskInfo di = stat.GetDiskInfo(m_diskPath);
			std::snprintf(m_lastDiskText, sizeof(m_lastDiskText), "Disk %s: %.2f / %.2f GB (free %.2f GB)", m_diskPath, di.usedGB, di.totalGB, di.freeGB);

			m_cpuPollTimer = 0.0f;
		}

		Rectangle settingsHotspot{ 0.0f, 0.0f, static_cast<float>(m_settingsHotspotSize), static_cast<float>(m_settingsHotspotSize) };
		const Vector2 mousePoint{ static_cast<float>(GetMouseX()), static_cast<float>(GetMouseY()) };
		if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(mousePoint, settingsHotspot)) {
			m_showSettings = !m_showSettings;
		}

		BeginDrawing();
		ClearBackground(BLACK);

		int screenW{ GetScreenWidth() };
		int screenH{ GetScreenHeight() };
		float t{ static_cast<float>(GetTime()) };
		float globalJitterY{ std::sin(t * 3.0f) * 1.5f };
		float redOffsetX{ -2.0f + std::sin(t * 5.0f) * 0.6f };
		float blueOffsetX{ 2.0f + std::cos(t * 4.0f) * 0.6f };

		if (m_showSettings && IsKeyPressed(KEY_X)) {
			m_showSettings = !m_showSettings;
		}

		if (!m_isRewinding) {
			m_rewindTimer += dt;
			if (m_rewindTimer >= m_rewindCooldown) {
				m_isRewinding = true;
				m_rewindTimeLeft = m_rewindDuration + (static_cast<float>(std::rand() % 100) / 100.0f) * 0.8f;
				m_rewindTimer = 0.0f;
			}
		} else {
			m_rewindTimeLeft -= dt;
			if (m_rewindTimeLeft <= 0.0f) {
				m_isRewinding = false;
				m_rewindCooldown = 6.0f + static_cast<float>(std::rand() % 8);
				m_rewindTimer = 0.0f;
			}
		}

		Rectangle destRec;
		if (m_textureLoaded) {
			destRec.width = static_cast<float>(m_texture.width);
			destRec.height = static_cast<float>(m_texture.height);
			destRec.x = (screenW - destRec.width) * 0.5f;
			destRec.y = (screenH - destRec.height) * 0.5f;

			float baseJitterX{ (m_isRewinding ? std::sin(t * 40.0f) * 4.0f : std::sin(t * 2.0f) * 1.5f) };
			destRec.x += baseJitterX;
			destRec.y += globalJitterY;

			DrawTexturePro(m_texture, sourceRec, destRec, {0.0f, 0.0f}, 0.0f, WHITE);

			BeginBlendMode(BLEND_ADDITIVE);
			Rectangle redDest{ destRec };
			redDest.x += redOffsetX;
			redDest.y += globalJitterY;
			DrawTexturePro(m_texture, sourceRec, redDest, {0.0f, 0.0f}, 0.0f, Color{120, 10, 10, 90});

			Rectangle blueDest{ destRec };
			blueDest.x += blueOffsetX;
			blueDest.y += globalJitterY * 1.1f;
			DrawTexturePro(m_texture, sourceRec, blueDest, {0.0f, 0.0f}, 0.0f, Color{10, 10, 120, 90});
			EndBlendMode();

			const int scanSpacing{ m_isRewinding ? 3 : 4 };
			const float scanAlpha{ m_isRewinding ? 0.18f : 0.08f };

			for (int y{ 0 }; y < screenH; y += scanSpacing) {
				DrawRectangle(0, y, screenW, 1, Fade(BLACK, scanAlpha));
			}

			int noiseCount{ m_isRewinding ? 120 : 30 };
			float noiseAlpha{ m_isRewinding ? 0.25f : 0.04f };

			for (int i{ 0 }; i < noiseCount; ++i) {
				int nx{ std::rand() % screenW };
				int ny{ std::rand() % screenH };
				int w{ (std::rand() % 3) + 1 };
				DrawRectangle(nx, ny, w, 1, Fade(WHITE, noiseAlpha));
			}

			if (m_isRewinding) {
				float prog{ std::max(0.0f, std::min(1.0f, m_rewindTimeLeft / (m_rewindDuration + 0.0001f))) };
				float flashAlpha{ 0.6f * prog };

				DrawRectangle(0, 0, screenW, screenH, Color{255, 255, 255, static_cast<unsigned char>(flashAlpha * 200.0f) });

				int smearCount{ m_distortionCount };
				for (int i{ 0 }; i < smearCount; ++i) {
					float localProg{ 1.0f - (static_cast<float>(i) / static_cast<float>(smearCount)) };
					float intensity{ 0.15f * prog * (0.6f + localProg * 0.8f) };
					float maxShift{ 1.0f + localProg * 220.0f };
					float shift{ (static_cast<float>((std::rand() % 200) - 100) / 500.0f) * maxShift };

					if (m_textureLoaded) {
						Rectangle smearDest{ destRec };
						smearDest.x += shift * (0.8f + std::sin(t * 40.0f) * 0.2f);
						smearDest.y += (std::rand() % 20) - 10;
						BeginBlendMode(BLEND_ADD_COLORS);
						DrawTexturePro(m_texture, sourceRec, smearDest, { 0.0f, 0.0f }, 0.0f, Color{ 255, 255, 255, static_cast<unsigned char>(intensity * 255.0f) });
						EndBlendMode();
					} else {
						int barH{ (std::rand() % (screenH / 6)) + 12 };
						int barY(std::rand() % (screenH - barH));
						DrawRectangle(0, barY, screenW, barH, Color{ 255, 255, 255, static_cast<unsigned char>(intensity * 255.0f) });
					}
				}
			}

			DrawLabel(screenW, screenH, destRec, "Vault Boy", "Status: Active");
			DrawLabel(screenW, screenH + 200, destRec, "CPU", m_lastCpuText);
			DrawLabel(screenW, screenH + 400, destRec, "RAM", m_lastRamText);
			DrawLabel(screenW - 100, screenH + 1000, destRec, "Disk", m_lastDiskText);

			if (m_showSettings) {
				const float menuX = static_cast<float>(m_settingsHotspotSize) + 8.0f;
				const float menuY = static_cast<float>(m_settingsHotspotSize) + 8.0f;
				const float menuW = 320.0f;
				const float menuH = 220.0f;
				Rectangle menuRect{ menuX, menuY, menuW, menuH };

				DrawRectangle(0, 0, screenW, screenH, Fade(BLACK, 0.25f));
				DrawRectangleRec(menuRect, Color{ 30, 30, 30, 230 });
				DrawRectangleLinesEx(menuRect, 2.0f, Fade(RAYWHITE, 0.12f));
				DrawText("Settings", static_cast<int>(menuX + 12.0f), static_cast<int>(menuY + 12.0f), 20, RAYWHITE);
				DrawText("Drive:", static_cast<int>(menuX + 12.0f), static_cast<int>(menuY + 44.0f), 16, RAYWHITE);
				DrawText(m_diskPath, static_cast<int>(menuX + 74.0f), static_cast<int>(menuY + 44.0f), 16, Color{ 200, 220, 180, 220 });
				DrawText("Press X Key to close.", static_cast<int>(menuX + 12.0f), static_cast<int>(menuY + menuH - 28.0f), 12, Fade(RAYWHITE, 0.7f));
			}

			DrawRectangle(0, 0, screenW, screenH, Fade(GREEN, 0.0f));

			if (!m_textureLoaded) {
				DrawText("DEBUG: Image not loaded", 8, 8, 14, Color{ 200, 220, 180, 200 });
			}
		}

		EndDrawing();
	}

	if (m_textureLoaded && m_texture.id != 0) {
		UnloadTexture(m_texture);
		m_textureLoaded = false;
	}

	CloseWindow();

	return;
}