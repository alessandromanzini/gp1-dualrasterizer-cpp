#include "Texture.h"
#include "DirectXHelper.h"

#include "LoadResourceFailed.h"
#include "Matrix.h"

#include <d3d11.h>
#include <SDL_image.h>
#include <sstream>

namespace dae
{
	Texture::Texture( SDL_Surface* pSurface, ID3D11Device* pDevice )
		: m_pSurface{ pSurface }
		, m_pSurfacePixels{ (uint32_t*) pSurface->pixels }
	{
		try
		{
			ID3D11Texture2D* pTexture2D{};
			ID3D11ShaderResourceView* pShaderResourceView{};
			D3D11Helper::Texture::CreateTexture2D( pDevice, pSurface, &pTexture2D, &pShaderResourceView );

			m_pTexture2D = d3d11_unique_ptr<ID3D11Texture2D>( pTexture2D );
			m_pShaderResourceView = d3d11_unique_ptr<ID3D11ShaderResourceView>( pShaderResourceView );
		}
		catch ( const D3D11Helper::BadHResultException& e )
		{
			std::wstringstream ss;
			ss << L"Texture: couldn't create texture.\nError: " << e.what( );
			throw LoadResourceFailed( ss.str( ) );
		}
	}

	Texture* Texture::LoadFromFile( ID3D11Device* pDevice, ID3D11DeviceContext* pDeviceContext, const std::string& path )
	{
		// Load SDL_Surface using IMG_LOAD, then pass it to CreateTexture2D
		// SDL_Surface is not needed anymore after CreateTexture2D
		auto pSurface = IMG_Load( path.c_str( ) );
		if ( !pSurface )
		{
			throw LoadResourceFailed( "Texture: Failed to load texture at " + path );
		}

		auto pTexture = new Texture{ pSurface, pDevice };
		//pDeviceContext->GenerateMips( pTexture->GetShaderResourceView( ) );

		return pTexture;
	}

	dae::ColorRGB Texture::Sample( const Vector2& uv ) const
	{
		//Sample the correct texel for the given uv
		const auto u{ int( uv.x * float( m_pSurface->w ) ) };
		const auto v{ int( uv.y * float( m_pSurface->h ) ) };

		const uint8_t base{ 255 };
		uint8_t r, g, b;
		SDL_GetRGB( m_pSurfacePixels[v * m_pSurface->w + u], m_pSurface->format, &r, &g, &b );
		return { float( r ) / base, float( g ) / base, float( b ) / base };
	}

	std::pair<dae::ColorRGB, uint8_t> Texture::SampleA( const Vector2& uv ) const
	{
		//Sample the correct texel for the given uv
		const auto u{ int( uv.x * float( m_pSurface->w ) ) };
		const auto v{ int( uv.y * float( m_pSurface->h ) ) };

		const uint8_t base{ 255 };
		uint8_t r, g, b, a;
		SDL_GetRGBA( m_pSurfacePixels[v * m_pSurface->w + u], m_pSurface->format, &r, &g, &b, &a );
		return std::make_pair( ColorRGB{ float( r ) / base, float( g ) / base, float( b ) / base }, a );
	}

	dae::Vector3 Texture::SampleNormal( const Vector2& uv, const Vector3& normal, const Vector3& tangent ) const
	{
		// Create tangent space matrix
		const auto binormal{ Vector3::Cross( normal, tangent ) };
		Matrix tangentSpaceMatrix{ tangent, binormal, normal, Vector4{ 0.f, 0.f, 0.f, 1.f } };

		// Sample the normal and remap from [0, 1] to [-1, 1]
		const auto sampledColor{ Sample( uv ) };
		auto sampledNormal{ Vector3{ sampledColor.r, sampledColor.g, sampledColor.b } };
		sampledNormal = 2.f * sampledNormal - Vector3{ 1.f, 1.f, 1.f };

		// Transform the sampled normal using the tangent space matrix and normalize
		return tangentSpaceMatrix.TransformVector( sampledNormal ).Normalized( );
	}

}