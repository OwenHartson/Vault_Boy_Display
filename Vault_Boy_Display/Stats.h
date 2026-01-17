#pragma once
#include <cstdint>

class Stats {
	public:
		Stats();
		~Stats();

		float GetCPUUsage();
		
		struct RamInfo {
			float usedGB;
			float totalGB;
		};
		RamInfo GetRAMInfo();

		struct DiskInfo {
			float usedGB;
			float totalGB;
			float freeGB;
		};
		DiskInfo GetDiskInfo(const char* path = "C:\\");

	private:
		uint64_t m_prevIdle{ 0 };
		uint64_t m_prevKernal{ 0 };
		uint64_t m_prevUser{ 0 };
};