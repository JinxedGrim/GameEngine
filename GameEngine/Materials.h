#pragma once
#include "EngineCore.h"

#define _NULL_MATERIAL_VALUES 1.0f, 0.0f, 1.0f
#define NULL_MATERIAL_COLOR Color(_NULL_MATERIAL_VALUES)
#define NULL_MATERIAL_COLOR_VEC3 Vec3(_NULL_MATERIAL_VALUES)

#define SoftUnlitMatAmbient Vec3(0.15f, 0.15f, 0.15f)
#define SoftUnlitMatDiffuse Vec3(0.25f, 0.25f, 0.25f)
#define SoftUnlitMatSpecular Vec3(0.1f, 0.1f, 0.1f)

class Material
{
public:
	// Blinn phong coloringws
	Vec3 AmbientColor = Vec3(0.0f, 0.0f, 0.0f);
	Vec3 DiffuseColor = Vec3(0.0f, 0.0f, 0.0f);
	Vec3 SpecularColor = Vec3(0.0f, 0.0f, 0.0f);
	Vec3 EmissiveColor = Vec3(_NULL_MATERIAL_VALUES);
	// Blinn Phong constants
	float Shininess = 32.0f;
	float EmissiveStrength = 1.0f;
	float Reflectivity = 0.0f;     // For mirror/reflection intensity (not implemented)
	float Opacity = 1.0f;          // For transparency or alpha blending (not implemented)
	float RefractiveIndex = 1.0f;  // For refraction (not implemented)

	// Core PBR params
	float Metallic = 0.0f;          // 0 = dielectric, 1 = metal
	float Roughness = 0.5f;         // Microfacet roughness
	float AO = 1.0f;                // Ambient occlusion multiplier

	float Clearcoat = 0.0f;           // Additional specular coating
	float ClearcoatRoughness = 0.1f;
	float Sheen = 0.0f;               // Soft grazing-angle reflection
	float SheenRoughness = 0.5f;


	// Blinn phong textures
	Texture* AmbientMap = nullptr;
	Texture* DiffuseMap = nullptr;
	Texture* SpecularMap = nullptr;
	Texture* EmissiveMap = nullptr;
	Texture* NormalMap = nullptr; 
	Texture* HeightMap = nullptr; // (for parallax/displacement)

	Texture* RoughnessMap = nullptr; // used as shininess map in blinn-phong, roughness map in pbr
	Texture* MetallicMap = nullptr;
	Texture* AOMap = nullptr;

	// add more properties TODO
	// ALSO TEXTURE MAPS (::

	std::string MaterialName = "NullMat";

	static inline std::vector<Material*> LoadedMaterials = {};


	static Material* FindMaterial(std::string MtlName)
	{
		for (Material* M : LoadedMaterials)
		{
			if (M->MaterialName == MtlName)
			{
				return M;
			}
		}

		return nullptr;
	}


	static Material* LoadMaterialFile(std::string MtlFn, std::string MtlName, const std::string& Prefix = "Assets\\")
	{
		Material* Mat = FindMaterial(MtlName);

		if (Mat != nullptr)
		{
			return Mat;
		}
		else
		{
			Mat = DEBUG_NEW Material(MtlName);
		}

		std::ifstream mtlFile(Prefix + MtlFn);
		if (!mtlFile.is_open())
		{
#ifdef _DEBUG
			TerraPGE::Core::LogError("[MATERIAL]", "Failed to load: " + Prefix + MtlFn, 0);
#endif
			delete Mat;
			Mat = GetNullMaterial();
			return Mat;
		}

		std::string line;
#ifdef _DEBUG
		TerraPGE::Core::LogInfo("[MATERIAL]", "Loading Material: " + Prefix + MtlFn);
#endif
		while (std::getline(mtlFile, line))
		{
			std::stringstream ss(line);
			std::string keyword;
			ss >> keyword;

			if (keyword == "newmtl")
			{
				std::string name;
				ss >> name;

				if (name == MtlName)
				{
					Mat->MaterialName = name;

					Mat->EmissiveStrength = 0.0f;

					while (std::getline(mtlFile, line))
					{
						std::stringstream ssProp(line);
						std::string propKeyword;
						ssProp >> propKeyword;

						if (line.find("newmtl") != std::string::npos)
							break;

						else if (propKeyword == "Ka")
						{
							ssProp >> Mat->AmbientColor.x >> Mat->AmbientColor.y >> Mat->AmbientColor.z;
						}
						else if (propKeyword == "Kd")
						{
							ssProp >> Mat->DiffuseColor.x >> Mat->DiffuseColor.y >> Mat->DiffuseColor.z;
						}
						else if (propKeyword == "Ke")
						{
							ssProp >> Mat->EmissiveColor.x >> Mat->EmissiveColor.y >> Mat->EmissiveColor.z;
						}
						else if (propKeyword == "Ks")
						{
							ssProp >> Mat->SpecularColor.x >> Mat->SpecularColor.y >> Mat->SpecularColor.z;
						}
						else if (propKeyword == "Ns")
						{	
							ssProp >> Mat->Shininess;
						}
						else if (propKeyword == "Es")
						{
							ssProp >> Mat->EmissiveStrength;
						}
						else if (propKeyword == "AO")
						{
							ssProp >> Mat->AO;
						}
						else if (propKeyword == "Pr")
						{
							ssProp >> Mat->Roughness;
						}
						else if (propKeyword == "Pm")
						{
							ssProp >> Mat->Metallic;
						}
						else if (propKeyword == "Ni")
						{
							ssProp >> Mat->RefractiveIndex;
						}
						else if (propKeyword == "Kr")
						{
							ssProp >> Mat->Reflectivity;
						}
						else if (propKeyword == "map_Ka")
						{
							std::string textureFilePath;
							ssProp >> textureFilePath;
							if (textureFilePath != "")
							{
#ifdef _DEBUG
								TerraPGE::Core::LogInfo("[MATERIAL]", "Loading Texture (ka): " + textureFilePath);
#endif
								Texture* txt = Texture::Create(textureFilePath, Texture::WrappingMode::Clamp, Prefix);
								Mat->AddAmbientMap((txt));
							}
						}
						else if (propKeyword == "map_Kd")
						{
							std::string textureFilePath;
							ssProp >> textureFilePath;
							if (textureFilePath != "")
							{
#ifdef _DEBUG
								TerraPGE::Core::LogInfo("[MATERIAL]", "Loading Texture (kd): " + textureFilePath);
#endif
								Texture* txt = Texture::Create(textureFilePath, Texture::WrappingMode::Clamp, Prefix);
								Mat->AddTexture(txt);
							}
						}
						else if (propKeyword == "map_Ks")
						{
							std::string textureFilePath;
							ssProp >> textureFilePath;
							if (textureFilePath != "")
							{
#ifdef _DEBUG
								TerraPGE::Core::LogInfo("[MATERIAL]", "Loading Texture (ks): " + textureFilePath);
#endif
								Texture* txt = Texture::Create(textureFilePath, Texture::WrappingMode::Clamp, Prefix);
								Mat->AddSpecularMap(txt);
							}
						}
						else if (propKeyword == "map_Bump")
						{
							std::string textureFilePath;
							ssProp >> textureFilePath;
							if (textureFilePath != "")
							{
#ifdef _DEBUG
								TerraPGE::Core::LogInfo("[MATERIAL]", "Loading Texture (kd): " + textureFilePath);
#endif
								Texture* txt = Texture::Create(textureFilePath, Texture::WrappingMode::Clamp, Prefix);
								Mat->AddNormalMap(txt);
							}
						}
						else if (propKeyword == "map_Ke")
						{
							std::string textureFilePath;
							ssProp >> textureFilePath;
							if (textureFilePath != "")
							{
#ifdef _DEBUG
								TerraPGE::Core::LogInfo("[MATERIAL]", "Loading Texture (e): " + textureFilePath);
#endif
								Texture* txt = Texture::Create(textureFilePath, Texture::WrappingMode::Clamp, Prefix);
								Mat->AddEmissiveMap(txt);
							}
						}
						else if (propKeyword == "#")
						{
							continue;
						}
						else if (propKeyword == "illum")
						{
							// Set shader type
							continue;
						}
						else if (propKeyword == "d")
						{
							ssProp >> Mat->Opacity;
						}
						else if (propKeyword.empty())
						{
							continue;
						}
						else
						{
							TerraPGE::Core::LogWarning("[MATERIAL]", "Unknown keyword: " + propKeyword);
						}
					}

					break;
				}
			}
		}

		LoadedMaterials.push_back(Mat);
		mtlFile.close();
		return Mat;
	}


	static Material* CreateMaterial(Vec3 AmbientColor, Vec3 DiffuseColor, Vec3 SpecularColor, float Shininess, std::string MtlName="")
	{
		Material* Mat = FindMaterial(MtlName);

		if (Mat == nullptr)
		{
			Mat = DEBUG_NEW Material(AmbientColor, DiffuseColor, SpecularColor, Shininess, MtlName);
		}

		return Mat;
	}


	static bool SaveAsMtl(Material* Mat, std::string Path, std::string Prefix="Assets\\")
	{
		std::ofstream File(Prefix + Path);

		if (!File.is_open())
		{
#ifdef _DEBUG
			TerraPGE::Core::LogError(
				"[MATERIAL]",
				"Failed to save: " + Prefix + Path,
				0
			);
#endif
			return false;
		}

		File << std::fixed << std::setprecision(6);

		File << "# TerraPGE Extended Material\n";
		File << "# Blinn-Phong + PBR\n\n";

		File << "newmtl " << Mat->MaterialName << "\n\n";

		// Surface properties
		File << "# Surface Colors\n";

		File << "Ka "
			<< Mat->AmbientColor.x << " "
			<< Mat->AmbientColor.y << " "
			<< Mat->AmbientColor.z << "\n";

		File << "Kd "
			<< Mat->DiffuseColor.x << " "
			<< Mat->DiffuseColor.y << " "
			<< Mat->DiffuseColor.z << "\n";

		File << "Ks "
			<< Mat->SpecularColor.x << " "
			<< Mat->SpecularColor.y << " "
			<< Mat->SpecularColor.z << "\n";

		File << "Ke "
			<< Mat->EmissiveColor.x << " "
			<< Mat->EmissiveColor.y << " "
			<< Mat->EmissiveColor.z << "\n\n";

		// Blinn-Phong properties
		File << "# Blinn-Phong Properties\n";

		File << "Ns " << Mat->Shininess << "\n";
		File << "d " << Mat->Opacity << "\n";
		File << "illum 2\n\n";

		// Extended PBR properties
		File << "# TerraPGE Extended Properties\n";

		File << "Pr " << Mat->Roughness << "\n";
		File << "Pm " << Mat->Metallic << "\n";
		File << "Ni " << Mat->RefractiveIndex << "\n";
		File << "Kr " << Mat->Reflectivity << "\n";
		File << "Es " << Mat->EmissiveStrength << "\n";
		File << "AO " << Mat->AO << "\n\n";

		// Texture maps
		File << "# Texture Maps\n";

		if (Mat->AmbientMap != nullptr)
			File << "map_Ka " << Mat->AmbientMap->GetPath() << "\n";

		if (Mat->DiffuseMap != nullptr)
			File << "map_Kd " << Mat->DiffuseMap->GetPath() << "\n";

		if (Mat->SpecularMap != nullptr)
			File << "map_Ks " << Mat->SpecularMap->GetPath() << "\n";

		if (Mat->EmissiveMap != nullptr)
			File << "map_Ke " << Mat->EmissiveMap->GetPath() << "\n";

		if (Mat->RoughnessMap != nullptr)
			File << "map_Ns " << Mat->RoughnessMap->GetPath() << "\n";

		if (Mat->MetallicMap != nullptr)
			File << "map_Pm " << Mat->MetallicMap->GetPath() << "\n";

		if (Mat->NormalMap != nullptr)
			File << "map_Bump " << Mat->NormalMap->GetPath() << "\n";

		if (Mat->HeightMap != nullptr)
			File << "map_height " << Mat->HeightMap->GetPath() << "\n";

		if (Mat->AOMap != nullptr)
			File << "map_AO " << Mat->AOMap->GetPath() << "\n";

		File.close();

#ifdef _DEBUG
		TerraPGE::Core::LogInfo(
			"[MATERIAL]",
			"Saved Material: " + Prefix + Path
		);
#endif

		return true;
	}


	// Need to copy the mat instead of returning it somehow or block modifications to this? 
	// But honestly if a user is grabbing the null mat they can change it if they want i guess
	// Not sure on the correct solution TODO
	static Material* GetNullMaterial()
	{
		Material* RetMat = FindMaterial("NullMat");
		if (RetMat == nullptr)
		{
			RetMat = DEBUG_NEW Material(Vec3(0,0,0), Vec3(0, 0, 0), Vec3(0, 0, 0), 0.0f, "NullMat");

			if (RetMat == nullptr)
			{
				throw;
			}

			RetMat->EmissiveColor = NULL_MATERIAL_COLOR_VEC3;
			RetMat->EmissiveStrength = 1.0f;
		}

		return RetMat;
	}


	size_t GetLoadedMatsSize()
	{
		return this->LoadedMaterials.size();
	}


	void Delete()
	{
		auto it = std::find(LoadedMaterials.begin(), LoadedMaterials.end(), this);

		if (it != LoadedMaterials.end())
		{
			this->LoadedMaterials.erase(it);
		}

		// TODO delete textures associated with this material if needed

		delete this;
	}


	static void DeleteAllMaterials()
	{
		for (Material* M : LoadedMaterials)
		{
			delete M;
		}

		LoadedMaterials.clear();
	}

	
	void AddAmbientMap(Texture* Tex)
	{
		this->AmbientMap = Tex;
	}


	void AddSpecularMap(Texture* Tex)
	{
		this->SpecularMap = Tex;
	}


	void AddNormalMap(Texture* Tex)
	{
		this->NormalMap = Tex;
	}


	void AddEmissiveMap(Texture* Tex)
	{
		this->EmissiveMap = Tex;
	}


	void AddRoughnessMap(Texture* Tex)
	{
		this->RoughnessMap = Tex;
	}


	void AddMetallicMap(Texture* Tex)
	{
		this->MetallicMap = Tex;
	}


	void AddAOMap(Texture* Tex)
	{
		this->AOMap = Tex;
	}


	void AddHeightMap(Texture* Tex)
	{
		this->HeightMap = Tex;
	}


	void AddTexture(Texture* Tex)
	{
		this->DiffuseMap = Tex;
	}

private:

	Material(const std::string& Uri)
	{
		this->AmbientColor = Vec3(0.0f, 0.0f, 0.0f);
		this->DiffuseColor = Vec3(0.0f, 0.0f, 0.0f);
		this->SpecularColor = Vec3(0.0f, 0.0f, 0.0f);
		this->EmissiveColor = Vec3(_NULL_MATERIAL_VALUES);

		//Core Blinn Phong
		this->Shininess = 32.0f;
		this->EmissiveStrength = 0.0f;
		this->Reflectivity = 0.0f;     // For mirror/reflection intensity TODO
		this->Opacity = 1.0f;          // For transparency or alpha blending
		this->RefractiveIndex = 1.0f;  // For refraction (TODO)

		// Core PBR params
		this->Metallic = 0.0f;          // 0 = dielectric, 1 = metal
		this->Roughness = 0.5f;         // Microfacet roughness
		this->AO = 1.0f;                // Ambient occlusion multiplier

		this->MaterialName = Uri;

		this->DiffuseMap = nullptr;
		this->SpecularMap = nullptr;
		this->NormalMap = nullptr;
		this->EmissiveMap = nullptr;
		this->RoughnessMap = nullptr;
		this->MetallicMap = nullptr;
		this->AOMap = nullptr;
		this->HeightMap = nullptr; // (for parallax/displacement)
	}


	Material(Vec3 AmbientColor, Vec3 DiffuseColor, Vec3 SpecularColor, float Shininess, const std::string& Uri)
	{
		this->AmbientColor = AmbientColor;
		this->DiffuseColor = DiffuseColor;
		this->SpecularColor = SpecularColor;
		this->Shininess = Shininess;

		this->EmissiveColor = Vec3(0.0f, 0.0f, 0.0f);
		this->EmissiveStrength = 0.0f;

		this->Shininess = 32.0f;
		this->Reflectivity = 0.0f;     // For mirror/reflection intensity TODO
		this->Opacity = 1.0f;          // For transparency or alpha blending
		this->RefractiveIndex = 1.0f;  // For refraction (TODO)

		this->MaterialName = Uri;

		LoadedMaterials.push_back(this);
	}


	~Material()
	{

	}
};

