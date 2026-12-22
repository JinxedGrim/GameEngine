#pragma once
#include "Math.h"
#include "GameObject.h"

//TODO
// Fix presets 
// Add spotlights
// Fix shadow mapping for point light

enum class LightTypes
{
	PointLight = 0,
	DirectionalLight = 1,
	SpotLight = 2,
};


class LightObject : public GameObject
{
public:

	float ShadowMapBias = 0.005f;

	LightObject() = delete;

	bool IsVpDirty = true;


	LightObject(
		Vec3 Pos,
		Vec3 LightColor = Vec3(253, 251, 211),
		float AmbientCoeff = 0.1f,
		float DiffuseCoeff = 0.25f,
		float SpecularCoeff = 0.5f,
		float Near = 0.1f,
		float Far = 100.0f)
		: GameObject(Vec3(1.0f, 1.0f, 1.0f), Vec3(0.0f, 0.0f, 0.0f), Pos)
	{
		this->InitializeLight(LightColor, AmbientCoeff, DiffuseCoeff, SpecularCoeff, Near, Far);
		this->LightMesh = PrimitiveMeshes::CubeMesh;
	}


	LightObject(
		Vec3 Pos,
		Vec3 LightColor,
		float AmbientCoeff,
		float DiffuseCoeff,
		float SpecularCoeff,
		Mesh LightMesh,
		float Near = 0.1f,
		float Far = 100.0f)
		: GameObject(Vec3(1.0f, 1.0f, 1.0f), Vec3(0.0f, 0.0f, 0.0f), Pos)
	{
		this->InitializeLight(LightColor, AmbientCoeff, DiffuseCoeff, SpecularCoeff, Near, Far);
		this->LightMesh = LightMesh;
	}


	virtual Vec3 GetLightDirection()
	{
		return this->Transform.GetWorldForward().Normalized();
	}


	virtual void CalcVpMats() = 0;

	virtual int SelectVpMat(Vec3 FragPos) = 0;

	virtual Vec4 CalcNdc(Vec4 InterpolatedPos) = 0;

	virtual __inline bool SampleShadowMap(
		float* ShadowMap,
		__int64 W,
		__int64 H,
		Vec3 WorldPos,
		float* ShadowDepth,
		float* ShadowMapDepth) = 0;


	__inline void EnsureVpMats()
	{
		if (this->IsVpDirty)
			this->CalcVpMats();
	}


	__inline void MarkVpDirty()
	{
		this->IsVpDirty = true;
	}


	// Color should be in [0-255], its stored as [0-1] internally to reduce shader calculations
	__inline void SetColor(const Vec3& NewColor)
	{
		this->Color = NewColor / 255.0f;
	}


	__inline void SetAmbientCoeff(float NewAmb)
	{
		this->AmbientCoeff = NewAmb;
	}


	__inline void SetDiffuseCoeff(float NewDiff)
	{
		this->DiffuseCoeff = NewDiff;
	}


	__inline void SetSpecularCoeff(float NewSpec)
	{
		this->SpecularCoeff = NewSpec;
	}


	__inline void SetShadowMapBias(float NewBias)
	{
		this->ShadowMapBias = NewBias;
	}


	__inline void SetCastsShadows(bool NewValue)
	{
		this->CastsShadows = NewValue;
	}


	__inline void SetRender(bool NewValue)
	{
		this->Render = NewValue;
	}


	__inline void SetFar(float NewFar)
	{
		this->Far = NewFar;
		this->MarkVpDirty();
	}


	__inline void SetNear(float NewNear)
	{
		this->Near = NewNear;
		this->MarkVpDirty();
	}


	__inline void SetClipPlanes(float NewNear, float NewFar)
	{
		this->Near = NewNear;
		this->Far = NewFar;
		this->MarkVpDirty();
	}


	LightTypes Type = LightTypes::DirectionalLight;

	Vec3 UpVector = Vec3(0, 1, 0);
	Vec3 Color = Vec3(253, 251, 211);

	Matrix VpMatrices[6] = { Matrix().CreateIdentity() };

	Mesh LightMesh = Mesh();

	bool Render = false;
	bool CastsShadows = false;

	float AmbientCoeff = 0.1f;
	float SpecularCoeff = 0.5f;
	float DiffuseCoeff = 0.25f;

	float Far = 100.0f;
	float Near = 0.1f;


protected:

	void InitializeLight(
		Vec3 LightColor,
		float AmbientCoeff,
		float DiffuseCoeff,
		float SpecularCoeff,
		float Near,
		float Far)
	{
		this->Color = LightColor / 255.0f;

		this->AmbientCoeff = AmbientCoeff;
		this->DiffuseCoeff = DiffuseCoeff;
		this->SpecularCoeff = SpecularCoeff;

		this->Near = Near;
		this->Far = Far;

		this->Render = false;
		this->CastsShadows = false;
		this->IsVpDirty = true;
	}
};


class DirectionalLight : public LightObject
{
	float _lightDistance = 50.0f;

	float Left = -40.0f;
	float Right = 40.0f;
	float Top = 40.0f;
	float Bottom = -40.0f;

	Vec3 LightDirection = Vec3(0, -1, 0);
	Vec3 CenterPoint = Vec3();


public:

	DirectionalLight()
		: DirectionalLight(
			Vec3(0, -1, 0),
			50.0f,
			Vec3(255, 244, 220),
			-40.0f, 40.0f,
			-40.0f, 40.0f,
			0.05f, 1.0f, 0.05f,
			Vec3())
	{
	}


	DirectionalLight(
		Vec3 LightDir,
		float LightDistance,
		Vec3 LightColor = Vec3(255, 244, 220),
		float Left = -40.0f,
		float Right = 40.0f,
		float Bottom = -40.0f,
		float Top = 40.0f,
		float AmbientCoeff = 0.05f,
		float DiffuseCoeff = 1.0f,
		float SpecularCoeff = 0.05f,
		Vec3 CenterPoint = Vec3())
		: LightObject(CenterPoint, LightColor, AmbientCoeff, DiffuseCoeff, SpecularCoeff)
	{
		this->LightDirection = LightDir.Normalized();
		this->_lightDistance = LightDistance;

		this->Left = Left;
		this->Right = Right;
		this->Bottom = Bottom;
		this->Top = Top;

		this->CenterPoint = CenterPoint;

		this->Type = LightTypes::DirectionalLight;
		this->IsVpDirty = true;
	}


	DirectionalLight(
		Vec3 LightDir,
		float LightDistance,
		Vec3 LightColor,
		float Left,
		float Right,
		float Bottom,
		float Top,
		float AmbientCoeff,
		float DiffuseCoeff,
		float SpecularCoeff,
		Mesh LightMesh,
		Vec3 CenterPoint = Vec3())
		: LightObject(CenterPoint, LightColor, AmbientCoeff, DiffuseCoeff, SpecularCoeff, LightMesh)
	{
		this->LightDirection = LightDir.Normalized();
		this->_lightDistance = LightDistance;

		this->Left = Left;
		this->Right = Right;
		this->Bottom = Bottom;
		this->Top = Top;

		this->CenterPoint = CenterPoint;

		this->Type = LightTypes::DirectionalLight;
		this->IsVpDirty = true;
	}


	__inline void SetLightDirection(const Vec3& NewDirection)
	{
		this->LightDirection = NewDirection.Normalized();
		this->MarkVpDirty();
	}


	__inline void SetLightDistance(float NewDistance)
	{
		this->_lightDistance = NewDistance;
		this->MarkVpDirty();
	}


	__inline void SetCenterPoint(const Vec3& NewCenter)
	{
		this->CenterPoint = NewCenter;
		this->MarkVpDirty();
	}


	__inline void SetOrthoBounds(float NewLeft, float NewRight, float NewBottom, float NewTop)
	{
		this->Left = NewLeft;
		this->Right = NewRight;
		this->Bottom = NewBottom;
		this->Top = NewTop;

		this->MarkVpDirty();
	}


	__inline void SetToSunlight()
	{
		this->SetColor(Vec3(255, 244, 220));
		this->SetDiffuseCoeff(1.0f);
		this->SetSpecularCoeff(0.05f);
		this->SetAmbientCoeff(0.05f);
	}


	__inline void SetToOvercast()
	{
		this->SetColor(Vec3(210, 220, 255));
		this->SetDiffuseCoeff(0.55f);
		this->SetSpecularCoeff(0.2f);
		this->SetAmbientCoeff(0.15f);
	}


	__inline void SetToMoonLight()
	{
		this->SetColor(Vec3(130, 155, 220));
		this->SetDiffuseCoeff(0.12f);
		this->SetSpecularCoeff(0.15f);
		this->SetAmbientCoeff(0.02f);
	}


	__inline void CalcVpMats() override
	{
		Vec3 LightPos = this->CenterPoint - this->LightDirection * this->_lightDistance;

		Matrix LightViewMatrix = Matrix::CalcViewMatrix(
			LightPos,
			this->CenterPoint,
			Vec3(0, 1, 0));

		Matrix LightProjectionMat = Matrix::CalcOrthoMatrix(
			this->Left,
			this->Right,
			this->Bottom,
			this->Top,
			this->Near,
			this->Far);

		this->VpMatrices[0] = LightViewMatrix * LightProjectionMat;

		this->IsVpDirty = false;
	}


	virtual Vec3 GetLightDirection() override
	{
		return this->LightDirection;
	}


	Matrix GetViewMatrix()
	{
		Vec3 LightPos = this->CenterPoint - this->LightDirection * this->_lightDistance;

		return Matrix::CalcViewMatrix(
			LightPos,
			this->CenterPoint,
			Vec3(0, 1, 0));
	}


	Matrix GetProjectionMatrix()
	{
		return Matrix::CalcOrthoMatrix(
			this->Left,
			this->Right,
			this->Bottom,
			this->Top,
			this->Near,
			this->Far);
	}


	__inline bool SampleShadowMap(
		float* ShadowMap,
		__int64 W,
		__int64 H,
		Vec3 WorldPos,
		float* ShadowDepth,
		float* ShadowMapDepth) override
	{
		Vec4 LightClip = Vec4(WorldPos, 1.0f) * this->VpMatrices[0];
		const float ClipW = LightClip.w;
		
		if (ClipW <= 0.000001f || !std::isfinite(ClipW))
			return false;

		if (LightClip.x < -ClipW || LightClip.x >= ClipW ||
			LightClip.y < -ClipW || LightClip.y >= ClipW ||
			LightClip.z < 0.0f || LightClip.z > ClipW)
			return false;

		float InvW = 1.0f / ClipW;

		const float U = LightClip.x * InvW * 0.5f + 0.5f;
		const float V = LightClip.y * InvW * 0.5f + 0.5f;

		int ShadowX = (int)(U * W);
		int ShadowY = (int)(V * H);
		int MapIdx = ContIdx(ShadowX, ShadowY, W);

		const float MapDepth = ShadowMap[MapIdx] + this->ShadowMapBias;
		const float Depth = LightClip.z * InvW;

		*ShadowMapDepth = ShadowMap[MapIdx] + this->ShadowMapBias;
		*ShadowDepth = Depth;

		return Depth > MapDepth;
	}


	__inline int SelectVpMat(Vec3 FragPos) override
	{
		return 0;
	}


	Vec4 CalcNdc(Vec4 InterpolatedPos) override
	{
		this->EnsureVpMats();

		InterpolatedPos *= this->VpMatrices[0];
		InterpolatedPos.CorrectPerspective();

		return InterpolatedPos;
	}
};


enum class DefaultPointLightPresets
{
	CandleLight = 0,
	FireLight = 1,
	StreetLamp = 2,
	CarHeadlight = 3,
	CarTaillight = 4,
	Flashlight = 5,
	LEDLight = 6,
};


class PointLight : public LightObject
{
public:

	float ConstantAttenuation = 1.0f;
	float LinearAttenuation = 0.0f;
	float QuadraticAttenuation = 0.0f;
	float Radius = 0.25f;


	PointLight()
		: PointLight(
			Vec3(),
			Vec3(255, 255, 255),
			0.25f,
			DefaultPointLightPresets::LEDLight)
	{
	}


	PointLight(
		Vec3 Pos,
		Vec3 LightColor = Vec3(255, 255, 255),
		float Radius = 0.25f)
		: LightObject(Pos, LightColor, 0.05f, 1.0f, 0.5f)
	{
		this->Radius = Radius;
		this->LightMesh = PrimitiveMeshes::Sphere(Radius, 20, 20);
		this->Type = LightTypes::PointLight;

		this->SetAttenuation(0.5f, 0.1f, 0.1f);
		this->SetAmbientCoeff(0.02f);
		this->SetDiffuseCoeff(1.0f);
		this->SetSpecularCoeff(0.1f);
	}


	PointLight(
		Vec3 Pos,
		Vec3 LightColor,
		float Radius,
		DefaultPointLightPresets Preset)
		: PointLight(Pos, LightColor, Radius)
	{
		this->SetPreset(Preset);
	}


	PointLight(
		Vec3 Pos,
		Vec3 LightColor,
		float ConstantAttenuation,
		float LinearAttenuation,
		float QuadraticAttenuation,
		float AmbientCoeff = 0.05f,
		float DiffuseCoeff = 1.0f,
		float SpecularCoeff = 0.5f)
		: LightObject(Pos, LightColor, AmbientCoeff, DiffuseCoeff, SpecularCoeff)
	{
		this->Radius = 0.25f;
		this->LightMesh = PrimitiveMeshes::Sphere(0.5f, 20, 20);
		this->Type = LightTypes::PointLight;

		this->SetAttenuation(
			ConstantAttenuation,
			LinearAttenuation,
			QuadraticAttenuation);
	}


	__inline void SetAttenuation(
		float NewConstant,
		float NewLinear,
		float NewQuadratic)
	{
		this->ConstantAttenuation = NewConstant;
		this->LinearAttenuation = NewLinear;
		this->QuadraticAttenuation = NewQuadratic;
	}


	__inline void SetConstantAttenuation(float NewValue)
	{
		this->ConstantAttenuation = NewValue;
	}


	__inline void SetLinearAttenuation(float NewValue)
	{
		this->LinearAttenuation = NewValue;
	}


	__inline void SetQuadraticAttenuation(float NewValue)
	{
		this->QuadraticAttenuation = NewValue;
	}


	__inline void SetRadius(float NewRadius)
	{
		this->Radius = NewRadius;
	}


	__inline void SetPreset(DefaultPointLightPresets Preset)
	{
		switch (Preset)
		{
		case DefaultPointLightPresets::CandleLight:
		{
			this->SetAttenuation(1.0f, 0.35f, 0.44f);
			this->SetAmbientCoeff(0.02f);
			this->SetDiffuseCoeff(1.0f);
			this->SetSpecularCoeff(0.1f);
			break;
		}

		case DefaultPointLightPresets::FireLight:
		{
			this->SetAttenuation(1.0f, 0.22f, 0.20f);
			this->SetColor(Vec3(255, 105, 30));
			this->SetAmbientCoeff(0.03f);
			this->SetDiffuseCoeff(1.0f);
			this->SetSpecularCoeff(0.15f);
			break;
		}

		case DefaultPointLightPresets::StreetLamp:
		{
			this->SetAttenuation(1.0f, 0.09f, 0.032f);
			this->SetColor(Vec3(255, 225, 175));
			this->SetAmbientCoeff(0.04f);
			this->SetDiffuseCoeff(1.0f);
			this->SetSpecularCoeff(0.25f);
			break;
		}

		case DefaultPointLightPresets::CarHeadlight:
		{
			this->SetAttenuation(1.0f, 0.035f, 0.012f);
			this->SetColor(Vec3(255, 250, 235));
			this->SetAmbientCoeff(0.01f);
			this->SetDiffuseCoeff(1.0f);
			this->SetSpecularCoeff(0.4f);
			break;
		}

		case DefaultPointLightPresets::CarTaillight:
		{
			this->SetAttenuation(1.0f, 0.12f, 0.08f);
			this->SetColor(Vec3(255, 15, 10));
			this->SetAmbientCoeff(0.01f);
			this->SetDiffuseCoeff(1.0f);
			this->SetSpecularCoeff(0.15f);
			break;
		}

		case DefaultPointLightPresets::Flashlight:
		{
			this->SetAttenuation(1.0f, 0.025f, 0.008f);
			this->SetColor(Vec3(255, 255, 245));
			this->SetAmbientCoeff(0.01f);
			this->SetDiffuseCoeff(1.0f);
			this->SetSpecularCoeff(0.5f);
			break;
		}

		case DefaultPointLightPresets::LEDLight:
		{
			this->SetAttenuation(1.0f, 0.07f, 0.025f);
			this->SetColor(Vec3(235, 245, 255));
			this->SetAmbientCoeff(0.02f);
			this->SetDiffuseCoeff(1.0f);
			this->SetSpecularCoeff(0.3f);
			break;
		}
		}
	}


	__inline float Attenuate(float Dist)
	{
		float Denominator =
			this->ConstantAttenuation +
			this->LinearAttenuation * Dist +
			this->QuadraticAttenuation * Dist * Dist;

		if (Denominator <= 0.000001f)
			return 0.0f;

		return 1.0f / Denominator;
	}


	__inline void CalcVpMats() override
	{
		Matrix Persp = Matrix::CalcPerspectiveMatrix(
			90.0f,
			1.0f,
			this->Far,
			this->Near);

		Vec3 LightPos = this->Transform.GetLocalPosition();

		this->VpMatrices[0] = Matrix::CalcViewMatrix(
			LightPos,
			LightPos + Vec3(1, 0, 0),
			Vec3(0, -1, 0)) * Persp;

		this->VpMatrices[1] = Matrix::CalcViewMatrix(
			LightPos,
			LightPos + Vec3(-1, 0, 0),
			Vec3(0, -1, 0)) * Persp;

		this->VpMatrices[2] = Matrix::CalcViewMatrix(
			LightPos,
			LightPos + Vec3(0, 1, 0),
			Vec3(0, 0, 1)) * Persp;

		this->VpMatrices[3] = Matrix::CalcViewMatrix(
			LightPos,
			LightPos + Vec3(0, -1, 0),
			Vec3(0, 0, -1)) * Persp;

		this->VpMatrices[4] = Matrix::CalcViewMatrix(
			LightPos,
			LightPos + Vec3(0, 0, 1),
			Vec3(0, -1, 0)) * Persp;

		this->VpMatrices[5] = Matrix::CalcViewMatrix(
			LightPos,
			LightPos + Vec3(0, 0, -1),
			Vec3(0, -1, 0)) * Persp;

		this->IsVpDirty = false;
	}


	__inline int SelectVpMat(Vec3 FragPos) override
	{
		Vec3 CardDir = this->Transform.GetLocalPosition().GetSignedCardinalDirection(FragPos);

		int Axis = CardDir.GetDominantAxis();

		if (CardDir.data[Axis] < 0)
			return Axis * 2 + 1;

		return Axis * 2;
	}


	Vec4 CalcNdc(Vec4 InterpolatedPos) override
	{
		this->EnsureVpMats();

		int Idx = this->SelectVpMat(InterpolatedPos);

		return InterpolatedPos * this->VpMatrices[Idx];
	}


	__inline bool SampleShadowMap(
		float* ShadowMap,
		__int64 W,
		__int64 H,
		Vec3 WorldPos,
		float* ShadowDepth,
		float* ShadowMapDepth) override
	{
		return false;
	}
};