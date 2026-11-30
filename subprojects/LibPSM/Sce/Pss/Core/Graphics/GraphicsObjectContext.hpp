#ifndef LIB_PSS_GRAPHICSOBJECTCONTEXT_H
#define LIB_PSS_GRAPHICSOBJECTCONTEXT_H 1
#include <glad/glad.h>

namespace Sce::Pss::Core::Graphics {

	class GraphicsObjectContext {
	public:
		GLuint Reference;
		int AlignedSize;
		int BufferSize;
	};

}

#endif