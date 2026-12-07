#include <Sce/Pss/Core/Graphics/GraphicsContext.hpp>
#include <Sce/Pss/Core/Threading/Thread.hpp>
#include <Sce/Pss/Core/System/Handles.hpp>
#include <Sce/Pss/Core/ExceptionInfo.hpp>
#include <Sce/Pss/Core/Graphics/OpenGL.hpp>
#include <Sce/Pss/Core/Graphics/GraphicsExtension.hpp>
#include <Sce/Pss/Core/Graphics/ColorMask.hpp>
#include <Sce/Pss/Core/Graphics/PixelBuffer.hpp>
#include <Sce/Pss/Core/Graphics/GraphicsResolution.hpp>
#include <Sce/Pss/Core/System/PlatformSpecific.hpp>
#include <Sce/Pss/Core/Metadata/AppInfo.hpp>

#include <LibShared.hpp>
#include <glad/glad.h>
#include <string.h>
#include <math.h>
#include <bit>


using namespace Sce::Pss::Core::Threading;
using namespace Sce::Pss::Core::System;
using namespace Sce::Pss::Core::Metadata;

using namespace Shared::Debug;
using namespace Shared::Windowing;
using namespace Shared::String;
using namespace Shared;

namespace Sce::Pss::Core::Graphics {

	const Vector4 GraphicsContext::g_NullVector = { 0 };
	Vector4 GraphicsContext::g_Vector = { 0 };
	VertexBuffer* GraphicsContext::g_VertexStorage = nullptr;
	int GraphicsContext::g_IndexCount = 0;

	const GLenum GraphicsContext::glEnableModes[0x7] = { GL_SCISSOR_TEST, GL_CULL_FACE, GL_BLEND, GL_DEPTH_TEST,
							                           GL_POLYGON_OFFSET_FILL, GL_STENCIL_TEST, GL_DITHER };
	const GLenum GraphicsContext::glStencilOps[0x8] = { GL_KEEP, GL_ZERO, GL_REPLACE, GL_INVERT,
								                      GL_INCR, GL_DECR, GL_INCR_WRAP, GL_DECR_WRAP };
	const GLenum GraphicsContext::glDepthFuncs[0x8] = { GL_ALWAYS, GL_NEVER, GL_EQUAL, GL_NOTEQUAL, GL_LESS,
								                      GL_GREATER, GL_LEQUAL, GL_GEQUAL };
	const GLenum GraphicsContext::glBlendModes[0x4] = { GL_FUNC_ADD, GL_FUNC_SUBTRACT, GL_FUNC_REVERSE_SUBTRACT, GL_FUNC_ADD };

	const GLenum GraphicsContext::glBlendSFactor[0x10] = { GL_ZERO, GL_ONE, GL_SRC_COLOR, GL_ONE_MINUS_SRC_COLOR, GL_SRC_ALPHA,
									                     GL_ONE_MINUS_SRC_ALPHA, GL_DST_COLOR, GL_ONE_MINUS_DST_COLOR,
									                     GL_DST_ALPHA, GL_ONE_MINUS_DST_ALPHA, GL_SRC_ALPHA_SATURATE,
									                     GL_ZERO, GL_ZERO, GL_ZERO };

	const GLenum GraphicsContext::glBlendDFactor[0x10] = { GL_ZERO, GL_ONE, GL_SRC_COLOR, GL_ONE_MINUS_SRC_COLOR, GL_SRC_ALPHA,
									                     GL_ONE_MINUS_SRC_ALPHA, GL_DST_COLOR, GL_ONE_MINUS_DST_COLOR,
									                     GL_DST_ALPHA, GL_ONE_MINUS_DST_ALPHA, GL_ZERO, GL_ZERO,
									                     GL_ZERO, GL_ZERO, GL_ZERO };
	const GLenum GraphicsContext::glShapeModes[0x8] = { GL_POINTS, GL_LINES, GL_LINE_STRIP, GL_TRIANGLES, GL_TRIANGLE_STRIP, GL_TRIANGLE_FAN, GL_LINE_LOOP, GL_POINTS };
	const GLenum GraphicsContext::glCullModes[0x4] = { GL_BACK, GL_FRONT, GL_BACK, GL_FRONT_AND_BACK };
	const GLenum GraphicsContext::glCullFrontFaceModes[0x2] = { GL_CW, GL_CCW };



	int GraphicsContext::setCurrentObject(ShaderProgram* shaderProgram) {
		int result = PSM_ERROR_NO_ERROR;

		if (shaderProgram != this->currentProgram) {
			// check if the current program is set 
			if (this->currentProgram != nullptr) {
				this->currentProgram->RemoveRef();
			}

			// update the current program
			this->currentProgram = shaderProgram;
			if (shaderProgram != nullptr) {
				shaderProgram->AddRef();
			}

		}

		return result;
	}
	int GraphicsContext::setCurrentObject(FrameBuffer* frameBuffer) {
		int result = PSM_ERROR_NO_ERROR;

		if (frameBuffer != this->currentFrameBuffer) {
			// check if the current frame buffer is set 
			if (this->currentFrameBuffer != nullptr) {
				this->currentFrameBuffer->RemoveRef();
			}

			// update the current frame buffer
			this->currentFrameBuffer = frameBuffer;
			if (frameBuffer != nullptr) {
				frameBuffer->AddRef();
			}

		}

		return result;
	}

	VertexBuffer* GraphicsContext::setVertexStorage(int indexCount, Vector4& vector4)
	{
		if (vector4 == g_NullVector)
			return nullptr;

		int lastIndexCount = 0;
		VertexBuffer* vbuf = g_VertexStorage;

		if (g_VertexStorage != nullptr) {
			lastIndexCount = g_IndexCount;
		}
		else {
			VertexFormat fmt = VertexFormat::Float4;
			vbuf = VertexBuffer::Create(0xFFFF, 0, &fmt, 1, 0, 0);
			g_VertexStorage = vbuf;
			g_IndexCount = 0;
		}

		if (indexCount > lastIndexCount) {
			g_IndexCount = indexCount;

			if (indexCount > 0) {
				g_Vector = vector4;
			}

			vbuf->SetVerticies(reinterpret_cast<float*>(&g_Vector), 0xFFFF0, 0, 0);
			vbuf->UpdateData(this->frameCount);

			return vbuf;
		}
		if (vector4 != g_Vector) {
			g_Vector = vector4;
		}

		return vbuf;
	}

	void GraphicsContext::handleNotifyDataFlags()
	{
		if (updateNotifyDataFlag != GraphicsUpdate::None) {
			updateNotifyDataFlag = GraphicsUpdate::None;

			for (size_t i = 0; i < vertexBuffers.size(); i++) {
				if(vertexBuffers[i] != nullptr) vertexBuffers[i]->UpdateData(this->frameCount);
			}

			this->UpdateHandles(GraphicsUpdate::VertexBuffer);
		}
	}

	void GraphicsContext::clearGraphicsData()
	{
		memset(&graphicsResolution, 0x00, sizeof(GraphicsResolution));
	}

	int GraphicsContext::storeResolution(GraphicsResolution* resolution)
	{
		if (resolution == nullptr
			|| resolution->depthBytes > 4u
			|| resolution->colorBytes > 5u
			|| resolution->unk7 > 4u
			|| resolution->stencilBytes > 3u)
		{
			return PSM_ERROR_INVALID_PARAMETER;
		}

		UNIMPLEMENTED();
	}



	bool GraphicsContext::scePssGraphicsSetup(int width, int height, PixelFormat colorFormat, PixelFormat depthFormat, MultiSampleMode multiSampleMode)
	{

		int vitaWidth = Config::GetScreenWidth();
		int vitaHeight = Config::GetScreenHeight();

		// Get screen width/height
		int screenWidth = PlatformSpecific::GetMetricsX();
		int screenHeight = PlatformSpecific::GetMetricsY();

		// scale to fit screen if it doesnt otherwise ..
		if (screenWidth > 0 && screenHeight > 0 && (vitaWidth > screenWidth || vitaHeight > screenHeight))
		{
			int dpi = vitaWidth * screenHeight;
			if (dpi > vitaHeight * screenWidth)
			{
				int heightScale = (vitaHeight * screenWidth + vitaWidth - 1) / vitaWidth;
				vitaWidth = screenWidth;
				vitaHeight = heightScale;
			}
			else
			{
				int widthScale = (dpi + vitaHeight - 1) / vitaHeight;
				vitaHeight = screenHeight;
				vitaWidth = widthScale;
			}
		}

		graphicsResolution.height = vitaHeight;
		graphicsResolution.width = vitaWidth;
		graphicsResolution.unk7 = 1;

		if (colorFormat != PixelFormat::None) {
			graphicsResolution.colorBytes = 1;
			if (colorFormat != PixelFormat::Rgb565)
				graphicsResolution.colorBytes = 4;
		}


		if (depthFormat != PixelFormat::None)
		{
			graphicsResolution.depthBytes = 2;
			switch (depthFormat)
			{
			case PixelFormat::Depth24:
				graphicsResolution.depthBytes = 3;
			case PixelFormat::Depth16:
			default:
				break;

			case PixelFormat::Depth24Stencil8:
				graphicsResolution.depthBytes = 3;
			case PixelFormat::Depth16Stencil8:
				graphicsResolution.stencilBytes = 2;
				break;
			}
		}

		if (multiSampleMode == MultiSampleMode::Msaa2x)
		{
			graphicsResolution.sampleCoverage = 2;
		}
		else if (multiSampleMode == MultiSampleMode::Msaa4x)
		{
			graphicsResolution.sampleCoverage = 4;
		}


		// check OpenGL version is greater than 2
		int res = PSM_ERROR_NO_ERROR;
		if (res == PSM_ERROR_NO_ERROR) {
			char* glVersion = (char*)glGetString(GL_VERSION);
			if (glVersion != NULL) {
				size_t vptr = 0;
				for (; glVersion[vptr] == 0x00 || (glVersion[vptr] >= '0' && glVersion[vptr] <= '9'); vptr++);
				if (glVersion[vptr] >= '2') return true;
			}

			ExceptionInfo::AddMessage("OpenGL 2.0 or later is required\n");
		}

		clearGraphicsData();
		return res == PSM_ERROR_NO_ERROR;;
	}

	int GraphicsContext::scePssGraphicsGetCurrentResolution(GraphicsResolution* resolution)
	{
		if (resolution == nullptr)
			return PSM_ERROR_INVALID_PARAMETER;

		memcpy(resolution, &graphicsResolution, sizeof(GraphicsResolution));

		return PSM_ERROR_NO_ERROR;
	}

	int GraphicsContext::scePssGraphicsGetResolutionCount(int* resolutionCount)
	{
		if (resolutionCount == nullptr) {
			return PSM_ERROR_INVALID_PARAMETER;
		}

		int numResolutions = 1;

		resolutionCount[0] = 0;
		Logger::Todo("g_resolution_count ?");
		resolutionCount[1] = numResolutions;

		return PSM_ERROR_NO_ERROR;
	}

	int GraphicsContext::scePssGraphicsGetResolution(int i, GraphicsResolution* resolution)
	{

		UNIMPLEMENTED();
		return 0;
	}
	
	int GraphicsContext::Update(GraphicsUpdate update, GraphicsState* state, int* handles) {
		// check if update is not VertexBuffer, Texture, VertexBuffer0, VertexBufferN, Texture0, or TextureN

		if ((update & 0xFFFF0000) != GraphicsUpdate::None)
		{
			// check update is a ShaderProgram
			if ((update & GraphicsUpdate::ShaderProgram) != GraphicsUpdate::None) {
				Logger::Debug("update & GraphicsUpdate::ShaderProgram");

				// Resolve the handle for the new shader program
				ShaderProgram* workingShaderProgram = ShaderProgram::LookupHandle(handles[GraphicsContext::shaderProgramHandleOffset]);
				
				// Set this shader program as the currently active shader program.
				setCurrentObject(workingShaderProgram);
			}

			// check update is a FrameBuffer
			if ((update & GraphicsUpdate::FrameBuffer) != GraphicsUpdate::None) {
				Logger::Debug("update & GraphicsUpdate::FrameBuffer");

				int fbHandle = handles[GraphicsContext::frameBufferHandleOffset];
				// Check this handle is valid ..
				if (FrameBuffer::CheckHandle(fbHandle)) {
					// Resolve the handle for the new shader program
					FrameBuffer* workingFrameBuffer = FrameBuffer::LookupHandle(fbHandle);

					// Set this frame buffer as the currently active frame buffer.
					setCurrentObject(workingFrameBuffer);
				}
				else {
					// Check the current frame buffer is set
					if (this->currentFrameBuffer != nullptr) {
						this->currentFrameBuffer->RemoveRef();

						// unset the current framebuffer.
						this->currentFrameBuffer = nullptr;
					}
				}
			}

			// check update is GraphicsUpdate::VertexBuffer
			if ((update & GraphicsUpdate::VertexBuffer) != GraphicsUpdate::None) {
				Logger::Debug("update & GraphicsUpdate::VertexBuffer");
				int count = ((update & GraphicsUpdate::VertexBufferN) != GraphicsUpdate::None) ? 4 : 1;
				for (int i = 0; i < count; i++) {
					VertexBuffer* newVert = VertexBuffer::LookupHandle(handles[GraphicsContext::vertexBufferHandleOffset + i]);
					VertexBuffer* oldVert = this->vertexBuffers[i];

					if (oldVert == newVert) {
						if (newVert != nullptr && newVert->NeedsUpdateData) {
							this->NotifyUpdateData(GraphicsUpdate::VertexBuffer);
						}
					}
					else {
						if (oldVert != nullptr) {
							oldVert->RemoveRef();
						}

						this->vertexBuffers[i] = newVert;

						if (newVert != nullptr) {
							newVert->AddRef();
							if (newVert->NeedsUpdateData) {
								this->NotifyUpdateData(GraphicsUpdate::VertexBuffer);
							}
						}
					}
				}
			}
		
			// check update is GraphicsUpdate::Texture
			if ((update & GraphicsUpdate::Texture) != GraphicsUpdate::None)
			{
				Logger::Debug("update & GraphicsUpdate::Texture");
				int count = ((update > GraphicsUpdate::None) ? 1 : 8);

				for (int i = 0; i < count; i++) {
					// get the current and previous texture ...
					Texture* newTex = dynamic_cast<Texture*>(PixelBuffer::LookupHandle(handles[GraphicsContext::textureHandleOffset + i]));
					Texture* oldTex = this->textures[i];
					
					// remove previous refernece and add a new reference if its not the same texture, 
					if (newTex != oldTex) {
						if (oldTex != nullptr) {
							oldTex->RemoveRef();
						}

						this->textures[i] = newTex;
						if (newTex != nullptr)
							newTex->AddRef();
					}
				}				
			}

		}

		this->NotifyUpdate(update);
		return this->CheckUpdate(state);
	}

	int GraphicsContext::UpdateHandles(GraphicsUpdate notifyFlag) {
		// check notifyFlag is ShaderProgram .
		if ((notifyFlag & GraphicsUpdate::ShaderProgram) != GraphicsUpdate::None) {
			Logger::Debug("notifyFlag & GraphicsUpdate::ShaderProgram");

			// bind the current program in openGL
			OpenGL::SetShaderProgram(this->currentProgram);

			// set the vertexBuffer notify flag.
			notifyFlag |= GraphicsUpdate::VertexBuffer;
		}

		// check notifyFlag is VertexBuffer
		if ((notifyFlag & GraphicsUpdate::VertexBuffer) != GraphicsUpdate::None) {
			ShaderProgram* program = this->currentProgram;
			
			int numAttributes = 0;
			if (program != nullptr) {
				numAttributes = program->Attributes.size();
			}

			VertexBuffer* vertexBuffer = this->vertexBuffers[0];

			int numStreams = 0;
			if (vertexBuffer != nullptr) {
				numStreams = vertexBuffer->FormatsLength;
			}

			this->indexCount = 0xFFFF;
			this->vertexCount = 0xFFFF;
			int disableMask = 0;
			int enableMask = 1;
			int eFlip = 0;

			OpenGL::SetVertexBuffer(vertexBuffer);

			if (numAttributes > 0) {
				for (int attrib = 0; attrib < numAttributes; attrib++) {
					int stream = program->GetAttributeStream(attrib);
					if (stream >= 0) {
						// set the specified stream ..
						if (stream >= numStreams) {
							for (int strId = 0; strId < 4; strId++) {
								vertexBuffer = this->vertexBuffers[attrib];
								
								if (vertexBuffer != nullptr) {
									numStreams = vertexBuffer->FormatsLength;
									if (stream < numStreams) {
										if (strId > 0) numStreams = 0;
										OpenGL::SetVertexBuffer(vertexBuffer);
										break;
									}
								}

							}
						}
						else {
							VertexFormat format = vertexBuffer->VertexFormats[stream];
							if (format != VertexFormat::None) {

								if (vertexBuffer->InstDivisor) {
									if (this->vertexCount > vertexBuffer->VertexCount)
										this->vertexCount = vertexBuffer->VertexCount;
								}
								else if(this->indexCount > vertexBuffer->VertexCount) {
									this->indexCount = vertexBuffer->VertexCount;
								}

								
								int location = program->GetAttributeLocation(attrib);
								if (location >= 0) {
									int vectorWidth = VertexBuffer::GetFormatVectorWidth(format);
									GLenum formatVectorType = OpenGL::GetVertexFormatType(format);
									GLenum formatVectorNormalized = OpenGL::GetVertexFormatNormalize(format);

									int stride = vertexBuffer->ctx[0].Offset;
									int pointer = vertexBuffer->FormatOffets[stream]; 
									if (vertexBuffer->InstDivisor)
										pointer += stride * this->unk24;

									glVertexAttribPointer(location, vectorWidth, formatVectorType, formatVectorNormalized, stride, (void*)pointer);
									if (HaveExtension(GraphicsExtension::InstancedArrays)) glVertexAttribDivisorEXT(location, vertexBuffer->InstDivisor);
									else ASSERT(vertexBuffer->InstDivisor == 0)

									glEnableVertexAttribArray(location);

									disableMask |= 1 << location;
									eFlip |= enableMask;
								}
							}
						}
					}

					enableMask = std::rotl<uint32_t>(enableMask, 1);
				}
			}
			
			for (int i = 0; i < 4; i++) {
				this->currentVertexBuffer = this->vertexBuffers[i];

				if (this->vertexBuffers[i] != nullptr && this->vertexBuffers[i]->IndexCount != 0) {
					glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, this->vertexBuffers[i]->ctx[1].Reference);
					this->indexCount = this->vertexBuffers[i]->IndexCount;
				}
			}
			
			uint32_t mask = this->disableMask & ~disableMask;
			this->disableMask = disableMask;
			for (int i = 0; mask != 0; mask >>= 1, i++) {
				if((mask & 1) != 0) glDisableVertexAttribArray(i);
			}

			for (int i = 0, bit = ~eFlip & ((1 << numAttributes) - 1); bit != 0; bit >>= 1, i++)
			{
				if ((bit & 1) != 0)
				{
					int location = program->GetAttributeLocation(i);
					if (location >= 0)
					{
						Vector4 value = program->GetAttributeValue(i);

						if (location || (vertexBuffer = setVertexStorage(this->indexCount, value)) == nullptr)
						{
							glVertexAttrib4f(location, value.X, value.Y, value.Z, value.W);
						}
						else
						{
							OpenGL::SetVertexBuffer(vertexBuffer);
							glVertexAttribPointer(0, 4, GL_FLOAT, 0, 0x10u, vertexBuffer->Buffer);
							glEnableVertexAttribArray(0);
						}
					}
				}
			}

		}

		// check notifyFlag is Texture
		if ((notifyFlag & GraphicsUpdate::Texture) != GraphicsUpdate::None) {
			Logger::Debug("notifyFlag & GraphicsUpdate::Texture");

			OpenGL::SetTexture(this->textures[0]);
			for (int slot = 1; slot < 8; slot++) {
				Texture* tex = this->textures[slot];
				glActiveTexture(slot + GL_TEXTURE0);
				GLenum glTextureType = GL_TEXTURE_2D;
				GLenum glHandle = GL_NONE;

				if (tex != nullptr) {
					glTextureType = tex->GLPixelBufferType();
					glHandle = tex->GLHandle;
				}
				
				glBindTexture(glTextureType, glHandle);
			}
			glActiveTexture(GL_TEXTURE0);
		}

		// check notifyFlag is FrameBuffer
		if ((notifyFlag & GraphicsUpdate::FrameBuffer) != GraphicsUpdate::None) {
			Logger::Debug("notifyFlag & GraphicsUpdate::FrameBuffer");

			// bind the framebuffer
			OpenGL::SetFrameBuffer(this->currentFrameBuffer);
			
			// set hasNoFrameBuffer and HasShaderOrNoFrameBuffer flags
			this->hasFrameBuffer = (!this->currentFrameBuffer  || this->currentFrameBuffer->unk12 );
			this->hasShaderOrNoFrameBuffer = (this->currentProgram == nullptr && this->hasFrameBuffer);

		}

		return PSM_ERROR_NO_ERROR;
	}

	int GraphicsContext::Clear(ClearMask mask) {
		if (this->hasFrameBuffer) {
			int glMask = 0;
			if ((mask & ClearMask::Color) != ClearMask::None)
				glMask |= GL_COLOR_BUFFER_BIT;
			if ((mask & ClearMask::Depth) != ClearMask::None)
				glMask |= GL_DEPTH_BUFFER_BIT;
			if ((mask & ClearMask::Stencil) != ClearMask::None)
				glMask |= GL_STENCIL_BUFFER_BIT;

			glClear(glMask);
			return PSM_ERROR_NO_ERROR;
		}
		else {
			ExceptionInfo::AddMessage("Frame buffer is not available\n");
			return PSM_ERROR_COMMON_INVALID_OPERATION;
		}
	}
	
	int GraphicsContext::EndFrame() {
		WindowControl::EndFrame();

		if (Thread::IsMainThread() /* && !endframe_related_ns && endframe_related_0 && endframe_related */) {
			if (this->frameInProgress) {
				this->frameInProgress = false;
			}
			return PSM_ERROR_NO_ERROR;
		}
		else {
			return PSM_ERROR_ERROR;
		}
	}

	int GraphicsContext::BeginFrame() {
		WindowControl::StartFrame();

		if (Thread::IsMainThread() /* || endframe_related_ns || startframe_related || !endframe_related_0 || !endframe_related */) {
			if (this->frameInProgress) {
				this->frameInProgress = false;
			}
		}
		else {
			return PSM_ERROR_ERROR;
		}
		return PSM_ERROR_NO_ERROR;
	}

	int GraphicsContext::SwapBuffers() {
		
		// end the current frame ..
		this->EndFrame();

		// swap buffers ..
		glFlush();
		WindowControl::SwapBuffers();

		// begin a new frame
		this->BeginFrame();
		
		// increment the frame counter
		this->frameCount++;

		if (this->numScreens >= 2) {
			glDisable(GL_SCISSOR_TEST);
			glClearColor(0.0, 0.0, 0.0, 0.0);
			glClear(GL_COLOR_BUFFER_BIT);
			glEnable(GL_SCISSOR_TEST);
			this->NotifyUpdate(GraphicsUpdate::ClearColor | GraphicsUpdate::Scissor | GraphicsUpdate::Enable);
			// this->mscreen_something |= 1;
		}

		double deltaTime = static_cast<double>(minFrameDelta->CalculateDelta());
		if (deltaTime < minFrameDelta->MinDelta()) {
			double maxSleepTime = (1 / 16);
			deltaTime -= maxSleepTime;
			Thread::Sleep(deltaTime);
			minFrameDelta->CalculateDelta();
		}

		return PSM_ERROR_NO_ERROR;
	}

	int GraphicsContext::UpdateState(GraphicsUpdate notifyFlag, GraphicsState* state) {
		// check notify flag is Scissor, Viewport, Depthrange, ClearColor, ClearDepth, or ClearStencil
		if ((notifyFlag & 
			(GraphicsUpdate::Scissor |
			GraphicsUpdate::Viewport |
			GraphicsUpdate::DepthRange |
			GraphicsUpdate::ClearColor |
			GraphicsUpdate::ClearDepth |
			GraphicsUpdate::ClearStencil)) != GraphicsUpdate::None) {

			if ((notifyFlag & GraphicsUpdate::Scissor) != GraphicsUpdate::None) {
				Logger::Debug("notifyFlag & GraphicsUpdate::Scissor");
				glScissor(state->scissor.X, state->scissor.Y, state->scissor.Width, state->scissor.Y);
			}

			if ((notifyFlag & GraphicsUpdate::Viewport) != GraphicsUpdate::None) {
				Logger::Debug("notifyFlag & GraphicsUpdate::Viewport");

				// Set OpenGL viewport,
				// if the width or height is less than 0, then the height/width is set to 0.

				glViewport(
					state->viewport.X,
					state->viewport.Y,
					state->viewport.Width < 0 ? 0 : state->viewport.Width,
					state->viewport.Height < 0 ? 0 : state->viewport.Height);


			}

			if ((notifyFlag & GraphicsUpdate::DepthRange) != GraphicsUpdate::None) {
				Logger::Debug("notifyFlag & GraphicsUpdate::DepthRange");
				// Set OpenGL Depth Range
				
				glDepthRangef(state->depthRange.X, state->depthRange.Y);

			}

			if ((notifyFlag & GraphicsUpdate::ClearColor) != GraphicsUpdate::None) {
				Logger::Debug("notifyFlag & GraphicsUpdate::ClearColor");
				// Set OpenGL Clear Color

				glClearColor(state->clearColor.X, state->clearColor.Y, state->clearColor.Z, state->clearColor.W);
			}

			if ((notifyFlag & GraphicsUpdate::ClearDepth) != GraphicsUpdate::None) {
				Logger::Debug("notifyFlag & GraphicsUpdate::ClearDepth");
				// Set OpenGL Clear Depth

				glClearDepthf(state->clearDepth);
			}

			if ((notifyFlag & GraphicsUpdate::ClearStencil) != GraphicsUpdate::None) {
				Logger::Debug("notifyFlag & GraphicsUpdate::ClearStencil");
				// Set OpenGL Clear Stencil

				glClearStencil(state->clearStencil);
			}

		}
			
		if ((notifyFlag & 0xE000) != GraphicsUpdate::None) { // TODO: work out what 0xE000 is.
			if ((notifyFlag & GraphicsUpdate::ColorMask) != GraphicsUpdate::None) {
				Logger::Debug("notifyFlag & GraphicsUpdate::ColorMask");

				glColorMask(
					(state->colorMask & ColorMask::R) != Sce::Pss::Core::Graphics::ColorMask::None,
					(state->colorMask & ColorMask::G) != Sce::Pss::Core::Graphics::ColorMask::None,
					(state->colorMask & ColorMask::B) != Sce::Pss::Core::Graphics::ColorMask::None,
					(state->colorMask & ColorMask::A) != Sce::Pss::Core::Graphics::ColorMask::None);

			}

			if ((notifyFlag & GraphicsUpdate::LineWidth) != GraphicsUpdate::None) {
				Logger::Debug("notifyFlag & GraphicsUpdate::LineWidth");

				float lnAdd = state->lineWidth + 0.5f;
				float lnFloor = floor(lnAdd);
				float lnBase = 1.0f;
				if (lnFloor >= 1.0f)
				{
					lnBase = lnFloor;
					if (lnFloor > 8.0f)
						lnBase = 8.0f;
				}
				glLineWidth(lnBase);
			}
		}
		
		if ((notifyFlag & (
			GraphicsUpdate::CullFace |
			GraphicsUpdate::BlendFunc |
			GraphicsUpdate::DepthFunc |
			GraphicsUpdate::PolygonOffset |
			GraphicsUpdate::StencilFunc |
			GraphicsUpdate::StencilOp)) != GraphicsUpdate::None) {


			if ((notifyFlag & GraphicsUpdate::CullFace) != GraphicsUpdate::None) {
				Logger::Debug("notifyFlag & GraphicsUpdate::CullFace");
				glCullFace(this->glCullModes[state->cullFace.bits & 3]);
				glFrontFace(this->glCullFrontFaceModes[(state->cullFace.bits >> 8) & 1]);

				if (state->cullFace.bits & 0xFF)
					this->cullFaceBits |= EnableMode::CullFace;
				else
					this->cullFaceBits |= 0xFFFFFFFD;
			}

			if ((notifyFlag & GraphicsUpdate::BlendFunc) != GraphicsUpdate::None) {
				Logger::Debug("notifyFlag & GraphicsUpdate::BlendFunc");
				glBlendEquationSeparate(
					this->glBlendModes[state->blendFuncRgb.bits & 0b11],
					this->glBlendModes[state->blendFuncAlpha.bits & 0b11]);
				glBlendFuncSeparate(
					this->glBlendSFactor[(state->blendFuncRgb.bits >> 8) & 0xF],
					this->glBlendDFactor[(state->blendFuncRgb.bits & 0x0000FFFF) & 0xF],
					this->glBlendSFactor[(state->blendFuncAlpha.bits >> 8) & 0xF],
					this->glBlendDFactor[(state->blendFuncAlpha.bits & 0x0000FFFF) & 0xF]);
			}

			if ((notifyFlag & GraphicsUpdate::DepthFunc) != GraphicsUpdate::None)
			{
				Logger::Debug("notifyFlag & GraphicsUpdate::DepthFunc");
				glDepthFunc(glDepthFuncs[state->depthFunc.bits & 7]);
				glDepthMask((state->depthFunc.bits >> 8) & 0xFF);
			}
			if ((notifyFlag & GraphicsUpdate::PolygonOffset) != GraphicsUpdate::None) {
				Logger::Debug("notifyFlag & GraphicsUpdate::PolygonOffset");
				glPolygonOffset(state->polygonOffset.Factor, state->polygonOffset.Units);
			}
			if ((notifyFlag & GraphicsUpdate::StencilFunc) != GraphicsUpdate::None)
			{
				Logger::Debug("notifyFlag & GraphicsUpdate::StencilFunc");
				
				glStencilFuncSeparate(GL_FRONT, 
									glDepthFuncs[state->stencilFuncFront.bits & 0b111],
									(state->stencilFuncFront.bits >> 8) & 0xFF,
									(state->stencilFuncFront.bits >> 16) & 0xFF
				);

				glStencilFuncSeparate(GL_BACK,
									glDepthFuncs[state->stencilFuncBack.bits & 0b111],
									(state->stencilFuncBack.bits >> 8) & 0xFF,
									(state->stencilFuncBack.bits >> 16) & 0xFF
				);

				glStencilMaskSeparate(GL_FRONT, (state->stencilFuncFront.bits >> 24) & 0xFF);
				glStencilMaskSeparate(GL_BACK, (state->stencilFuncBack.bits >> 24) & 0xFF);

			}
			if ((notifyFlag & GraphicsUpdate::StencilOp) != GraphicsUpdate::None)
			{
				Logger::Debug("notifyFlag & GraphicsUpdate::StencilOp");

				glStencilOpSeparate(
					GL_FRONT,
					glStencilOps[state->stencilOpFront.bits & 0b111],
					glStencilOps[(state->stencilOpFront.bits >> 8) & 0b111],
					glStencilOps[((state->stencilOpFront.bits >> 16) & 0xFFFF) & 0b111]
				);
				glStencilOpSeparate(
					GL_BACK,
					glStencilOps[state->stencilOpBack.bits & 0b111],
					glStencilOps[(state->stencilOpBack.bits >> 8) & 0b111],
					glStencilOps[((state->stencilOpBack.bits >> 16) & 0xFFFF) & 0b111]
				);
			}


		}

		if ((notifyFlag & GraphicsUpdate::Enable) != GraphicsUpdate::None) {
			Logger::Debug("notifyFlag & GraphicsUpdate::Enable");
			EnableMode enableModeToggleFlags = (state->enable & this->cullFaceBits);
			EnableMode enableModeBitlist = (enableModeToggleFlags ^ this->currentEnableModes) & EnableMode::All;
			
			if (this->currentEnableModes == static_cast<EnableMode>(0xFF)) {
				enableModeBitlist = EnableMode::All;
			}

			this->currentEnableModes = enableModeToggleFlags;
			

			for (int i = 0; enableModeBitlist != EnableMode::None; i++) {
				// if there is an enable mode set
				if ((enableModeBitlist & 1) != EnableMode::None) {
					// check if should be enabled or disabled
					if ((enableModeToggleFlags & 1) != EnableMode::None) {
						glEnable(this->glEnableModes[i]);
					}
					else {
						glDisable(this->glEnableModes[i]);
					}
				}

				enableModeToggleFlags = enableModeToggleFlags >> 1;
				enableModeBitlist = enableModeBitlist >> 1;
			};
		}

		return PSM_ERROR_NO_ERROR;
	}

	int GraphicsContext::UpdateMultiScreen(GraphicsUpdate notifyFlag, GraphicsState* state, char unk) {
		UNIMPLEMENTED();
	}

	int GraphicsContext::DrawArrays(DrawMode mode, int first, int count, int repeat)
	{
		handleNotifyDataFlags();
		if (!this->hasShaderOrNoFrameBuffer) {
			ExceptionInfo::AddMessage("Shader program or frame buffer is not available\n");
			return PSM_ERROR_COMMON_INVALID_OPERATION;
		}

		if (mode > (DrawMode::TriangleStrip | DrawMode::LineStrip))
			return PSM_ERROR_COMMON_ARGUMENT;

		if (first >= 0xFFFF || count > 0xFFFF || repeat > 0xFFFF || (first + repeat * count) > this->indexCount)
			return PSM_ERROR_COMMON_ARGUMENT_OUT_OF_RANGE;

		GLenum glMode = glShapeModes[static_cast<int>(mode) & 0b111];

		if (this->currentVertexBuffer != nullptr) {
			if (repeat > 0)
			{
				for(int i = repeat; i != 1; i--)
				{
					glDrawElements(glMode, count, GL_UNSIGNED_SHORT, (void*)((first * sizeof(uint16_t) + count * sizeof(uint16_t) * i)));
				}
			}
			return PSM_ERROR_NO_ERROR;
		}

		if (repeat <= 0)
			return PSM_ERROR_NO_ERROR;

		for (int i = repeat; i >= 0; i--) {
			glDrawArrays(glMode, first, count);
			first += count;
		}

		return PSM_ERROR_NO_ERROR;
	}

	int GraphicsContext::CheckUpdate(GraphicsState* state) {
		GraphicsUpdate notifyFlag = this->updateNotifyFlag;
		int res = PSM_ERROR_NO_ERROR;
		if (this->updateNotifyFlag != GraphicsUpdate::None) {
			this->updateNotifyFlag = GraphicsUpdate::None;

			if ((notifyFlag & 0xFFFF0000) != GraphicsUpdate::None) {
				res = this->UpdateHandles(notifyFlag);
				if (res != PSM_ERROR_NO_ERROR) return res;
			}

			if (notifyFlag != GraphicsUpdate::None) {
				res = this->UpdateState(notifyFlag, state);
				if (res != PSM_ERROR_NO_ERROR) return res;
			}

			if (this->numScreens >= 2) {
				res = this->UpdateMultiScreen(notifyFlag, state, 0);
				if (res != PSM_ERROR_NO_ERROR) return res;
			}
		}

		return res;
	}

	GraphicsUpdate GraphicsContext::NotifyUpdateData(GraphicsUpdate updateDataFlag) {
		this->updateNotifyDataFlag |= updateDataFlag;
		return updateNotifyDataFlag;
	}

	GraphicsUpdate GraphicsContext::NotifyUpdate(GraphicsUpdate updateFlag) {
		this->updateNotifyFlag |= updateFlag;
		return updateFlag;
	}


	GraphicsCapsState& GraphicsContext::GetCaps() {
		return GraphicsContext::UniqueObject()->capsState;
	}

	const char* GraphicsContext::ExtensionToName(GraphicsExtension ext) {
		switch (ext) {
		case GraphicsExtension::None:
			return "GraphicsExtension::None";
		case GraphicsExtension::DepthTexture:
			return "GraphicsExtension::DepthTexture";
		case GraphicsExtension::Texture3D:
			return "GraphicsExtension::Texture3D";
		case GraphicsExtension::TextureNpot:
			return "GraphicsExtension::TextureNpot";
		case GraphicsExtension::TextureFilterAnisotropic:
			return "GraphicsExtension::TextureFilterAnisotropic";
		case GraphicsExtension::Rgb8Rgba8:
			return "GraphicsExtension::Rgb8Rgba8";
		case GraphicsExtension::Depth24:
			return "GraphicsExtension::Depth24";
		case GraphicsExtension::Depth32:
			return "GraphicsExtension::Depth32";
		case GraphicsExtension::PackedDepthStencil:
			return "GraphicsExtension::PackedDepthStencil";
		case GraphicsExtension::VertexHalfFloat:
			return "GraphicsExtension::VertexHalfFloat";
		case GraphicsExtension::Vertex1010102:
			return "GraphicsExtension::Vertex1010102";
		case GraphicsExtension::TextureFloat:
			return "GraphicsExtension::TextureFloat";
		case GraphicsExtension::TextureHalfFloat:
			return "GraphicsExtension::TextureHalfFloat";
		case GraphicsExtension::TextureFloatLinear:
			return "GraphicsExtension::TextureFloatLinear";
		case GraphicsExtension::TextureHalfFloatLinear:
			return "GraphicsExtension::TextureHalfFloatLinear";
		case GraphicsExtension::Texture2101010Rev:
			return "GraphicsExtension::Texture2101010Rev";
		case GraphicsExtension::TextureNPot2DMipMap:
			return "GraphicsExtension::TextureNPot2DMipMap";
		case GraphicsExtension::DrawInstanced:
			return "GraphicsExtension::DrawInstanced";
		case GraphicsExtension::InstancedArrays:
			return "GraphicsExtension::InstancedArrays";
		default:
			return "unknown extension";
		}

	}
	bool GraphicsContext::HaveExtension(GraphicsExtension ext)
	{
		if ((GetCaps().Extension & ext) != GraphicsExtension::None) {
			return true;
		}
		Logger::Warn("You are lacking OpenGL Extension: " + std::string(ExtensionToName(ext)));
		return false;
	}

	bool GraphicsContext::InitDevice(int width, int height, PixelFormat colorFormat, PixelFormat depthFormat, MultiSampleMode multiSampleMode) {
		GraphicsContext::AdjustFormat(colorFormat, depthFormat, multiSampleMode);
		if (scePssGraphicsSetup(width, height, colorFormat, depthFormat, multiSampleMode))
			return true;

		if (colorFormat != PixelFormat::None || depthFormat != PixelFormat::None || multiSampleMode != MultiSampleMode::None)
			return scePssGraphicsSetup(width, height, PixelFormat::None, PixelFormat::None, MultiSampleMode::None);

		return false;
	}

	int GraphicsContext::AdjustFormat(PixelFormat colorFormat, PixelFormat depthFormat, MultiSampleMode multiSampleMode)
	{
		UNIMPLEMENTED();
	}

	int GraphicsContext::CheckDeviceScreen() {
		if (this->numScreens < 0)
			this->numScreens = 0;

		GraphicsResolution resolution;
		scePssGraphicsGetCurrentResolution(&resolution);

		this->Width = resolution.height;
		this->Height = resolution.width;

		if (this->numScreens >= 2) {
			UNIMPLEMENTED_MSG("numScreens >= 2");
		}

		int redBits, greenBits, blueBits, alphaBits, depthBits, stencilBits, samples;

		glGetIntegerv(GL_RED_BITS, &redBits);
		glGetIntegerv(GL_GREEN_BITS, &greenBits);
		glGetIntegerv(GL_BLUE_BITS, &blueBits);
		glGetIntegerv(GL_ALPHA_BITS, &alphaBits);
		glGetIntegerv(GL_DEPTH_BITS, &depthBits);
		glGetIntegerv(GL_STENCIL_BITS, &stencilBits);
		glGetIntegerv(GL_SAMPLES, &samples);


		this->DepthFormat = PixelFormat::None;
		this->SampleMode = MultiSampleMode::None;
		this->ColorFormat = PixelFormat::Rgb565;

		if (redBits >= 8 && greenBits >= 8 && blueBits >= 8 && alphaBits >= 8)
			this->ColorFormat = PixelFormat::Rgba;

		if (depthBits >= 16)
			this->DepthFormat = (stencilBits >= 8) ? PixelFormat::Depth16Stencil8 : PixelFormat::Depth16;
		if (depthBits >= 24)
			this->DepthFormat = (stencilBits >= 8) ? PixelFormat::Depth24Stencil8 : PixelFormat::Depth24;

		this->SampleMode = MultiSampleMode::None;
		if (samples >= 2)
			this->SampleMode = MultiSampleMode::Msaa2x;
		if (samples >= 4)
			this->SampleMode = MultiSampleMode::Msaa4x;


		return samples;
	}

	int GraphicsContext::CheckDeviceCaps()
	{
		memset(&this->capsState, 0x00, sizeof(GraphicsCapsState));

		glGetIntegerv(GL_MAX_VIEWPORT_DIMS, &this->capsState.MaxViewportWidth);
		glGetIntegerv(GL_MAX_TEXTURE_SIZE, &this->capsState.MaxTextureSize);
		glGetIntegerv(GL_MAX_CUBE_MAP_TEXTURE_SIZE, &this->capsState.MaxCubeMapTextureSize);
		glGetIntegerv(GL_MAX_RENDERBUFFER_SIZE, &this->capsState.MaxRenderbufferSize);
		glGetIntegerv(GL_MAX_VERTEX_UNIFORM_VECTORS, &this->capsState.MaxVertexUniformVectors);
		glGetIntegerv(GL_MAX_FRAGMENT_UNIFORM_VECTORS, &this->capsState.MaxFragmentUniformVectors);
		glGetIntegerv(GL_MAX_VERTEX_ATTRIBS, &this->capsState.MaxVertexAttribs);
		glGetIntegerv(GL_MAX_VARYING_VECTORS, &this->capsState.MaxVaryingVectors);
		glGetIntegerv(GL_MAX_COMBINED_TEXTURE_IMAGE_UNITS, &this->capsState.MaxCombinedTextureImageUnits);
		glGetIntegerv(GL_MAX_TEXTURE_IMAGE_UNITS, &this->capsState.MaxTextureImageUnits);
		glGetIntegerv(GL_MAX_VERTEX_TEXTURE_IMAGE_UNITS, &this->capsState.MaxVertexTextureImageUnits);

		glGetFloatv(GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT, &this->capsState.MaxTextureMaxAnisotropy);
		glGetFloatv(GL_ALIASED_LINE_WIDTH_RANGE, &this->capsState.MinAliasedLineWidth);
		glGetFloatv(GL_ALIASED_POINT_SIZE_RANGE, &this->capsState.MinAliasedPointSize);

		CLEAR_GL_ERRORS();

		char* glVendor = (char*)glGetString(GL_VENDOR);
		char* glRenderer = (char*)glGetString(GL_RENDERER);
		char* glVersion = (char*)glGetString(GL_VERSION);
		char* glslVersion = (char*)glGetString(GL_SHADING_LANGUAGE_VERSION);

		Logger::Info("GL Vendor: " + std::string(glVendor));
		Logger::Info("GL Renderer: " + std::string(glRenderer));
		Logger::Info("GL Version: " + std::string(glVersion));
		Logger::Info("GL Shader Language Version: " + std::string(glslVersion));

		char* glExtensions = (char*)glGetString(GL_EXTENSIONS);
		std::vector<std::string> glExtensionList = Format::Split(glExtensions == nullptr ? "" : std::string(glExtensions), " ");

		GraphicsExtension gext = GraphicsExtension::None;
		for (const std::string& extension : glExtensionList) {

			if (extension == "GL_OES_depth_texture")
				gext |= GraphicsExtension::DepthTexture;

			if (extension == "GL_OES_texture_3D")
				gext |= GraphicsExtension::Texture3D;

			if (extension == "GL_OES_texture_npot")
				gext |= GraphicsExtension::TextureNpot;

			if (extension == "GL_EXT_texture_filter_anisotropic")
				gext |= GraphicsExtension::TextureFilterAnisotropic;

			if (extension == "GL_OES_rgb8_rgba8")
				gext |= GraphicsExtension::Rgb8Rgba8;

			if (extension == "GL_OES_depth24")
				gext |= GraphicsExtension::Depth24;

			if (extension == "GL_OES_depth32")
				gext |= GraphicsExtension::Depth32;

			if (extension == "GL_OES_packed_depth_stencil")
				gext |= GraphicsExtension::PackedDepthStencil;

			if (extension == "GL_OES_vertex_half_float")
				gext |= GraphicsExtension::TextureHalfFloat;

			if (extension == "GL_OES_vertex_type_10_10_10_2")
				gext |= GraphicsExtension::Vertex1010102;

			if (extension == "GL_OES_texture_float")
				gext |= GraphicsExtension::TextureFloat;

			if (extension == "GL_OES_texture_float_linear")
				gext |= GraphicsExtension::TextureFloatLinear;

			if (extension == "GL_OES_texture_half_float_linear")
				gext |= GraphicsExtension::TextureHalfFloatLinear;

			if (extension == "GL_EXT_texture_type_2_10_10_10_REV")
				gext |= GraphicsExtension::Texture2101010Rev;

			if (extension == "GL_NV_texture_npot_2D_mipmap")
				gext |= GraphicsExtension::TextureNPot2DMipMap;

			if (extension == "GL_EXT_draw_instanced")
				gext |= GraphicsExtension::DrawInstanced;

			if (extension == "GL_EXT_instanced_arrays")
				gext |= GraphicsExtension::InstancedArrays;

		}

		// set limits

		if (this->capsState.MaxTextureSize > 0x800)
			this->capsState.MaxTextureSize = 0x800;
		if (this->capsState.MaxCubeMapTextureSize > 0x800)
			this->capsState.MaxCubeMapTextureSize = 0x800;
		if (this->capsState.MaxRenderbufferSize > 0x800)
			this->capsState.MaxRenderbufferSize = 0x800;
		if (this->capsState.MaxVertexUniformVectors > 0x80)
			this->capsState.MaxVertexUniformVectors = 0x80;
		if (this->capsState.MaxFragmentUniformVectors > 0x40)
			this->capsState.MaxFragmentUniformVectors = 0x40;
		if (this->capsState.MaxVertexAttribs > 0x8)
			this->capsState.MaxVertexAttribs = 0x8;
		if (this->capsState.MaxVaryingVectors > 0x8)
			this->capsState.MaxVaryingVectors = 0x8;
		if (this->capsState.MaxCombinedTextureImageUnits > 0x8)
			this->capsState.MaxCombinedTextureImageUnits = 0x8;
		if (this->capsState.MaxTextureImageUnits > 0x8)
			this->capsState.MaxTextureImageUnits = 0x8;
		if (this->capsState.MaxVertexTextureImageUnits > 0x0)
			this->capsState.MaxVertexTextureImageUnits = 0x0;
			
		if (this->capsState.MaxAliasedLineWidth > 8.0)
			this->capsState.MaxAliasedLineWidth = 8.0;
		if (this->capsState.MaxAliasedPointSize > 128.0)
			this->capsState.MaxAliasedPointSize = 128.0;

		this->capsState.Extension = (gext & (GraphicsExtension::TextureFilterAnisotropic |
			GraphicsExtension::Rgb8Rgba8 |
			GraphicsExtension::Depth24 |
			GraphicsExtension::PackedDepthStencil |
			GraphicsExtension::VertexHalfFloat |
			GraphicsExtension::TextureHalfFloat |
			GraphicsExtension::TextureHalfFloatLinear |
			GraphicsExtension::TextureNPot2DMipMap |
			GraphicsExtension::DrawInstanced |
			GraphicsExtension::InstancedArrays));

		if (std::string(glRenderer) == "Adreno") {
			this->IsAdreno = true;
		}

		return PSM_ERROR_NO_ERROR;
	}

	int GraphicsContext::LoadIcon()
	{
		// get ptr to AppInfo
		std::vector<uint8_t> icon;
		AppInfo* info = AppInfo::UniqueObject();

		std::string title = info->GetName();

		// read 128x128 icon ...
		if (!info->Icon128x128.Empty()) {
			icon.resize(info->Icon128x128.Length());

			info->Icon128x128.Seek(0);
			info->Icon128x128.Read(icon.data(), icon.size());
		}

		WindowControl::ChangeWindow(title, icon.empty() ? nullptr : icon.data(), icon.empty() ? 0 : icon.size());

		return PSM_ERROR_NO_ERROR;
	}

	GraphicsContext::GraphicsContext(int width, int height, PixelFormat colorFormat, PixelFormat depthFormat, MultiSampleMode multiSampleMode) {

		if (width > 0x800 || height > 0x800) {
			SET_ERROR_AND_RETURN(PSM_ERROR_COMMON_ARGUMENT_OUT_OF_RANGE);
		}

		if (!(PixelBuffer::GetFormatIsValid(colorFormat) && PixelBuffer::GetFormatIsValid(depthFormat) && multiSampleMode <= MultiSampleMode::Msaa4x)) {
			SET_ERROR_AND_RETURN(PSM_ERROR_COMMON_ARGUMENT);
		}


		if (colorFormat != PixelFormat::None && 
			PixelBuffer::GetFormatHasRgb(colorFormat) == false ||
			depthFormat != PixelFormat::None &&
			PixelBuffer::GetFormatHasDepth(depthFormat) == false ||
			PixelBuffer::GetFormatHasHalfFloat(colorFormat) != 0 ||
			PixelBuffer::IsFormatDxt(colorFormat)
		) {
			ExceptionInfo::AddMessage("Unsupported format\n");
			SET_ERROR_AND_RETURN(PSM_ERROR_COMMON_NOT_SUPPORTED);
		}

		if (this->InitDevice(width, height, colorFormat, depthFormat, multiSampleMode)) {
			this->CheckDeviceScreen();
			this->CheckDeviceCaps();
			this->LoadIcon();

		}
		else {
			SET_ERROR_AND_RETURN(PSM_ERROR_GRAPHICS_SYSTEM);
		}

		/*this->Width = width;
		this->Height = height;
		this->ColorFormat = colorFormat;
		this->DepthFormat = depthFormat;
		this->SampleMode = multiSampleMode;
			

		// Set width/height
		if (width == 0)
			this->Width = Shared::Config::GetScreenWidth();
		if (height == 0)
			this->Height = Shared::Config::GetScreenHeight();

		// set depth formats and stuff
		int redBits = 0;
		int greenBits = 0;
		int blueBits = 0;
		int alphaBits = 0;
		int depthBits = 0;
		int stencilBits = 0;
		int glSamples = 0;

		glGetIntegerv(GL_RED_BITS, &redBits);
		glGetIntegerv(GL_GREEN_BITS, &greenBits);
		glGetIntegerv(GL_BLUE_BITS, &blueBits);
		glGetIntegerv(GL_ALPHA_BITS, &alphaBits);
		glGetIntegerv(GL_DEPTH_BITS, &depthBits);
		glGetIntegerv(GL_STENCIL_BITS, &stencilBits);
		glGetIntegerv(GL_SAMPLES, &glSamples);

		if (depthFormat == PixelFormat::None) {
			this->DepthFormat = PixelFormat::None;

			if (depthBits >= 16)
				this->DepthFormat = (stencilBits >= 8) ? PixelFormat::Depth16Stencil8 : PixelFormat::Depth16;
			if (depthBits >= 24)
				this->DepthFormat = (stencilBits >= 8) ? PixelFormat::Depth24Stencil8 : PixelFormat::Depth24;
		}

		if (colorFormat == PixelFormat::None) {
			this->ColorFormat = PixelFormat::Rgb565;
			if (redBits >= 8 && greenBits >= 8 && blueBits >= 8 && alphaBits >= 8)
				this->ColorFormat = PixelFormat::Rgba;
		}

		if (multiSampleMode == MultiSampleMode::None) {
			this->SampleMode = MultiSampleMode::None;
			if (glSamples >= 2)
				this->SampleMode = MultiSampleMode::Msaa2x;
			if (glSamples >= 4)
				this->SampleMode = MultiSampleMode::Msaa4x;
		}

		// Populate capsState

		glGetIntegerv(GL_MAX_VIEWPORT_DIMS, &capsState.MaxViewportWidth);
		glGetIntegerv(GL_MAX_TEXTURE_SIZE, &capsState.MaxTextureSize);
		glGetIntegerv(GL_MAX_CUBE_MAP_TEXTURE_SIZE, &capsState.MaxCubeMapTextureSize);
		glGetIntegerv(GL_MAX_RENDERBUFFER_SIZE, &capsState.MaxRenderbufferSize);
		glGetIntegerv(GL_MAX_VERTEX_UNIFORM_VECTORS, &capsState.MaxVertexUniformVectors);
		glGetIntegerv(GL_MAX_FRAGMENT_UNIFORM_VECTORS, &capsState.MaxFragmentUniformVectors);
		glGetIntegerv(GL_MAX_VERTEX_ATTRIBS, &capsState.MaxVertexAttribs);
		glGetIntegerv(GL_MAX_VARYING_VECTORS, &capsState.MaxVaryingVectors);
		glGetIntegerv(GL_MAX_COMBINED_TEXTURE_IMAGE_UNITS, &capsState.MaxCombinedTextureImageUnits);
		glGetIntegerv(GL_MAX_TEXTURE_IMAGE_UNITS, &capsState.MaxTextureImageUnits);
		glGetIntegerv(GL_MAX_VERTEX_TEXTURE_IMAGE_UNITS, &capsState.MaxVertexTextureImageUnits);

		glGetFloatv(GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT, &capsState.MaxTextureMaxAnisotropy);
		glGetFloatv(GL_ALIASED_LINE_WIDTH_RANGE, &capsState.MinAliasedLineWidth);
		glGetFloatv(GL_ALIASED_POINT_SIZE_RANGE, &capsState.MinAliasedPointSize);

		char* glExtensions = (char*)glGetString(GL_EXTENSIONS);

		std::vector<std::string> extensionList = Format::Split(glExtensions == NULL ? "" : std::string(glExtensions), " ");

		char* glVendor = (char*)glGetString(GL_VENDOR);
		char* glRenderer = (char*)glGetString(GL_RENDERER);
		char* glVersion = (char*)glGetString(GL_VERSION);
		char* glslVersion = (char*)glGetString(GL_SHADING_LANGUAGE_VERSION);

		Logger::Info("GL Vendor: " + std::string(glVendor));
		Logger::Info("GL Renderer: " + std::string(glRenderer));
		Logger::Info("GL Version: " + std::string(glVersion));
		Logger::Info("GL Shader Language Version: " + std::string(glslVersion));


		GraphicsExtension gext = GraphicsExtension::None;
		for (const std::string& extension : extensionList) {

			if (extension == "GL_OES_depth_texture")
				gext |= GraphicsExtension::DepthTexture;

			if (extension == "GL_OES_texture_3D")
				gext |= GraphicsExtension::Texture3D;

			if (extension == "GL_OES_texture_npot")
				gext |= GraphicsExtension::TextureNpot;

			if (extension == "GL_EXT_texture_filter_anisotropic")
				gext |= GraphicsExtension::TextureFilterAnisotropic;

			if (extension == "GL_OES_rgb8_rgba8")
				gext |= GraphicsExtension::Rgb8Rgba8;

			if (extension == "GL_OES_depth24")
				gext |= GraphicsExtension::Depth24;

			if (extension == "GL_OES_depth32")
				gext |= GraphicsExtension::Depth32;

			if (extension == "GL_OES_packed_depth_stencil")
				gext |= GraphicsExtension::PackedDepthStencil;

			if (extension == "GL_OES_vertex_half_float")
				gext |= GraphicsExtension::TextureHalfFloat;

			if (extension == "GL_OES_vertex_type_10_10_10_2")
				gext |= GraphicsExtension::Vertex1010102;

			if (extension == "GL_OES_texture_float")
				gext |= GraphicsExtension::TextureFloat;

			if (extension == "GL_OES_texture_float_linear")
				gext |= GraphicsExtension::TextureFloatLinear;

			if (extension == "GL_OES_texture_half_float_linear")
				gext |= GraphicsExtension::TextureHalfFloatLinear;

			if (extension == "GL_EXT_texture_type_2_10_10_10_REV")
				gext |= GraphicsExtension::Texture2101010Rev;

			if (extension == "GL_NV_texture_npot_2D_mipmap")
				gext |= GraphicsExtension::TextureNPot2DMipMap;

			if (extension == "GL_EXT_draw_instanced")
				gext |= GraphicsExtension::DrawInstanced;

			if (extension == "GL_EXT_instanced_arrays")
				gext |= GraphicsExtension::InstancedArrays;

		}
		if (g_capsState.MaxTextureSize > 0x800)
			g_capsState.MaxTextureSize = 0x800;
		if (g_capsState.MaxCubeMapTextureSize > 0x800)
			g_capsState.MaxCubeMapTextureSize = 0x800;
		if (g_capsState.MaxRenderbufferSize > 0x800)
			g_capsState.MaxRenderbufferSize = 0x800;
		if (g_capsState.MaxVertexUniformVectors > 0x80)
			g_capsState.MaxVertexUniformVectors = 0x80;
		if (g_capsState.MaxFragmentUniformVectors > 0x40)
			g_capsState.MaxFragmentUniformVectors = 0x40;
		if (g_capsState.MaxVertexAttribs > 0x8)
			g_capsState.MaxVertexAttribs = 0x8;
		if (g_capsState.MaxVaryingVectors > 0x8)
			g_capsState.MaxVaryingVectors = 0x8;
		if (g_capsState.MaxCombinedTextureImageUnits > 0x8)
			g_capsState.MaxCombinedTextureImageUnits = 0x8;
		if (g_capsState.MaxTextureImageUnits > 0x8)
			g_capsState.MaxTextureImageUnits = 0x8;
		if (g_capsState.MaxVertexTextureImageUnits > 0x0)
			g_capsState.MaxVertexTextureImageUnits = 0x0;

		if (g_capsState.MaxAliasedLineWidth > 8.0)
			g_capsState.MaxAliasedLineWidth = 8.0;
		if (g_capsState.MaxAliasedPointSize > 128.0)
			g_capsState.MaxAliasedPointSize = 128.0;

		g_capsState.Extension = (gext & (GraphicsExtension::TextureFilterAnisotropic |
										GraphicsExtension::Rgb8Rgba8 | 
										GraphicsExtension::Depth24 | 
										GraphicsExtension::PackedDepthStencil | 
										GraphicsExtension::VertexHalfFloat | 
										GraphicsExtension::TextureHalfFloat | 
										GraphicsExtension::TextureHalfFloatLinear | 
										GraphicsExtension::TextureNPot2DMipMap | 
										GraphicsExtension::DrawInstanced | 
										GraphicsExtension::InstancedArrays));
			
			
		this->minFrameDelta = std::make_unique<DeltaTime>(60);*/

	}

	void GraphicsContext::DeleteGraphicsCtx()
	{
		if (GraphicsContext::UniqueObjectExists()) {
			GraphicsContext* gobj = GraphicsContext::UniqueObject();
			GraphicsContext::Delete(gobj);
			GraphicsContext::MakeLocalObject();

			Handles<ShaderProgram>::DeleteEverything();
			Handles<VertexBuffer>::DeleteEverything();
			Handles<PixelBuffer>::DeleteEverything();
			Handles<FrameBuffer>::DeleteEverything();
		}
	}

	GraphicsContext::~GraphicsContext()
	{
		GraphicsContext::DeleteGraphicsCtx();
	}
}
