#pragma once
// +----------------------------------------+
// | DirectX headers						|
// +----------------------------------------+
#include <dxgi.h>
#include <d3d11.h>
#include <d3dcompiler.h>
#include <d3dx11effect.h>

// +----------------------------------------+
// | SDL headers							|
// +----------------------------------------+
#include <SDL_syswm.h>
#include <memory>

// +----------------------------------------+
// | Standard headers				        |
// +----------------------------------------+
#include <exception>

// +----------------------------------------+
// | Defines								|
// +----------------------------------------+

namespace D3D11Helper
{
	// +----------------------------------------+
	// | Exception classes						|
	// +---------------------------------------- +
	class BadHResultException : public std::exception
	{
	public:
		BadHResultException( HRESULT result );

		const char* what( ) const override;

		HRESULT GetResult( ) const;

	private:
		HRESULT result{};
	};

	namespace Initialize
	{
		// +----------------------------------------+
		// | 0. Create device and device context    |
		// +----------------------------------------+
		void InitializeDevice( _Out_ ID3D11Device** ppDevice, _Out_ ID3D11DeviceContext** ppDeviceContext );

		// +----------------------------------------+
		// | 1. Create DXGI Factory 			    |
		// +----------------------------------------+
		void CreateDXGIFactory( _Out_ IDXGIFactory1** ppFactory );

		// +----------------------------------------+
		// | 2. Create Swap Chain					|
		// +----------------------------------------+
		void CreateSwapChain( _Inout_ IDXGIFactory* pFactory, _Inout_ ID3D11Device* pDevice, _Out_ IDXGISwapChain** ppSwapChain, _Inout_ SDL_Window* pWindow, _In_ int width, _In_ int height );

		// +----------------------------------------+
		// | 3. DepthStencil & DepthStencilView		|
		// +----------------------------------------+
		void CreateDepthStencil( _Inout_ ID3D11Device* pDevice, _In_ int width, _In_ int height, _Out_ ID3D11Texture2D** ppDepthStencilBuffer, _Out_ ID3D11DepthStencilView** ppDepthStencilView );

		// +-------------------------------------------+
		// | 4. Create RenderTarget & RenderTargetView |
		// +-------------------------------------------+
		void CreateRenderTarget( _Inout_ IDXGISwapChain* pSwapChain, _Inout_ ID3D11Device* pDevice, _Out_ ID3D11Texture2D** ppRenderTargetBuffer, _Out_ ID3D11RenderTargetView** ppRenderTargetView );

		// +------------------------------------------+
		// | 5. Bind RTV & DSV to Output Merge State |
		// +------------------------------------------+
		void BindRTVAndDSV( _Inout_ ID3D11DeviceContext* pDeviceContext, _Inout_ ID3D11RenderTargetView* pRenderTargetView, _Inout_ ID3D11DepthStencilView* pDepthStencilView );

		// +----------------------------------------+
		// | 6. Set viewport						|
		// +----------------------------------------+
		void SetViewport( _Inout_ ID3D11DeviceContext* pDeviceContext, _In_ int width, _In_ int height );
	}

	namespace RenderOutput
	{
		// +----------------------------------------+
		// | 1. Clear RTV & DSV						|
		// +----------------------------------------+
		void ClearRTVandDSV( _Inout_ ID3D11DeviceContext* pDeviceContext, _Inout_ ID3D11RenderTargetView* pRenderTargetView, _Inout_ ID3D11DepthStencilView* pDepthStencilView, _In_ const float* clearColor );

		// +----------------------------------------+
		// | 3. Present Back buffer					|
		// +----------------------------------------+
		void PresentBackbuffer( _Inout_ IDXGISwapChain* pSwapChain );
	}

	namespace Texture
	{
		void CreateTexture2D( _In_ ID3D11Device* pDevice, _In_ SDL_Surface* pSurface, _Out_ ID3D11Texture2D** ppTexture2D, _Out_ ID3D11ShaderResourceView** ppShaderResourceView );
	
		void CreatePointSampler( _In_ ID3D11Device* pDevice, _Out_ ID3D11SamplerState** ppSamplerState );
		void CreateLinearSampler( _In_ ID3D11Device* pDevice, _Out_ ID3D11SamplerState** ppSamplerState );
		void CreateAnisotropicSampler( _In_ ID3D11Device* pDevice, _Out_ ID3D11SamplerState** ppSamplerState );
	}

	namespace Shader
	{
		// +----------------------------------------+
		// | Create Input layout					|
		// +----------------------------------------+
		void CreateInputLayout( _In_ ID3D11Device* pDevice, _In_ ID3DX11EffectTechnique* pTechnique, _In_ D3D11_INPUT_ELEMENT_DESC* vertexDesc, _In_ uint32_t elementsCount, _Out_ ID3D11InputLayout** ppInputLayout );

		// +----------------------------------------+
		// | Create Vertex Buffer					|
		// +----------------------------------------+
		void CreateVertexBuffer( _In_ ID3D11Device* pDevice, _In_ UINT byteWidth, _In_ void* data, _Out_ ID3D11Buffer** ppVertexBuffer );

		// +----------------------------------------+
		// | Create Index Buffer					|
		// +----------------------------------------+
		void CreateIndexBuffer( _In_ ID3D11Device* pDevice, _In_ UINT byteWidth, _In_ void* data, _Out_ ID3D11Buffer** ppIndexBuffer );
	}

	// Release happens in reversed order of creation
	namespace Release
	{
		// +--------------------------------------------+
		// | 1. Release RenderTarget & RenderTargetView |
		// +--------------------------------------------+
		void ReleaseRenderTarget( _Inout_ ID3D11Texture2D** ppRenderTargetBuffer, _Inout_ ID3D11RenderTargetView** ppRenderTargetView );

		// +--------------------------------------------+
		// | 2. Release DepthStencil & DepthStencilView |
		// +--------------------------------------------+
		void ReleaseDepthStencil( _Inout_ ID3D11Texture2D** ppDepthStencilBuffer, _Inout_ ID3D11DepthStencilView** ppDepthStencilView );

		// +----------------------------------------+
		// | 3. Release Swap Chain					|
		// +----------------------------------------+
		void ReleaseSwapChain( _Inout_ IDXGISwapChain** ppSwapChain );
		 
		// +----------------------------------------+
		// | 4. Release device and device context	|
		// +----------------------------------------+
		void ReleaseDevice( _Inout_ ID3D11Device** ppDevice, _Inout_ ID3D11DeviceContext** ppDeviceContext );

		// +----------------------------------------+
		// | 5. Release Factory						|
		// +----------------------------------------+
		void ReleaseFactory( _Inout_ IDXGIFactory1** ppFactory );

	}

	namespace Memory
	{
		// +----------------------------------------+
		// | Custom deleters						|
		// +----------------------------------------+
		struct D3D11_ResourceDeleter
		{
			void operator()( IUnknown* pResource )
			{
				if ( pResource )
				{
					pResource->Release( );
				}
			}
		};

		template <class resource_t>
		using d3d11_unique_ptr = std::unique_ptr<resource_t, D3D11_ResourceDeleter>;

		template <class resource_t>
		std::shared_ptr<resource_t> d3d11_make_shared( resource_t* pResource )
		{
			return std::shared_ptr<resource_t>( pResource, D3D11_ResourceDeleter( ) );
		}
	}
};
