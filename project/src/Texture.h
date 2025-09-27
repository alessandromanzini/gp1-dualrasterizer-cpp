#pragma once
#include <string>
#include <SDL_surface.h>
#include "DirectXHelper.h"
#include "ColorRGB.h"
#include "Vector2.h"
#include "Vector3.h"

struct ID3D11Device;
struct ID3D11Texture2D;
struct ID3D11ShaderResourceView;

using D3D11Helper::Memory::d3d11_unique_ptr;
using D3D11Helper::Memory::d3d11_make_shared;

namespace dae
{
	class Texture
	{
	public:
		static Texture* LoadFromFile( ID3D11Device* pDevice, ID3D11DeviceContext* pDeviceContext, const std::string& path );
		
		ColorRGB Sample( const Vector2& uv ) const;
		std::pair<ColorRGB, uint8_t> SampleA( const Vector2& uv ) const;
		Vector3 SampleNormal( const Vector2& uv, const Vector3& normal, const Vector3& tangent ) const;

		ID3D11ShaderResourceView* GetShaderResourceView( ) const
		{
			return m_pShaderResourceView.get();
		}

	private:
		SDL_Surface* m_pSurface{};
		uint32_t* m_pSurfacePixels{ nullptr };

		d3d11_unique_ptr<ID3D11Texture2D> m_pTexture2D;
		d3d11_unique_ptr<ID3D11ShaderResourceView> m_pShaderResourceView{};

		Texture( SDL_Surface* pSurface, ID3D11Device* pDevice );
	};
}