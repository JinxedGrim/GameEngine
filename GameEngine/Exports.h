#pragma once
#ifdef TPGE_EXPORTS
#define TPGE_API extern "C" __declspec(dllexport)
#else
#define TPGE_API 
#endif
#include "TerraPGE.h"
#include "MatXViewerScene.h"

namespace TerraPGE
{
	namespace API
	{
		TPGE_API void CreateDefaultWindow()
		{
			BrushPP ClearBrush = (HBRUSH)GetStockObject(LTGRAY_BRUSH);
			WndCreatorW Wnd = WndCreatorW(CS_OWNDC, L"GameEngine", L"Game Engine", LoadCursorW(NULL, IDC_ARROW), NULL, ClearBrush, (DWORD)WndExModes::BorderLessEx, (DWORD)WndModes::BorderLess | (DWORD)WndModes::ClipChildren, 0, 0, TerraPGE::Renderer::sx, TerraPGE::Renderer::sy);
		}

		namespace _Engine
		{
			struct GraphicsSettings
			{
				bool UseHDR;
				bool DoGammaCorrection;
				bool DebugClip;
				bool DebugShadowMap;
				bool DebugColliders;
				bool DebugDepthBuffer;
				bool DoLighting;
				int shadowMapWidth;
				int shadowMapHeight;
			};

			TPGE_API void SetGraphicsSettings(GraphicsSettings settings)
			{
				TerraPGE::Renderer::UseHDR = settings.UseHDR;
				TerraPGE::Renderer::DoGammaCorrection = settings.DoGammaCorrection;
				TerraPGE::Renderer::DebugClip = settings.DebugClip;
				TerraPGE::Renderer::DebugShadowMap = settings.DebugShadowMap;
				TerraPGE::DebugColliders = settings.DebugColliders;
				TerraPGE::Renderer::DebugDepthBuffer = settings.DebugDepthBuffer;
				TerraPGE::Renderer::DoLighting = settings.DoLighting;
				TerraPGE::Renderer::ShadowMapWidth = settings.shadowMapWidth;
				TerraPGE::Renderer::ShadowMapHeight = settings.shadowMapHeight;
			}

			TPGE_API GraphicsSettings GetGraphicsSettings()
			{
				GraphicsSettings settings;
				settings.UseHDR = TerraPGE::Renderer::UseHDR;
				settings.DoGammaCorrection = TerraPGE::Renderer::DoGammaCorrection;
				settings.DebugClip = TerraPGE::Renderer::DebugClip;
				settings.DebugShadowMap = TerraPGE::Renderer::DebugShadowMap;
				settings.DebugColliders = TerraPGE::DebugColliders;
				settings.DebugDepthBuffer = TerraPGE::Renderer::DebugDepthBuffer;
				settings.DoLighting = TerraPGE::Renderer::DoLighting;
				settings.shadowMapWidth = TerraPGE::Renderer::ShadowMapWidth;
				settings.shadowMapHeight = TerraPGE::Renderer::ShadowMapHeight;
				return settings;
			}
		}


		namespace _Scene
		{
			TPGE_API void DestroyScene(void* scene)
			{
				MatXViewerScene* exScene = static_cast<MatXViewerScene*>(scene);
				if (exScene)
				{
					delete exScene;
				}
			}

			TPGE_API void* GetCurrentScene()
			{
				return TerraPGE::CurrScene;
			}
		}


		namespace _Camera
		{
			TPGE_API void* GetMainCamera(void* scene)
			{
				MatXViewerScene* exScene = static_cast<MatXViewerScene*>(scene);
				if (exScene && exScene->MainCamera)
				{
					return exScene->MainCamera;
				}

				return nullptr;
			}

			TPGE_API void ChangeCameraPosition(void* Cam, float x, float y, float z)
			{
				((Camera*)Cam)->SetLocalPosition(Vec3(x, y, z));
				Camera* CamPtr = (Camera*)Cam;
			}
		}

		namespace ObjectInterface
		{
			struct MaterialInfo
			{
				Vec3 AmbientColor;
				Vec3 DiffuseColor;
				Vec3 SpecularColor;
				Vec3 EmissiveColor;

				float EmissiveStrength;
				float Shininess;
				float Reflectivity;
				float Opacity;
				float RefractiveIndex;
				float Metallic;
				float Roughness;
				float AO;

				void* DiffuseMap;
				void* SpecularMap;
				void* EmissiveMap;
				void* NormalMap;

				char* MaterialName;
			};


			struct MeshInfo
			{

			};


			namespace Material
			{
				TPGE_API void SetMaterialInfo(MaterialInfo Info, void* Material)
				{
					if (Material == nullptr)
						return;

					::Material* mat = static_cast<::Material*>(Material);
					mat->AmbientColor = Info.AmbientColor;
					mat->DiffuseColor = Info.DiffuseColor;
					mat->AddTexture((::Texture*)Info.DiffuseMap);
					mat->SpecularColor = Info.SpecularColor;
					mat->AddSpecularMap((::Texture*)Info.SpecularMap);
					mat->EmissiveColor = Info.EmissiveColor;
					mat->AddEmissiveMap((::Texture*)Info.EmissiveMap);
					mat->EmissiveStrength = Info.EmissiveStrength;
					mat->AddNormalMap((::Texture*)Info.NormalMap);
					mat->Shininess = Info.Shininess;
					mat->Reflectivity = Info.Reflectivity;
					mat->Opacity = Info.Opacity;
					mat->RefractiveIndex = Info.RefractiveIndex;
					mat->Metallic = Info.Metallic;
					mat->Roughness = Info.Roughness;
					mat->AO = Info.AO;
				}


				TPGE_API void* CreateMaterial(MaterialInfo info)
				{
					::Material* mat = ::Material::CreateMaterial(info.AmbientColor, info.DiffuseColor, info.SpecularColor, info.Shininess, std::string(info.MaterialName));
					SetMaterialInfo(info, mat);
					return mat;
				}


				TPGE_API void* LoadMaterial(std::string MaterialFilePath, std::string MtlName, std::string Prefix = "Assets\\")
				{
					return ::Material::LoadMaterialFile(MaterialFilePath, MtlName, Prefix);
				}

				TPGE_API void** GetAllLoadedMaterials()
				{
					return (void**)(::Material::LoadedMaterials.data());
				}


				namespace Texture
				{
					TPGE_API void* CreateTexture()
					{
//						return ::Texture::Create(Vec3(info.ACr, info.ACg, info.ACb), Vec3(info.DCr, info.DCg, info.DCb), Vec3(info.SCr, info.SCg, info.SCb), info.Es, std::string(info.MaterialName));
						return nullptr;
					}

					// load texture from file

					TPGE_API void** GetAllLoadedTextures()
					{
						return (void**)(::Texture::LoadedTextures.data());
					}
				}
			}


			TPGE_API size_t GetObjectCount(void* scene)
			{
				MatXViewerScene* exScene = static_cast<MatXViewerScene*>(scene);
				if (exScene)
				{
					return exScene->GetObjects()->size();
				}

				return 0;
			}


			TPGE_API char* GetObjectName(void* object)
			{
				TerraPGE::Renderable* rend = static_cast<TerraPGE::Renderable*>(object);
				if (rend)
				{
					return (char*)rend->mesh->MeshName.c_str();
				}
				return nullptr;
			}


			TPGE_API void* GetObjectAt(void* scene, __int32 index)
			{
				MatXViewerScene* exScene = static_cast<MatXViewerScene*>(scene);
				if (exScene)
				{
					const std::vector<TerraPGE::Renderable*>* objects = exScene->GetObjects();
					if (index >= 0 && index < objects->size()) 
					{
						return (*objects)[index];
					}
				}
				return nullptr;
			}


			TPGE_API __int32 GetMaterialCount(void* object)
			{
				return static_cast<TerraPGE::Renderable*>(object)->mesh->Materials.size();
			}


			TPGE_API MaterialInfo GetMaterialInfo(void* object, __int32 mIdx)
			{
				TerraPGE::Renderable* rend = static_cast<TerraPGE::Renderable*>(object);

				::Material* mat = rend->mesh->Materials[mIdx];

				MaterialInfo info = {};

				info.AmbientColor = mat->AmbientColor;
				info.DiffuseColor = mat->DiffuseColor;
				info.SpecularColor = mat->SpecularColor;
				info.EmissiveColor = mat->EmissiveColor;
				info.EmissiveStrength = mat->EmissiveStrength;
				info.Shininess = mat->Shininess;
				info.Reflectivity = mat->Reflectivity;	
				info.AO = mat->AO;
				info.Opacity = mat->Opacity;
				info.RefractiveIndex = mat->RefractiveIndex;


				if(mat->DiffuseMap)
					info.DiffuseMap = mat->DiffuseMap;

				if (mat->SpecularMap)
					info.SpecularMap = mat->SpecularMap;

				if (mat->NormalMap)
					info.NormalMap = mat->NormalMap;

				if (mat->EmissiveMap)	
					info.EmissiveMap = mat->EmissiveMap;

				if (!mat->MaterialName.empty())
					info.MaterialName = _strdup(mat->MaterialName.c_str());

				return info;
			}


			TPGE_API void* GetObjectMaterial(void* object, __int32 mIdx)
			{
				TerraPGE::Renderable* rend = static_cast<TerraPGE::Renderable*>(object);
				
				if (rend && !rend->mesh->Materials.empty())
				{
					return rend->mesh->Materials[mIdx];
				}

				return nullptr;
			}


			TPGE_API void SetObjectMaterial(void* object, void* material)
			{
				TerraPGE::Renderable* rend = static_cast<TerraPGE::Renderable*>(object);
				::Material* mat = static_cast<::Material*>(material);
				if (rend && mat)
				{
					rend->mesh->ForceMatInfo((::Material*)material);
				}
			}
			

			TPGE_API void SetObjectMaterialInfo(void* object, __int32 mIdx, MaterialInfo& info)
			{
				TerraPGE::Renderable* rend = static_cast<TerraPGE::Renderable*>(object);
				::Material* mat = rend->mesh->Materials[mIdx];

				::TerraPGE::API::ObjectInterface::Material::SetMaterialInfo(info, mat);
			}


			TPGE_API void GetMeshInfo()
			{

			}


			TPGE_API void GetRootObject()
			{

			}



		}
	}
}



// need a way to provide a scene to the engine from the outside, maybe a function pointer or a scene factory
// maybe serialized scene?
TPGE_API void RunEngine(HWND WndHnd)
{
	WndCreatorW Wnd = WndCreatorW(WndHnd);

#ifdef _DEBUG
	TerraPGE::Renderer::RenderingUtils::OpenConsole();
#endif

	MatXViewerScene* ExScene = new MatXViewerScene();

	TerraPGE::Run(Wnd, ExScene);
}