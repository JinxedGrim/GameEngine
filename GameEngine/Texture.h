#pragma once
#include "EngineCore.h"

#include <iostream>
#include <algorithm>

#define _NULL_TEXTURE_VALUES 255.0f, 0.0f, 255.0f
#define NULL_TEXTURE_COLOR Color(_NULL_TEXTURE_VALUES)
#define NULL_TEXTURE_COLOR_VEC3 Vec3(_NULL_TEXTURE_VALUES)

// Future plans
// Resource system should actually look for images rather than the texture object -- texture obj doesnt store much data compared to images
// Resource system should also count references
// Finish some of the wrapping modes and test
// fix uv issues
// add texture filtering



// call fact create / load
//     this function creates and registers the data
//     during registry a hash is created that points to the obj
//     on delete, make sure to clear the data and deregister (or subtract ref count and delete on 0)

#define CUBEMAP_PX 0
#define CUBEMAP_PY 1
#define CUBEMAP_PZ 2
#define CUBEMAP_NX 3
#define CUBEMAP_NY 4
#define CUBEMAP_NZ 5


class TextureCoords
{
public:

	TextureCoords()
	{
		u = 0;
		v = 0;
		w = 1.0f;
	}

	TextureCoords(float _u, float _v, float _w = 1.0f)
	{
		u = _u;
		v = _v;
		w = _w;
	}

	float u = 0;
	float v = 0;
	float w = 1.0f;

	void __inline CorrectPerspective(float _w)
	{
		if (_w != 0)
		{
			this->u = this->u / _w;
			this->v = this->v / _w;
			this->w = 1.0f / _w;
		}
	}

	TextureCoords Lerp(const TextureCoords& end, float t) const
	{
		TextureCoords result;

		result.u = this->u + (end.u - this->u) * t;
		result.v = this->v + (end.v - this->v) * t;
		result.w = this->w + (end.w - this->w) * t;

		return result;
	}

	__inline Vec3 AsVec3() const
	{
		return
		{
			this->u,
			this->v,
			this->w,
		};
	}

	__inline TextureCoords operator - (const TextureCoords& B)
	{
		return
		{
			this->u - B.u,
			this->v - B.v,
			this->w - B.w
		};
	}

	void Lerped(const TextureCoords& end, float t)
	{
		this->u = this->u + (end.u - this->u) * t;
		this->v = this->v + (end.v - this->v) * t;
		this->w = this->w + (end.w - this->w) * t;
	}
};


class Image2D
{
	std::vector<unsigned char> PixelData = {};
	int Width = 0;
	int Height = 0;
	bool Loaded = false;
	bool StoreNormalized = true;
	std::string Path = "";

	Image2D()
	{

	}

	public:


	bool LoadBMP(const std::string& filename)
	{
		std::ifstream file(filename, std::ios::in | std::ios::binary);

		this->Path = filename;

		if (!file || !file.is_open())
		{
			return false;
		}

		// Read the BMP header
		char header[54];
		file.read(header, 54);

		// Check the BMP signature
		if (header[0] != 'B' || header[1] != 'M')
		{
			file.close();
			return false;
		}

		// Extract width and height from the header
		Width = *(int*)&header[18];
		Height = *(int*)&header[22];
		int colorDepth = *(__int16*)&header[28]; // Bits per pixel

		// Calculate the number of bytes per pixel (based on color depth)
		int bytesPerPixel = colorDepth / 8;

		// Calculate the size of the pixel data (excluding padding)
		int dataSize = Width * Height * bytesPerPixel;

		// Read pixel data
		std::vector<unsigned char> rawPixelData(dataSize);
		file.read(reinterpret_cast<char*>(rawPixelData.data()), dataSize);

		file.close();

		// If color depth is greater than 3 (such as 4), convert to 3 (24 bits)
		if (bytesPerPixel > 3) {
			// Convert to 24-bit (3 bytes per pixel)
			PixelData.resize(Width * Height * 3);
			for (int i = 0, j = 0; i < dataSize; i += bytesPerPixel, j += 3) {
				PixelData[j] = rawPixelData[i];         // Red
				PixelData[j + 1] = rawPixelData[i + 1]; // Green
				PixelData[j + 2] = rawPixelData[i + 2]; // Blue
			}
		}
		else {
			// Color depth is already 3, no need to convert
			PixelData = std::move(rawPixelData);
		}

		this->Loaded = true;
		return true;
	}
	
	std::string GetPath() const
	{
		return this->Path;
	}

	bool LoadSPR(const std::string& filename)
	{
		std::ifstream file(filename, std::ios::in | std::ios::binary);

		if (!file) 
		{
			std::cerr << "Failed to open SPR file." << std::endl;
			return false;
		}

		// Read SPR header (assuming a simple format)
		int sprWidth = 0, sprHeight = 0;
		file.read(reinterpret_cast<char*>(&sprWidth), sizeof(int));
		file.read(reinterpret_cast<char*>(&sprHeight), sizeof(int));


		// Ensure that the header was read correctly
		if (sprWidth <= 0 || sprHeight <= 0) {
			std::cerr << "Invalid SPR file format." << std::endl;
			return false;
		}

		// Update the texture width and height
		this->Width = sprWidth;
		this->Height = sprHeight;

		// Read pixel data
		int dataSize = this->Width * this->Height * 3; // Assuming 3 channels (RGB)
		this->PixelData.resize(dataSize);
		file.read(reinterpret_cast<char*>(this->PixelData.data()), dataSize);

		file.close();

		this->Loaded = true;
		return true;
	}


	static Image2D* Load(const std::string& FilePath)
	{
		Image2D* Out = new Image2D();

		bool Success = false;

		Out->Path = FilePath;

		if (FilePath.find(".bmp") != std::string::npos)
		{
			Success = Out->LoadBMP(FilePath);
		}
		else if (FilePath.find(".spr") != std::string::npos)
		{
			Success = Out->LoadSPR(FilePath);
		}

		if (!Out->Loaded || !Success)
		{
			TerraPGE::Core::LogError("[IMAGE]", "Failed to load texture: " + FilePath, 0);
			return nullptr;
		}

		return Out;
	}


	void SetColorAtPixel(const int x, const int y, const Color& Col)
	{
		int index = (x + this->Width * y) * 3;

		this->PixelData[index] = (int)Col.R;
		this->PixelData[index + 1] = (int)Col.G;
		this->PixelData[index + 2] = (int)Col.B;
	}


	bool IsLoaded() const
	{
		return this->Loaded;
	}


	__inline Color GetColorAtPixel(const int x, const int y) const
	{
		int index = (x + this->Width * y) * 3;

		int b = static_cast<int>(this->PixelData[index]);
		int g = static_cast<int>(this->PixelData[index + 1]);
		int r = static_cast<int>(this->PixelData[index + 2]);

		return Color(r, g, b, 1.0f).Normalized();
	}


	__inline Color GetColorAtPixel(const float U, const float V) const
	{
		float u = (U) * (float)(this->Width - 1);
		float v = (V) * (float)(this->Height - 1);

		u = std::clamp(u, 0.0f, (float)this->Width-1);
		v = std::clamp(v, 0.0f, (float)this->Height-1);

		return this->GetColorAtPixel((int)u, (int)v);
	}


	bool IsSquare()
	{
		if (Width == Height)
		{
			return true;
		}

		return false;
	}


	int GetWidth() const
	{
		return this->Width;
	}


	int GetHeight() const
	{
		return this->Height;
	}


	void Delete()
	{
		this->Loaded = false;
		delete this;
	}
};


class Texture
{
	public:

	enum class WrappingMode
	{
		Clamp,
		Repeat,
		MirroredRepeat
	};

	enum class FilterMode
	{
		Nearest,
		Bilinear
	};

	static inline std::vector<Texture*> LoadedTextures = {};

	private:

	WrappingMode WrapMode;
	Image2D* Image = nullptr;

	~Texture()
	{
		if (Image != nullptr)
		{
			if (Image != nullptr)
			{
				Image->Delete();
				Image = nullptr;
			}
		}
	}


	Texture()
	{
		this->Used = false;
		this->WrapMode = WrappingMode::Clamp;
	}


	Texture(const std::string& Filename, WrappingMode Mode = WrappingMode::Clamp, const std::string& Prefix = "Assets\\")
	{
		TerraPGE::Core::LogInfo("[Texture]", "Loading Texture: " + Filename);
		this->Image = Image2D::Load(Prefix + Filename);

		this->Used = (this->Image != nullptr && this->Image->IsLoaded());
		this->Name = std::to_string(Prefix.length()) + Filename + std::to_string((int)this->WrapMode);
		this->WrapMode = Mode;

		if (this->Used)
			LoadedTextures.push_back(this);
	}

	public:
	bool Used = false;

	std::string GetPath() const
	{
		return this->Image->GetPath();
	}

	void SetWrapMode(WrappingMode WrapMode)
	{
		this->WrapMode = WrapMode;
	}


	std::string Name = "";


	static Texture* Create(const std::string& Filename, WrappingMode Mode = WrappingMode::Clamp, const std::string& Prefix = "Assets\\")
	{
		if (Texture::FindTexture(Filename) != nullptr)
		{
			return FindTexture(Filename);
		}

		return DEBUG_NEW Texture(Filename, Mode, Prefix);
	}


	static Texture* FindTexture(std::string Name)
	{
		for (Texture* T : LoadedTextures)
		{
			if (T->Name == Name)
			{
				return T;
			}
		}

		return nullptr;
	}


	Color GetPixelColor(float u, float v) const
	{
		if (!this || this->Image == nullptr || this->Image->IsLoaded() == false)
		{
			return NULL_TEXTURE_COLOR;
		}

		if (WrapMode == WrappingMode::Repeat)
		{
			u = u - std::floor(u); // Repeat mode
			v = v - std::floor(v);
		}
		else if (WrapMode == WrappingMode::MirroredRepeat)
		{
			if (static_cast<int>(std::floor(u)) % 2) { u = 1.0f - (u - std::floor(u)); }
			else { u = u - std::floor(u); }
			if (static_cast<int>(std::floor(v)) % 2) { v = 1.0f - (v - std::floor(v)); }
			else { v = v - std::floor(v); }
		}

		int Width = this->Image->GetWidth();
		int Height = this->Image->GetHeight();
		
		// Calculate pixel coordinates
		int x = PixelRound(u * (float)(Width - 1.0f));
		int y = PixelRound(v * (float)(Height - 1.0f));

		// Ensure coordinates are within bounds
		x = std::clamp<int>(x, 0, (Width - 1));
		y = std::clamp<int>(y, 0, (Height - 1));

		return this->Image->GetColorAtPixel(x, y);
	}


	static void Delete(Texture*& texture)
	{
		if (texture == nullptr || texture->Used)
		{
			return;
		}

		auto it = std::find(LoadedTextures.begin(), LoadedTextures.end(), texture);

		if (it != LoadedTextures.end())
		{
			texture->LoadedTextures.erase(it);
		}

		delete texture;
		texture = nullptr;
	}


	static void DeleteAllTextures()
	{
		for (Texture* T : LoadedTextures)
		{
			Texture::Delete(T);
		}

		LoadedTextures.clear();
	}
};


class CubeMap
{
	Image2D* Faces[6];
	int FaceSize = 0;

	CubeMap(Image2D* f1, Image2D* f2, Image2D* f3, Image2D* f4, Image2D* f5, Image2D* f6)
	{
		this->Faces[0] = f1;
		this->Faces[1] = f2;
		this->Faces[2] = f3;

		this->Faces[3] = f4;
		this->Faces[4] = f5;
		this->Faces[5] = f6;
	}

	bool CheckFaces()
	{
		for (int i = 0; i < 6; i++)
		{
			if ((Faces[i] == nullptr) || !Faces[i]->IsLoaded() && !Faces[i]->IsSquare())
			{
				return false;
			}
		}

		return true;
	}

	public:

	int GetFaceSize()
	{
		return this->FaceSize;
	}

	static CubeMap* LoadCubemapFromImages(std::string px, std::string py, std::string pz, std::string nx, std::string ny, std::string nz)
	{
		CubeMap* Out = new CubeMap(Image2D::Load(px), Image2D::Load(py), Image2D::Load(pz), Image2D::Load(nx), Image2D::Load(ny), Image2D::Load(nz));

		if (!Out->CheckFaces())
		{
			TerraPGE::Core::LogError("[CUBEMAP]", "Failed to load one or more faces", 0);
			return nullptr;
		}

		Out->FaceSize = Out->Faces[0]->GetWidth();

		return Out;
	}

	static CubeMap* LoadCubemapFromDirectory(const std::string CubemapDirectory, const std::string Ext = ".bmp", const std::string& Prefix = "Assets\\")
	{
		TerraPGE::Core::LogInfo("[CUBEMAP]", "Loading Cubmap textures from dir: " + Prefix + CubemapDirectory);
		return LoadCubemapFromImages(Prefix + CubemapDirectory + "px" + Ext, Prefix + CubemapDirectory + "py" + Ext, Prefix + CubemapDirectory + "pz" + Ext, Prefix + CubemapDirectory + "nx" + Ext, Prefix + CubemapDirectory + "ny" + Ext, Prefix + CubemapDirectory + "nz" + Ext);
	}


	// Color must 0-255
	void SetPixel(const int& x, const int& y, const int& face, const Color& RGB)
	{
		this->Faces[face]->SetColorAtPixel(x, y, RGB);
	}


	Color Sample(int x, int y, int face)
	{
		return this->Faces[face]->GetColorAtPixel(x, y).Denormalized();
	}
	

	Color Sample(const Vec3& viewDirection)
	{
		const float ax = fabsf(viewDirection.x);
		const float ay = fabsf(viewDirection.y);
		const float az = fabsf(viewDirection.z);

		float u, v;
		int face;

		if (ax >= ay && ax >= az)
		{
			const float inv = 1.0f / ax;
			const bool positive = viewDirection.x > 0.0f;

			u = (positive ? -viewDirection.z : viewDirection.z) * inv;
			v = viewDirection.y * inv;
			face = positive ? CUBEMAP_PX : CUBEMAP_NX;
		}
		else if (ay >= az)
		{
			const float inv = 1.0f / ay;
			const bool positive = viewDirection.y > 0.0f;

			u = viewDirection.x * inv;
			v = (positive ? -viewDirection.z : viewDirection.z) * inv;
			face = positive ? CUBEMAP_PY : CUBEMAP_NY;
		}
		else
		{
			const float inv = 1.0f / az;
			const bool positive = viewDirection.z > 0.0f;

			u = (positive ? viewDirection.x : -viewDirection.x) * inv;
			v = viewDirection.y * inv;
			face = positive ? CUBEMAP_PZ : CUBEMAP_NZ;
		}

		u = (u + 1.0f) * 0.5f;
		v = (v + 1.0f) * 0.5f;

		return Faces[face]->GetColorAtPixel(u, v);
	}
};