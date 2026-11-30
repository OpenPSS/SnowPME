#ifndef LIB_PSS_PSM_OBJECT_H
#define LIB_PSS_PSM_OBJECT_H 1
#include <Sce/Pss/Core/Errorable.hpp>
#include <Sce/Pss/Core/Error.hpp>
#include <Sce/Pss/Core/System/Handles.hpp>
#include <Sce/Pss/Core/PsmMutexObject.hpp>
#include <Sce/Pss/Core/PsmUniqueObject.hpp>
#include <Sce/Pss/Core/Memory/HeapAllocator.hpp>
#include <LibShared.hpp>

#include <mutex>
#include <memory>
#include <utility>
#include <cstdint>
#include <cmath>

#define TO_BITS(x) static_cast<int>((x) * 8.0)
#define TO_BYTES(x) static_cast<int>((x) / 8.0)
#define TO_BYTES_C(x) static_cast<int>(ceil((static_cast<double>(x)) / 8.0))

#define ROUND_UP_TO_NEXT_MULT(x, y) (y % x == 0) ? y : y + (x - (y % x)) // original: ((-x) & (x + y - 1))
#define ROUND_TO(x, y) (x + (x%y))  // original: (x * y + 3) & 0xFFFFFFFC


namespace Sce::Pss::Core {

	template<typename T> class PsmObject : public Errorable, public PsmMutexObject<PsmObject<T>> {
		template<typename U> friend class PsmObject;

	protected:
		int handle = Sce::Pss::Core::System::Handles<T>::NoHandle;
		PsmObject() = default;
		virtual ~PsmObject() {
			if (this->handle == Sce::Pss::Core::System::Handles<T>::NoHandle) return;
			if (this->handle == Sce::Pss::Core::System::Handles<T>::NoRawHandle) return;

			if (Sce::Pss::Core::System::Handles<T>::IsValid(this->handle)) {
				Sce::Pss::Core::System::Handles<T>::Delete(this->handle);
			}

			this->handle = Sce::Pss::Core::System::Handles<T>::NoHandle;
		};
		
	public:
		
		template <typename... Args, typename = T> static T* Create(Args&&... args) {
			std::shared_ptr<T> obj = std::make_shared<T>(std::forward<Args>(args)...);
			obj->handle = Sce::Pss::Core::System::Handles<T>::Create(obj);
			return obj.get();
		}

		static T* Create(std::shared_ptr<T> obj) {
			std::reinterpret_pointer_cast<T>(obj)->handle = Sce::Pss::Core::System::Handles<T>::Create(obj);
			return obj.get();
		}

		static void Delete(int handle) {
			T::Delete(LookupHandle(handle));
		}

		static void Delete(T* obj) {
			if (CheckHandle(obj->Handle()))
				Sce::Pss::Core::System::Handles<T>::Delete(obj->Handle());
			obj = nullptr;
		}
		
		int Handle() {
			return this->handle;
		}

		static T* LookupHandle(uint64_t handle) {
			return T::LookupHandle(static_cast<int>(handle));
		}

		static T* LookupHandle(int handle) {
			return Sce::Pss::Core::System::Handles<T>::Get(handle);
		}

		static bool CheckHandle(uint64_t handle) {
			return T::CheckHandle(static_cast<int>(handle));
		}

		static bool CheckHandle(int handle) {
			return Sce::Pss::Core::System::Handles<T>::IsValid(handle);
		}

		CUSTOM_ALLOC();

	};

}

#endif