#ifndef LIB_PSS_GRAPHICSCONTEXT_H
#define LIB_PSS_GRAPHICSCONTEXT_H 1

#include <Sce/Pss/Core/Graphics/DrawMode.hpp>
#include <Sce/Pss/Core/Graphics/PixelFormat.hpp>
#include <Sce/Pss/Core/Graphics/GraphicsUpdate.hpp>
#include <Sce/Pss/Core/Graphics/ClearMask.hpp>
#include <Sce/Pss/Core/Graphics/TextureCubeFace.hpp>
#include <Sce/Pss/Core/Graphics/GraphicsState.hpp>
#include <Sce/Pss/Core/Graphics/Primitive.hpp>
#include <Sce/Pss/Core/Graphics/GraphicsCapsState.hpp>
#include <Sce/Pss/Core/Graphics/MultiSampleMode.hpp>
#include <Sce/Pss/Core/Imaging/ImageSize.hpp>

#include <Sce/Pss/Core/Graphics/GraphicsObject.hpp>
#include <Sce/Pss/Core/Graphics/ShaderProgram.hpp>
#include <Sce/Pss/Core/Graphics/FrameBuffer.hpp>
#include <Sce/Pss/Core/Graphics/VertexBuffer.hpp>
#include <Sce/Pss/Core/Graphics/Texture.hpp>
#include <Sce/Pss/Core/Timing/DeltaTime.hpp>
#include <Sce/Pss/Core/PsmUniqueObject.hpp>
#include <Sce/Pss/Core/Graphics/GraphicsResolution.hpp>

#include <LibShared.hpp>

#include <mono/mono.h>
#include <glad/glad.h>
#include <list>
#include <memory>
#include <cstdint>
#include <vector>
#include <array>

using namespace Sce::Pss::Core::Imaging;
using namespace Sce::Pss::Core::Timing;
namespace Sce::Pss::Core::Graphics {

	
	class GraphicsContext : public PsmObject<GraphicsContext>, public PsmUniqueObject<GraphicsContext> {
	private:
		const int shaderProgramHandleOffset = 0;
		const int frameBufferHandleOffset = 1;
		const int vertexBufferHandleOffset = 4;
		const int textureHandleOffset = 8;

		static VertexBuffer* g_VertexStorage;
		static int g_IndexCount;
		static Vector4 g_Vector;
		static const Vector4 g_NullVector;


		static const GLenum glEnableModes[0x7];
		static const GLenum glStencilOps[0x8];
		static const GLenum glDepthFuncs[0x8];
		static const GLenum glBlendModes[0x4];
		static const GLenum glBlendSFactor[0x10];
		static const GLenum glBlendDFactor[0x10];
		static const GLenum glShapeModes[0x8];
		static const GLenum glCullModes[0x4];
		static const GLenum glCullFrontFaceModes[0x2];

		ShaderProgram* currentProgram = nullptr;
		FrameBuffer* currentFrameBuffer = nullptr;
		VertexBuffer* currentVertexBuffer = nullptr;

		std::array<VertexBuffer*, 4> vertexBuffers = { nullptr };
		std::array<Texture*, 8> textures = { nullptr };

		EnableMode currentEnableModes = EnableMode::Dither;
		EnableMode cullFaceBits = EnableMode::All;
		int disableMask = 0;

		int indexCount = 0;
		int vertexCount = 0;

		int unk24 = 0;

		GraphicsResolution graphicsResolution = { 0 };

		bool hasFrameBuffer = true;
		bool hasShaderOrNoFrameBuffer = false;
		bool frameInProgress = false;

		GraphicsUpdate updateNotifyFlag = GraphicsUpdate::None;
		GraphicsUpdate updateNotifyDataFlag = GraphicsUpdate::None;

		std::unique_ptr<DeltaTime> minFrameDelta = std::make_unique<DeltaTime>(60);

		int setCurrentObject(ShaderProgram* program);
		int setCurrentObject(FrameBuffer* frameBuffer);

		VertexBuffer* setVertexStorage(int indexCount, Vector4& vector4);
		void handleNotifyDataFlags();
		void clearGraphicsData();
		int storeResolution(GraphicsResolution* resolution);

		bool scePssGraphicsSetup(int width, int height, PixelFormat colorFormat, PixelFormat depthFormat, MultiSampleMode multiSampleMode);
		int scePssGraphicsGetCurrentResolution(GraphicsResolution* resolution);
		int scePssGraphicsGetResolutionCount(int* resolutionCount);
		int scePssGraphicsGetResolution(int i, GraphicsResolution* resolution);


		int numScreens = -1;
		int frameCount = 0;

		GraphicsCapsState capsState = { 0 };


	public:
		GraphicsContext(int width, int height, PixelFormat colorFormat, PixelFormat depthFormat, MultiSampleMode multiSampleMode);
		~GraphicsContext() override;
		
		int EndFrame();
		int BeginFrame();

		int Update(GraphicsUpdate update, GraphicsState* state, int* handles);
		int Clear(ClearMask mask);
		int SwapBuffers();

		int Width = Shared::Config::GetScreenWidth();
		int Height = Shared::Config::GetScreenHeight();


		PixelFormat ColorFormat = PixelFormat::None;
		PixelFormat DepthFormat = PixelFormat::None;
		MultiSampleMode SampleMode = MultiSampleMode::None;
		bool IsAdreno = false;

		// actual graphics handling ..
		GraphicsUpdate NotifyUpdate(GraphicsUpdate updateFlag);
		GraphicsUpdate NotifyUpdateData(GraphicsUpdate updateDataFlag);

		static GraphicsCapsState& GetCaps();
		static bool HaveExtension(GraphicsExtension ext);
		static const char* ExtensionToName(GraphicsExtension ext);

		int DrawArrays(DrawMode mode, int first, int count, int repeat);


		int CheckUpdate(GraphicsState* state);
		int CheckDeviceScreen();
		int CheckDeviceCaps();
		int LoadIcon();

		int UpdateHandles(GraphicsUpdate notifyFlag);
		int UpdateState(GraphicsUpdate notifyFlag, GraphicsState* state);
		int UpdateMultiScreen(GraphicsUpdate notifyFlag, GraphicsState* state, char unk); // TODO: work out this unknown parameter;
	
		bool InitDevice(int width, int height, PixelFormat colorFormat, PixelFormat depthFormat, MultiSampleMode multiSampleMode);
		int AdjustFormat(PixelFormat colorFormat, PixelFormat depthFormat, MultiSampleMode multiSampleMode);
		static void DeleteGraphicsCtx();
	};
}

#endif