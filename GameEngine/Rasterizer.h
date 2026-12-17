#pragma once
#include "EngineCore.h"
#include "Shading.h"
#include "Mesh.h"
#include "Renderable.h"

// Important mathematical concepts used in this rasterizer
// Barycentric Interpolation (alpha-beta-gamma) (Derived from edge equations)
// 


namespace TerraPGE::Renderer
{
	static bool DebugDepthBuffer = false;
	static bool DebugShadows = false;
	static bool DebugShadowMap = false;
	static bool DebugShadowValue = false;
	static bool SkipDepthTesting = false;
	static float TestDepth = -1.0f;
	static float TestDepthMapped = -1.0f;
	static bool DoShadows = true;
	static bool WireFrame = false;
	static bool ShowTriLines = false; // TODO make a shader for this
	static float TestHdrExposure = 1.0f;
	static bool UseHDR = true;
	static bool DoGammaCorrection = true;
	static bool DoLighting = true;
	static bool DebugClip = false;
	static bool DoCull = true;

	namespace RenderingCore
	{
		__inline void SetPixelFrameBuffer(float* Dst, const int x, const int y, const int Width, const float R, const float G, const float B)
		{
			int index = ContIdx(x, y, Width) * 3;
			Dst[index++] = R;
			Dst[index++] = G;
			Dst[index] = B;
		}
	}


	struct FragmentInfo
	{
		Vec3 BaryCoords;
		Vec4 InterpolatedPos;
		Vec4 NdcPos;
		float Depth;
	};


	struct BaryCoords
	{
		float Alpha;
		float Beta;
		float Gamma;

		float InvW0;
		float InvW1;
		float InvW2;
		float Denominator = 0.0f;
		float ReciprocalDenominator = 0.0f;


		//  should be called AFTER setting InvW!
		void SetBary(const float A, const float B, const float G)
		{
			this->Alpha = A;
			this->Beta = B;
			this->Gamma = G;

			Denominator =
				Alpha * InvW0 +
				Beta * InvW1 +
				Gamma * InvW2;

			ReciprocalDenominator = 1.0f / Denominator;
		}


		void SetInvW(const float w0, const float w1, const float w2)
		{
			this->InvW0 = w0;
			this->InvW1 = w1;
			this->InvW2 = w2;
		}


		float NaiveInterpolate(const float& a, const float& b, const float& c)
		{
			return a * this->Alpha + b * this->Beta + this->Gamma * c;
		}


		const float PerspectiveCorrectInterpolate(float Val0, float Val1, float Val2)
		{
			// Undivide && interpolate
			//float InterpolatedW = this->NaiveInterpolate(InvW0, InvW1, InvW2);

			//if (InterpolatedW <= 0.0f)
				//InterpolatedW = FLOAT_LOWEST;

			// 
			float vInterpolated =
				(Val0 * InvW0) * this->Alpha +
				(Val1 * InvW1) * this->Beta +
				(Val2 * InvW2) * this->Gamma;

			// 
			return vInterpolated * ReciprocalDenominator;;
		}
	};


	namespace RasterUtils
	{
		__inline bool ShouldCulltriangle(const Vec3& WorldSpacePos, Vec3 FaceNormal, const Vec3& CamPos)
		{
			//if ((TriNormal.Dot(WorldSpaceTri.Points[0] - Cam->Pos) < 0.0f) || !TerraPGE::DoCull || !MeshToRender->BackfaceCulling) // backface culling
			float facing = FaceNormal.Dot(WorldSpacePos - CamPos);
			return facing >= 0.0f;
		}


		__inline bool ShouldCulltriangle(const Vec3& ViewSpacePos, const Vec3& FaceNormal, const Matrix& ViewMatrix)
		{
			Vec3 viewPos = ViewSpacePos * ViewMatrix;
			Vec3 normalVS = FaceNormal * ViewMatrix;
			float facing = normalVS.Dot(viewPos);
			return facing >= 0.0f;
		}


		Vec3 MapInterpedVec3ToColor(Vec3 p0, Vec3 p1, Vec3 p2, Vec3 InterpedVal)
		{
			Vec3 minPos = Vec3(
				std::min({ p0.x, p1.x, p2.x }),
				std::min({ p0.y, p1.y, p2.y }),
				std::min({ p0.z, p1.z, p2.z })
			);

			Vec3 maxPos = Vec3(
				std::max({ p0.x, p1.x, p2.x }),
				std::max({ p0.y, p1.y, p2.y }),
				std::max({ p0.z, p1.z, p2.z })
			);

			Vec3 Out;

			float Denom0 = (maxPos.x - minPos.x);
			float Denom1 = (maxPos.y - minPos.y);
			float Denom2 = (maxPos.z - minPos.z);

			Denom0 = Denom0 + (FLOAT_LOWEST * (Denom0 == 0.0f));
			Denom1 = Denom0 + (FLOAT_LOWEST * (Denom0 == 0.0f));
			Denom2 = Denom0 + (FLOAT_LOWEST * (Denom0 == 0.0f));

			Out.x = (InterpedVal.x - minPos.x) / Denom0;
			Out.y = (InterpedVal.y - minPos.y) / Denom1;
			Out.z = (InterpedVal.z - minPos.z) / Denom2;

			Out.x = std::clamp(Out.x, 0.0f, 1.0f);
			Out.y = std::clamp(Out.y, 0.0f, 1.0f);
			Out.z = std::clamp(Out.z, 0.0f, 1.0f);


			return Out;
		}

		float MapInterpolatedfloatToGray(float p0, float p1, float p2, float Val)
		{
			float min = std::min({ p0, p1, p2 });
			float max = std::max({ p0, p1, p2 });


			return (Val - min) / (max - min);

		}


		__inline void TransformToWorld(TransformedVertexBuffer& Buffer, const Matrix& Model)
		{
			Buffer.TransformGeometry(Model);
			Buffer.CopyVertsToWorldSpace();
		}


		__inline void TransformToWorldSSE(TransformedVertexBuffer& Buffer, const Matrix& Model)
		{
			Buffer.TransformGeometrySSE(Model);
			Buffer.CopyVertsToWorldSpace();
		}


		__inline void TransformToWorldAVX(TransformedVertexBuffer& Buffer, const Matrix& Model)
		{
			Buffer.TransformGeometrySSE(Model);
			Buffer.CopyVertsToWorldSpace();
		}


		__inline void TransformToViewSpace(TransformedVertexBuffer& Buffer, const Matrix& View)
		{
			Buffer.TransformGeometry(View);
		}

		__inline void TransformToViewSpaceSSE(TransformedVertexBuffer& Buffer, const Matrix& View)
		{
			Buffer.TransformGeometrySSE(View);
		}

		__inline void TransformToViewSpaceAVX(TransformedVertexBuffer& Buffer, const Matrix& View)
		{
			Buffer.TransformGeometryAVX(View);
		}


		__inline void ProjectToClipSpace(TransformedVertexBuffer& Buffer, const Matrix& Projection)
		{
			Buffer.TransformGeometry(Projection);
		}


		__inline void ProjectToClipSpaceSSE(TransformedVertexBuffer& Buffer, const Matrix& Projection)
		{
			Buffer.TransformGeometrySSE(Projection);
		}


		__inline void ProjectToClipSpaceAVX(TransformedVertexBuffer& Buffer, const Matrix& Projection)
		{
			Buffer.TransformGeometryAVX(Projection);
		}


		void ProjectToScreenSpace(TransformedVertexBuffer& VertexData, int sx, int sy)
		{
			// Clip Space -> NDC Space
			VertexData.ApplyPerspectiveDivide();

			// Offset to viewport space (Ndc -> Screen Space)
			VertexData.ScaleGeometry(Vec3((float)(sx * 0.5f), (float)(sy * 0.5f), 1.0f));
			VertexData.TranslateGeometry(Vec3((float)(sx * 0.5f), (float)(sy * 0.5f), 0.0f));
		}
	}

	uint8_t GetClipOutCode(const Vec4& V)
	{
		uint8_t Code = 0;

		if (V.x < -V.w) Code |= 1 << 0;
		if (V.x > V.w) Code |= 1 << 1;
		if (V.y < -V.w) Code |= 1 << 2;
		if (V.y > V.w) Code |= 1 << 3;
		if (V.z < 0.0f) Code |= 1 << 4;
		if (V.z > V.w)  Code |= 1 << 5;

		return Code;
	}

	std::vector<Triangle> ClipAllTriangles(
		const std::vector<Triangle>& SourceTriangles,
		TransformedVertexBuffer& Source)
	{

		std::vector<Triangle> Tris;
		Tris.reserve(SourceTriangles.size() * 2);

		static const Vec4 Planes[6] =
		{
			{  0,  0,  1,  0 },
			{  1,  0,  0,  1 },
			{ -1,  0,  0,  1 },
			{  0,  1,  0,  1 },
			{  0, -1,  0,  1 },
			{  0,  0, -1,  1 }
		};

		for (const Triangle& Tri : SourceTriangles)
		{
			uint8_t Code0 = GetClipOutCode(Tri.GetPoint(Source, 0));
			uint8_t Code1 = GetClipOutCode(Tri.GetPoint(Source, 1));
			uint8_t Code2 = GetClipOutCode(Tri.GetPoint(Source, 2));

			// All three vertices are outside at least one common plane.
			if ((Code0 & Code1 & Code2) != 0)
				continue;

			// All three vertices are inside the frustum.
			if ((Code0 | Code1 | Code2) == 0)
			{
				Tris.push_back(Tri);
				continue;
			}

			Triangle::ClipVertex InputBuffer[9] =
			{
				{
					Source.GetVertex(Tri.V1),
					Source.GetNormal(Tri.N1),
					Source.GetTextureCoord(Tri.T1),
					Source.GetWorldVertex(Tri.V1)
				},
				{
					Source.GetVertex(Tri.V2),
					Source.GetNormal(Tri.N2),
					Source.GetTextureCoord(Tri.T2),
					Source.GetWorldVertex(Tri.V2)
				},
				{
					Source.GetVertex(Tri.V3),
					Source.GetNormal(Tri.N3),
					Source.GetTextureCoord(Tri.T3),
					Source.GetWorldVertex(Tri.V3)
				}
			};

			Triangle::ClipVertex OutputBuffer[9];

			Triangle::ClipVertex* Input = InputBuffer;
			Triangle::ClipVertex* Output = OutputBuffer;

			int ClippedVertexCount = 3;
			bool WasClipped = false;

			for (int PlaneIndex = 0; PlaneIndex < 6; PlaneIndex++)
			{
				// Determine whether any original polygon vertex
				// is outside this plane.
				for (int i = 0; i < ClippedVertexCount; i++)
				{
					if (Planes[PlaneIndex].Dot(Input[i].Position) < 0.0f)
					{
						WasClipped = true;
						break;
					}
				}

				ClippedVertexCount = Triangle::ClipAgainstPlane(
					Planes[PlaneIndex],
					Input,
					ClippedVertexCount,
					Output
				);

				if (ClippedVertexCount == 0)
					break;

				std::swap(Input, Output);
			}

			if (ClippedVertexCount < 3)
				continue;

			std::vector<uint32_t> PositionIndices;
			std::vector<uint32_t> NormalIndices;
			std::vector<uint32_t> TextureIndices;

			PositionIndices.reserve(ClippedVertexCount);
			NormalIndices.reserve(ClippedVertexCount);
			TextureIndices.reserve(ClippedVertexCount);

			for (int i = 0; i < ClippedVertexCount; i++)
			{
				const Triangle::ClipVertex& Vertex = Input[i];

				const uint32_t PositionIndex =
					static_cast<uint32_t>(Source.Vertices.size() / 4);

				Source.Vertices.push_back(Vertex.Position.x);
				Source.Vertices.push_back(Vertex.Position.y);
				Source.Vertices.push_back(Vertex.Position.z);
				Source.Vertices.push_back(Vertex.Position.w);

				Source.WorldSpaceVerts.push_back(Vertex.WorldPosition.x);
				Source.WorldSpaceVerts.push_back(Vertex.WorldPosition.y);
				Source.WorldSpaceVerts.push_back(Vertex.WorldPosition.z);
				Source.WorldSpaceVerts.push_back(Vertex.WorldPosition.w);

				const uint32_t NormalIndex =
					static_cast<uint32_t>(Source.VertexNormals.size() / 3);

				Source.VertexNormals.push_back(Vertex.Normal.x);
				Source.VertexNormals.push_back(Vertex.Normal.y);
				Source.VertexNormals.push_back(Vertex.Normal.z);

				const uint32_t TextureIndex =
					static_cast<uint32_t>(Source.TexCoords.size() / 3);

				Source.TexCoords.push_back(Vertex.TexCoord.u);
				Source.TexCoords.push_back(Vertex.TexCoord.v);
				Source.TexCoords.push_back(Vertex.TexCoord.w);

				PositionIndices.push_back(PositionIndex);
				NormalIndices.push_back(NormalIndex);
				TextureIndices.push_back(TextureIndex);
			}

			for (int i = 0; i < ClippedVertexCount; i++)
			{
				const Vec4& A = Input[i].Position;
				const Vec4& B = Input[(i + 1) % ClippedVertexCount].Position;
			}

			// Triangulate the surviving convex polygon.
			for (int i = 1; i < ClippedVertexCount - 1; i++)
			{
				Triangle OutputTriangle = Tri;

				OutputTriangle.V1 = PositionIndices[0];
				OutputTriangle.V2 = PositionIndices[i];
				OutputTriangle.V3 = PositionIndices[i + 1];

				OutputTriangle.N1 = NormalIndices[0];
				OutputTriangle.N2 = NormalIndices[i];
				OutputTriangle.N3 = NormalIndices[i + 1];

				OutputTriangle.T1 = TextureIndices[0];
				OutputTriangle.T2 = TextureIndices[i];
				OutputTriangle.T3 = TextureIndices[i + 1];

				if (DebugClip)
				{
					OutputTriangle.OverrideTextureColor = true;

					if (!WasClipped)
					{
						OutputTriangle.Color = Vec3(0, 255, 0);
					}
					else if (ClippedVertexCount == 4)
					{
						OutputTriangle.Color = Vec3(0, 0, 255);
					}
					else
					{
						OutputTriangle.Color = Vec3(255, 0, 0);
					}
				}

				Tris.push_back(OutputTriangle);
			}
		}

		return Tris;
	}


	std::vector<Triangle> VertexShader(TransformedVertexBuffer& VertexData, Camera* Cam, Renderable* Object)
	{
		std::vector<Triangle> ClipSpaceTris = {};
		ClipSpaceTris.reserve(Object->mesh->Triangles.size());

		// TODO somewhere before this get vert buffer
		// 3D Space / World Space
		RasterUtils::TransformToWorld(VertexData, Object->Transform.GetWorldMatrix());

		// TODO add normalization to function
		VertexData.TransformNormals(Object->Transform.GetNormalMatrix());

		for (Triangle& Tri : Object->mesh->Triangles)
		{
			//TODO Fix this whole damn thing calc normals at mesh gen or at vertex shade time fuck the rest
			Vec3 FaceNormal = Tri.GetTriangleFaceNormal(VertexData);

			if (!RasterUtils::ShouldCulltriangle(Tri.GetTriangleCenter(VertexData), FaceNormal, Cam->GetWorldPosition()) || !DoCull) // backface culling
			{
				ClipSpaceTris.push_back(Tri);
			}
		}

		RasterUtils::TransformToViewSpace(VertexData, Cam->GetViewMatrix());
		RasterUtils::ProjectToClipSpace(VertexData, Cam->GetProjectionMatrix());

		return ClipSpaceTris;
	}


	std::vector<Triangle> VertexShader_SIMD_SSE(TransformedVertexBuffer& VertexData, Camera* Cam, Renderable* Object)
	{
		std::vector<Triangle> ClipSpaceTris = {};
		ClipSpaceTris.reserve(Object->mesh->Triangles.size());

		Vec3 TriNormal = Vec3(0, 0, 0);
		static const float INV_3 = 1.0f / 3.0f;

		// TODO somewhere before this get vert buffer

		// 3D Space / World Space
		RasterUtils::TransformToWorldSSE(VertexData, Object->Transform.GetWorldMatrix());

		// TODO add normalization to function
		VertexData.TransformNormalsSSE(Object->Transform.GetNormalMatrix());

		for (Triangle& Tri : Object->mesh->Triangles)
		{
			//TODO Fix this whole damn thing calc normals at mesh gen or at vertex shade time fuck the rest
			Vec3 FaceNormal = Tri.GetTriangleFaceNormal(VertexData);

			if (!RasterUtils::ShouldCulltriangle(Tri.GetTriangleCenter(VertexData), FaceNormal, Cam->GetWorldPosition()) || !DoCull) // backface culling
			{
				ClipSpaceTris.push_back(Tri);
			}
		}

		RasterUtils::TransformToViewSpaceSSE(VertexData, Cam->GetViewMatrix());
		RasterUtils::ProjectToClipSpaceSSE(VertexData, Cam->GetProjectionMatrix());

		return ClipSpaceTris;
	}


	template<typename T>
	void __fastcall BaryCentricRasterizer(float* FrameBuffer, float* DepthBuffer, const int ScreenWidth, const int ScreenHeight, float* ShadowMap, const int ShadowMapWidth, const int ShadowMapHeight, T&& Shader, ShaderArgs* Input)
	{
		//ShaderArgs* BaseArgs = ShaderArgs(BaseArgs1);

		// Allocating now reduces copying
		//BaseArgs->PrepareFragmentShader();

		const Triangle* ScreenSpaceTri = Input->GetUniformAsPtr<Triangle>(TPGE_SHDR_TRI_);
		//Matrix Vp = BaseArgs->FindShaderResourceValue<Matrix>(TPGE_SHDR_CAMERA_VIEW_MATRIX) * BaseArgs->FindShaderResourceValue<Matrix>(TPGE_SHDR_CAMERA_PROJ_MATRIX);
		LightObject** Lights = *Input->GetUniformAsPtr<LightObject**>(TPGE_SHDR_LIGHT_OBJECTS_);
		const ShaderTypes ShaderType = *Input->GetUniformAsPtr<ShaderTypes>(TPGE_SHDR_TYPE_);
		size_t LightCount = *Input->GetUniformAsPtr<size_t>(TPGE_SHDR_LIGHT_COUNT_);
		bool HasLight = LightCount > 0;

		Input->BindOwnedVarying(TPGE_SHDR_FRAG_COLOR_, new Color(255, 0, 255));
		Input->BindOwnedVarying(TPGE_SHDR_FRAG_BARY_COORDS_, new Vec3());
		Input->BindOwnedVarying(TPGE_SHDR_TEX_UVW_, new TextureCoords());
		Input->BindOwnedVarying(TPGE_SHDR_FRAG_POS_, new Vec3());
		Input->BindOwnedVarying(TPGE_SHDR_FRAG_NORMAL_, new Vec3());
		Input->BindOwnedVarying(TPGE_SHDR_PIXEL_COORDS_, new Vec2);
		Input->BindOwnedVarying(TPGE_SHDR_IS_IN_SHADOW_, new bool);


		Color* FragmentColor = Input->GetVaryingAsPtr<Color>(TPGE_SHDR_FRAG_COLOR_);
		Vec3* FragBaryCoords = Input->GetVaryingAsPtr<Vec3>(TPGE_SHDR_FRAG_BARY_COORDS_);
		TextureCoords* UVW = Input->GetVaryingAsPtr<TextureCoords>(TPGE_SHDR_TEX_UVW_);
		Vec3* FragPos = Input->GetVaryingAsPtr<Vec3>(TPGE_SHDR_FRAG_POS_);
		Vec3* FragNormal = Input->GetVaryingAsPtr<Vec3>(TPGE_SHDR_FRAG_NORMAL_);
		Vec2* PixelCoords = Input->GetVaryingAsPtr<Vec2>(TPGE_SHDR_PIXEL_COORDS_);
		bool* IsInShdow = Input->GetVaryingAsPtr(TPGE_SHDR_IS_IN_SHADOW_);
		const Material* RenderMaterial = Input->GetUniformAsPtr(TPGE_SHDR_MATERIAL_);

		const TransformedVertexBuffer* InputVertexData = Input->GetUniformAsPtr<TransformedVertexBuffer>(TPGE_SHDR_VERTEX_BUFFER);

		bool MidPixel = false;

		BaryCoords Interp;

		// Screen Space
		Vec4 v0 = ScreenSpaceTri->GetPoint(InputVertexData, 0);
		Vec4 v1 = ScreenSpaceTri->GetPoint(InputVertexData, 1);
		Vec4 v2 = ScreenSpaceTri->GetPoint(InputVertexData, 2);

		// Extract per-vertex attributes
		Vec3 uvw0 = ScreenSpaceTri->GetTextureCoords(InputVertexData, 0).AsVec3();
		Vec3 uvw1 = ScreenSpaceTri->GetTextureCoords(InputVertexData, 1).AsVec3();
		Vec3 uvw2 = ScreenSpaceTri->GetTextureCoords(InputVertexData, 2).AsVec3();
		Vec3 FaceNormal = ScreenSpaceTri->GetTriangleFaceNormal(InputVertexData);

		Vec3 n0 = ScreenSpaceTri->GetNormals(InputVertexData, 0), n1 = ScreenSpaceTri->GetNormals(InputVertexData, 1), n2 = ScreenSpaceTri->GetNormals(InputVertexData, 2);

		Vec4 world0 = ScreenSpaceTri->GetWorldPoint(InputVertexData, 0);
		Vec4 world1 = ScreenSpaceTri->GetWorldPoint(InputVertexData, 1);
		Vec4 world2 = ScreenSpaceTri->GetWorldPoint(InputVertexData, 2);
		float w0 = v0.w;
		float w1 = v1.w;
		float w2 = v2.w;

		if (w0 == 0)
			w0 = FLOAT_LOWEST;
		if (w1 == 0)
			w1 = FLOAT_LOWEST;
		if (w2 == 0)
			w2 = FLOAT_LOWEST;

		float InvW0 = 1 / w0;
		float InvW1 = 1 / w1;
		float InvW2 = 1 / w2;

		const float v1y_Sub_v2y = v1.y - v2.y;
		const float v2y_Sub_v0y = v2.y - v0.y;
		const float v0x_Sub_v2x = v0.x - v2.x;
		const float v2x_Sub_v1x = v2.x - v1.x;

		Interp.SetInvW(InvW0, InvW1, InvW2);


		// Triangle bounding box
		int minX = std::max(0, (int)std::floor(std::min({ v0.x, v1.x, v2.x })));
		int maxX = std::min(ScreenWidth - 1, (int)std::ceil(std::max({ v0.x, v1.x, v2.x })));
		int minY = std::max(0, (int)std::floor(std::min({ v0.y, v1.y, v2.y })));
		int maxY = std::min(ScreenHeight - 1, (int)std::ceil(std::max({ v0.y, v1.y, v2.y })));

		// Hacky way to tell tri winding
		float triArea = (v1y_Sub_v2y) * (v0x_Sub_v2x)+(v2.x - v1.x) * (v0.y - v2.y); 		// Signed area of tri in screen space
		bool ccw = triArea > 0.0f;
		if (triArea == 0.0f) return; // Degenerate triangle
		float invArea = 1 / triArea;

		// Calculate barycentric coordinates at the first pixel center
		const float AlphaStepX = v1y_Sub_v2y * invArea;
		const float BetaStepX = v2y_Sub_v0y * invArea;

		const float AlphaStepY = v2x_Sub_v1x * invArea;
		const float BetaStepY = v0x_Sub_v2x * invArea;
		const float StartX = (float)minX + 0.5f;
		const float StartY = (float)minY + 0.5f;

		const float StartAlpha =
			(v1y_Sub_v2y * (StartX - v2.x) +
				v2x_Sub_v1x * (StartY - v2.y)) * invArea;

		const float StartBeta =
			(v2y_Sub_v0y * (StartX - v2.x) +
				v0x_Sub_v2x * (StartY - v2.y)) * invArea;

		// Incremental rasterization
		float RowAlpha = StartAlpha;
		float RowBeta = StartBeta;

		for (int y = minY; y <= maxY; y++)
		{
			float alpha = RowAlpha;
			float beta = RowBeta;

			int PixelIdx = ContIdx(minX, y, ScreenWidth);

			for (int x = minX; x <= maxX; x++, alpha += AlphaStepX, beta += BetaStepX, PixelIdx++)
			{
				MidPixel = (x * 2 == ScreenWidth && y * 2 == ScreenHeight);
				// Compute barycentric coordinates
				//float alpha = (v1y_Sub_v2y * ((x + 0.5f) - v2.x) + (v2x_Sub_v1x) * ((y + 0.5f) - v2.y)) * invArea;
				//float beta = (v2y_Sub_v0y * ((x + 0.5f) - v2.x) + (v0x_Sub_v2x) * ((y + 0.5f) - v2.y)) * invArea;
				float gamma = 1.0f - alpha - beta;

				//				if (triArea < 0.0f)
				//				{
				//					triArea = -triArea;
				//					alpha = -alpha;
				//					beta = -beta;
				//					gamma = -gamma;
				//				}

				if (alpha < 0 || beta < 0 || gamma < 0)
					continue;

				if (false)
				{
					Renderer::RenderingCore::SetPixelFrameBuffer(FrameBuffer, x, y, ScreenWidth, alpha, beta, gamma);
					continue;
				}

				Interp.SetBary(alpha, beta, gamma);

				float Depth =
					alpha * v0.z +
					beta * v1.z +
					gamma * v2.z;

				//float Depth = Interp.PerspectiveCorrectInterpolate(v0.z, v1.z, v2.z);

				if (Depth < DepthBuffer[PixelIdx] || SkipDepthTesting)
				{
					DepthBuffer[PixelIdx] = Depth;

					if (DebugDepthBuffer)
					{
						if (MidPixel)
						{
							TestDepth = Depth;
						}

						Renderer::RenderingCore::SetPixelFrameBuffer(FrameBuffer, x, y, ScreenWidth, FragmentColor->R, FragmentColor->G, FragmentColor->B);
						continue;
					}

					float ShadowMapDepth = 0.0f;
					float ShadowDepth = 0.0f;

					Vec3 InterpolatedWorldPos;
					InterpolatedWorldPos.x = Interp.PerspectiveCorrectInterpolate(world0.x, world1.x, world2.x);
					InterpolatedWorldPos.y = Interp.PerspectiveCorrectInterpolate(world0.y, world1.y, world2.y);
					InterpolatedWorldPos.z = Interp.PerspectiveCorrectInterpolate(world0.z, world1.z, world2.z);

					Vec3 InterpolatedNormal;
					InterpolatedNormal.x = Interp.PerspectiveCorrectInterpolate(n0.x, n1.x, n2.x);
					InterpolatedNormal.y = Interp.PerspectiveCorrectInterpolate(n0.y, n1.y, n2.y);
					InterpolatedNormal.z = Interp.PerspectiveCorrectInterpolate(n0.z, n1.z, n2.z);


					if (false)
					{
						Vec3 Color = RasterUtils::MapInterpedVec3ToColor(world0, world1, world2, InterpolatedWorldPos);
						Renderer::RenderingCore::SetPixelFrameBuffer(FrameBuffer, x, y, ScreenWidth, Color.x, Color.y, Color.z);
						continue;
					}

					if (Renderer::DoShadows && HasLight)
					{
						bool isInShadow = Lights[0]->SampleShadowMap(ShadowMap, ShadowMapWidth, ShadowMapHeight, InterpolatedWorldPos, &ShadowDepth, &ShadowMapDepth);

						if (MidPixel && (DebugShadows || DebugShadowValue || DebugShadows))
						{
							TestDepth = ShadowDepth;
							TestDepthMapped = ShadowMapDepth;
						}

						if (DebugShadowValue)
						{
							Renderer::RenderingCore::SetPixelFrameBuffer(FrameBuffer, x, y, ScreenWidth, ShadowDepth, ShadowDepth, ShadowDepth);
							continue;
						}
						else if (DebugShadowMap)
						{
							ShadowMapDepth = std::clamp(ShadowMapDepth, 0.0f, 1.0f);
							float ColorVal = (ShadowMapDepth);
							Renderer::RenderingCore::SetPixelFrameBuffer(FrameBuffer, x, y, ScreenWidth, ColorVal, ColorVal, ColorVal);
							continue;
						}
						if (isInShadow)
						{
							*IsInShdow = true;

							if (DebugShadows)
							{
								Renderer::RenderingCore::SetPixelFrameBuffer(FrameBuffer, x, y, ScreenWidth, 255.0f, 0.0f, 0.0f);
								continue;
							}
						}
						else
						{
							*IsInShdow = false;
						}
					}

					if (WireFrame)
					{
						Vec3 BaryCoords = Vec3(alpha, beta, gamma);
						*FragBaryCoords = BaryCoords;
						TerraPGE::EngineShaders::DebugShaders::Shader_WireFrame(Input);
						Renderer::RenderingCore::SetPixelFrameBuffer(FrameBuffer, x, y, ScreenWidth, FragmentColor->R, FragmentColor->G, FragmentColor->B);
						continue;
					}

					if ((ShaderTypes)ShaderType != ShaderTypes::SHADER_FRAGMENT || ScreenSpaceTri->OverrideTextureColor || !Renderer::DoLighting)
					{
						// Debug dispatching
						if (ScreenSpaceTri->OverrideTextureColor)
						{
							*FragmentColor = Color(ScreenSpaceTri->Color.x, ScreenSpaceTri->Color.y, ScreenSpaceTri->Color.z);
						}
						else if (RenderMaterial->DiffuseMap != nullptr)
						{
							Vec3 uvw;
							uvw.x = Interp.PerspectiveCorrectInterpolate(uvw0.x, uvw1.x, uvw2.x);
							uvw.y = Interp.PerspectiveCorrectInterpolate(uvw0.y, uvw1.y, uvw2.y);
							uvw.z = Interp.PerspectiveCorrectInterpolate(uvw0.z, uvw1.z, uvw2.z);

							*UVW = { uvw.x / uvw.z, uvw.y / uvw.z, uvw.z };
							EngineShaders::Shader_Sample_Texture(Input);
							Renderer::RenderingCore::SetPixelFrameBuffer(FrameBuffer, x, y, ScreenWidth, FragmentColor->R, FragmentColor->G, FragmentColor->B);
							continue;
						}
						else
						{
							*FragmentColor = Color(RenderMaterial->AmbientColor.x, RenderMaterial->AmbientColor.y, RenderMaterial->AmbientColor.z);
						}
					}
					else
					{
						// Fragment Shader dispatch
						float w = uvw0.z;
						Vec3 uvw;
						uvw.x = Interp.PerspectiveCorrectInterpolate(uvw0.x, uvw1.x, uvw2.x);
						uvw.y = Interp.PerspectiveCorrectInterpolate(uvw0.y, uvw1.y, uvw2.y);
						uvw.z = Interp.PerspectiveCorrectInterpolate(uvw0.z, uvw1.z, uvw2.z);

						// Set up some shader args and call fragment shader
						Vec3 BaryCoords = Vec3(alpha, beta, gamma);
						*FragPos = InterpolatedWorldPos;
						*FragNormal = InterpolatedNormal;
						*UVW = { uvw.x / uvw.z, uvw.y / uvw.z, uvw.z };
						*FragBaryCoords = BaryCoords;
						*PixelCoords = Vec2((float)x, (float)y);
						Shader(Input);
					}

					// Set pixel in pixel buffer
					if (!UseHDR)
					{
						FragmentColor->R = std::clamp<float>(FragmentColor->R, 0.0f, 1.0f);
						FragmentColor->G = std::clamp<float>(FragmentColor->G, 0.0f, 1.0f);
						FragmentColor->B = std::clamp<float>(FragmentColor->B, 0.0f, 1.0f);
					}

					Renderer::RenderingCore::SetPixelFrameBuffer(FrameBuffer, x, y, ScreenWidth, FragmentColor->R, FragmentColor->G, FragmentColor->B);

					//COLORREF PixelClr = RGB(PixelRoundFloor(FragmentColor->R), PixelRoundFloor(FragmentColor->G), PixelRoundFloor(FragmentColor->B));
					//Gdi->QuickSetPixel(x, y, PixelClr);
				}

			}

			RowAlpha += AlphaStepY;
			RowBeta += BetaStepY;
		}

		//BaseArgs->Delete();
	}


	// input tri is clip space
	void __fastcall BaryCentricRasterizerDepth(TransformedVertexBuffer& Input, const Triangle* ClipSpaceTri, float* Buffer, const SIZE_T BufferWidth, const SIZE_T BufferHeight)
	{
		// Screen Space
		Vec4 v0 = ClipSpaceTri->GetPoint(Input, 0);
		Vec4 v1 = ClipSpaceTri->GetPoint(Input, 1);
		Vec4 v2 = ClipSpaceTri->GetPoint(Input, 2);

		const float v1y_Sub_v2y = v1.y - v2.y;
		const float v2y_Sub_v0y = v2.y - v0.y;
		const float v0x_Sub_v2x = v0.x - v2.x;
		const float v2x_Sub_v1x = v2.x - v1.x;

		float w0 = v0.w;
		float w1 = v1.w;
		float w2 = v2.w;

		if (w0 == 0)
			w0 = FLOAT_LOWEST;
		if (w1 == 0)
			w1 = FLOAT_LOWEST;
		if (w2 == 0)
			w2 = FLOAT_LOWEST;

		const float InvW0 = 1 / w0;
		const float InvW1 = 1 / w1;
		const float InvW2 = 1 / w2;

		//BaryCoords Interp;

		// --- 2. Compute triangle bounding box ---
		// WARNING i think this code could be problematic if supporting high resolution
		int minX = std::max(0, (int)std::floor(std::min({ v0.x, v1.x, v2.x })));
		int maxX = std::min((int)BufferWidth - 1, (int)std::ceil(std::max({ v0.x, v1.x, v2.x })));
		int minY = std::max(0, (int)std::floor(std::min({ v0.y, v1.y, v2.y })));
		int maxY = std::min((int)BufferHeight - 1, (int)std::ceil(std::max({ v0.y, v1.y, v2.y })));

		if (minX > maxX || minY > maxY)
			return;

		float denom = (v1y_Sub_v2y) * (v0x_Sub_v2x)+(v2.x - v1.x) * (v0.y - v2.y);
		if (denom == 0.0f) return; // Degenerate triangle
		float invDenom = 1 / denom;

		//Interp.SetInvW(InvW0, InvW1, InvW2);

		// Calculate barycentric coordinates at the first pixel center
		const float AlphaStepX = v1y_Sub_v2y * invDenom;
		const float BetaStepX = v2y_Sub_v0y * invDenom;

		const float AlphaStepY = v2x_Sub_v1x * invDenom;
		const float BetaStepY = v0x_Sub_v2x * invDenom;
		const float StartX = (float)minX + 0.5f;
		const float StartY = (float)minY + 0.5f;

		const float StartAlpha =
			(v1y_Sub_v2y * (StartX - v2.x) +
				v2x_Sub_v1x * (StartY - v2.y)) * invDenom;

		const float StartBeta =
			(v2y_Sub_v0y * (StartX - v2.x) +
				v0x_Sub_v2x * (StartY - v2.y)) * invDenom;

		// Incremental rasterization
		float RowAlpha = StartAlpha;
		float RowBeta = StartBeta;

		for (int y = minY; y <= maxY; y++)
		{
			float Alpha = RowAlpha;
			float Beta = RowBeta;

			int PixelIdx = ContIdx(minX, y, BufferWidth);

			for (int x = minX; x <= maxX; x++, Alpha += AlphaStepX, Beta += BetaStepX, PixelIdx++)
			{
				// Compute barycentric coordinates
				//float alpha = (v1y_Sub_v2y * ((x + 0.5f) - v2.x) + (v2x_Sub_v1x) * ((y + 0.5f) - v2.y)) * invDenom;
				//float beta = (v2y_Sub_v0y * ((x + 0.5f) - v2.x) + (v0x_Sub_v2x) * ((y + 0.5f) - v2.y)) * invDenom;
				//float gamma = 1.0f - alpha - beta;

				const float Gamma = 1.0f - Alpha - Beta;

				if (Alpha < 0 || Beta < 0 || Gamma < 0)
				{
					continue;
				}

				//Interp.SetBary(Alpha, Beta, Gamma);

				// this is correct for non ortho projection TODO make a switch for this in my main renderer and here 
				//float Depth = Interp.PerspectiveCorrectInterpolate(v0.z, v1.z, v2.z);

				float Depth =
					Alpha * v0.z +
					Beta * v1.z +
					Gamma * v2.z;

				if (Depth < 0.0f)
				{
					continue;
				}

				if (Depth < Buffer[PixelIdx])
				{
					Buffer[PixelIdx] = Depth;
				}
			}

			RowAlpha += AlphaStepY;
			RowBeta += BetaStepY;
		}
	}


	namespace Multithreaded
	{
		struct RasterizerTile
		{
			float* Dst;
			int DstWidth;
			int MinY;
			int MaxY;
			int MinX;
			int MaxX;
		};


		void __inline RasterizeDepthTile(RasterizerTile Tile, const Vec4 v0, const Vec4 v1, const Vec4 v2, const float v1y_Sub_v2y, const float v2y_Sub_v0y, const float v0x_Sub_v2x, const float v2x_Sub_v1x, const float invDenom)
		{

			float w0 = v0.w;
			float w1 = v1.w;
			float w2 = v2.w;

			if (w0 == 0)
				w0 = FLOAT_LOWEST;
			if (w1 == 0)
				w1 = FLOAT_LOWEST;
			if (w2 == 0)
				w2 = FLOAT_LOWEST;

			float InvW0 = 1 / w0;
			float InvW1 = 1 / w1;
			float InvW2 = 1 / w2;
			BaryCoords Interp;

			Interp.SetInvW(InvW0, InvW1, InvW2);

			for (int y = Tile.MinY; y <= Tile.MaxY; y++)
			{
				for (int x = Tile.MinX; x <= Tile.MaxX; x++)
				{
					// Compute barycentric coordinates
					float alpha = (v1y_Sub_v2y * ((x + 0.5f) - v2.x) + (v2x_Sub_v1x) * ((y + 0.5f) - v2.y)) * invDenom;
					float beta = (v2y_Sub_v0y * ((x + 0.5f) - v2.x) + (v0x_Sub_v2x) * ((y + 0.5f) - v2.y)) * invDenom;
					float gamma = 1.0f - alpha - beta;

					if (alpha < 0 || beta < 0 || gamma < 0) continue;

					Interp.SetBary(alpha, beta, gamma);

					// this is correct for non ortho projection TODO make a switch for this in my main renderer and here 
					float Depth = Interp.PerspectiveCorrectInterpolate(v0.z, v1.z, v2.z);

					if (Depth < 0.0f)
						continue;

					int idx = ContIdx(x, y, Tile.DstWidth);

					if (Depth < Tile.Dst[idx])
					{
						Tile.Dst[idx] = Depth;
					}
				}
			}
		}


		// not worth the overhead
		void __fastcall BaryCentricRasterizerDepth(TransformedVertexBuffer& Source, Triangle* ClipSpaceTri, float* Buffer, const SIZE_T BufferWidth, const SIZE_T BufferHeight)
		{
			// Screen Space
			Vec4 v0 = ClipSpaceTri->GetPoint(Source, 0);
			Vec4 v1 = ClipSpaceTri->GetPoint(Source, 1);
			Vec4 v2 = ClipSpaceTri->GetPoint(Source, 2);

			const float v1y_Sub_v2y = v1.y - v2.y;
			const float v2y_Sub_v0y = v2.y - v0.y;
			const float v0x_Sub_v2x = v0.x - v2.x;
			const float v2x_Sub_v1x = v2.x - v1.x;

			BaryCoords Interp;

			// --- 2. Compute triangle bounding box ---
			int minX = std::max(0, (int)std::floor(std::min({ v0.x, v1.x, v2.x })));
			int maxX = std::min(BufferWidth - 1, (SIZE_T)std::ceil(std::max({ v0.x, v1.x, v2.x })));
			int minY = std::max(0, (int)std::floor(std::min({ v0.y, v1.y, v2.y })));
			int maxY = std::min(BufferHeight - 1, (SIZE_T)std::ceil(std::max({ v0.y, v1.y, v2.y })));

			const float denom = (v1y_Sub_v2y) * (v0x_Sub_v2x)+(v2.x - v1.x) * (v0.y - v2.y);
			if (denom == 0.0f) return; // Degenerate triangle

			const float invDenom = 1/denom;

			const int tileSize = 32;

			for (int tileY = minY; tileY <= maxY; tileY += tileSize)
			{
				for (int tileX = minX; tileX <= maxX; tileX += tileSize)
				{
					int tileMaxY = std::min(tileY + tileSize - 1, maxY);
					int tileMaxX = std::min(tileX + tileSize - 1, maxX);
					RasterizerTile Tile{};
					Tile.Dst = Buffer;
					Tile.DstWidth = BufferWidth;
					Tile.MinX = tileX;
					Tile.MaxX = tileMaxX;
					Tile.MinY = tileY;
					Tile.MaxY = tileMaxY;



					Core::ThreadPool.EnqueueTask([Tile, &v2, &v1y_Sub_v2y, &v2y_Sub_v0y, &v0x_Sub_v2x, &v2x_Sub_v1x, &v0, &v1, &invDenom]()
						{
							RasterizeDepthTile(Tile, v0, v1, v2, v1y_Sub_v2y, v2y_Sub_v0y, v0x_Sub_v2x, v2x_Sub_v1x, invDenom);
						});
				}
			}

			Core::ThreadPool.WaitUntilAllTasksFinished();
		}
	

		/*
		void __inline RasterizeTile(RasterizerTile Tile, const Vec4 v0, const Vec4 v1, const Vec4 v2, const float v1y_Sub_v2y, const float v2y_Sub_v0y, const float v0x_Sub_v2x, const float v2x_Sub_v1x, const float invArea)
		{
			bool MidPixel = false;

			for (int y = Tile.MinY; y <= Tile.MaxY; y++)
			{
				for (int x = Tile.MinX; x <= Tile.MaxX; x++)
				{
					int idx = ContIdx(x, y, Tile.DstWidth);
					MidPixel = (x * 2 == Tile.DstWidth && y * 2 == Tile.DstHeight);
					// Compute barycentric coordinates
					float alpha = (v1y_Sub_v2y * ((x + 0.5f) - v2.x) + (v2x_Sub_v1x) * ((y + 0.5f) - v2.y)) * invArea;
					float beta = (v2y_Sub_v0y * ((x + 0.5f) - v2.x) + (v0x_Sub_v2x) * ((y + 0.5f) - v2.y)) * invArea;
					float gamma = 1.0f - alpha - beta;

					//				if (triArea < 0.0f)
					//				{
					//					triArea = -triArea;
					//					alpha = -alpha;
					//					beta = -beta;
					//					gamma = -gamma;
					//				}

					if (alpha < 0 || beta < 0 || gamma < 0) continue;

					if (false)
					{
						Renderer::RenderingCore::SetPixelFrameBuffer(FrameBuffer, x, y, Tile.DstWidth, alpha, beta, gamma);
						continue;
					}

					Interp.SetBary(alpha, beta, gamma);
					float Depth = Interp.PerspectiveCorrectInterpolate(v0.z, v1.z, v2.z, v0.w, v1.w, v2.w);

					if (Depth < DepthBuffer[idx] || SkipDepthTesting)
					{
						DepthBuffer[idx] = Depth;

						if (DebugDepthBuffer)
						{
							if (MidPixel)
							{
								TestDepth = Depth;
							}

							Renderer::RenderingCore::SetPixelFrameBuffer(FrameBuffer, x, y, Tile.DstWidth, FragmentColor->R, FragmentColor->G, FragmentColor->B);
							continue;
						}

						float ShadowMapDepth = 0.0f;
						float ShadowDepth = 0.0f;

						Vec3 InterpolatedWorldPos;
						InterpolatedWorldPos.x = Interp.PerspectiveCorrectInterpolate(world0.x, world1.x, world2.x, v0.w, v1.w, v2.w);
						InterpolatedWorldPos.y = Interp.PerspectiveCorrectInterpolate(world0.y, world1.y, world2.y, v0.w, v1.w, v2.w);
						InterpolatedWorldPos.z = Interp.PerspectiveCorrectInterpolate(world0.z, world1.z, world2.z, v0.w, v1.w, v2.w);


						if (false)
						{
							Vec3 Color = RasterUtils::MapInterpedVec3ToColor(world0, world1, world2, InterpolatedWorldPos);
							Renderer::RenderingCore::SetPixelFrameBuffer(FrameBuffer, x, y, ScreenWidth, Color.x, Color.y, Color.z);
							continue;
						}

						if (Renderer::DoShadows && HasLight)
						{
							bool isInShadow = Lights[0]->SampleShadowMap(ShadowMap, ShadowMapWidth, ShadowMapHeight, InterpolatedWorldPos, &ShadowDepth, &ShadowMapDepth);

							if (MidPixel && (DebugShadows || DebugShadowValue || DebugShadows))
							{
								TestDepth = ShadowDepth;
								TestDepthMapped = ShadowMapDepth;
							}

							if (DebugShadowValue)
							{
								Renderer::RenderingCore::SetPixelFrameBuffer(FrameBuffer, x, y, ScreenWidth, ShadowDepth, ShadowDepth, ShadowDepth);
								continue;
							}
							else if (DebugShadowMap)
							{
								ShadowMapDepth = std::clamp(ShadowMapDepth, 0.0f, 1.0f);
								float ColorVal = (ShadowMapDepth);
								Renderer::RenderingCore::SetPixelFrameBuffer(FrameBuffer, x, y, ScreenWidth, ColorVal, ColorVal, ColorVal);
								continue;
							}

							if (isInShadow)
							{
								BaseArgs->EditShaderDataValue(TPGE_SHDR_IS_IN_SHADOW, true);

								if (DebugShadows)
								{
									Renderer::RenderingCore::SetPixelFrameBuffer(FrameBuffer, x, y, ScreenWidth, 255.0f, 0.0f, 0.0f);
									continue;
								}
							}
							else
							{
								BaseArgs->EditShaderDataValue(TPGE_SHDR_IS_IN_SHADOW, false);
							}
						}

						if (WireFrame)
						{
							Vec3 BaryCoords = Vec3(alpha, beta, gamma);
							BaseArgs->EditShaderDataValue<Vec3>(TPGE_SHDR_FRAG_BARY_COORDS, BaryCoords);
							TerraPGE::EngineShaders::DebugShaders::Shader_WireFrame(BaseArgs);
							Renderer::RenderingCore::SetPixelFrameBuffer(FrameBuffer, x, y, ScreenWidth, FragmentColor->R, FragmentColor->G, FragmentColor->B);
							continue;
						}

						if (*ShaderType != ShaderTypes::SHADER_FRAGMENT || ScreenSpaceTri->OverrideTextureColor || !Renderer::DoLighting)
						{
							// Debug dispatching
							if (ScreenSpaceTri->OverrideTextureColor)
							{
								BaseArgs->EditShaderDataValue<Color>(TPGE_SHDR_FRAG_COLOR, Color(ScreenSpaceTri->Col.x, ScreenSpaceTri->Col.y, ScreenSpaceTri->Col.z));
							}
							else if (ScreenSpaceTri->Material->HasUsableTexture())
							{
								Vec3 uvw;
								uvw.x = Interp.PerspectiveCorrectInterpolate(uvw0.x, uvw1.x, uvw2.x, v0.w, v1.w, v2.w);
								uvw.y = Interp.PerspectiveCorrectInterpolate(uvw0.y, uvw1.y, uvw2.y, v0.w, v1.w, v2.w);
								uvw.z = Interp.PerspectiveCorrectInterpolate(uvw0.z, uvw1.z, uvw2.z, v0.w, v1.w, v2.w);

								BaseArgs->EditShaderDataValue<TextureCoords>(TPGE_SHDR_TEX_UVW, { uvw.x / uvw.z, uvw.y / uvw.z, uvw.z });
								EngineShaders::Shader_Sample_Texture(BaseArgs);
								Renderer::RenderingCore::SetPixelFrameBuffer(FrameBuffer, x, y, ScreenWidth, FragmentColor->R, FragmentColor->G, FragmentColor->B);
								continue;
							}
							else
							{
								BaseArgs->EditShaderDataValue<Color>(TPGE_SHDR_FRAG_COLOR, Color(ScreenSpaceTri->Material->AmbientColor.x, ScreenSpaceTri->Material->AmbientColor.y, ScreenSpaceTri->Material->AmbientColor.z));
							}
						}
						else
						{
							// Fragment Shader dispatch
							float w = uvw0.z;
							Vec3 uvw;
							uvw.x = Interp.PerspectiveCorrectInterpolate(uvw0.x, uvw1.x, uvw2.x, v0.w, v1.w, v2.w);
							uvw.y = Interp.PerspectiveCorrectInterpolate(uvw0.y, uvw1.y, uvw2.y, v0.w, v1.w, v2.w);
							uvw.z = Interp.PerspectiveCorrectInterpolate(uvw0.z, uvw1.z, uvw2.z, v0.w, v1.w, v2.w);

							// Set up some shader args and call fragment shader
							Vec3 BaryCoords = Vec3(alpha, beta, gamma);
							BaseArgs->EditShaderDataValue<Vec3>(TPGE_SHDR_FRAG_POS, InterpolatedWorldPos);
							BaseArgs->EditShaderDataValue<Vec3>(TPGE_SHDR_FRAG_NORMAL, ScreenSpaceTri->FaceNormal);
							BaseArgs->EditShaderDataValue<TextureCoords>(TPGE_SHDR_TEX_UVW, { uvw.x / uvw.z, uvw.y / uvw.z, uvw.z });
							BaseArgs->EditShaderDataValue<Vec3>(TPGE_SHDR_FRAG_BARY_COORDS, BaryCoords);
							BaseArgs->EditShaderDataValue<Vec2>(TPGE_SHDR_PIXEL_COORDS, Vec2((float)x, (float)y));
							Shader(BaseArgs);
						}

						// Set pixel in pixel buffer
						if (!UseHDR)
						{
							FragmentColor->R = std::clamp<float>(FragmentColor->R, 0.0f, 1.0f);
							FragmentColor->G = std::clamp<float>(FragmentColor->G, 0.0f, 1.0f);
							FragmentColor->B = std::clamp<float>(FragmentColor->B, 0.0f, 1.0f);
						}

						Renderer::RenderingCore::SetPixelFrameBuffer(FrameBuffer, x, y, ScreenWidth, FragmentColor->R, FragmentColor->G, FragmentColor->B);

						//COLORREF PixelClr = RGB(PixelRoundFloor(FragmentColor->R), PixelRoundFloor(FragmentColor->G), PixelRoundFloor(FragmentColor->B));
						//Gdi->QuickSetPixel(x, y, PixelClr);
					}
				}
			}
		}



		template<typename T>
		void __fastcall BaryCentricRasterizer(float* FrameBuffer, float* DepthBuffer, const int ScreenWidth, const int ScreenHeight, float* ShadowMap, const int ShadowMapWidth, const int ShadowMapHeight, T&& Shader, ShaderArgs* BaseArgs1)
		{
			ShaderArgs* BaseArgs = DEBUG_NEW ShaderArgs(BaseArgs1);

			// Allocating now reduces copying
			BaseArgs->PrepareFragmentShader();

			Triangle* ScreenSpaceTri = BaseArgs->FindShaderResourcePtr<Triangle*>(TPGE_SHDR_TRI);
			//Matrix Vp = BaseArgs->FindShaderResourceValue<Matrix>(TPGE_SHDR_CAMERA_VIEW_MATRIX) * BaseArgs->FindShaderResourceValue<Matrix>(TPGE_SHDR_CAMERA_PROJ_MATRIX);
			LightObject** Lights = BaseArgs->FindShaderResourcePtr<LightObject**>(TPGE_SHDR_LIGHT_OBJECTS);
			ShaderTypes* ShaderType = BaseArgs->FindShaderResourcePtr<ShaderTypes*>(TPGE_SHDR_TYPE);
			size_t LightCount = BaseArgs->FindShaderResourceValue<size_t>(TPGE_SHDR_LIGHT_COUNT);
			bool HasLight = LightCount > 0;
			Color* FragmentColor = BaseArgs->FindShaderResourcePtr<Color*>(TPGE_SHDR_FRAG_COLOR);

			bool MidPixel = false;

			BaryCoords Interp;

			// Screen Space
			Vec4 v0 = ScreenSpaceTri->Points.Points[0];
			Vec4 v1 = ScreenSpaceTri->Points.Points[1];
			Vec4 v2 = ScreenSpaceTri->Points.Points[2];

			// Extract per-vertex attributes
			Vec3 uvw0 = ScreenSpaceTri->TexCoords[0].AsVec3(), uvw1 = ScreenSpaceTri->TexCoords[1].AsVec3(), uvw2 = ScreenSpaceTri->TexCoords[2].AsVec3();
			Vec3 n0 = ScreenSpaceTri->FaceNormal, n1 = ScreenSpaceTri->FaceNormal, n2 = ScreenSpaceTri->FaceNormal;

			Vec4 world0 = ScreenSpaceTri->WorldSpaceVerts.Points[0];
			Vec4 world1 = ScreenSpaceTri->WorldSpaceVerts.Points[1];
			Vec4 world2 = ScreenSpaceTri->WorldSpaceVerts.Points[2];

			const float v1y_Sub_v2y = v1.y - v2.y;
			const float v2y_Sub_v0y = v2.y - v0.y;
			const float v0x_Sub_v2x = v0.x - v2.x;
			const float v2x_Sub_v1x = v2.x - v1.x;

			// Triangle bounding box
			int minX = std::max(0, (int)std::floor(std::min({ v0.x, v1.x, v2.x })));
			int maxX = std::min(ScreenWidth - 1, (int)std::ceil(std::max({ v0.x, v1.x, v2.x })));
			int minY = std::max(0, (int)std::floor(std::min({ v0.y, v1.y, v2.y })));
			int maxY = std::min(ScreenHeight - 1, (int)std::ceil(std::max({ v0.y, v1.y, v2.y })));

			// Hacky way to tell tri winding
			float triArea = (v1y_Sub_v2y) * (v0x_Sub_v2x)+(v2.x - v1.x) * (v0.y - v2.y); 		// Signed area of tri in screen space
			bool ccw = triArea > 0.0f;
			if (triArea == 0.0f) return; // Degenerate triangle
			float invArea = 1 / triArea;

			const int tileSize = 32;

			for (int tileY = minY; tileY <= maxY; tileY += tileSize)
			{
				for (int tileX = minX; tileX <= maxX; tileX += tileSize)
				{
					int tileMaxY = std::min(tileY + tileSize - 1, maxY);
					int tileMaxX = std::min(tileX + tileSize - 1, maxX);
					RasterizerTile Tile{};
					Tile.Dst = Buffer;
					Tile.DstWidth = BufferWidth;
					Tile.MinX = tileX;
					Tile.MaxX = tileMaxX;
					Tile.MinY = tileY;
					Tile.MaxY = tileMaxY;

					Core::ThreadPool.EnqueueTask([Tile, &v2, &v1y_Sub_v2y, &v2y_Sub_v0y, &v0x_Sub_v2x, &v2x_Sub_v1x, &v0, &v1, &invDenom]()
						{
							RasterizeDepthTile(Tile, v0, v1, v2, v1y_Sub_v2y, v2y_Sub_v0y, v0x_Sub_v2x, v2x_Sub_v1x, invDenom);
						});
				}
			}
			BaseArgs->Delete();
		}
		*/
	}
}