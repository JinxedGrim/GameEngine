#pragma once
#include "Renderable.h"

// TODO:
// Cahnge MainCamera to something that specifys that its the camera being rendered
// Make gameobject what is stored for roots (overloadable types) 
// Maybe rework renderable into a component system so that it can be attached to gameobjects and other things rather tham being a gameobject itself
//



namespace TerraPGE
{
	typedef void(__fastcall* BeginScene_T)(WndCreator&);
	typedef void(__fastcall* DoTick_T)(GdiPP*, WndCreator&, const float&, std::vector<Renderable*>*, std::vector<LightObject*>*);
	typedef void(__fastcall* EndScene_T)();


	class Scene
	{
		// store a list of assets -- this list should be immutable and only be cleared when the scene is destroyed
		std::vector<TerraPGE::Renderable*> RenderQueue;
		std::vector<LightObject*> Lights;
		std::vector<TerraPGE::Renderable*> Roots;

	public:
		EnvironmentRenderable* SkyboxToRender = nullptr;
		Camera* MainCamera;

		Scene()
		{
			this->MainCamera = nullptr;
		}

		void AddToRenderQueue(Renderable* Object)
		{
			this->RenderQueue.push_back(Object);
		}


		void ClearRenderQueue()
		{
			this->RenderQueue.clear();
		}


		void AddLight(LightObject* Object)
		{
			this->Lights.push_back(Object);
		}


		void ClearLights()
		{
			this->Lights.clear();
		}


		// certainly a proper way is to copy TODO
		const std::vector<Renderable*>* GetObjects()
		{
			return &this->RenderQueue;
		}

		
		// certainly a proper way is to copy TODO
		const std::vector<LightObject*>* GetLights()
		{
			return &this->Lights;
		}


		const std::vector <Renderable*> GetRoots() 
		{
			std::vector<Renderable*> roots;

			for (Renderable* Obj : RenderQueue)
			{
				if (Obj->Transform.Parent == nullptr)
				{
					roots.push_back(Obj);
				}
			}

			return roots;
		}


		static void ClearAllLoadedAssets()
		{
			Material::DeleteAllMaterials();
			Texture::DeleteAllTextures();
		}


		virtual void BeginScene(WndCreator&) = 0;
		
		
		virtual void RunTick(GdiPP*, WndCreator&, const float&) = 0;
		
		
		virtual void DrawSceneGUI(GdiPP* Gdi, const float& ElapsedTime) = 0;
		
		
		virtual void DrawLoadingScreen(GdiPP* Gdi) = 0;
	
		
		virtual void EndScene()
		{
			TerraPGE::Core::LogInfo("[SCENE]", "EndScene Called");

			ClearAllLoadedAssets();

			if (this->SkyboxToRender)
				delete this->SkyboxToRender;

			if (this->MainCamera)
				delete this->MainCamera;
		}
	};
}