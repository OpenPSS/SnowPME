#ifndef LIB_PSS_GRAPHICSRESOLUTION_H
#define LIB_PSS_GRAPHICSRESOLUTION_H 1

namespace Sce::Pss::Core::Graphics {

	typedef struct GraphicsResolution {
		int height;
		int width;
		int colorBytes;
		int depthBytes;
		int stencilBytes;
		int sampleCoverage;
		int unk7;
	} GraphicsResolution;



}

#endif