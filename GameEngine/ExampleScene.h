#pragma once
#pragma once 
#include "TerraPGE.h"

class ExampleScene : public TerraPGE::Scene
{
	Mesh* AK47 = nullptr;
	Mesh* Spyro = nullptr;
	Mesh* Plane = nullptr;
	Mesh* CubeMsh = nullptr;
	Mesh* CubeMesh2 = nullptr;
	Material* CubeMat = nullptr;
	Vec3 LightSrcPos = Vec3();
	Vec3 PointLightPos = Vec3();
	PointLight sl; // TODO make this ptr
	DirectionalLight Dl; // TODO make this ptr

	CubeMap* Sky = nullptr;

	Material* WorldBlockMat = nullptr;

	bool ShowStrs = true;
	int CurrMesh = 0;
	bool IsFullScreen = true;

	TerraPGE::Renderable* SlRender = nullptr;
	TerraPGE::Renderable* CubeRender = nullptr;
	TerraPGE::Renderable* PlaneRender = nullptr;
	TerraPGE::Renderable* RCAMMO_Render = nullptr;
	TerraPGE::Renderable* HoveredRend = nullptr;
	TerraPGE::Renderable* Ak47Render = nullptr;
	std::vector<TerraPGE::Renderable*> WorldCubes = {};

	int DebugMenuTab = 0;
	int ObjectMenuTab = 0;
	int LoadingMode = 0;
	bool Paused = false;
	bool LockCamera = false;

	bool EndSettings = false;
	std::thread SettingsTh;
	Texture* Txt = nullptr;
	Texture* TxtN = nullptr;
	Texture* TxtE = nullptr;

	public:

	ExampleScene()
	{

	}


	TerraPGE::Renderable* SpawnCubeAt(Vec3 Position)
	{
		return DEBUG_NEW TerraPGE::Renderable(CubeMesh2, Vec3(1.0f, 1.0f, 1.0f), Vec3(0.0f, 0.0f, 0.0f), Position, TerraPGE::EngineShaders::DefaultShader);
	}


	void BeginScene(WndCreator& Wnd) override
	{
		//Vec3 Dir = -(LightSrcPos.GetDirectionToVector(Vec3(0.0f, 0.0f, 0.0f)).Normalized());
		Vec3 InitialVelocity = Vec3(4.0f, 1.5f, 0.0f);
		this->LightSrcPos = { 0, 50, -10 };
		this->MainCamera = DEBUG_NEW Camera(Vec3(0, 3, 0), (float)((float)TerraPGE::Renderer::sy / (float)TerraPGE::Renderer::sx));
		this->SkyboxToRender = Skybox::Create(this->MainCamera, CubeMap::LoadCubemapFromDirectory("Skybox_Sky_HD\\"));
		Vec3 SunDir = ((Skybox*)this->SkyboxToRender)->SampleForSunDirection();

		Dl = DirectionalLight(SunDir, 50.0f);
		Dl.CastsShadows = true;

		this->PointLightPos = { 0, 7, -4 };
		sl = PointLight(this->PointLightPos, Vec3(0, 255, 0), 0.25f);
		sl.CastsShadows = true;
		sl.Render = true;

		this->LoadingMode++;
		TerraPGE::UpdateLoadingScreen(Wnd, this);
		this->Plane = DEBUG_NEW Mesh("FlatTerrain.obj", "Assets\\DefaultScene\\");

		//this->Txt = Texture::Create("Test.bmp", Texture::WrappingMode::Clamp, "Assets\\DefaultScene\\");
		//this->TxtN = Texture::Create("Test-normal.bmp", Texture::WrappingMode::Clamp, "Assets\\DefaultScene\\");
		//this->TxtE = Texture::Create("Test-emissive.bmp", Texture::WrappingMode::Clamp, "Assets\\DefaultScene\\");

		//this->CubeMat = Material::CreateMaterial(SoftUnlitMatAmbient, SoftUnlitMatDiffuse, SoftUnlitMatSpecular, 32.0f, "SmileCubemat");
		this->CubeMat = Material::LoadMaterialFile("SmileCubeMat.mtl", "SmileCubemat", "Assets\\DefaultScene\\");
		//Material::SaveAsMtl(this->CubeMat, "SmileCubeMat.mtl", "Assets\\DefaultScene\\");

		this->CubeMsh = DEBUG_NEW PrimitiveMeshes::Cube(1, 1, 1, CubeMat);
		this->CubeMesh2 = DEBUG_NEW PrimitiveMeshes::Cube(1, 1, 1, WorldBlockMat);
		this->LoadingMode++;
		TerraPGE::UpdateLoadingScreen(Wnd, this);

		LockCamera = false;
		this->MainCamera->SetLocalPosition(Vec3(0, 3, 0));
		this->MainCamera->SetLocalViewAngles(Vec3(0, 0, 0));

		this->LoadingMode++;
		TerraPGE::UpdateLoadingScreen(Wnd, this);
		CubeRender = DEBUG_NEW TerraPGE::Renderable(CubeMsh, Vec3(1.0f, 1.0f, 1.0f), Vec3(0.0f, 0.0f, 0.0f), Vec3(0.0f, 5.f, -4.0f), TerraPGE::EngineShaders::DefaultShader);
		CubeRender->collider.PhysicsEnabled = false;
		Ak47Render = DEBUG_NEW TerraPGE::Renderable(CubeMesh2, Vec3(1.0f, 1.0f, 1.0f), Vec3(0.0f, 0.0f, 0.0f), Vec3(0.0f, 6.f, 4.0f), TerraPGE::EngineShaders::DefaultShader);
		PlaneRender = DEBUG_NEW TerraPGE::Renderable(Plane, Vec3(2.0f, 1.0f, 2.0f), Vec3(0.0f, 0.0f, 0.0f), Vec3(0.0f, 0.0f, 0.0f), TerraPGE::EngineShaders::DefaultShader);
		//TerraPGE::EngineShaders::Shader_Frag_Phong         Shader_Texture_Only
		AABBColliderParams params = Collider::CalculateAABB(Ak47Render->mesh);
		Ak47Render->AddAABBCollider(params, 1.0f, 0.2f, DEFAULT_LAYER, COLLISION_MASK_EVERYTHING, InitialVelocity);
		Ak47Render->collider.body.KineticFriction = ICE_KINETIC_FRICTION;
		Ak47Render->collider.body.restitution = 0.35f;
		CubeRender->AddAABBCollider(params, 5, 0.5f);

		params = Collider::CalculateAABB(PlaneRender->mesh);
		PlaneRender->AddAABBCollider(params, 1000.0f, 0.1f);
		PlaneRender->collider.body.KineticFriction = ICE_KINETIC_FRICTION;
		PlaneRender->collider.PhysicsEnabled = false;

		this->SlRender = DEBUG_NEW TerraPGE::Renderable(&(sl.LightMesh), Vec3(1.0f, 1.0f, 1.0f), Vec3(0.0f, 0.0f, 0.0f), sl.Transform.GetLocalPosition(), TerraPGE::EngineShaders::Shader_Frag_Phong_Shadows, ShaderTypes::SHADER_FRAGMENT);
		SettingsTh = std::thread(ExampleScene::Settings, this);

		//this->SkyboxToRender = nullptr;

		this->LoadingMode++;
		TerraPGE::UpdateLoadingScreen(Wnd, this);

		sl.Render = true;

		//for (int x = 0; x < 20; x++) 
		//{
		//	for (int z = 0; z < 20; z++) 
		//	{
		//		for (int y = 0; y <= 0; y++) 
		//		{
		//			TerraPGE::Renderable* Block = SpawnCubeAt(Vec3(x,y,z));
		//			Block->mesh->ForceMatInfo(CubeMat);
		//			WorldCubes.push_back(Block);
		//		}
		//	}
		//}
	}


	void DrawLoadingScreen(GdiPP* Gdi)
	{
		std::stringstream str;

		switch (LoadingMode)
		{
			case 0:
				str << "Loadiing Scene";
				break;
			case 1:
				str << "Loadiing Meshes";
				break;
			case 2:
				str << "Creating Lighting Objs";
				break;
			case 3:
				str << "Creating Objects And Calculating Bounding boxes";
				break;
			case 4:
				str << TerraPGE::Renderer::TPGE_TEXT_COLOR_TOKEN  << "{255}{0}{0}" << "Spawning World";
				break;
			default:
				break;
		}

		TerraPGE::Renderer::RenderingCore::RenderFormattedText(TerraPGE::Renderer::sx / 2, TerraPGE::Renderer::sy / 2, str.str(), RGB(255, 255, 255));
	}


	void HandleMovement(WndCreator& Wnd, const float& ElapsedTime)
	{
		Vec3 Euler = this->MainCamera->GetLocalViewAngles();

		if (Wnd.Input.IsKeyDown(Inputs::Space))
		{
			this->MainCamera->Transform.SetLocalPosition(MainCamera->Transform.GetLocalPosition() + (MainCamera->GetNewVelocity(Vec3(0, 1, 0) * MainCamera->Transform.GetWorldMatrix().GetBasis())) * ElapsedTime);
		}

		if (Wnd.Input.IsKeyDown(Inputs::Shift))
		{
			this->MainCamera->Transform.SetLocalPosition(MainCamera->Transform.GetLocalPosition() + (MainCamera->GetNewVelocity(Vec3(0, -1, 0) * MainCamera->Transform.GetWorldMatrix().GetBasis())) * ElapsedTime);
		}

		if (Wnd.Input.IsKeyDown(Inputs::UP))
		{
			Euler += Vec3((float)20 * ElapsedTime, 0, 0);

			if (Euler.x > 89)
				Euler.x = 89;
			if (Euler.x < -89)
				Euler.x = -89;
		}

		if (Wnd.Input.IsKeyDown(Inputs::DOWN))
		{
			Euler += Vec3((float)-20 * ElapsedTime, 0, 0);

			if (Euler.x > 89)
				Euler.x = 89;
			if (Euler.x < -89)
				Euler.x = -89;
		}

		if (Wnd.Input.IsKeyDown(Inputs::LEFT))
		{
			Euler += Vec3(0, (float)(float)-20 * ElapsedTime, 0);

		}

		if (Wnd.Input.IsKeyDown(Inputs::RIGHT))
		{
			Euler += Vec3(0, (float)(float)20 * ElapsedTime, 0);
		}

		if (Wnd.Input.IsKeyDown('A'))
		{
			this->MainCamera->SetLocalPosition(MainCamera->Transform.GetLocalPosition() + (-MainCamera->GetNewVelocity(MainCamera->Transform.GetWorldMatrix().GetRight())) * ElapsedTime);
		}

		if (Wnd.Input.IsKeyDown('D'))
		{
			this->MainCamera->SetLocalPosition(MainCamera->Transform.GetLocalPosition() + (MainCamera->GetNewVelocity(MainCamera->Transform.GetWorldMatrix().GetRight())) * ElapsedTime);
		}

		if (Wnd.Input.IsKeyDown('W'))
		{
			this->MainCamera->SetLocalPosition(MainCamera->Transform.GetLocalPosition() + (MainCamera->GetNewVelocity(MainCamera->Transform.GetWorldMatrix().GetForward())) * ElapsedTime);
		}

		if (Wnd.Input.IsKeyDown('S'))
		{
			this->MainCamera->SetLocalPosition(MainCamera->GetLocalPosition() + (-MainCamera->GetNewVelocity(MainCamera->Transform.GetWorldMatrix().GetForward())) * ElapsedTime);
		}


		if (!LockCamera)
		{
			Euler -= Vec3((float)Wnd.Input.Current.DeltaY * TerraPGE::Sensitivity, 0, 0);
			Euler += Vec3(0, (float)Wnd.Input.Current.DeltaX * TerraPGE::Sensitivity, 0);
		}

		if (Euler.x > 89)
			Euler.x = 89;
		if (Euler.x < -89)
			Euler.x = -89;
		Euler.z = 0;

		this->MainCamera->SetLocalViewAngles(Euler);
	}


	void HandleInput(WndCreator& Wnd, const float& ElapsedTime)
	{
		if (Wnd.Input.IsKeyDown('C'))
		{
			MainCamera->PointAt(CubeRender->Transform.GetWorldPosition());
		}

		if (Wnd.Input.IsKeyPressed(Inputs::TAB))
		{
			this->DebugMenuTab++;
			if (!(this->DebugMenuTab < 3))
				this->DebugMenuTab = 0;
		}

		if (Wnd.Input.IsKeyPressed(VK_F1))
		{
			ShowStrs = !ShowStrs;

			// Prevents controls from being used when not open
			this->DebugMenuTab = -1;

			if (ShowStrs)
			{
				this->DebugMenuTab = 0;
			}
		}

		if (Wnd.Input.IsKeyPressed(VK_F2))
		{
			float fov = this->MainCamera->GetFov();
			switch (this->DebugMenuTab)
			{
				case 0:
					fov += 30;
					this->MainCamera->SetFov(fov);
					if (fov > 120)
					{
						fov = 60;
						this->MainCamera->SetFov(fov);
					}
					break;
				case 1:
					TerraPGE::Core::DoMultiThreading = !TerraPGE::Core::DoMultiThreading;
					break;
				case 2:

					break;
				default:
					break;
			}
		}

		if (Wnd.Input.IsKeyPressed(VK_F3))
		{
			switch (this->DebugMenuTab)
			{
				case 0:
					break;
				case 1:
					TerraPGE::Core::SimdAcceleration = !TerraPGE::Core::SimdAcceleration;
					break;
				case 2:
					TerraPGE::Renderer::DoLighting = !TerraPGE::Renderer::DoLighting;
					break;
				default:
					break;
			}
		}

		if (Wnd.Input.IsKeyPressed(VK_F4))
		{
			switch (this->DebugMenuTab)
			{
				case 0:
					break;
				case 1:
					TerraPGE::DoPhysics = !TerraPGE::DoPhysics;
					break;
				case 2:
					TerraPGE::Renderer::DoShadows = !TerraPGE::Renderer::DoShadows;
					break;
				default:
					break;
			}
		}

		if (Wnd.Input.IsKeyPressed(VK_F5))
		{
			switch (this->DebugMenuTab)
			{
				case 0:
					break;
				case 1:
					break;
				case 2:
					TerraPGE::Renderer::WireFrame = !TerraPGE::Renderer::WireFrame;
					break;
				default:
					break;
			}
		}

		if (Wnd.Input.IsKeyPressed(VK_F6))
		{
			switch (this->DebugMenuTab)
			{
				case 0:
					break;
				case 1:
					break;
				case 2:
					TerraPGE::Renderer::UseHDR = !TerraPGE::Renderer::UseHDR;
					break;
				default:
					break;
			}
		}

		if (Wnd.Input.IsKeyPressed(VK_F7))
		{
			switch (this->DebugMenuTab)
			{
				case 0:
					break;
				case 1:
					break;
				case 2:
					TerraPGE::Renderer::DoGammaCorrection = !TerraPGE::Renderer::DoGammaCorrection;
					break;
				default:
					break;
			}
		}

		if (Wnd.Input.IsKeyPressed(VK_F8))
		{
			switch (this->DebugMenuTab)
			{
				case 0:
					break;
				case 1:
					break;
				case 2:
					TerraPGE::Renderer::DebugClip = !TerraPGE::Renderer::DebugClip;
					break;
				default:
					break;
			}
		}

		if (Wnd.Input.IsKeyPressed(VK_F9))
		{
			switch (this->DebugMenuTab)
			{
				case 0:
					break;
				case 1:
					break;
				case 2:
					TerraPGE::Renderer::DebugShadowMap = !TerraPGE::Renderer::DebugShadowMap;
					break;
				default:
					break;
			}
		}

		if (Wnd.Input.IsKeyPressed(VK_F10))
		{
			TerraPGE::Renderer::DoGammaCorrection = !TerraPGE::Renderer::DoGammaCorrection;
		}

		if (Wnd.Input.IsKeyPressed(VK_INSERT))
		{
			if (IsFullScreen)
			{
				Wnd.ResetStyle((LONG_PTR)WndModes::Windowed);
				Wnd.ResetStyleEx((LONG_PTR)WndExModes::WindowedEx);
				IsFullScreen = !IsFullScreen;
			}
			else
			{
				Wnd.ResetStyle((LONG_PTR)WndModes::FullScreen);
				Wnd.ResetStyleEx((LONG_PTR)WndExModes::FullScreenEx);
				IsFullScreen = !IsFullScreen;
			}
			TerraPGE::Renderer::RenderingCore::UpdateScreenInfo();
			MainCamera->SetAspectRatio((float)((float)TerraPGE::Renderer::sy / (float)TerraPGE::Renderer::sx));
		}

		if (Wnd.Input.IsKeyPressed(Inputs::Esc))
		{
			this->Paused = !Paused;
			TerraPGE::Renderer::LockCursor = !Paused;
			LockCamera = Paused;
			TerraPGE::Renderer::CursorShow = !TerraPGE::Renderer::CursorShow;
			TerraPGE::Core::UpdateMouseIn = !TerraPGE::Core::UpdateMouseIn;
			TerraPGE::DoPhysics = !Paused;
		}

		if (Wnd.Input.IsKeyPressed(Inputs::HOME))
		{
			//LockCamera = !LockCamera;
			//Matrix Proj;
			//Proj.MakeOrthoMatrix(-40.0f, 40.0f, -40.0f, 40.0f, TerraPGE::Core::FNEAR, TerraPGE::Core::FFAR);
			//Cam->ProjectionMatrix = Proj;
			//Cam->ViewMatrix = Matrix::CalcViewMatrix(((Vec3(0.0f, 0.0f, 0.0f) - LightSrcPos).Normalized()) * 100.0f, Vec3(0.0f, 0.0f, 0.0f), Vec3(0, 1, 0));
			//Cam->Transform.SetLocalPosition(-((Vec3(0.0f, 0.0f, 0.0f) - LightSrcPos).Normalized()) * 100.0f);
		}

		if (Wnd.Input.IsKeyPressed('P'))
		{
			TerraPGE::DoPhysics = !TerraPGE::DoPhysics;
		}

		if (Wnd.Input.IsLeftMousePressed())
		{
			if (HoveredRend)
			{
				HoveredRend->collider.body.Velocity += this->MainCamera->GetLookDirection().Normalized() * 8.0f;
			}
		}

		if (Wnd.Input.IsRightMousePressed())
		{
			if (HoveredRend)
			{
				this->MainCamera->Transform.SetParent(&HoveredRend->Transform);
			}
		}

		HandleMovement(Wnd, ElapsedTime);

		if (Wnd.Input.IsKeyDown('V'))
		{
			//this->MainCamera->ChangeStyle(CameraStyles::Orthographic);
			//this->MainCamera->SetLeft(40);
			//this->MainCamera->SetRight(40);
			//this->MainCamera->SetTop(40);
			//this->MainCamera->SetBottom(40);
			this->MainCamera->SetViewMatrix(this->Dl.GetViewMatrix());
			this->MainCamera->SetProjectionMatrix(this->Dl.GetProjectionMatrix());
			this->LockCamera = true;
		}
	}


	TerraPGE::Renderable* GetHoveredObj(const std::vector<TerraPGE::Renderable*>* ToRender)
	{
		TerraPGE::Renderable* hovered = nullptr;
		this->MainCamera->Transform.UpdateTransformChain();
		Ray ray = this->MainCamera->ScreenPointToRay(TerraPGE::Renderer::sx * 0.5f, TerraPGE::Renderer::sy * 0.5f, TerraPGE::Renderer::sx, TerraPGE::Renderer::sy);

		//ray.origin = this->MainCamera->Transform.GetWorldPosition();
		//ray.direction = this->MainCamera->Transform.GetWorldMatrix().GetForward().Normalized();

		float Closest = FLT_MAX;

		for (TerraPGE::Renderable* obj : *ToRender)
		{
			RaycastHit Out;

			if (RaycastMesh(ray, obj->mesh, &Out, obj->Transform._GetWorldMatrixPtr()))
			{
				if (Out.distance < Closest)
				{
					Closest = Out.distance;
					hovered = obj;
				}
			}
		}

		return hovered;
	}


	void RunTick(GdiPP* Gdi, WndCreator& Wnd, const float& ElapsedTime) override
	{
		HandleInput(Wnd, ElapsedTime);

		this->AddToRenderQueue(CubeRender);
		//this->AddToRenderQueue(PlaneRender);
		//this->AddToRenderQueue(Ak47Render);

		//for (TerraPGE::Renderable* Block : WorldCubes)
		//{
		//	this->AddToRenderQueue(Block);
		//}
		//this->sl.LightMesh = this->SlRender->mesh;
		this->AddLight(&Dl);

		HoveredRend = GetHoveredObj(this->GetObjects());
	}


	void DrawCrosshair(GdiPP* Gdi)
	{
		Vec2 CenterPoint = Vec2(TerraPGE::Renderer::sx / 2, TerraPGE::Renderer::sy / 2);
		float Gap = 6.0f;
		float Len = 10.0f;
		float Thickness = 2.0f;

		PenPP Pen = PenPP(PS_SOLID, 1, RGB(255, 255, 255));

		Gdi->DrawLine(CenterPoint.x, CenterPoint.y - Gap - Len, CenterPoint.x, CenterPoint.y - Gap, Pen);       // Top
		Gdi->DrawLine(CenterPoint.x, CenterPoint.y + Gap, CenterPoint.x, CenterPoint.y + Gap + Len, Pen);       // Bottom
		Gdi->DrawLine(CenterPoint.x - Gap - Len, CenterPoint.y, CenterPoint.x - Gap, CenterPoint.y, Pen);       // Left
		Gdi->DrawLine(CenterPoint.x + Gap, CenterPoint.y, CenterPoint.x + Gap + Len, CenterPoint.y, Pen);       // Right
	}


	void DrawSceneGUI(GdiPP* Gdi, const float& ElapsedTime) override
	{
		if (TerraPGE::Core::FpsEngineCounter && ShowStrs)
		{
			static std::string MenuStr = "(F1) Debug Menu";

			static const std::string CameraMenu = "    (TAB) Camera Settings";
			static const std::string FovStr = "    (F2) Fov: ";
			static const std::string AspectStr = "  Aspect: ";
			static const std::string NearStr = "  Near: ";
			static const std::string FarStr = "  Far: ";
			static const std::string CamPosXstr = "    Camera Pos: ( X: ";
			static const std::string CamPosYstr = ", Y: ";
			static const std::string CamPosZstr = ", Z: ";
			static const std::string CamPosEndstr = ")";
			static const std::string CamPosWolrd = "  World: ( X: ";
			static const std::string CamRotXstr = "    Camera Rot: ( Pitch: ";
			static const std::string CamRotYstr = ", Yaw: ";
			static const std::string CamRotZstr = ", Roll: ";
			static const std::string CamRotEndstr = ")";
			static const std::string CamWorldRotXstr = " World: ( Pitch: ";
			static const std::string ParentStr = " Parent: ";

			static const std::string EngineMenu = "    (TAB) Engine Settings";
			static const std::string PhysTimeStr = "    PhysicsTime: ";
			static const std::string FrameTimeStr = "    RenderTime: ";
			static const std::string EnvTimeStr = "    Environment: ";
			static const std::string SmTimeStr = "    ShadowMapping: ";
			static const std::string SmTimeLStr = "    Longest Shadow Raster: ";
			static const std::string MrTimeStr = "    Mesh Rendering: ";
			static const std::string MrTimeLStr = "    Longest Mesh Raster: ";
			static const std::string VsTimeLStr = "    Longest Vertex Shader: ";

			static const std::string PrTimeStr = "    PresentationTime: ";
			static const std::string CpuStr = "    CPU: ";
			static const std::wstring GpuStr = L"    GPU: ";
			static const std::string SIMDStr = "    SIMD Support: ";

			static const std::string MultiThreadingStr = "    (F2)  MultiThreading: ";
			static const std::string SimdAccelStr = "    (F3)  SIMD Accelleration: ";
			static const std::string PhysicsEngineStr = "    (F4)  PhysicsEnabled: ";

			static const std::string RendererMenu = "    (TAB) Renderer Settings";
			static const std::string CullingStr = "    (F2)  Culling: ";
			static const std::string LightingStr = "    (F3)  Lighting: ";
			static const std::string ShadowStr = "    (F4)  Shadows: ";
			static const std::string WireframeStr = "    (F5)  Wireframe: ";
			static const std::string HdrStr = "    (F6)  Hdr: ";
			static const std::string GammaCorrectionStr = "    (F7)  GammCorrection: ";
			static const std::string DbgClip = "    (F8)  DebugClip: ";
			static const std::string DbgShadows = "    (F9)  DebugShadows: ";
			static const std::string DepthStr = "    Depth: ";

			Vec3 LocalPos = MainCamera->GetLocalPosition();
			Vec3 WorldPos = MainCamera->GetWorldPosition();
			Vec3 LocalEuler = MainCamera->GetLocalViewAngles();
			Vec3 WorldEuler = MainCamera->GetWorldViewAngles();
			std::stringstream outStr;

			if (this->DebugMenuTab == 0)
			{
				std::string pstr = "None";
				if (this->MainCamera->Transform.Parent != nullptr)
					"Yes";

				outStr << MenuStr << TerraPGE::Renderer::TPGE_TEXT_NEW_LINE_TOKEN <<
					CameraMenu << AspectStr << MainCamera->GetAspectRatio() << NearStr << MainCamera->GetNear() << FarStr << MainCamera->GetFar() << TerraPGE::Renderer::TPGE_TEXT_NEW_LINE_TOKEN <<
					FovStr << this->MainCamera->GetFov() << TerraPGE::Renderer::TPGE_TEXT_NEW_LINE_TOKEN <<
					ParentStr << pstr << TerraPGE::Renderer::TPGE_TEXT_NEW_LINE_TOKEN <<
					CamPosXstr << LocalPos.x << CamPosYstr << LocalPos.y << CamPosZstr << LocalPos.z << CamPosEndstr << CamPosWolrd << std::to_string(WorldPos.x) << CamPosYstr << WorldPos.y << CamPosZstr << WorldPos.z << CamPosEndstr << TerraPGE::Renderer::TPGE_TEXT_NEW_LINE_TOKEN <<
					CamRotXstr << LocalEuler.x << CamRotYstr << LocalEuler.y << CamRotZstr << LocalEuler.z << CamRotEndstr << CamWorldRotXstr << WorldEuler.x << CamRotYstr << WorldEuler.y << CamRotZstr << WorldEuler.z << CamRotEndstr;

				TerraPGE::Renderer::RenderingCore::RenderFormattedText(20, 40, outStr.str(), RGB(255, 0, 0));

				//Gdi->DrawStringA(20, 40, MenuStr, RGB(255, 0, 0), TRANSPARENT);
				//Gdi->DrawStringA(20, 60, CameraMenu, RGB(255, 0, 0), TRANSPARENT);
				//Gdi->DrawStringA(20, 80, FovStr + std::to_string(this->MainCamera->GetFov()) + AspectStr + std::to_string(MainCamera->GetAspectRatio()) + NearStr + std::to_string(MainCamera->GetNear()) + FarStr + std::to_string(MainCamera->GetFar()), RGB(255, 0, 0), TRANSPARENT);
				//Gdi->DrawStringA(20, 100, CamPosXstr + std::to_string(LocalPos.x) + CamPosYstr + std::to_string(LocalPos.y) + CamPosZstr + std::to_string(LocalPos.z) + CamPosEndstr + CamPosWolrd + std::to_string(WorldPos.x) + CamPosYstr + std::to_string(WorldPos.y) + CamPosZstr + std::to_string(WorldPos.z) + CamPosEndstr, RGB(255, 0, 0), TRANSPARENT);
				//Gdi->DrawStringA(20, 120, CamRotXstr + std::to_string(LocalEuler.x) + CamRotYstr + std::to_string(LocalEuler.y) + CamRotZstr + std::to_string(LocalEuler.z) + CamRotEndstr + CamWorldRotXstr + std::to_string(WorldEuler.x) + CamRotYstr + std::to_string(WorldEuler.y) + CamRotZstr + std::to_string(WorldEuler.z) + CamRotEndstr, RGB(255, 0, 0), TRANSPARENT);
			}
			else if (DebugMenuTab == 1)
			{
				outStr << MenuStr << TerraPGE::Renderer::TPGE_TEXT_NEW_LINE_TOKEN <<
					EngineMenu << TerraPGE::Renderer::TPGE_TEXT_NEW_LINE_TOKEN <<
					CpuStr << TerraPGE::Renderer::CpuCores << TerraPGE::Renderer::TPGE_TEXT_NEW_LINE_TOKEN <<
					SIMDStr << TerraPGE::Renderer::SimdInfo.GetSupportString() << TerraPGE::Renderer::TPGE_TEXT_NEW_LINE_TOKEN <<
					TerraPGE::Renderer::TPGE_TEXT_NEW_LINE_TOKEN << TerraPGE::Renderer::TPGE_TEXT_NEW_LINE_TOKEN <<

					FrameTimeStr << TerraPGE::FrameTime << TerraPGE::Renderer::TPGE_TEXT_NEW_LINE_TOKEN << 
					PhysTimeStr << TerraPGE::PhysTime << TerraPGE::Renderer::TPGE_TEXT_NEW_LINE_TOKEN <<
					EnvTimeStr << TerraPGE::Renderer::EnvironmentRendertime << TerraPGE::Renderer::TPGE_TEXT_NEW_LINE_TOKEN <<
					SmTimeStr << TerraPGE::Renderer::RenderMeshDepthTime << TerraPGE::Renderer::TPGE_TEXT_NEW_LINE_TOKEN <<
					SmTimeLStr << TerraPGE::Renderer::ShadowLongestRasterization << TerraPGE::Renderer::TPGE_TEXT_NEW_LINE_TOKEN <<
					MrTimeStr << TerraPGE::Renderer::RenderMeshTime << TerraPGE::Renderer::TPGE_TEXT_NEW_LINE_TOKEN <<
					MrTimeLStr << TerraPGE::Renderer::MeshLongestRasterization << TerraPGE::Renderer::TPGE_TEXT_NEW_LINE_TOKEN <<
					VsTimeLStr << TerraPGE::Renderer::LongestVertexShader << TerraPGE::Renderer::TPGE_TEXT_NEW_LINE_TOKEN <<

					PrTimeStr << TerraPGE::Renderer::PresentTime << TerraPGE::Renderer::TPGE_TEXT_NEW_LINE_TOKEN << TerraPGE::Renderer::TPGE_TEXT_NEW_LINE_TOKEN  <<

					MultiThreadingStr << TerraPGE::Core::DoMultiThreading << TerraPGE::Renderer::TPGE_TEXT_NEW_LINE_TOKEN <<
					SimdAccelStr << TerraPGE::Core::SimdAcceleration << TerraPGE::Renderer::TPGE_TEXT_NEW_LINE_TOKEN <<
					PhysicsEngineStr << TerraPGE::DoPhysics << TerraPGE::Renderer::TPGE_TEXT_NEW_LINE_TOKEN;

				Gdi->DrawStringW(20, 120, GpuStr + TerraPGE::Renderer::RenderingUtils::Profiler::GetDevList(), RGB(255, 0, 0), TRANSPARENT);
				TerraPGE::Renderer::RenderingCore::RenderFormattedText(20, 40, outStr.str(), RGB(255, 0, 0));
			}
			else if (DebugMenuTab == 2)
			{
				outStr << MenuStr << TerraPGE::Renderer::TPGE_TEXT_NEW_LINE_TOKEN <<
					RendererMenu << TerraPGE::Renderer::TPGE_TEXT_NEW_LINE_TOKEN <<
					CullingStr << TerraPGE::Renderer::DoCull << TerraPGE::Renderer::TPGE_TEXT_NEW_LINE_TOKEN <<
					LightingStr << TerraPGE::Renderer::DoLighting << TerraPGE::Renderer::TPGE_TEXT_NEW_LINE_TOKEN <<
					ShadowStr << TerraPGE::Renderer::DoShadows << TerraPGE::Renderer::TPGE_TEXT_NEW_LINE_TOKEN <<
					WireframeStr << TerraPGE::Renderer::WireFrame << TerraPGE::Renderer::TPGE_TEXT_NEW_LINE_TOKEN <<
					HdrStr << TerraPGE::Renderer::UseHDR << TerraPGE::Renderer::TPGE_TEXT_NEW_LINE_TOKEN <<
					GammaCorrectionStr << TerraPGE::Renderer::DoGammaCorrection << TerraPGE::Renderer::TPGE_TEXT_NEW_LINE_TOKEN <<
					DbgClip << TerraPGE::Renderer::DebugClip << TerraPGE::Renderer::TPGE_TEXT_NEW_LINE_TOKEN <<
					DbgShadows << TerraPGE::Renderer::DebugShadowMap << TerraPGE::Renderer::TPGE_TEXT_NEW_LINE_TOKEN <<
					DepthStr << TerraPGE::Renderer::TestDepth << TerraPGE::Renderer::TPGE_TEXT_NEW_LINE_TOKEN;

				TerraPGE::Renderer::RenderingCore::RenderFormattedText(20, 40, outStr.str(), RGB(255, 0, 0));
			}
		}

		if (this->Paused)
		{
			const static std::string PauseTitle = "Paused";
			std::stringstream str;
			str  << PauseTitle;
			TerraPGE::Renderer::RenderingCore::RenderFormattedText(TerraPGE::Renderer::sx / 2, TerraPGE::Renderer::sy / 2, str.str(), RGB(255, 255, 255));
		}

		DrawCrosshair(Gdi);

		const static int rightSideGap = 250;

		if (HoveredRend != nullptr)
		{
			std::stringstream str;

			str << "Object Debug Menu:  " << HoveredRend->mesh->MeshName << "\n";
			str << "Use (MouseWheel) to change menu\n";

			//TerraPGE::Renderer::sx - rightSideGap, 80,

			if(ObjectMenuTab == 0)
				str << std::setprecision(5) << "Object Pos: {" << HoveredRend->Transform.GetLocalPosition() << "} Rot: {" << HoveredRend->Transform.GetWorldRotation() << "} Scale: {" << HoveredRend->Transform.GetLocalScale() << "}\n";
			
			if (ObjectMenuTab == 0)
			{
				str << "{ ";
				if (HoveredRend->mesh->Materials.size() == 0)
				{
					str << "No Materials }\n";
				}
				
				if (HoveredRend->mesh->Materials.size() == 1)
				{
					str << HoveredRend->mesh->Materials[0]->MaterialName << " }\n";
					if (HoveredRend->mesh->Materials[0]->DiffuseMap != nullptr)
					{
						str << HoveredRend->mesh->Materials[0]->DiffuseMap->Name << "\n";
					}
					else
						str << "No Texture\n";
				}
				else
				{
					int i = 0;
					for (; i < HoveredRend->mesh->Materials.size() - 1; i++)
					{
						str << HoveredRend->mesh->Materials[i]->MaterialName << ", ";

						if (i % 4 == 0.0f)
						{
							str << "\n";
						}
					}
					str << HoveredRend->mesh->Materials[i++]->MaterialName << "} ";
				}
			}

			str << "ShaderType: " << (int)HoveredRend->SHADER_TYPE << "\n";
			str << "Physics Enabled: " << HoveredRend->collider.PhysicsEnabled << "\n";

			if (HoveredRend->collider.PhysicsEnabled)
				str << "Velocity: {" << HoveredRend->collider.body.Velocity << "}";

			TerraPGE::Renderer::RenderingCore::RenderFormattedText(20, 300, str.str(), RGB(255, 0, 0));
		}

	}


	static void Settings(ExampleScene* Scene)
	{
		while (!Scene->EndSettings)
		{
			if (GetAsyncKeyState(VK_F11))
			{
				static bool ca = false;

				if (!ca)
					Texture::Delete(Scene->Txt);
				ca = true;
			}
			std::this_thread::sleep_for(std::chrono::milliseconds(300));
		}
	}
};