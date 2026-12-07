#ifndef SNOW_PME_APPLICATIONEVENT_H
#define SNOW_PME_APPLICATIONEVENT_H 1
#include <Graphics/Window.hpp>
#include <LibShared.hpp>
#include <memory>
#include <mutex>
#include <atomic>
namespace SnowPME::Runtime {

	class ApplicationEvent {
	private:
		static std::mutex captureLock;
		static Shared::Windowing::Events::Capture state;
		static std::atomic<bool> initalized;

		static bool updateTitle(std::string& title);
		static bool updateIcon(uint8_t* icon, size_t iconSize);

	public:
		static void Init();
		
		static void FrameStart();
		static void FrameEnd();
		static void SwapBuffers();
		static uint64_t GetTime();
		static bool YesNoMessageBox(const char* message, const char* caption);
		static std::string GetBackend();

		static void ProcessEvent();

	};


}

#endif
