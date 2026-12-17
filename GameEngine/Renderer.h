#pragma once
#include "ParrallelPP.h"
#include "Rasterizer.h"
#include "EnvironmentRenderable.h"
#include "WndCreator.hpp"
#include "GdiPP.hpp"

//TODO
// X. Add icons to text formatter
// X. Add fonts to format parser
// X. Remove aspect from render calculation


namespace TerraPGE::Renderer
{
	struct TEXT_PARAMS
	{
		int X = 0;
		int Y = 0;
		int BkMode = 0;
		COLORREF Clr = RGB(0, 0, 0);
		std::string Text = "";


		TEXT_PARAMS(const int x, const int y, const std::string text, COLORREF clr, const int BkMode)
		{
			this->X = x;
			this->Y = y;
			this->Text = text;
			this->Clr = clr;
			this->BkMode = BkMode;
		}
	};

	enum class RenderingBackendType : int
	{
		CPU = 0,
		MULTITHREADED = 1,
		GPU = 2
	};


	static SIZE_T MaxMemoryMB = 0;
	static CPUID CpuId(1);
	static SupportedInstructions SimdInfo = { 0 };
	static int CpuCores = 0;

	static float RenderMeshDepthTime = 0.0f;
	static float DepthLongestRasterization = 0.0f;
	static float ShadowLongestRasterization = 0.0f;
	static float MeshLongestRasterization = 0.0f;
	static float RenderMeshTime = 0.0f;
	static float EnvironmentRendertime = 0.0f;
	static float PresentTime = 0.0f;

	static bool SystemHasBeenProbed;

	static constexpr const char* TPGE_TEXT_COLOR_TOKEN = "\\^c";
	static constexpr const char* TPGE_TEXT_RESET_TOKEN = "\\^r";
	static constexpr const char* TPGE_TEXT_SHIFT_X_TOKEN = "\\^x";
	static constexpr const char* TPGE_TEXT_SHIFT_Y_TOKEN = "\\^y";
	static constexpr const char* TPGE_TEXT_EFFECT_TOKEN = "\\^e";
	static constexpr const char* TPGE_TEXT_NEW_LINE_TOKEN = "\n";
	static constexpr const char* TPGE_TEXT_BK_TOKEN = "\\^b";
	static const std::string FpsStr = "Fps: ";
	static const std::wstring FpsWStr = L"Fps: ";
	static const Vec3 PlaneNormal = { 0.0f, 0.0f, 1.0f };

	static RenderingBackendType CurrBackend = RenderingBackendType::CPU;
	static GdiPP* EngineGdi = nullptr;
	static BrushPP ClearBrush = -1;

	static bool LockCursor = true;
	static bool CursorShow = false;

	static int sx = GetSystemMetrics(SM_CXSCREEN);
	static int sy = GetSystemMetrics(SM_CYSCREEN);
	static int ox = GetSystemMetrics(SM_CXSCREEN);
	static int oy = GetSystemMetrics(SM_CYSCREEN);

	static float* DepthBuffer = DEBUG_NEW float[sx * sy];
	static float* FrameBuffer = DEBUG_NEW float[sx * sy * 3];

	// move out and into ligting objects
	static int ShadowMapHeight = 1024;
	static int ShadowMapWidth = 1024;
	static float* ShadowMap = DEBUG_NEW float[ShadowMapWidth * ShadowMapHeight];

	namespace RenderingUtils
	{
		namespace Profiler
		{
			static int GPUDevCount = 0;
			static std::vector<std::wstring> GPUDevNames = {};
			static std::wstring PrimaryGPUDevName;
			std::string CpuName;

			double GetCpuUsageInfo()
			{
				FILETIME creation, exit, kernel, user;
				GetProcessTimes(GetCurrentProcess(), &creation, &exit, &kernel, &user);

				ULARGE_INTEGER k, u;
				k.LowPart = kernel.dwLowDateTime;
				k.HighPart = kernel.dwHighDateTime;
				u.LowPart = user.dwLowDateTime;
				u.HighPart = user.dwHighDateTime;

				return (k.QuadPart + u.QuadPart) * 100; // FILETIME = 100ns units
			}


			double CalculateCpuUsage(double  cpuTimeDeltaNs, double  wallTimeDeltaNs, int coreCount)
			{
				return (double)cpuTimeDeltaNs / (double)(wallTimeDeltaNs * coreCount) * 100.0;
			}


			SIZE_T GetUsedMemory()
			{
				PROCESS_MEMORY_COUNTERS_EX  Pmc;

				if (GetProcessMemoryInfo(GetCurrentProcess(), (PROCESS_MEMORY_COUNTERS*)&Pmc, sizeof(Pmc)))
					return Pmc.PrivateUsage / 1024 / 1024;

				return 0;
			}


			SIZE_T GetUsedHeap()
			{
				_CrtMemState memState = {};
				_CrtMemCheckpoint(&memState);
				return memState.lTotalCount / 1024 / 1024;
			}


			void GetCpuInfo()
			{
				SYSTEM_INFO SysInf;

				SimdInfo = CpuId.GetSupportedInstructions();
				GetSystemInfo(&SysInf);
				CpuCores = SysInf.dwNumberOfProcessors;
				CpuName = CpuId.GetProcessorName();
			}


			std::wstring GetDevList()
			{
				std::wstring out = L"";
				for (const std::wstring& str : GPUDevNames)
				{
					out += str;
					out += +L", ";
				}

				return out;
			}


			void UpdateSystemInfo()
			{
				GetCpuInfo();

				MEMORYSTATUSEX MemInf;
				DISPLAY_DEVICE DispDev;

				DispDev.cb = sizeof(DispDev);
				MemInf.dwLength = sizeof(MEMORYSTATUSEX);
				int DevIdx = 0;

				if (GlobalMemoryStatusEx(&MemInf))
					MaxMemoryMB = (MemInf.ullTotalPhys / 1024 / 1024);

				if (EnumDisplayDevices(NULL, DevIdx, &DispDev, 0))
				{
					GPUDevNames.push_back(DispDev.DeviceString);
					GPUDevCount++;

					if (DispDev.StateFlags & DISPLAY_DEVICE_PRIMARY_DEVICE)
						PrimaryGPUDevName = DispDev.DeviceString;
				}

			}
		}


		void PrepareLights(LightObject** SceneLights, size_t LightCount)
		{
			// already do this? TODO
			for (int i = 0; i < LightCount; i++)
			{
				LightObject* Light = SceneLights[i];
				Light->Transform.UpdateTransformChain();
				Light->CalcVpMats();
			}
		}


		void BuildRenderQueue(const Renderable** Renderables, int Sz)
		{
			// This is where i can do filtering and checking for transparency and stuff TODO
		}
	
		
		void OpenConsole()
		{
			AllocConsole();

			FILE* fp;
			freopen_s(&fp, "CONOUT$", "w", stdout);
			freopen_s(&fp, "CONOUT$", "w", stderr);
			freopen_s(&fp, "CONIN$", "r", stdin);

			Core::HasOpenConsole = true;
		}
	}


	class RenderingContext
	{
		static SIZE_T MaxMemoryMB;
		static CPUID CpuId;
		static SupportedInstructions SimdInfo;
		static int CpuCores;
		int BackendType = 0;
		static RenderingBackendType CurrBackend;

		RenderingContext(int type)
		{

		}

		public:

		RenderingContext() = delete;

		__inline void  GetSysInfo()
		{
			Renderer::RenderingUtils::Profiler::UpdateSystemInfo();
		}

		virtual RenderingContext CreateType(int type, bool SimdEnabled = false)
		{
			switch (type)
			{
				case (int)RenderingBackendType::CPU:
				{

				}
				case (int)RenderingBackendType::MULTITHREADED:
				{

				}
				case (int)RenderingBackendType::GPU:
				{

				}
				default:
				{
					Core::LogError("[RENDERER]", "Unsupported Rendering backend!", 1);
				}
			}
		}

		virtual RenderingContext CreateBestType(bool PreferQuality)
		{
			if (PreferQuality)
			{

			}
			else
			{

			}
		}
	};


	namespace RenderingCore
	{
		void PrepareRenderingBackend(WndCreator& Wnd)
		{
			Renderer::RenderingUtils::Profiler::UpdateSystemInfo();
			std::stringstream msg;
			Core::LogInfo("[RENDERER]", "Initializing Rendering Backend");
			msg << "[CPU] Name: " << Renderer::RenderingUtils::Profiler::CpuName << std::endl << "[CPU] Cores: " << Renderer::CpuCores << std::endl << "[CPU] " << Renderer::SimdInfo.GetSupportString();
			Core::LogInfo("[RENDERER]", msg.str());

			if (Renderer::SimdInfo.SSE_VER >= 42)
			{
				Core::LogInfo("[RENDERER]", "Detected >= SSE 4.2 Activating SIMD Acceleration");
				//Core::SimdAcceleration = true;
			}
			else
				Core::SimdAcceleration = false;

			msg.str("");
			msg.clear();
			std::wstring GpuDev = Renderer::RenderingUtils::Profiler::GetDevList();
			std::string s(GpuDev.begin(), GpuDev.end());
			msg << "[RENDERER] Other Devices: " << s << std::endl;
			Core::LogInfo("[RENDERER]", msg.str());

			switch (CurrBackend)
			{
				case RenderingBackendType::CPU:
				{
					EngineGdi = new GdiPP(Wnd.Wnd, true);
					sx = Wnd.GetClientArea().Width;
					sy = Wnd.GetClientArea().Height;

					msg.str("");
					msg.clear();
					msg << "[CPU] Created GDI object with WxH: " << Renderer::sx << "x" << Renderer::sy;

					Core::LogInfo("[RENDERER]", msg.str());

					delete[] Renderer::DepthBuffer;
					delete[] Renderer::FrameBuffer;

					// Create depth buffer
					Renderer::DepthBuffer = DEBUG_NEW float[(SIZE_T)(Renderer::sx * Renderer::sy)];
					Renderer::FrameBuffer = DEBUG_NEW float[(SIZE_T)(Renderer::sx * Renderer::sy * 3)];

					// Initial Client Region
					EngineGdi->UpdateClientRgn();
					Core::LogInfo("[RENDERER]", "[CPU] Rendering backend created successfully\n");
					break;
				}
				default:
					Core::LogError("[RENDERER]", "Unsupported Rendering backend!", 1);
			}
		}


		void DeleteRenderingBackend()
		{
			Core::LogInfo("[RENDERER]", "Destroying renderer");

			delete[] DepthBuffer;
			delete[] FrameBuffer;
			delete[] ShadowMap;
		}


		void DispatchRenderingCall()
		{

		}


		// Update screen info
		void UpdateScreenInfo()
		{
			// Update GDI info
			EngineGdi->UpdateClientRgn();

			// Update screen dimenstions
			sx = EngineGdi->ClientRect.right - EngineGdi->ClientRect.left;
			sy = EngineGdi->ClientRect.bottom - EngineGdi->ClientRect.top;

			// Update DepthBuffer
			delete[] DepthBuffer;
			delete[] FrameBuffer;
			DepthBuffer = DEBUG_NEW float[sx * sy];
			DepthBuffer = DEBUG_NEW float[sx * sy * 3];
		}


		void SetClearColor(int BrushIdx)
		{
			ClearBrush = (HBRUSH)GetStockObject(BrushIdx);
		}


		void __inline UpdateCursor(WndCreator& Wnd)
		{
			if (Wnd.HasFocus())
			{
				static POINT Tmp;

				if (LockCursor)
					SetCursorPos(sx / 2, sy / 2);

				if (CursorShow)
					while (ShowCursor(TRUE) < 0) {}
				else
					while (ShowCursor(FALSE) >= 0) {}
			}
		}


		void UpdateWindow(WndCreator& Wnd, MSG* msg)
		{
			Wnd.Input.BeginFrame();

			while (PeekMessageW(msg, NULL, 0, 0, PM_REMOVE))
			{
				// Check Msg
				if (msg->message == WM_QUIT || msg->message == WM_CLOSE || msg->message == WM_DESTROY)
				{
					break;
				}
				else
				{
					TranslateMessage(msg);
					DispatchMessageW(msg);
				}
			}

			UpdateCursor(Wnd);
		}


		// Some sort of way to force backend to implement this
		// Probably this Renderer Becomes a class thats derivable
		void RenderFormattedText(const int& startX, const int& startY, const std::string& str, const COLORREF& InitialColor, const int& BkMode = TRANSPARENT)
		{
			size_t  lastPoint = 0;
			std::vector<TEXT_PARAMS> SubStrs;

			int CurrX = startX;
			int CurrY = startY;
			COLORREF CurrColor = InitialColor;
			int CurrBkMode = BkMode;
			bool RainBowMode = false;
			bool WaveMode = false;

			static float RainbowStep = 0.0f;
			static float RainbowSpeed = 0.25f;
			static float WaveStep = 0.0f;
			static float WaveSpeed = 0.0f;
			static float WavePeriod = 0.0f;
			static float WaveAmplitude = 0.0f;
			int waveOffsetY = 0;

			for (size_t i = 0; i < str.length(); i++)
			{
				if (str.at(i) == '\n')
				{
					SubStrs.push_back(TEXT_PARAMS(CurrX, CurrY, str.substr(lastPoint, i - lastPoint), CurrColor, CurrBkMode));
					CurrY += 20; // TODO Dont hardcode this (ratio?) also (font, size etc)
					CurrX = startX;

					lastPoint = i + 1;
					continue;
				}
				else if (i + 2 < str.length() && str[i] == '\\' && str[i + 1] == '^') 
				{
					int consumed = 0;

					switch (str.at(i+2))
					{
						case 'c':
						{
							// switch color
							int r, g, b;
							int consumed = 0;

							if (sscanf_s(&str[i], "\\^c{%d}{%d}{%d}%n", &r, &g, &b, &consumed) == 3)
							{
								std::string sub = str.substr(lastPoint, i - lastPoint);
								SubStrs.push_back(TEXT_PARAMS(CurrX, CurrY, sub, CurrColor, CurrBkMode));
								CurrX += EngineGdi->MeasureTextWidth(sub.c_str());
								CurrColor = RGB(r, g, b);

								i += consumed - 1;
								lastPoint = i + 1;
								RainBowMode = false;
								continue;
							}
							Core::LogError("[RENDERER]", "Failed to parse token! \\^c", TerraPGE::Core::TPGE_LOG_ERROR_RENDERER_NON_FATAL);
							break;						
						}
						case 'b':
						{
							int bkMode;
							int consumed = 0;

							if (sscanf_s(&str[i], "\\^b{%d}%n", &bkMode, &consumed) == 1)
							{
								std::string sub = str.substr(lastPoint, i - lastPoint);
								SubStrs.push_back(TEXT_PARAMS(CurrX, CurrY, sub, CurrColor, CurrBkMode));
								CurrX += EngineGdi->MeasureTextWidth(sub.c_str());

								i += consumed - 1;
								lastPoint = i + 1;
								CurrBkMode = bkMode;
								continue;
							}
							Core::LogError("[RENDERER]", "Failed to parse token! \\^b", TerraPGE::Core::TPGE_LOG_ERROR_RENDERER_NON_FATAL);
							break;
						}
						case 'x':
						{
							int consumed = 0;
							int offsetX = 0;

							if (sscanf_s(&str[i], "\\^x{%d}%n", &offsetX, &consumed) == 1)
							{
								std::string sub = str.substr(lastPoint, i - lastPoint);
								SubStrs.push_back(TEXT_PARAMS(CurrX, CurrY, sub, CurrColor, CurrBkMode));
								CurrX += EngineGdi->MeasureTextWidth(sub.c_str());

								i += consumed - 1;
								lastPoint = i + 1;
								CurrX += offsetX;
								continue;
							}
						
							Core::LogError("[RENDERER]", "Failed to parse token! \\^x", TerraPGE::Core::TPGE_LOG_ERROR_RENDERER_NON_FATAL);
							break;					
						}
						case 'y':
						{
							int consumed = 0;
							int offsetY = 0;

							if (sscanf_s(&str[i], "\\^y{%d}%n", &offsetY, &consumed) == 1)
							{
								std::string sub = str.substr(lastPoint, i - lastPoint);
								SubStrs.push_back(TEXT_PARAMS(CurrX, CurrY, sub, CurrColor, CurrBkMode));
								CurrX += EngineGdi->MeasureTextWidth(sub.c_str());

								i += consumed - 1;
								lastPoint = i + 1;
								CurrY += offsetY;							
								continue;
							}

							Core::LogError("[RENDERER]", "Failed to parse token! \\^y", TerraPGE::Core::TPGE_LOG_ERROR_RENDERER_NON_FATAL);
							break;
						}
						case 'r':
						{
							int consumed = 3;
							std::string sub = str.substr(lastPoint, i - lastPoint);
							SubStrs.push_back(TEXT_PARAMS(CurrX, CurrY, sub, CurrColor, CurrBkMode));
							CurrX += EngineGdi->MeasureTextWidth(sub.c_str());
							CurrColor = InitialColor;
							RainBowMode = false;
							CurrBkMode = BkMode;

							i += consumed - 1;
							lastPoint = i + 1;
							continue;
							break;
						}
						case 'e':
						{
							char effect[45] = {'\0'};
							float ElapsedTime = 0.0f;
							int consumedParameters = 0;

							if (sscanf_s(&str[i], "\\^e{%[^}]}{%f}%n", effect, (unsigned)_countof(effect), &ElapsedTime, &consumed) == 2)
							{
								if (strcmp(effect, "Rainbow") == 0)
								{
									if (sscanf_s(&str[i+consumed], "{%f}%n", &RainbowSpeed, &consumedParameters) == 1)
									{
										consumed += consumedParameters;
									}

									std::string sub = str.substr(lastPoint, i - lastPoint);
									SubStrs.push_back(TEXT_PARAMS(CurrX, CurrY, sub, CurrColor, CurrBkMode));
									CurrX += EngineGdi->MeasureTextWidth(sub.c_str());

									RainBowMode = true;
									Color c = Color::RainbowColor(RainbowStep);
									RainbowStep += ElapsedTime * RainbowSpeed;
									CurrColor = RGB((int)c.R, (int)c.G, (int)c.B);
								}
								else if(strcmp(effect, "Wave") == 0)
								{
									WaveMode = true;

									std::string sub = str.substr(lastPoint, i - lastPoint);
									SubStrs.push_back(TEXT_PARAMS(CurrX, CurrY, sub, CurrColor, CurrBkMode));
									CurrX += EngineGdi->MeasureTextWidth(sub.c_str());
									WaveStep += ElapsedTime * WaveSpeed;

									if (sscanf_s(&str[i + consumed], "{%f}{%f}{%f}%n", &WaveAmplitude, &WavePeriod, &WaveSpeed, &consumedParameters) == 3)
									{
										consumed += consumedParameters;
									}
								}

								i += consumed - 1;
								lastPoint = i + 1;
								continue;
							}

							Core::LogError("[RENDERER]", "Failed to parse token! \\^e", TerraPGE::Core::TPGE_LOG_ERROR_RENDERER_NON_FATAL);
							break;
						}
						default:
							Core::LogError("[RENDERER]", "Failed to parse token!", TerraPGE::Core::TPGE_LOG_ERROR_RENDERER_NON_FATAL);
							break;
					}
				}
				
				if (RainBowMode)
				{
					Color c = Color::RainbowColor(RainbowStep);
					RainbowStep += 1.0f * RainbowSpeed;
					CurrColor = RGB((int)c.R, (int)c.G, (int)c.B);
				}
				
				if (WaveMode)
				{
					float phase = WaveStep / WavePeriod;
					waveOffsetY = (int)(WaveAmplitude * sinf(phase * 2.0f * PI));

					WaveStep += WaveSpeed;
				}

				if (RainBowMode || WaveMode)
				{
					std::string sub = str.substr(i, 1);

					SubStrs.push_back(TEXT_PARAMS(CurrX, CurrY + waveOffsetY, sub, CurrColor, CurrBkMode));
					CurrX += EngineGdi->MeasureTextWidth(sub.c_str());

					lastPoint = i + 1;
					continue;
				}
			}

			if (lastPoint < str.length())
			{
				std::string sub = str.substr(lastPoint);
				SubStrs.push_back(TEXT_PARAMS(CurrX, CurrY, sub, CurrColor, CurrBkMode));
			}

			for (const TEXT_PARAMS& params : SubStrs)
			{
				if (params.Text.empty())
					continue;

				EngineGdi->DrawStringA(params.X, params.Y, params.Text, params.Clr, params.BkMode);
			}
		}


		// TODO pass buffer params
		void Render3DLine(Camera* Cam, Vec3 Start, Vec3 End, Color Color)
		{
			Vec2 P1;
			Vec2 P2;

			if (Cam->PointToScreen(Start, P1, Renderer::sx, Renderer::sy) && Cam->PointToScreen(End, P2, Renderer::sx, Renderer::sy))
			{
				Renderer::EngineGdi->DrawLine(P1.x, P1.y, P2.x, P2.y, PenPP((int)PenPPStyles::Solid, 2, RGB(Color.R, Color.G, Color.B)));
			}
		}


		void DrawFpsCounter(WndCreator& Wnd, const float& Fps, const SIZE_T CurrMB, double FrameTime, double CpuUsage)
		{
#ifdef UNICODE
			// Draw FPS and some debug info
			std::wstringstream ss;
			ss << std::fixed << std::setprecision(2) << Renderer::FpsWStr << Fps << L" Cpu/Time: " << CpuUsage << L"/" << FrameTime << L" Memory Usage: " << CurrMB << L"/"
				<< Renderer::MaxMemoryMB << L" MB " << (Core::DoMultiThreading ? L"(MultiThreaded)" : L"") << (Core::SimdAcceleration ? L" (SIMD)" : L"");

			//Wnd.SetWndTitle(Str);
			Renderer::EngineGdi->DrawStringW(20, 20, ss.str(), RGB(255, 0, 0), TRANSPARENT);
#endif
#ifndef UNICODE
			std::stringstream ss;
			ss << std::fixed << std::setprecision(2) << Renderer::FpsStr << Fps << " Cpu/Time: " << CpuUsage << "/" << FrameTime << " Memory Usage: " << CurrMB << "/"
				<< Core::MaxMemoryMB << " MB " << (Core::DoMultiThreading ? "(MultiThreaded)" : "") << (Core::SimdAcceleration ? " (SIMD)" : L"");		//Wnd.SetWndTitle(Str);
			EngineGdi.DrawStringA(20, 20, ss.str(), RGB(255, 0, 0), TRANSPARENT);
#endif
		}


		void ClearScreen(bool FullClear = false)
		{
			// clear the screen

			if ((HBRUSH)ClearBrush == (HBRUSH)-1)
			{
				SetClearColor(BLACK_BRUSH);
			}

			if(FullClear)
				Renderer::EngineGdi->Clear();

			std::fill(Renderer::DepthBuffer, Renderer::DepthBuffer + Renderer::sx * Renderer::sy, 1.0f);
			std::fill(Renderer::ShadowMap, Renderer::ShadowMap + Renderer::ShadowMapWidth * Renderer::ShadowMapHeight, 1.0f);
			std::fill(Renderer::FrameBuffer, Renderer::FrameBuffer + (Renderer::sx * Renderer::sy * 3), 0.0f);
		}


		void SwapFrameBuffer(bool Hdr, bool GammaCorrection)
		{
			float hdrMask = Renderer::UseHDR ? 1.0f : 0.0f;
			float gammaMask = Renderer::DoGammaCorrection ? 1.0f : 0.0f;

			for (int i = 0; i < Renderer::sx * Renderer::sy; i++)
			{
				int index = i * 3;
				float* ChannelPtr = Renderer::FrameBuffer + index;

				float Rf, Gf, Bf = 0.0f;
				int R, G, B = 0;

				Rf = ChannelPtr[0];
				Gf = ChannelPtr[1];
				Bf = ChannelPtr[2];

				// this is done to remove branches
				Rf = Rf + hdrMask * ((Rf / (1.0f + Rf)) - Rf);
				Gf = Gf + hdrMask * ((Gf / (1.0f + Gf)) - Gf);
				Bf = Bf + hdrMask * ((Bf / (1.0f + Bf)) - Bf);

				Rf = std::clamp<float>(Rf, 0, 1.0f);
				Gf = std::clamp<float>(Gf, 0, 1.0f);
				Bf = std::clamp<float>(Bf, 0, 1.0f);

				// this is done to remove branches
				float gammaMask = Renderer::DoGammaCorrection ? 1.0f : 0.0f;
				Rf = Rf + gammaMask * (Color::LinearToSRGB_Channel(Rf) - Rf);
				Gf = Gf + gammaMask * (Color::LinearToSRGB_Channel(Gf) - Gf);
				Bf = Bf + gammaMask * (Color::LinearToSRGB_Channel(Bf) - Bf);

				// Final transformation to RGB Space
				R = Rf * 255.0f;
				G = Gf * 255.0f;
				B = Bf * 255.0f;

				int y = i / Renderer::sx;
				int x = i % Renderer::sx;

				// Write to out buffer
				EngineGdi->QuickSetPixel(x, y, RGB(R, G, B));
			}
		}
	}


	namespace ScalarRendering
	{
		// Render function for rendering entire meshes
		// Rendering Pipeline: Recieve call with mesh info including positions & lights sources -> Calc and apply world matrix + normals -> backface culling	
		// -> Clipping + Frustum culling -> Call Draw Triangle from graphics API with shader supplied -> Shader called from triangle routine with pixel info + normals -> SetPixel
		void RenderMesh(Camera* Cam, Renderable* Object, LightObject** SceneLights, size_t LightCount)
		{
			// initialize shader
			CodeTimer Timer;

			ShaderArgs BaseArgs = ShaderArgs();
			Vec3 WorldPos = Cam->Transform.GetWorldPosition();
			Vec3 LDir = Cam->GetLookDirection();
			Matrix* ViewMat = Cam->_GetViewMatrixPtr();
			Matrix* ProjMat = Cam->_GetProjectionMatrixPtr();
			Matrix* WorldMat = Object->Transform._GetWorldMatrixPtr();
			ShaderTypes* shaderType = &Object->SHADER_TYPE;

			TransformedVertexBuffer VertexData = TransformedVertexBuffer(Object->mesh->_VertBuffer);

			BaseArgs.BindUniform<ShaderTypes>(TPGE_SHDR_TYPE_, shaderType);
			BaseArgs.BindUniform<Vec3>(TPGE_SHDR_CAMERA_POS_, &WorldPos);
			BaseArgs.BindUniform<Vec3>(TPGE_SHDR_CAMERA_LDIR_, &LDir);
			BaseArgs.BindUniform<Matrix>(TPGE_SHDR_CAMERA_VIEW_MATRIX_, ViewMat);
			BaseArgs.BindUniform<Matrix>(TPGE_SHDR_CAMERA_PROJ_MATRIX_, ProjMat);
			BaseArgs.BindUniform<Matrix>(TPGE_SHDR_OBJ_MATRIX_, WorldMat);
			BaseArgs.BindUniform<LightObject**>(TPGE_SHDR_LIGHT_OBJECTS_, &SceneLights);
			BaseArgs.BindUniform<size_t>(TPGE_SHDR_LIGHT_COUNT_, &LightCount);
			// Should be marked as varying because it is both an in and an out
			BaseArgs.BindUniform<TransformedVertexBuffer>(TPGE_SHDR_VERTEX_BUFFER, &VertexData);

			// TODO  add sub mesh somewhere here
			BaseArgs.BindUniform<Material>(TPGE_SHDR_MATERIAL_, Object->mesh->SubMeshes[0].material);
			std::vector<Triangle> ClipSpaceTris = VertexShader(VertexData, Cam, Object);

			std::vector<Triangle> Clipped = Renderer::ClipAllTriangles(ClipSpaceTris, VertexData);
			RasterUtils::ProjectToScreenSpace(VertexData, sx, sy);


			for (const Triangle& ToDraw : Clipped)
			{
				// TODO make copy of shader args (non owning)
				ShaderArgs Args = ShaderArgs(BaseArgs);

				//SceneLights, LightCount
				Args.BindUniform<Triangle>(TPGE_SHDR_TRI_, &ToDraw);


				// Calc lighting (only if lighting is applied at a tri level)
				if ((Renderer::DoLighting) && Object->SHADER_TYPE == ShaderTypes::SHADER_TRIANGLE)
				{
					Object->Shader(&Args);
				}

				Timer.Start();
				Renderer::BaryCentricRasterizer(Renderer::FrameBuffer, Renderer::DepthBuffer, Renderer::sx, Renderer::sy, Renderer::ShadowMap, Renderer::ShadowMapWidth, Renderer::ShadowMapHeight, Object->Shader, &Args);
				float RasterTime = Timer.Stop();

				if (MeshLongestRasterization < RasterTime)
					MeshLongestRasterization = RasterTime;

				
				Args.DeleteData();
			}
		}


		void RenderMeshes(Camera* Cam, Renderable** SceneObjects, LightObject** SceneLights, size_t ObjectCount, size_t LightCount /*T&& Shader, const ShaderTypes SHADER_TYPE = ShaderTypes::SHADER_FRAGMENT*/)
		{
			// TODO MultiThread??
			// TODO Allow vertex shaders (:
			// Project and translate object 
			RenderingUtils::PrepareLights(SceneLights, LightCount);

			for (int i = 0; i < ObjectCount; i++)
			{
				RenderMesh(Cam, SceneObjects[i], SceneLights, LightCount);
			}
		}


		void RenderShadowMaps(Renderable** SceneObjects, LightObject** SceneLights, size_t ObjectCount, size_t LightCount, float* Buffer, Camera* Cam = nullptr)
		{
			CodeTimer Timer;
			// camptr is used for culling
			bool HasLight = LightCount >= 1;

			TransformedVertexBuffer WorldData = TransformedVertexBuffer();
			TransformedVertexBuffer Projected = TransformedVertexBuffer();

			for (int objIdx = 0; objIdx < ObjectCount; objIdx++)
			{
				Renderable* Object = SceneObjects[objIdx];

				// Create Copy
				WorldData.CopyFrom(Object->mesh->_VertBuffer);

				RasterUtils::TransformToWorld(WorldData, Object->Transform.GetWorldMatrix());

				Projected.CopyFrom(WorldData);

				// should loop over lights
				if (Renderer::DoShadows && HasLight)
				{
					// TODO Add more maps for supporting more lights
					LightObject* Light = SceneLights[0];

					// 3D Space -> Viewed Space -> Clipped Space
					// TODO add normal calc or switch to vertex shading
					//if (Cam != nullptr && Renderer::ShouldCulltriangle(Proj.Points.Points[0], Proj.FaceNormal, Light->Transform.GetWorldPosition()))
					//	continue;

					if (Light->Type == LightTypes::DirectionalLight)
					{
						const Matrix VpMatrix = Light->VpMatrices[0];
						RasterUtils::TransformToViewSpace(Projected, VpMatrix);

						std::vector<Triangle> Clipped =
							Renderer::ClipAllTriangles(Object->mesh->Triangles, Projected);

						Projected.ApplyPerspectiveDivide();
						Projected.ScaleGeometry(Vec3((float)((Renderer::ShadowMapWidth - 1) * 0.5f), (float)((Renderer::ShadowMapHeight - 1) * 0.5f), 1.0f));
						Projected.TranslateGeometry(Vec3((float)((Renderer::ShadowMapWidth - 1) * 0.5f), (float)((Renderer::ShadowMapHeight - 1) * 0.5f), 0.0f));

						for (const Triangle& Tri : Clipped)
						{
							Timer.Start();
							Renderer::BaryCentricRasterizerDepth(Projected, &Tri, Renderer::ShadowMap, (SIZE_T)Renderer::ShadowMapWidth, (SIZE_T)Renderer::ShadowMapHeight);

							float RasterTime = Timer.Stop();

							if (ShadowLongestRasterization < RasterTime)
								ShadowLongestRasterization = RasterTime;
						}
					}
					else if (Light->Type == LightTypes::PointLight)
					{
						for (int face = 0; face < 6; face++)
						{
							Matrix VpMatrix = SceneLights[0]->VpMatrices[face];
							RasterUtils::TransformToViewSpace(Projected, VpMatrix);

							std::vector<Triangle> Clipped =
								Renderer::ClipAllTriangles(Object->mesh->Triangles, Projected);

							Projected.ApplyPerspectiveDivide();
							Projected.ScaleGeometry(Vec3((float)((Renderer::ShadowMapWidth - 1) * 0.5f), (float)((Renderer::ShadowMapHeight - 1) * 0.5f), 1.0f));
							Projected.TranslateGeometry(Vec3((float)((Renderer::ShadowMapWidth - 1) * 0.5f), (float)((Renderer::ShadowMapHeight - 1) * 0.5f), 0.0f));

							for (const Triangle& Tri : Clipped)
							{
								Timer.Start();
								Renderer::BaryCentricRasterizerDepth(Projected, &Tri, Renderer::ShadowMap, (SIZE_T)Renderer::ShadowMapWidth, (SIZE_T)Renderer::ShadowMapHeight);

								float RasterTime = Timer.Stop();

								if (ShadowLongestRasterization < RasterTime)
									ShadowLongestRasterization = RasterTime;
							}
						}
					}

					Projected.CopyFrom(WorldData);
				}
			}
		}


		void RenderEnvironment(EnvironmentRenderable** Objects, size_t Count)
		{
			//Vertex Shading

			//for (int i = 0; i < Count; i++)
			//{
			//	Objects[i]->;
			//}
		}


		void RenderSkybox(const float* Dst, const int W, const int H, Camera* Cam, EnvironmentRenderable* sky)
		{
			if (sky == nullptr)
				return;

			const Matrix& Proj = Cam->GetProjectionMatrix();
			const Matrix3x3 CamRot = Cam->GetRotationMatrix(); // rotation only
			const float Fov = Cam->GetFov();
			const float Aspect = Cam->GetAspectRatio();

			for (int y = 0; y < H; ++y)
			{
				for (int x = 0; x < W; ++x)
				{
					Color skyColor = sky->Render(x, y, (1.0f / W), (1.0f / H), Fov, Aspect, CamRot);



					Renderer::RenderingCore::SetPixelFrameBuffer(Renderer::FrameBuffer, x, y, Renderer::sx, skyColor.R, skyColor.G, skyColor.B);
				}
			}
		}
	}


	namespace SIMD
	{
		namespace SSE
		{
			static __inline void ApplyHDR(__m128& R, __m128& G, __m128& B, const __m128& HdrMask, const __m128& one)
			{
				R = _mm_add_ps(R, _mm_mul_ps(HdrMask, _mm_sub_ps(_mm_div_ps(R, _mm_add_ps(one, R)), R)));
				G = _mm_add_ps(G, _mm_mul_ps(HdrMask, _mm_sub_ps(_mm_div_ps(G, _mm_add_ps(one, G)), G)));
				B = _mm_add_ps(B, _mm_mul_ps(HdrMask, _mm_sub_ps(_mm_div_ps(B, _mm_add_ps(one, B)), B)));
			}


			static __inline void ApplyGamma(__m128& R, __m128& G, __m128& B, const __m128& GammaMask)
			{
				__m128 Rgamma = R;
				__m128 Ggamma = G;
				__m128 Bgamma = B;

				SIMDUtils::SSE::LinearToSRGB4(Rgamma);
				SIMDUtils::SSE::LinearToSRGB4(Ggamma);
				SIMDUtils::SSE::LinearToSRGB4(Bgamma);

				R = _mm_add_ps(R, _mm_mul_ps(GammaMask, _mm_sub_ps(Rgamma, R)));
				G = _mm_add_ps(G, _mm_mul_ps(GammaMask, _mm_sub_ps(Ggamma, G)));
				B = _mm_add_ps(B, _mm_mul_ps(GammaMask, _mm_sub_ps(Bgamma, B)));
			}

			
			void SwapFrameBufferByChunk(float* Frame, const unsigned __int32 width, const unsigned __int32  y0, const unsigned __int32 y1)
			{
				float hdrMask = Renderer::UseHDR ? 1.0f : 0.0f;

				const __m128 zero = _mm_set1_ps(0.0f);
				const __m128 one = _mm_set1_ps(1.0f);
				const __m128 max1 = _mm_set1_ps(1.0f);
				const __m128 scale = _mm_set1_ps(255.0f);

				const __m128 HdrMask = _mm_set1_ps(hdrMask);
				const __m128 gammaMask = _mm_set1_ps(Renderer::DoGammaCorrection ? 1.0f : 0.0f);

				for (unsigned __int32 y = y0; y < y1; ++y)
				{
					unsigned __int32 rowBase = y * width * 3;
					unsigned __int32 x = 0;

					for (; x+3 < width; x+=4)
					{
						float* ChannelPtr = Frame + rowBase + x * 3;

						__m128 R, G, B;

						SIMDUtils::SSE::LoadRGB4(ChannelPtr, R, G, B);

						ApplyHDR(R, G, B, HdrMask, one);

						SIMDUtils::SSE::ClampRGBFloat4(R, G, B, zero, max1);

						// Gamma
						SIMDUtils::SSE::LinearToSRGB4(R);
						SIMDUtils::SSE::LinearToSRGB4(G);
						SIMDUtils::SSE::LinearToSRGB4(B);

						// Scale
						R = _mm_mul_ps(R, scale);
						G = _mm_mul_ps(G, scale);
						B = _mm_mul_ps(B, scale);

						__m128i r, g, b;
						SIMDUtils::SSE::RGB4ToByte4(R, G, B, r, g, b);

						// Interleave BGR into 12-byte output
						uint8_t* out = Renderer::EngineGdi->GetPixelBuffer() + rowBase + x * 3;
						SIMDUtils::SSE::RGB4StoreBGR4(r, g, b, out);
					}
					for (; x < width; ++x)
					{
						float* ChannelPtr = Frame + rowBase + x * 3;

						float Rf = 0.0f, Gf = 0.0f, Bf = 0.0f;
						int R = 0, G = 0, B = 0;

						Rf = ChannelPtr[0];
						Gf = ChannelPtr[1];
						Bf = ChannelPtr[2];

						Rf = Rf + hdrMask * ((Rf / (1.0f + Rf)) - Rf);
						Gf = Gf + hdrMask * ((Gf / (1.0f + Gf)) - Gf);
						Bf = Bf + hdrMask * ((Bf / (1.0f + Bf)) - Bf);

						Rf = std::clamp<float>(Rf, 0, 1.0f);
						Gf = std::clamp<float>(Gf, 0, 1.0f);
						Bf = std::clamp<float>(Bf, 0, 1.0f);

						if (Renderer::DoGammaCorrection)
						{
							// Gamma Correction
							Rf = Color::LinearToSRGB_Channel(Rf);
							Gf = Color::LinearToSRGB_Channel(Gf);
							Bf = Color::LinearToSRGB_Channel(Bf);
						}

						// Final transformation to RGB Space
						R = (int)(Rf * 255.0f);
						G = (int)(Gf * 255.0f);
						B = (int)(Bf * 255.0f);

						// Write to out buffer
						EngineGdi->QuickSetPixel(x, y, RGB(R, G, B));
					}
				}
			}


			void RenderSkyboxByChunk(EnvironmentRenderable* sky, const Camera* Cam, const uint64_t y0, const uint64_t y1, const uint64_t width, const uint64_t height, const float& Fov, const Matrix& Proj, const Matrix3x3& CamRot)
			{
				const float Aspect = Cam->GetAspectRatio();

				for (uint64_t y = y0; y < y1; ++y)
				{
					for (uint64_t x = 0; x + 4 <= width; x += 4) 
					{
						Color skyColor = sky->Render(x, y, (1.0f / width), (1.0f / height), Fov, Aspect, CamRot);

						Renderer::RenderingCore::SetPixelFrameBuffer(Renderer::FrameBuffer, x, y, width, skyColor.R, skyColor.G, skyColor.B);
					}
				}
			}


			void SwapFrameBuffer(float* Src, const int& Width, const int& Height, unsigned __int8* OutBuffer, const bool Hdr, const bool GammaCorrection)
			{
				const int pixelCount = Width * Height;
				const float hdrMask = Renderer::UseHDR ? 1.0f : 0.0f;
				const float gammaMask = Renderer::DoGammaCorrection ? 1.0f : 0.0f;


				const __m128 zero = _mm_set1_ps(0.0f);
				const __m128 one = _mm_set1_ps(1.0f);
				const __m128 max1 = _mm_set1_ps(1.0f);
				const __m128 scale = _mm_set1_ps(255.0f);

				const __m128 HdrMask = _mm_set1_ps(hdrMask ? 1.0f : 0.0f);
				const __m128 GammaMask = _mm_set1_ps(gammaMask ? 1.0f : 0.0f);

				int i = 0;
				for (; i <= pixelCount - 4; i += 4)
				{
					float* src = Src + i * 3;

					__m128 R, G, B;

					// Load 12 floats (4 pixels)
					SIMDUtils::SSE::LoadRGB4(src, R, G, B);

					// HDR
					ApplyHDR(R, G, B, HdrMask, one);

					SIMDUtils::SSE::ClampRGBFloat4(R, G, B, zero, max1);

					// Gamma
					ApplyGamma(R, G, B, GammaMask);

					// Scale
					R = _mm_mul_ps(R, scale);
					G = _mm_mul_ps(G, scale);
					B = _mm_mul_ps(B, scale);

					__m128i r, g, b;
					SIMDUtils::SSE::RGB4ToByte4(R, G, B, r, g, b);

					// Interleave BGR into 12-byte output
					uint8_t* out = OutBuffer + i * 3;
					SIMDUtils::SSE::RGB4StoreBGR4(r, g, b, out);
				}

				for (; i < pixelCount; ++i)
				{
					int index = i * 3;
					float* ChannelPtr = Src + index;

					float Rf, Gf, Bf = 0.0f;
					int R, G, B = 0;

					Rf = ChannelPtr[0];
					Gf = ChannelPtr[1];
					Bf = ChannelPtr[2];

					// this is done to remove branches
					Rf = Rf + hdrMask * ((Rf / (1.0f + Rf)) - Rf);
					Gf = Gf + hdrMask * ((Gf / (1.0f + Gf)) - Gf);
					Bf = Bf + hdrMask * ((Bf / (1.0f + Bf)) - Bf);

					Rf = std::clamp<float>(Rf, 0, 1.0f);
					Gf = std::clamp<float>(Gf, 0, 1.0f);
					Bf = std::clamp<float>(Bf, 0, 1.0f);

					// this is done to remove branches
					Rf = Rf + gammaMask * (Color::LinearToSRGB_Channel(Rf) - Rf);
					Gf = Gf + gammaMask * (Color::LinearToSRGB_Channel(Gf) - Gf);
					Bf = Bf + gammaMask * (Color::LinearToSRGB_Channel(Bf) - Bf);

					R = (int)(Rf * 255.0f);
					G = (int)(Gf * 255.0f);
					B = (int)(Bf * 255.0f);

					int y = i / Renderer::sx;
					int x = i % Renderer::sx;

					EngineGdi->QuickSetPixel(x, y, RGB(R, G, B));
				}
			}
		}


		namespace AVX
		{
			static __inline void ApplyHDR(__m256& R, __m256& G, __m256& B, const __m256& HdrMask, const __m256& one)
			{
				R = _mm256_add_ps(R, _mm256_mul_ps(HdrMask, _mm256_sub_ps(_mm256_div_ps(R, _mm256_add_ps(one, R)), R)));
				G = _mm256_add_ps(G, _mm256_mul_ps(HdrMask, _mm256_sub_ps(_mm256_div_ps(G, _mm256_add_ps(one, G)), G)));
				B = _mm256_add_ps(B, _mm256_mul_ps(HdrMask, _mm256_sub_ps(_mm256_div_ps(B, _mm256_add_ps(one, B)), B)));
			}


			static __inline void ApplyGamma(__m256& R, __m256& G, __m256& B, const __m256& GammaMask)
			{
				__m256 Rgamma = R;
				__m256 Ggamma = G;
				__m256 Bgamma = B;

				SIMDUtils::AVX::LinearToSRGB8(Rgamma);
				SIMDUtils::AVX::LinearToSRGB8(Ggamma);
				SIMDUtils::AVX::LinearToSRGB8(Bgamma);

				R = _mm256_add_ps(R, _mm256_mul_ps(GammaMask, _mm256_sub_ps(Rgamma, R)));
				G = _mm256_add_ps(G, _mm256_mul_ps(GammaMask, _mm256_sub_ps(Ggamma, G)));
				B = _mm256_add_ps(B, _mm256_mul_ps(GammaMask, _mm256_sub_ps(Bgamma, B)));
			}


			void SwapFrameBuffer(float* Src, const int& Width, const int& Height, unsigned __int8* OutBuffer, const bool Hdr, const bool GammaCorrection)
			{
				const int pixelCount = Width * Height;
				const float hdrMask = Renderer::UseHDR ? 1.0f : 0.0f;
				const float gammaMask = Renderer::DoGammaCorrection ? 1.0f : 0.0f;


				const __m256 zero = _mm256_set1_ps(0.0f);
				const __m256 one = _mm256_set1_ps(1.0f);
				const __m256 max1 = _mm256_set1_ps(1.0f);
				const __m256 scale = _mm256_set1_ps(255.0f);

				const __m256 HdrMask = _mm256_set1_ps(hdrMask ? 1.0f : 0.0f);
				const __m256 GammaMask = _mm256_set1_ps(gammaMask ? 1.0f : 0.0f);

				int i = 0;
				for (; i <= pixelCount - 8; i += 8)
				{
					float* src = Src + i * 3;

					__m256 R, G, B;

					// Load 12 floats (4 pixels)
					SIMDUtils::AVX::LoadRGB8(src, R, G, B);

					// HDR
					ApplyHDR(R, G, B, HdrMask, one);

					SIMDUtils::AVX::ClampRGBFloat8(R, G, B, zero, max1);

					// Gamma
					ApplyGamma(R, G, B, GammaMask);

					// Scale
					R = _mm256_mul_ps(R, scale);
					G = _mm256_mul_ps(G, scale);
					B = _mm256_mul_ps(B, scale);

					__m256i r, g, b;
					SIMDUtils::AVX::RGB8ToByte8(R, G, B, r, g, b);

					// Interleave BGR into 12-byte output
					uint8_t* out = OutBuffer + i * 3;
					SIMDUtils::AVX::RGB8StoreBGR8(r, g, b, out);
				}

				for (; i < pixelCount; ++i)
				{
					int index = i * 3;
					float* ChannelPtr = Src + index;

					float Rf, Gf, Bf = 0.0f;
					int R, G, B = 0;

					Rf = ChannelPtr[0];
					Gf = ChannelPtr[1];
					Bf = ChannelPtr[2];

					// this is done to remove branches
					Rf = Rf + hdrMask * ((Rf / (1.0f + Rf)) - Rf);
					Gf = Gf + hdrMask * ((Gf / (1.0f + Gf)) - Gf);
					Bf = Bf + hdrMask * ((Bf / (1.0f + Bf)) - Bf);

					Rf = std::clamp<float>(Rf, 0, 1.0f);
					Gf = std::clamp<float>(Gf, 0, 1.0f);
					Bf = std::clamp<float>(Bf, 0, 1.0f);

					// this is done to remove branches
					Rf = Rf + gammaMask * (Color::LinearToSRGB_Channel(Rf) - Rf);
					Gf = Gf + gammaMask * (Color::LinearToSRGB_Channel(Gf) - Gf);
					Bf = Bf + gammaMask * (Color::LinearToSRGB_Channel(Bf) - Bf);

					R = (int)(Rf * 255.0f);
					G = (int)(Gf * 255.0f);
					B = (int)(Bf * 255.0f);

					int y = i / Renderer::sx;
					int x = i % Renderer::sx;

					EngineGdi->QuickSetPixel(x, y, RGB(R, G, B));
				}
			}
		

			void SwapFrameBufferByChunk(float* Frame, const unsigned __int32 width, const unsigned __int32  y0, const unsigned __int32 y1)
			{
				float hdrMask = Renderer::UseHDR ? 1.0f : 0.0f;

				const __m256 zero = _mm256_set1_ps(0.0f);
				const __m256 one = _mm256_set1_ps(1.0f);
				const __m256 max1 = _mm256_set1_ps(1.0f);
				const __m256 scale = _mm256_set1_ps(255.0f);

				const __m256 HdrMask = _mm256_set1_ps(hdrMask);
				const __m256 gammaMask = _mm256_set1_ps(Renderer::DoGammaCorrection ? 1.0f : 0.0f);

				for (unsigned __int32 y = y0; y < y1; ++y)
				{
					unsigned __int32 rowBase = y * width * 3;
					unsigned __int32 x = 0;

					for (; x + 7 < width; x += 8)
					{
						float* ChannelPtr = Frame + rowBase + x * 3;

						__m256 R, G, B;

						SIMDUtils::AVX::LoadRGB8(ChannelPtr, R, G, B);

						ApplyHDR(R, G, B, HdrMask, one);

						SIMDUtils::AVX::ClampRGBFloat8(R, G, B, zero, max1);

						// Gamma
						SIMDUtils::AVX::LinearToSRGB8(R);
						SIMDUtils::AVX::LinearToSRGB8(G);
						SIMDUtils::AVX::LinearToSRGB8(B);

						// Scale
						R = _mm256_mul_ps(R, scale);
						G = _mm256_mul_ps(G, scale);
						B = _mm256_mul_ps(B, scale);

						__m256i r, g, b;
						SIMDUtils::AVX::RGB8ToByte8(R, G, B, r, g, b);

						// Interleave BGR into 12-byte output
						uint8_t* out = Renderer::EngineGdi->GetPixelBuffer() + rowBase + x * 3;
						SIMDUtils::AVX::RGB8StoreBGR8(r, g, b, out);
					}
					for (; x < width; ++x)
					{
						float* ChannelPtr = Frame + rowBase + x * 3;

						float Rf = 0.0f, Gf = 0.0f, Bf = 0.0f;
						int R = 0, G = 0, B = 0;

						Rf = ChannelPtr[0];
						Gf = ChannelPtr[1];
						Bf = ChannelPtr[2];

						Rf = Rf + hdrMask * ((Rf / (1.0f + Rf)) - Rf);
						Gf = Gf + hdrMask * ((Gf / (1.0f + Gf)) - Gf);
						Bf = Bf + hdrMask * ((Bf / (1.0f + Bf)) - Bf);

						Rf = std::clamp<float>(Rf, 0, 1.0f);
						Gf = std::clamp<float>(Gf, 0, 1.0f);
						Bf = std::clamp<float>(Bf, 0, 1.0f);

						if (Renderer::DoGammaCorrection)
						{
							// Gamma Correction
							Rf = Color::LinearToSRGB_Channel(Rf);
							Gf = Color::LinearToSRGB_Channel(Gf);
							Bf = Color::LinearToSRGB_Channel(Bf);
						}

						// Final transformation to RGB Space
						R = (int)(Rf * 255.0f);
						G = (int)(Gf * 255.0f);
						B = (int)(Bf * 255.0f);

						// Write to out buffer
						EngineGdi->QuickSetPixel(x, y, RGB(R, G, B));
					}
				}
			}


			void RenderSkyboxByChunk(EnvironmentRenderable* sky, const Camera* Cam, const uint64_t y0, const uint64_t y1, const uint64_t width, const uint64_t height, const float& Fov, const Matrix& Proj, const Matrix3x3& CamRot)
			{
				const float Aspect = Cam->GetAspectRatio();

				for (uint64_t y = y0; y < y1; ++y)
				{
					for (uint64_t x = 0; x + 3 < width; x += 3)
					{
						Color skyColor = sky->Render(x, y, (1.0f/width), (1.0f / height), Fov, Aspect, CamRot);

						Renderer::RenderingCore::SetPixelFrameBuffer(Renderer::FrameBuffer, x, y, width, skyColor.R, skyColor.G, skyColor.B);
					}
				}
			}
		}


		__inline void RenderSkyboxByChunk(EnvironmentRenderable* sky, const Camera* Cam, const uint64_t y0, const uint64_t y1, const uint64_t width, const uint64_t height, const float& Fov, const Matrix& Proj, const Matrix3x3& CamRot)
		{
			if (SimdInfo.AVX2)
				AVX::RenderSkyboxByChunk(sky, Cam, y0, y1, width, height, Fov, Proj, CamRot);
			else
				SSE::RenderSkyboxByChunk(sky, Cam, y0, y1, width, height, Fov, Proj, CamRot);
		}


		inline void RenderSkybox(EnvironmentRenderable* sky, Camera* Cam, const uint64_t width, const uint64_t height)
		{
			const float Fov = Cam->GetFov();
			const Matrix Proj = Cam->GetProjectionMatrix();
			const Matrix3x3 CamRot = Cam->GetRotationMatrix();

			// for loop
			const uint64_t chunkCount = std::thread::hardware_concurrency();
			const uint64_t rowsPerChunk = (height + chunkCount - 1) / chunkCount;

			for (uint64_t chunk = 0; chunk < chunkCount; ++chunk)
			{
				const uint64_t y0 = chunk * rowsPerChunk;
				const uint64_t y1 = std::min<uint64_t>(y0 + rowsPerChunk, height);

				if (y0 >= y1)
					continue;

				SIMD::RenderSkyboxByChunk(sky, Cam, y0, y1, width, height, Fov, Proj, CamRot);
			}
		}


		void RenderMesh(Camera* Cam, Renderable* Object, LightObject** SceneLights, size_t LightCount)
		{
			// initialize shader
			ShaderArgs BaseArgs = ShaderArgs();
			Vec3 WorldPos = Cam->Transform.GetWorldPosition();
			Vec3 LDir = Cam->GetLookDirection();
			Matrix* ViewMat = Cam->_GetViewMatrixPtr();
			Matrix* ProjMat = Cam->_GetProjectionMatrixPtr();
			Matrix* WorldMat = Object->Transform._GetWorldMatrixPtr();

			TransformedVertexBuffer VertexData = TransformedVertexBuffer(Object->mesh->_VertBuffer);

			BaseArgs.BindUniform<ShaderTypes>(TPGE_SHDR_TYPE_, (ShaderTypes*)(&Object->SHADER_TYPE));
			BaseArgs.BindUniform<Vec3>(TPGE_SHDR_CAMERA_POS_, &WorldPos);
			BaseArgs.BindUniform<Vec3>(TPGE_SHDR_CAMERA_LDIR_, &LDir);
			BaseArgs.BindUniform<Matrix>(TPGE_SHDR_CAMERA_VIEW_MATRIX_, ViewMat);
			BaseArgs.BindUniform<Matrix>(TPGE_SHDR_CAMERA_PROJ_MATRIX_, ProjMat);
			BaseArgs.BindUniform<Matrix>(TPGE_SHDR_OBJ_MATRIX_, WorldMat);
			BaseArgs.BindUniform<LightObject**>(TPGE_SHDR_LIGHT_OBJECTS_, &SceneLights);
			BaseArgs.BindUniform<size_t>(TPGE_SHDR_LIGHT_COUNT_, &LightCount);
			BaseArgs.BindUniform<TransformedVertexBuffer>(TPGE_SHDR_VERTEX_BUFFER, &VertexData);

			//   add sub mesh somewhere here
			BaseArgs.BindUniform<Material>(TPGE_SHDR_MATERIAL_, Object->mesh->SubMeshes[0].material);
			std::vector<Triangle> ClipSpaceTris = VertexShader_SIMD_SSE(VertexData, Cam, Object);
			std::vector<Triangle> Clipped = Renderer::ClipAllTriangles(ClipSpaceTris, VertexData);
			RasterUtils::ProjectToScreenSpace(VertexData, sx, sy);


			for (const Triangle& ToDraw : Clipped)
			{
				// TODO make copy of shader args (non owning)
				ShaderArgs Args = ShaderArgs(BaseArgs);

				//SceneLights, LightCount
				BaseArgs.BindUniform<Triangle>(TPGE_SHDR_TRI_, &ToDraw);


				// Calc lighting (only if lighting is applied at a tri level)
				if ((Renderer::DoLighting) && Object->SHADER_TYPE == ShaderTypes::SHADER_TRIANGLE)
				{
					Object->Shader(&Args);
				}

				Renderer::BaryCentricRasterizer(Renderer::FrameBuffer, Renderer::DepthBuffer, Renderer::sx, Renderer::sy, Renderer::ShadowMap, Renderer::ShadowMapWidth, Renderer::ShadowMapHeight, Object->Shader, &Args);
				Args.DeleteData();
			}
		}


		// Render function for rendering entire meshes
		// Rendering Pipeline: Recieve call with mesh info including positions & lights sources -> Calc and apply world matrix + normals -> backface culling	
		// -> Clipping + Frustum culling -> Call Draw Triangle from graphics API with shader supplied -> Shader called from triangle routine with pixel info + normals -> SetPixel
		void RenderMeshes(Camera* Cam, Renderable** SceneObjects, LightObject** SceneLights, size_t ObjectCount, size_t LightCount /*T&& Shader, const ShaderTypes SHADER_TYPE = ShaderTypes::SHADER_FRAGMENT*/)
		{
			// TODO MultiThread??
			// TODO Allow vertex shaders (:
			// Project and translate object 
			RenderingUtils::PrepareLights(SceneLights, LightCount);

			for (int i = 0; i < ObjectCount; i++)
			{
				TerraPGE::Renderer::SIMD::RenderMesh(Cam, SceneObjects[i], SceneLights, LightCount);
			}
		}


		void RenderShadowMaps(Renderable** SceneObjects, LightObject** SceneLights, size_t ObjectCount, size_t LightCount, float* Buffer, Camera* Cam = nullptr)
		{
			// camptr is used for culling
			bool HasLight = LightCount >= 1;

			for (int objIdx = 0; objIdx < ObjectCount; objIdx++)
			{
				Renderable* Object = SceneObjects[objIdx];

				// Create Copy
				TransformedVertexBuffer WorldData = TransformedVertexBuffer(Object->mesh->_VertBuffer);
				RasterUtils::TransformToWorldSSE(WorldData, Object->Transform.GetWorldMatrix());

				// should loop over lights
				if (Renderer::DoShadows && HasLight)
				{
					// TODO Add more maps for supporting more lights
					LightObject* Light = SceneLights[0];
					// 3D Space -> Viewed Space -> Clipped Space

					TransformedVertexBuffer Projected = TransformedVertexBuffer(WorldData);

					// TODO add normal calc or switch to vertex shading
					//if (Cam != nullptr && Renderer::ShouldCulltriangle(Proj.Points.Points[0], Proj.FaceNormal, Light->Transform.GetWorldPosition()))
					//	continue;

					if (Light->Type == LightTypes::DirectionalLight)
					{
						const Matrix VpMatrix = Light->VpMatrices[0];
						RasterUtils::TransformToViewSpaceSSE(Projected, VpMatrix);
						Projected.ApplyPerspectiveDivideSSE();
						Projected.ScaleGeometrySSE(Vec3((float)((Renderer::ShadowMapWidth - 1) * 0.5f), (float)((Renderer::ShadowMapHeight - 1) * 0.5f), 1.0f));
						Projected.TranslateGeometrySSE(Vec3((float)((Renderer::ShadowMapWidth - 1) * 0.5f), (float)((Renderer::ShadowMapHeight - 1) * 0.5f), 0.0f));

						for (const Triangle& Tri : Object->mesh->Triangles)
						{
							Renderer::BaryCentricRasterizerDepth(Projected, &Tri, Renderer::ShadowMap, (SIZE_T)Renderer::ShadowMapWidth, (SIZE_T)Renderer::ShadowMapHeight);
						}
					}
					else if (Light->Type == LightTypes::PointLight)
					{
						for (int face = 0; face < 6; face++)
						{
							Matrix VpMatrix = SceneLights[0]->VpMatrices[face];
							RasterUtils::TransformToViewSpaceSSE(Projected, VpMatrix);

							for (const Triangle& Tri : Object->mesh->Triangles)
							{
								Renderer::BaryCentricRasterizerDepth(Projected, &Tri, Renderer::ShadowMap, (SIZE_T)Renderer::ShadowMapWidth, (SIZE_T)Renderer::ShadowMapHeight);
							}
						}

						TransformedVertexBuffer Projected = TransformedVertexBuffer(WorldData);
					}
				}
			}
		}


		void RenderScene(Camera* Cam, Renderable** SceneObjects, LightObject** SceneLights, size_t ObjectCount, size_t LightCount, EnvironmentRenderable* Skybox = nullptr)
		{
			if (SimdInfo.AVX2)
			{
				CodeTimer Timer;
				Timer.Start();
				Renderer::ScalarRendering::RenderSkybox(Renderer::FrameBuffer, Renderer::sx, Renderer::sy, Cam, Skybox);
				float t = Timer.Stop();
				Renderer::EnvironmentRendertime = t;

				// multithreaded version not worth it
				Timer.Start();
				RenderShadowMaps(SceneObjects, SceneLights, ObjectCount, LightCount, Renderer::ShadowMap);
				t = Timer.Stop();
				Renderer::RenderMeshDepthTime = t;

				Timer.Start();
				RenderMeshes(Cam, SceneObjects, SceneLights, ObjectCount, LightCount);
				t = Timer.Stop();
				Renderer::RenderMeshTime = t;

				Timer.Start();
				Renderer::SIMD::AVX::SwapFrameBuffer(Renderer::FrameBuffer, Renderer::sx, Renderer::sy, Renderer::EngineGdi->GetPixelBuffer(), Renderer::UseHDR, Renderer::DoGammaCorrection);
				Renderer::EngineGdi->SetNeedsPixelsRedrawn();
				t = Timer.Stop();
				Renderer::PresentTime = t;
			}
			else
			{
				CodeTimer Timer;

				Timer.Start();
				Renderer::ScalarRendering::RenderSkybox(Renderer::FrameBuffer, Renderer::sx, Renderer::sy, Cam, Skybox);
				float t = Timer.Stop();
				Renderer::EnvironmentRendertime = t;

				// multithreaded version not worth it
				Timer.Start();
				RenderShadowMaps(SceneObjects, SceneLights, ObjectCount, LightCount, Renderer::ShadowMap);
				t = Timer.Stop();
				Renderer::RenderMeshDepthTime = t;

				Timer.Start();
				RenderMeshes(Cam, SceneObjects, SceneLights, ObjectCount, LightCount);
				t = Timer.Stop();
				Renderer::RenderMeshTime = t;
				//Renderer::RenderEnvironment();

				Timer.Start();
				Renderer::SIMD::SSE::SwapFrameBuffer(Renderer::FrameBuffer, Renderer::sx, Renderer::sy, Renderer::EngineGdi->GetPixelBuffer(), Renderer::UseHDR, Renderer::DoGammaCorrection);
				Renderer::EngineGdi->SetNeedsPixelsRedrawn();
				t = Timer.Stop();
				Renderer::PresentTime = t;
			}
		}
	}


	namespace Multithreaded
	{
		void SwapFrameBufferByChunk(float* Frame, const unsigned __int32 width, const unsigned __int32  y0, const unsigned __int32 y1)
		{
			float hdrMask = Renderer::UseHDR ? 1.0f : 0.0f;

			for (unsigned __int32 y = y0; y < y1; ++y)
			{
				unsigned __int32 rowBase = y * width * 3;

				for (unsigned __int32 x = 0; x < width; ++x)
				{
					float* ChannelPtr = Frame + rowBase + x * 3;

					float Rf = 0.0f, Gf = 0.0f, Bf = 0.0f;
					int R = 0, G = 0, B = 0;

					Rf = ChannelPtr[0];
					Gf = ChannelPtr[1];
					Bf = ChannelPtr[2];

					Rf = Rf + hdrMask * ((Rf / (1.0f + Rf)) - Rf);
					Gf = Gf + hdrMask * ((Gf / (1.0f + Gf)) - Gf);
					Bf = Bf + hdrMask * ((Bf / (1.0f + Bf)) - Bf);

					Rf = std::clamp<float>(Rf, 0, 1.0f);
					Gf = std::clamp<float>(Gf, 0, 1.0f);
					Bf = std::clamp<float>(Bf, 0, 1.0f);

					if (Renderer::DoGammaCorrection)
					{
						// Gamma Correction
						Rf = Color::LinearToSRGB_Channel(Rf);
						Gf = Color::LinearToSRGB_Channel(Gf);
						Bf = Color::LinearToSRGB_Channel(Bf);
					}

					// Final transformation to RGB Space
					R = (int)(Rf * 255.0f);
					G = (int)(Gf * 255.0f);
					B = (int)(Bf * 255.0f);

					// Write to out buffer
					EngineGdi->QuickSetPixel(x, y, RGB(R, G, B));
				}
			}
		}


		void SwapFrameBuffer(float* Frame, uint64_t Width, uint64_t Height, bool Hdr, bool GammaCorrection)
		{
			uint64_t ChunkSz = std::max<uint64_t>(1, Height / Renderer::CpuCores);

			for (uint64_t y = 0; y < Height; y += ChunkSz)
			{
				uint64_t y0 = y;
				uint64_t y1 = std::min(y + ChunkSz, Height);

				if(!Core::SimdAcceleration)
					Core::ThreadPool.EnqueueTask([Frame, y0, y1, Width]()
						{
							SwapFrameBufferByChunk(Frame, Width, y0, y1);
						});
				else
					Core::ThreadPool.EnqueueTask([Frame, y0, y1, Width]()
						{
							if(SimdInfo.AVX2)
								Renderer::SIMD::AVX::SwapFrameBufferByChunk(Frame, Width, y0, y1);
							else
								Renderer::SIMD::SSE::SwapFrameBufferByChunk(Frame, Width, y0, y1);
						});
			}

			Core::ThreadPool.WaitUntilAllTasksFinished();
		}


		void RenderSkyboxByChunk(EnvironmentRenderable* sky, const Camera* Cam, const uint64_t y0, const uint64_t y1, const uint64_t width, const uint64_t height, const float& Fov, const Matrix& Proj, const Matrix3x3& CamRot)
		{
			const float Aspect = Cam->GetAspectRatio();

			for (uint64_t y = y0; y < y1; ++y)
			{
				for (uint64_t x = 0; x < width; ++x)
				{
					Color skyColor = sky->Render(x, y, (1.0f / width), (1.0f / height), Fov, Aspect, CamRot);

					Renderer::RenderingCore::SetPixelFrameBuffer(Renderer::FrameBuffer, x, y, width, skyColor.R, skyColor.G, skyColor.B);
				}
			}
		}


		void RenderSkybox(Camera* Cam, EnvironmentRenderable* sky)
		{
			if (!sky) return;

			const Matrix& Proj = Cam->GetProjectionMatrix();
			const Matrix3x3 CamRot = Cam->GetRotationMatrix();

			const uint64_t Width = Renderer::sx;
			const uint64_t Height = Renderer::sy;

			const uint64_t ChunkSz = std::max<uint64_t>(1, Height / Renderer::CpuCores);
			const float Fov = Cam->GetFov();

			for (uint64_t y = 0; y < Height; y += ChunkSz)
			{
				uint64_t y0 = y;
				uint64_t y1 = std::min(y + ChunkSz, Height);

				if(Core::SimdAcceleration)
					Core::ThreadPool.EnqueueTask([sky, Cam, y0, y1, Width, Height, &Fov, &Proj, &CamRot]()
						{
							// Fix SSE / AVX Ver
							RenderSkyboxByChunk(sky, Cam, y0, y1, Width, Height, Fov, Proj, CamRot);
						});
				else
					Core::ThreadPool.EnqueueTask([sky, Cam, y0, y1, Width, Height, &Fov, &Proj, &CamRot]()
						{
							RenderSkyboxByChunk(sky, Cam, y0, y1, Width, Height, Fov, Proj, CamRot);
						});
			}

			Core::ThreadPool.WaitUntilAllTasksFinished();
		}

		/*
		// not worth it currently (maybe one thread per shadow map would be better since its such a quick op) TODO
		void RenderShadowMaps(Renderable** SceneObjects, LightObject** SceneLights, size_t ObjectCount, size_t LightCount, float* Buffer)
		{
			bool HasLight = LightCount >= 1;

			for (int objIdx = 0; objIdx < ObjectCount; objIdx++)
			{
				Renderable* Object = SceneObjects[objIdx];
				Matrix ObjWorld = Object->Transform.GetWorldMatrix();

				for (const Triangle& Tri : Object->mesh->Triangles)
				{
					// 3D Space / World Space
					Triangle Proj = Tri;
					Proj.ApplyMatrix(ObjWorld);

					for (int i = 0; i < 3; i++)
					{
						Proj.WorldSpaceVerts.Points[i] = Proj.Points.Points[i];
					}

					if (Renderer::DoShadows && HasLight)
					{
						// TODO Add more maps for supporting more lights
						LightObject* Light = SceneLights[0];
						// 3D Space -> Viewed Space -> Clipped Space

						if (Light->Type == LightTypes::DirectionalLight)
						{
							const Matrix VpMatrix = Light->VpMatrices[0];
							Proj.ApplyMatrix(VpMatrix);

							Renderer::BaryCentricRasterizerDepth(&Proj, Renderer::ShadowMap, (SIZE_T)Renderer::ShadowMapWidth, (SIZE_T)Renderer::ShadowMapHeight);
						}
						else if (Light->Type == LightTypes::PointLight)
						{
							for (int face = 0; face < 6; face++)
							{
								Matrix VpMatrix = SceneLights[0]->VpMatrices[face];
								Proj.ApplyMatrix(VpMatrix);

								Renderer::BaryCentricRasterizerDepth(&Proj, Renderer::ShadowMap, (SIZE_T)Renderer::ShadowMapWidth, (SIZE_T)Renderer::ShadowMapHeight);
							}
						}
					}
				}
			}
		}
		*/

		void RenderScene(Camera* Cam, Renderable** SceneObjects, LightObject** SceneLights, size_t ObjectCount, size_t LightCount, EnvironmentRenderable* Skybox = nullptr)
		{
			CodeTimer Timer;

			Timer.Start();
			Multithreaded::RenderSkybox(Cam, Skybox);
			float t = Timer.Stop();
			Renderer::EnvironmentRendertime = t;

			// multithreaded version not worth it
			Timer.Start();
			Renderer::ScalarRendering::RenderShadowMaps(SceneObjects, SceneLights, ObjectCount, LightCount, Renderer::ShadowMap, Cam);
			t = Timer.Stop();
			Renderer::RenderMeshDepthTime = t;

			Timer.Start();
			Renderer::ScalarRendering::RenderMeshes(Cam, SceneObjects, SceneLights, ObjectCount, LightCount);
			t = Timer.Stop();
			Renderer::RenderMeshTime = t;
			//Renderer::RenderEnvironment();

			Timer.Start();
			Multithreaded::SwapFrameBuffer(Renderer::FrameBuffer, Renderer::sx, Renderer::sy, UseHDR, Renderer::DoGammaCorrection);
			t = Timer.Stop();
			Renderer::PresentTime = t;
		}
	}


	namespace _GPU
	{

	}


	// called once per rendering pass and sets all callbacks 
	void _SetCallbacks()
	{

	}


	void RenderScene(Camera* Cam, Renderable** SceneObjects, LightObject** SceneLights, size_t ObjectCount, size_t LightCount, EnvironmentRenderable* Skybox = nullptr)
	{
		CodeTimer Timer;

		DepthLongestRasterization = 0.0f;
		ShadowLongestRasterization = 0.0f;
		MeshLongestRasterization = 0.0f;

		Timer.Start();
		Renderer::ScalarRendering::RenderSkybox(Renderer::FrameBuffer, Renderer::sx, Renderer::sy, Cam, Skybox);
		float t = Timer.Stop();
		Renderer::EnvironmentRendertime = t;

		// multithreaded version not worth it
		Timer.Start();
		Renderer::ScalarRendering::RenderShadowMaps(SceneObjects, SceneLights, ObjectCount, LightCount, Renderer::ShadowMap, Cam);
		t = Timer.Stop();
		Renderer::RenderMeshDepthTime = t;

		Timer.Start();
		Renderer::ScalarRendering::RenderMeshes(Cam, SceneObjects, SceneLights, ObjectCount, LightCount);
		t = Timer.Stop();
		Renderer::RenderMeshTime = t;

		Timer.Start();
		Renderer::RenderingCore::SwapFrameBuffer(Renderer::UseHDR, Renderer::DoGammaCorrection);
		Renderer::EngineGdi->SetNeedsPixelsRedrawn();
		t = Timer.Stop();
		Renderer::PresentTime = t;
	}
}


//class RenderingBackend
//{

//};

//class CPUBackend: RenderingBackend
//{

//};


//class Renderer
//{
//	Renderer(RenderingBackend* backend)
//	{

//	}

//	public:

//	Renderer* Create(RenderingBackend* Backend)
//	{

//	}

//	void RenderScene(Camera* Cam, TerraPGE::Renderable** SceneObjects, LightObject** SceneLights, size_t ObjectCount, size_t LightCount, EnvironmentRenderable* Skybox = nullptr)
//	{

//	}
//};





// TODO salvage this code for a debug routine?
//if (false)
//{
	//if (Object->mesh->MeshName != "Ray")
	//{
		//EngineGdi->DrawFilledTriangle(PixelRound(ToDraw.Points[0].x), PixelRound(ToDraw.Points[0].y), PixelRound(ToDraw.Points[1].x), PixelRound(ToDraw.Points[1].y), PixelRound(ToDraw.Points[2].x), PixelRound(ToDraw.Points[2].y), BrushPP(RGB(ToDraw.Col.x, ToDraw.Col.y, ToDraw.Col.z)), PenPP(PS_SOLID, 1, RGB(1, 1, 1)));
		//if (ShowNormals)
		//{
		//	Ray NormalRay = Ray(ToDraw.NormalPositions[0], ToDraw.NormDirections[0]);
		//	NormalRay.GenerateMesh();
		//	RenderMesh(Gdi, Cam, NormalRay.mesh, Scalar, RotationRads, Pos, Vec3(0, 0, 0), Vec3(1, 1, 1), 0.f, 0.f, 0.f, EngineShaders::Shader_Material);
		//	NormalRay.mesh.UseSingleMat = true;
		//	NormalRay = Ray(ToDraw.NormalPositions[1], ToDraw.NormDirections[0]);
		//	NormalRay.GenerateMesh();
		//	NormalRay.mesh.Mat.AmbientColor = Vec3(0, 0, 255);
		//	RenderMesh(Gdi, Cam, NormalRay.mesh, Scalar, RotationRads, Pos, Vec3(0, 0, 0), Vec3(1, 1, 1), 0.f, 0.f, 0.f, EngineShaders::Shader_Material);
		//	NormalRay = Ray(ToDraw.NormalPositions[2], ToDraw.NormDirections[0]);
		//	NormalRay.GenerateMesh();
		//	NormalRay.mesh.Mat.AmbientColor = Vec3(0, 0, 255);
		//	RenderMesh(Gdi, Cam, NormalRay.mesh, Scalar, RotationRads, Pos, Vec3(0, 0, 0), Vec3(1, 1, 1), 0.f, 0.f, 0.f, EngineShaders::Shader_Material);
		//	NormalRay = Ray(ToDraw.NormalPositions[3], ToDraw.NormDirections[0]);
		//	NormalRay.GenerateMesh();
		//	NormalRay.mesh.Mat.AmbientColor = Vec3(0, 0, 255);
		//	RenderMesh(Gdi, Cam, NormalRay.mesh, Scalar, RotationRads, Pos, Vec3(0, 0, 0), Vec3(1, 1, 1), 0.f, 0.f, 0.f, EngineShaders::Shader_Material);
		//}
	//}
	//else
	//{
		//EngineGdi->DrawFilledTriangle(PixelRound(ToDraw.Points[0].x), PixelRound(ToDraw.Points[0].y), PixelRound(ToDraw.Points[1].x), PixelRound(ToDraw.Points[1].y), PixelRound(ToDraw.Points[2].x), PixelRound(ToDraw.Points[2].y), BrushPP(RGB(ToDraw.Col.x, ToDraw.Col.y, ToDraw.Col.z)), PenPP(PS_SOLID, 1, RGB(ToDraw.Col.x, ToDraw.Col.y, ToDraw.Col.z)));
	//}
//}