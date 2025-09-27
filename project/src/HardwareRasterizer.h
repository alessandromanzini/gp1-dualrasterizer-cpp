#pragma once
#include "BaseRasterizer.h"

// +--------------------------------+
// | DirectX Header					|
// +--------------------------------+
#include <dxgi.h>
#include <d3d11.h>
#include <d3dcompiler.h>

// +--------------------------------+
// | State Defines Header			|
// +--------------------------------+
#include "BaseShader.h"
#include "HRHandle.h"

class HardwareRasterizer final : public BaseRasterizer
{
public:
	HardwareRasterizer( ) = default;
	~HardwareRasterizer( ) noexcept;
	
	HardwareRasterizer( const HardwareRasterizer& )					= delete;
	HardwareRasterizer( HardwareRasterizer&& ) noexcept				= delete;
	HardwareRasterizer& operator=( const HardwareRasterizer& ) 		= delete;
	HardwareRasterizer& operator=( HardwareRasterizer&& ) noexcept 	= delete;

	bool InitializePipeline( uint32_t viewWidth, uint32_t viewHeight, SDL_Window* pWindow ) override;

	void Render( const std::span<std::unique_ptr<Mesh>>& meshes, const RenderData& data ) override;

	ID3D11Device* GetDevice( ) const;
	ID3D11DeviceContext* GetDeviceContext( ) const;

	uint8_t GetSamplerType( ) const;

	friend void HRHandle::SetSamplerType( uint8_t );

private:
	uint8_t m_SamplerType{};

#pragma region DirectX
	// DirectX Factory interface
	IDXGIFactory1* m_pFactory{ nullptr };

	// DirectX Device interfaces
	ID3D11Device* m_pDevice{ nullptr };
	ID3D11DeviceContext* m_pDeviceContext{ nullptr };

	// DirectX Swap chain
	IDXGISwapChain* m_pSwapChain{ nullptr };

	// DirectX DepthStencil interfaces
	ID3D11Texture2D* m_pDepthStencilBuffer{ nullptr };
	ID3D11DepthStencilView* m_pDepthStencilView{ nullptr };

	// DirectX RenderTarget interfaces
	ID3D11Texture2D* m_pRenderTargetBuffer{ nullptr };
	ID3D11RenderTargetView* m_pRenderTargetView{ nullptr };
#pragma endregion // DirectX

	static constexpr DualRGBA m_ClearColor{ .39f, .59f, .93f, 1.f };
};
