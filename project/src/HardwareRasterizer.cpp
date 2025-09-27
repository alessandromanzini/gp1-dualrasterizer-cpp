#include "HardwareRasterizer.h"

#include "Mesh.h"

#include "DirectXHelper.h"

HardwareRasterizer::~HardwareRasterizer( ) noexcept
{
	D3D11Helper::Release::ReleaseRenderTarget( &m_pRenderTargetBuffer, &m_pRenderTargetView );
	D3D11Helper::Release::ReleaseDepthStencil( &m_pDepthStencilBuffer, &m_pDepthStencilView );
	D3D11Helper::Release::ReleaseSwapChain( &m_pSwapChain );
	D3D11Helper::Release::ReleaseDevice( &m_pDevice, &m_pDeviceContext );
	D3D11Helper::Release::ReleaseFactory( &m_pFactory );
}

bool HardwareRasterizer::InitializePipeline( uint32_t viewWidth, uint32_t viewHeight, SDL_Window* pWindow )
{
	try
	{
		D3D11Helper::Initialize::InitializeDevice( &m_pDevice, &m_pDeviceContext );

		D3D11Helper::Initialize::CreateDXGIFactory( &m_pFactory );

		D3D11Helper::Initialize::CreateSwapChain( m_pFactory, m_pDevice, &m_pSwapChain, pWindow, viewWidth, viewHeight );
		D3D11Helper::Initialize::CreateDepthStencil( m_pDevice, viewWidth, viewHeight, &m_pDepthStencilBuffer, &m_pDepthStencilView );
		D3D11Helper::Initialize::CreateRenderTarget( m_pSwapChain, m_pDevice, &m_pRenderTargetBuffer, &m_pRenderTargetView );

		D3D11Helper::Initialize::BindRTVAndDSV( m_pDeviceContext, m_pRenderTargetView, m_pDepthStencilView );
		D3D11Helper::Initialize::SetViewport( m_pDeviceContext, viewWidth, viewHeight );
	}
	catch ( const D3D11Helper::BadHResultException& )
	{
		return false;
	}

	return true;
}

void HardwareRasterizer::Render( const std::span<std::unique_ptr<Mesh>>& meshes, const RenderData& data )
{
	// Clear render target and depth stencil
	D3D11Helper::RenderOutput::ClearRTVandDSV( m_pDeviceContext, m_pRenderTargetView, m_pDepthStencilView, GetUniformClear() ? m_UniformClearColor : m_ClearColor );

	for ( auto& pMesh : meshes )
	{
		pMesh->Render( m_pDeviceContext, data );
	}

	// Swap chain stage leading to present
	D3D11Helper::RenderOutput::PresentBackbuffer( m_pSwapChain );
}

ID3D11Device* HardwareRasterizer::GetDevice( ) const
{
	return m_pDevice;
}

ID3D11DeviceContext* HardwareRasterizer::GetDeviceContext( ) const
{
	return m_pDeviceContext;
}

uint8_t HardwareRasterizer::GetSamplerType( ) const
{
	return m_SamplerType;
}
