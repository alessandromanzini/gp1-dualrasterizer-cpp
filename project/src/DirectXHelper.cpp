#include "DirectXHelper.h"
#include <sstream>

// +----------------------------------------+
// | EXCEPTIONS								|
// +----------------------------------------+
D3D11Helper::BadHResultException::BadHResultException( HRESULT result ) : result{ result }
{
}

const char* D3D11Helper::BadHResultException::what( ) const
{
	std::stringstream ss;
	ss << "Bad HRESULT: " << result;
	return ss.str( ).c_str( );
}

HRESULT D3D11Helper::BadHResultException::GetResult( ) const
{
	return result;
}

// +----------------------------------------+
// | INITIALIZE								|
// +----------------------------------------+
void D3D11Helper::Initialize::InitializeDevice( ID3D11Device** ppDevice, ID3D11DeviceContext** ppDeviceContext )
{
	D3D_FEATURE_LEVEL featureLevel{ D3D_FEATURE_LEVEL_11_1 };
	uint32_t createDeviceFlags{ 0 };

#if defined( DEBUG ) || defined( _DEBUG )
	createDeviceFlags |= D3D11_CREATE_DEVICE_DEBUG;
#endif

	HRESULT result{ D3D11CreateDevice( nullptr, D3D_DRIVER_TYPE_HARDWARE, 0,
										createDeviceFlags, &featureLevel,
										1, D3D11_SDK_VERSION, ppDevice,
										nullptr, ppDeviceContext ) };
	if ( FAILED( result ) )
	{
		throw BadHResultException( result );
	}
}

void D3D11Helper::Initialize::CreateDXGIFactory( _Out_ IDXGIFactory1** ppFactory )
{
	HRESULT result{ CreateDXGIFactory( __uuidof( IDXGIFactory ), reinterpret_cast<void**>( ppFactory ) ) };
	if ( FAILED( result ) )
	{
		throw BadHResultException( result );
	}
}

void D3D11Helper::Initialize::CreateSwapChain( _Inout_ IDXGIFactory* pFactory, _Inout_ ID3D11Device* pDevice, _Out_ IDXGISwapChain** ppSwapChain, _Inout_ SDL_Window* pWindow, _In_ int width, _In_ int height )
{
	DXGI_SWAP_CHAIN_DESC swapChainDesc{};
	swapChainDesc.BufferDesc.Width = width;
	swapChainDesc.BufferDesc.Height = height;
	swapChainDesc.BufferDesc.RefreshRate.Numerator = 1;
	swapChainDesc.BufferDesc.RefreshRate.Denominator = 60;
	swapChainDesc.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
	swapChainDesc.BufferDesc.ScanlineOrdering = DXGI_MODE_SCANLINE_ORDER_UNSPECIFIED;
	swapChainDesc.BufferDesc.Scaling = DXGI_MODE_SCALING_UNSPECIFIED;
	swapChainDesc.SampleDesc.Count = 1;
	swapChainDesc.SampleDesc.Quality = 0;
	swapChainDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
	swapChainDesc.BufferCount = 2;
	swapChainDesc.Windowed = true;
	swapChainDesc.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;
	swapChainDesc.Flags = 0;

	SDL_SysWMinfo wmInfo{};
	SDL_GetVersion( &wmInfo.version );
	SDL_GetWindowWMInfo( pWindow, &wmInfo );

	swapChainDesc.OutputWindow = wmInfo.info.win.window;

	HRESULT result{ pFactory->CreateSwapChain( pDevice, &swapChainDesc, ppSwapChain ) };

	if ( FAILED( result ) )
	{
		throw BadHResultException( result );
	}
}

void D3D11Helper::Initialize::CreateDepthStencil( _Inout_ ID3D11Device* pDevice, _In_ int width, _In_ int height, _Out_ ID3D11Texture2D** ppDepthStencilBuffer, _Out_ ID3D11DepthStencilView** ppDepthStencilView )
{
	D3D11_TEXTURE2D_DESC depthStencilDesc{};
	depthStencilDesc.Width = width;
	depthStencilDesc.Height = height;
	depthStencilDesc.MipLevels = 1;
	depthStencilDesc.ArraySize = 1;
	depthStencilDesc.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
	depthStencilDesc.SampleDesc.Count = 1;
	depthStencilDesc.SampleDesc.Quality = 0;
	depthStencilDesc.Usage = D3D11_USAGE_DEFAULT;
	depthStencilDesc.BindFlags = D3D11_BIND_DEPTH_STENCIL;
	depthStencilDesc.CPUAccessFlags = 0;
	depthStencilDesc.MiscFlags = 0;

	// View
	D3D11_DEPTH_STENCIL_VIEW_DESC depthStencilViewDesc{};
	depthStencilViewDesc.Format = depthStencilDesc.Format;
	depthStencilViewDesc.ViewDimension = D3D11_DSV_DIMENSION_TEXTURE2D;
	depthStencilViewDesc.Texture2D.MipSlice = 0;

	HRESULT result{ pDevice->CreateTexture2D( &depthStencilDesc, nullptr, ppDepthStencilBuffer ) };
	if ( FAILED( result ) )
	{
		throw BadHResultException( result );
	}

	result = pDevice->CreateDepthStencilView( *ppDepthStencilBuffer, &depthStencilViewDesc, ppDepthStencilView );
	if ( FAILED( result ) )
	{
		throw BadHResultException( result );
	}
}

void D3D11Helper::Initialize::CreateRenderTarget( _Inout_ IDXGISwapChain* pSwapChain, _Inout_ ID3D11Device* pDevice, _Out_ ID3D11Texture2D** ppRenderTargetBuffer, _Out_ ID3D11RenderTargetView** ppRenderTargetView )
{
	// Resource
	HRESULT result = pSwapChain->GetBuffer( 0, __uuidof( ID3D11Texture2D ), reinterpret_cast<void**>( ppRenderTargetBuffer ) );
	if ( FAILED( result ) )
	{
		throw BadHResultException( result );
	}

	// View
	result = pDevice->CreateRenderTargetView( *ppRenderTargetBuffer, nullptr, ppRenderTargetView );
	if ( FAILED( result ) )
	{
		throw BadHResultException( result );
	}
}

void D3D11Helper::Initialize::BindRTVAndDSV( _Inout_ ID3D11DeviceContext* pDeviceContext, _Inout_ ID3D11RenderTargetView* pRenderTargetView, _Inout_ ID3D11DepthStencilView* pDepthStencilView )
{
	pDeviceContext->OMSetRenderTargets( 1, &pRenderTargetView, pDepthStencilView );
}

void D3D11Helper::Initialize::SetViewport( _Inout_ ID3D11DeviceContext* pDeviceContext, _In_ int width, _In_ int height )
{
	D3D11_VIEWPORT viewport{};
	viewport.Width = static_cast<float>( width );
	viewport.Height = static_cast<float>( height );
	viewport.TopLeftX = 0;
	viewport.TopLeftY = 0;
	viewport.MinDepth = 0.0f;
	viewport.MaxDepth = 1.0f;
	pDeviceContext->RSSetViewports( 1, &viewport );
}

// +----------------------------------------+
// | RENDER OUTPUT							|
// +----------------------------------------+
void D3D11Helper::RenderOutput::ClearRTVandDSV( _Inout_ ID3D11DeviceContext* pDeviceContext, _Inout_ ID3D11RenderTargetView* pRenderTargetView, _Inout_ ID3D11DepthStencilView* pDepthStencilView, const float* clearColor )
{
	pDeviceContext->ClearRenderTargetView( pRenderTargetView, clearColor );
	pDeviceContext->ClearDepthStencilView( pDepthStencilView, D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.f, 0 );
}

void D3D11Helper::RenderOutput::PresentBackbuffer( _Inout_ IDXGISwapChain* pSwapChain )
{
	pSwapChain->Present( 0, 0 );
}

// +----------------------------------------+
// | TEXTURE								|
// +----------------------------------------+
void D3D11Helper::Texture::CreateTexture2D( _In_ ID3D11Device* pDevice, _In_ SDL_Surface* pSurface, _Out_ ID3D11Texture2D** ppTexture2D, _Out_ ID3D11ShaderResourceView** ppShaderResourceView )
{
	DXGI_FORMAT format{ DXGI_FORMAT_R8G8B8A8_UNORM };
	D3D11_TEXTURE2D_DESC desc{};
	desc.Width = pSurface->w;
	desc.Height = pSurface->h;
	desc.MipLevels = 1;
	desc.ArraySize = 1;
	desc.Format = format;
	desc.SampleDesc.Count = 1;
	desc.SampleDesc.Quality = 0;
	desc.Usage = D3D11_USAGE_DEFAULT;
	desc.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET;
	desc.CPUAccessFlags = 0;
	desc.MiscFlags = D3D11_RESOURCE_MISC_GENERATE_MIPS;

	D3D11_SUBRESOURCE_DATA initData{};
	initData.pSysMem = pSurface->pixels;
	initData.SysMemPitch = static_cast<UINT>( pSurface->pitch );
	initData.SysMemSlicePitch = static_cast<UINT>( pSurface->h * pSurface->pitch );

	HRESULT result{ pDevice->CreateTexture2D( &desc, &initData, ppTexture2D ) };

	if ( FAILED( result ) )
	{
		throw BadHResultException( result );
	}

	D3D11_SHADER_RESOURCE_VIEW_DESC SRVDesc{};
	SRVDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
	SRVDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
	SRVDesc.Texture2D.MostDetailedMip = 0;
	SRVDesc.Texture2D.MipLevels = 1;
	result = pDevice->CreateShaderResourceView( *ppTexture2D, &SRVDesc, ppShaderResourceView );

	if ( FAILED( result ) )
	{
		throw BadHResultException( result );
	}
}

// +--------------------------------------------+
// | RELEASE									|
// +--------------------------------------------+
void D3D11Helper::Release::ReleaseRenderTarget( _Inout_ ID3D11Texture2D** ppRenderTargetBuffer, _Inout_ ID3D11RenderTargetView** ppRenderTargetView )
{
	if ( *ppRenderTargetView )
	{
		( *ppRenderTargetView )->Release( );
		*ppRenderTargetView = nullptr;
	}
	if ( *ppRenderTargetBuffer )
	{
		( *ppRenderTargetBuffer )->Release( );
		*ppRenderTargetBuffer = nullptr;
	}
}

void D3D11Helper::Release::ReleaseDepthStencil( _Inout_ ID3D11Texture2D** ppDepthStencilBuffer, _Inout_ ID3D11DepthStencilView** ppDepthStencilView )
{
	if ( *ppDepthStencilView )
	{
		( *ppDepthStencilView )->Release( );
		*ppDepthStencilView = nullptr;
	}
	if ( *ppDepthStencilBuffer )
	{
		( *ppDepthStencilBuffer )->Release( );
		*ppDepthStencilBuffer = nullptr;
	}
}

void D3D11Helper::Release::ReleaseSwapChain( _Inout_ IDXGISwapChain** ppSwapChain )
{
	if ( *ppSwapChain )
	{
		( *ppSwapChain )->Release( );
		*ppSwapChain = nullptr;
	}
}

void D3D11Helper::Release::ReleaseDevice( _Inout_ ID3D11Device** ppDevice, _Inout_ ID3D11DeviceContext** ppDeviceContext )
{
	if ( *ppDeviceContext )
	{
		( *ppDeviceContext )->ClearState( );
		( *ppDeviceContext )->Flush( );
		( *ppDeviceContext )->Release( );

		*ppDeviceContext = nullptr;
	}
	if ( *ppDevice )
	{
		( *ppDevice )->Release( );
		*ppDevice = nullptr;
	}
}

void D3D11Helper::Release::ReleaseFactory( _Inout_ IDXGIFactory1** ppFactory )
{
	if ( *ppFactory )
	{
		( *ppFactory )->Release( );
		*ppFactory = nullptr;
	}
}

void D3D11Helper::Shader::CreateInputLayout( _In_ ID3D11Device* pDevice, _In_ ID3DX11EffectTechnique* pTechnique, _In_ D3D11_INPUT_ELEMENT_DESC* vertexDesc, _In_ uint32_t elementsCount, _Out_ ID3D11InputLayout** ppInputLayout )
{
	D3DX11_PASS_DESC passDesc{};
	pTechnique->GetPassByIndex( 0 )->GetDesc( &passDesc );

	const HRESULT result = pDevice->CreateInputLayout(
		vertexDesc,
		elementsCount,
		passDesc.pIAInputSignature,
		passDesc.IAInputSignatureSize,
		ppInputLayout );

	if ( FAILED( result ) )
	{
		throw BadHResultException( result );
	}
}

void D3D11Helper::Shader::CreateVertexBuffer( ID3D11Device* pDevice, UINT byteWidth, void* data, ID3D11Buffer** ppVertexBuffer )
{
	D3D11_BUFFER_DESC bufferDesc{};
	D3D11_SUBRESOURCE_DATA initData{};

	bufferDesc.Usage = D3D11_USAGE_IMMUTABLE;
	bufferDesc.ByteWidth = byteWidth;
	bufferDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
	bufferDesc.CPUAccessFlags = 0;
	bufferDesc.MiscFlags = 0;

	initData.pSysMem = data;

	HRESULT result = pDevice->CreateBuffer( &bufferDesc, &initData, ppVertexBuffer );

	if ( FAILED( result ) )
	{
		throw BadHResultException( result );
	}
}

void D3D11Helper::Shader::CreateIndexBuffer( ID3D11Device* pDevice, UINT byteWidth, void* data, ID3D11Buffer** ppIndexBuffer )
{
	D3D11_BUFFER_DESC bufferDesc{};
	D3D11_SUBRESOURCE_DATA initData{};

	bufferDesc.Usage = D3D11_USAGE_IMMUTABLE;
	bufferDesc.ByteWidth = byteWidth;
	bufferDesc.BindFlags = D3D11_BIND_INDEX_BUFFER;
	bufferDesc.CPUAccessFlags = 0;
	bufferDesc.MiscFlags = 0;

	initData.pSysMem = data;

	HRESULT result = pDevice->CreateBuffer( &bufferDesc, &initData, ppIndexBuffer );

	if ( FAILED( result ) )
	{
		throw BadHResultException( result );
	}
}
