#ifndef LIB_PSS_VECTOR2_H
#define LIB_PSS_VECTOR2_H
#include <string>
#include <cstring>


namespace Sce::Pss::Core {
	typedef struct Vector2 {
		float X;
		float Y;
	} Vector2;

	inline bool operator==(Vector2 l, Vector2 r) { return (memcmp(&l, &r, sizeof(Vector2)) == 0); };

}

#endif