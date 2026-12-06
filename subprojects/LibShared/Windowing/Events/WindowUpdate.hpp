#ifndef SHARED_CHANGEWINDOW_H
#define SHARED_CHANGEWINDOW_H 1
#include <vector>
#include <string>
#include <cstdint>

namespace Shared::Windowing::Events {
	typedef struct WindowUpdate {
		const char* Title = "SnowPME";
		uint8_t* Icon = nullptr;
		size_t IconSize = 0;
	} WindowUpdate;
};

#endif