#pragma once
#include "BaseRasterizer.h"

// +--------------------------------+
// | Standard Headers				|
// +--------------------------------+
#include <vector>
#include <span>

// +--------------------------------+
// | Project Headers				|
// +--------------------------------+
#include "Matrix.h"
#include "Mesh.h"
#include "ColorRGB.h"
#include "SRHandle.h"

// +--------------------------------+
// | Forward Declarations			|
// +--------------------------------+
struct SDL_Window;
struct SDL_Surface;

class SoftwareRasterizer : public BaseRasterizer
{
public:
	SoftwareRasterizer( ) = default;
	~SoftwareRasterizer( ) noexcept;
	
	SoftwareRasterizer( const SoftwareRasterizer& )					= delete;
	SoftwareRasterizer( SoftwareRasterizer&& ) noexcept				= delete;
	SoftwareRasterizer& operator=( const SoftwareRasterizer& ) 		= delete;
	SoftwareRasterizer& operator=( SoftwareRasterizer&& ) noexcept 	= delete;

	bool GetShowDepthBuffer( ) const;
	ShadingMode GetShadingMode( ) const;
	bool GetNormalMapEnabled( ) const;
	bool GetClippingEnabled( ) const;
	bool GetShowBoundingBox( ) const;

	bool InitializePipeline( uint32_t viewWidth, uint32_t viewHeight, SDL_Window* pWindow ) override;

	void Render( const std::span<std::unique_ptr<Mesh>>& meshes, const RenderData& data ) override;

	friend void SRHandle::SetShadingMode( ShadingMode );
	friend void SRHandle::SetShowBoundingBox( bool );
	friend void SRHandle::SetShowDepthBuffer( bool );
	friend void SRHandle::SetShowNormalMap( bool );
	friend void SRHandle::SetClipping( bool );

private:
	uint32_t m_Width{};
	uint32_t m_Height{};
	uint32_t m_TotalPixels{};

	SDL_Window* m_pWindow{ nullptr };

	SDL_Surface* m_pFrontBuffer{ nullptr };
	SDL_Surface* m_pBackBuffer{ nullptr };
	uint32_t* m_pBackBufferPixels{};

	float* m_pDepthBufferPixels{};

	std::vector<Vertex_Out> m_VerticesScreen{};
	std::vector<Vertex_Out> m_VerticesOut{};
	std::vector<Vertex_Out> m_ClippingBuffer{};

	bool m_ShowDepthBuffer{ false };
	ShadingMode m_ShadingMode{ ShadingMode::combined };

	bool m_NormalMapEnabled{ true };
	bool m_ClippingEnabled{ true };
	bool m_ShowBoundingBox{ false };

	const ColorRGB m_AmbientLight{ .025f, .025f, .025f };

	static constexpr DualRGBA m_ClearColor{ .39f, .39f, .39f, 1.f };

	void ClearDepthBuffer( );

	void VertexTransformationFunction( const std::vector<Vertex_In>& vertices_in, std::vector<Vertex_Out>& vertices_out, const Matrix& worldMatrix, const Matrix& viewProjMatrix ) const;
	void PixelShading( const Vertex_Out& v, const Mesh* pMesh, ColorRGB& finalColor ) const;
	void UnlitDiffusePixelShading( const Vertex_Out& v, const Mesh* pMesh, ColorRGB& finalColor, uint8_t& alpha ) const;
	void RenderVertices( std::vector<Vertex_Out>& vertices_screen, const Mesh* pMesh, const RenderData& data );

	bool ClipTriangle( std::vector<Vertex_Out>& vertices_screen );

	Vertex_Out IntersectFrustum( const Vertex_Out& inner, const Vertex_Out& outer ) const;
	bool TryIntersectEdgeFrustum( const Vertex_Out& inner, const Vertex_Out& outer, Vertex_Out& res0, Vertex_Out& res1 ) const;

	bool FrustumCulling( const Vector4& p ) const;
	void NDCToScreenSpace( Vector4& p ) const;

	void UpdateBuffer( dae::ColorRGB& finalColor, uint32_t* const pBufferHead ) const;
	void BlendBuffer( ColorRGB& finalColor, uint8_t alpha, uint32_t* const pBufferHead ) const;
};
