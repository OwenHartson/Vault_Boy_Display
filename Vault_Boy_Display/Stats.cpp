#include "Stats.h"
#include <Windows.h>

Stats::Stats() {
	FILETIME idleTime, kernalTime, userTime;
}

Stats::~Stats() {}

float Stats::GetCPUUsage() {
	FILETIME idleTime, kernelTime, userTime;
	if (!GetSystemTimes(&idleTime, &kernelTime, &userTime)) {
		return 0.0f;
	}

	auto ftToUint64 = [](const FILETIME& ft) -> uint64_t {
		ULARGE_INTEGER u = {};
		u.LowPart = ft.dwLowDateTime;
		u.HighPart = ft.dwHighDateTime;

		return u.QuadPart;
	};

	uint64_t idle = ftToUint64(idleTime);
	uint64_t kern = ftToUint64(kernelTime);
	uint64_t user = ftToUint64(userTime);

	if (m_prevIdle == 0 && m_prevKernal == 0 && m_prevUser == 0) {
		m_prevIdle = idle;
		m_prevKernal = kern;
		m_prevUser = user;

		return 0.0f;
	}

	uint64_t prevSystem = m_prevKernal + m_prevUser;
	uint64_t curSystem = kern + user;

	uint64_t sysDiff = (curSystem > prevSystem) ? (curSystem - prevSystem) : 0;
	uint64_t idleDiff = (idle > m_prevIdle) ? (idle - m_prevIdle) : 0;

	float cpuPercent = 0.0f;
	if (sysDiff > 0) {
		cpuPercent = 100.0f * (1.0f - (static_cast<double>(idleDiff) / static_cast<double>(sysDiff)));
		if (cpuPercent < 0.0f) cpuPercent = 0.0f;
		if (cpuPercent > 100.0f) cpuPercent = 100.0f;
	}

	m_prevIdle = idle;
	m_prevKernal = kern;
	m_prevUser = user;

	return cpuPercent;
}

Stats::RamInfo Stats::GetRAMInfo() {
	MEMORYSTATUSEX memInfo = {};
	memInfo.dwLength = sizeof(MEMORYSTATUSEX);

	if (!GlobalMemoryStatusEx(&memInfo)) {
		return Stats::RamInfo{ 0.0f, 0.0f };
	}

	const DWORDLONG totalPhys{ memInfo.ullTotalPhys };
	const DWORDLONG availPhys{ memInfo.ullAvailPhys };
	const DWORDLONG usedPhys{ (totalPhys > availPhys) ? (totalPhys - availPhys) : 0 };

	const double bytesInGB{ 1024.0 * 1024.0 * 1024.0 };

	float totalGB{ static_cast<float>(static_cast<double>(totalPhys) / bytesInGB) };
	float usedGB{ static_cast<float>(static_cast<double>(usedPhys) / bytesInGB) };

	return Stats::RamInfo{ usedGB, totalGB };
}

Stats::DiskInfo Stats::GetDiskInfo(const char* path) {
	ULARGE_INTEGER freeBytesAvailable = {};
	ULARGE_INTEGER totalNumberOfBytes = {};
	ULARGE_INTEGER totalNumberOfFreeBytes = {};

	if (!GetDiskFreeSpaceExA(path, &freeBytesAvailable, &totalNumberOfBytes, &totalNumberOfFreeBytes)) {
		return DiskInfo{ 0.0f, 0.0f, 0.0f };
	}

	const unsigned long long total = totalNumberOfBytes.QuadPart;
	const unsigned long long free = totalNumberOfFreeBytes.QuadPart;
	const unsigned long long used = (total > free) ? (total - free) : 0ULL;

	const double bytesInGB = 1024.0 * 1024.0 * 1024.0;
	float totalGB = static_cast<float>(static_cast<double>(total) / bytesInGB);
	float usedGB = static_cast<float>(static_cast<double>(used) / bytesInGB);
	float freeGB = static_cast<float>(static_cast<double>(free) / bytesInGB);

	return DiskInfo{ usedGB, totalGB, freeGB };
}