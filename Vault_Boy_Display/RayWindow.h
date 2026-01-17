#pragma once

#include "raylib.h"
#include <cstdio>
#include <cmath>
#include <ctime>
#include <algorithm>
#include <cstdint>
#include "Stats.h"

class RayWindow {
	public:
		RayWindow();
		~RayWindow();

		void CreateWindow();
		void Play();

	private:
		const int m_WINDOW_WIDTH{ 800 };
		const int m_WINDOW_HEIGHT{ 600 };
		const char* m_WINDOW_TITLE{ "Vault Boy Info Display" };
		const int m_TARGET_FPS{ 60 };
		const char* m_IMAGE_PATH{ "vaultboy.png" };
		Texture2D m_texture{};
		bool m_textureLoaded{ false };

		bool m_isRewinding{ false };
		float m_rewindTimer{ 0.0f };
		float m_rewindCooldown{ 8.0f };
		float m_rewindTimeLeft{ 0.0f };
		float m_rewindDuration{ 1.2f };
		int m_distortionCount{ 6 };

		float m_cpuPollTimer{ 10.0f };
		const float m_cpuPollInterval{ 10.0f };
		float m_lastCPU{ 0.0f };
		char m_lastCpuText[64]{};

		char m_lastRamText[64]{};

		char m_lastDiskText[128]{};
		const char* m_diskPath{ "C:\\" };

		Stats stat;

		bool m_showSettings{ false };
		int m_settingsHotspotSize{ 36 };

		void DrawLabel(int screenW, int screenH, Rectangle destRec, const char* title, const char* subtitle);
};