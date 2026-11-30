#ifndef LIB_PSS_VERTEXBUFFER_H
#define LIB_PSS_VERTEXBUFFER_H 1
#include <cstdint>
#include <vector>
#include <Sce/Pss/Core/Vector4.hpp>
#include <Sce/Pss/Core/Graphics/ElementType.hpp>
#include <Sce/Pss/Core/Graphics/VertexFormat.hpp>
#include <Sce/Pss/Core/Graphics/GraphicsObject.hpp>
#include <Sce/Pss/Core/Graphics/GraphicsObjectContext.hpp>
#include <Sce/Pss/Core/PsmObject.hpp>


namespace Sce::Pss::Core::Graphics {


	class VertexBuffer : public GraphicsObject<VertexBuffer> {
	private:
		bool translationScaleNormalize(VertexFormat inputFormat, VertexFormat* outputFormat, Vector4** trans, Vector4** scale);
		
		int previousFrameCount = -1;
		bool fakeVbufMallocSuccess = false;
		int ctxCount = 1;
		bool bufferStilActive = false;
		bool bufferEmpty = false;

	public:
		VertexBuffer(int vertexCount, int indexCount, VertexFormat* vertexFormats, int vertexFormatsLen, int instDivisor, int option);
		~VertexBuffer();

		static bool GetFormatIsValid(VertexFormat format);
		static ElementType GetFormatElementType(VertexFormat format);
		static int GetFormatVectorHeight(VertexFormat format);
		static int GetFormatVectorWidth(VertexFormat format);
		static int GetFormatVectorSize(VertexFormat format);
		static bool GetFormatElementNormalize(VertexFormat format);
		static int GetFormatElementSize(VertexFormat format);
		int SetVerticies(float* vertexBuffer, int vertexBufferSz, int to, int from);
		int SetVerticies(int stream, float* vertexBuffer, int vertexBufferSz, int offset, int stride, VertexFormat format, Vector4* trans, Vector4* scale, int to, int from, int count);
		
		void UpdateData(int frameCount);

		std::vector<VertexFormat> VertexFormats;
		std::vector<uint32_t> FormatOffets;

		uint8_t* Buffer = nullptr;
		GraphicsObjectContext ctx[3] = { 0 };

		int VertexCount = 0;
		int IndexCount = 0;
		int FormatsLength = 0;
		int InstDivisor = 0;
		int Option = 0;

		int NeedsUpdateData = true;


	};

}

#endif