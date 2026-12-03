#ifndef LIB_PSS_VECTOR4_H
#define LIB_PSS_VECTOR4_H
#include <string>
#include <cstring>

namespace Sce::Pss::Core {
	typedef struct Vector4 {
		float X;
		float Y;
		float Z;
		float W;
	} Vector4;

	inline bool operator==(Vector4 l, Vector4 r) { return (memcmp(&l, &r, sizeof(Vector4)) == 0); };
}

#endif