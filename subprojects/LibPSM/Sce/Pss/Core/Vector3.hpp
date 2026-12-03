#ifndef LIB_PSS_VECTOR3_H
#define LIB_PSS_VECTOR3_H
#include <string>
#include <cstring>


namespace Sce::Pss::Core {
	typedef struct Vector3 {
		float X;
		float Y;
		float Z;
	} Vector3;

	inline bool operator==(Vector3 l, Vector3 r) { return (memcmp(&l, &r, sizeof(Vector3)) == 0); };

}

#endif