#include "Effect.h"

// +----------------------------------------+
// | DirectX headers				        |
// +----------------------------------------+
#include <d3dcompiler.h>

// +----------------------------------------+
// | Standard headers				        |
// +----------------------------------------+

Effect::Effect( ID3D11Device* pDevice, const std::wstring& assetFile )
	: BaseShader( pDevice, assetFile )
{
	// Load matrices
	m_pMatWorldVariable = GetMatrix("gMatWorld" );

	// Load lighting inputs
	m_pCameraPositionVariable = GetVector( "gCameraPosition" );

	// Load texture maps
	m_pDiffuseMapVariable = GetShaderResource( "gDiffuseMap" );
	m_pSpecularMapVariable = GetShaderResource( "gSpecularMap" );
	m_pNormalMapVariable = GetShaderResource( "gNormalMap" );
	m_pGlossMapVariable = GetShaderResource( "gGlossMap" );

	// Load rasterizer state
	m_pRasterizerStateVariable = GetRasterizerState( "gRasterizerState" );
}

void Effect::SetCullMode( ID3D11Device* pDevice, D3D11_CULL_MODE mode )
{
	ID3D11RasterizerState* state{};
	D3D11_RASTERIZER_DESC desc{};

	m_pRasterizerStateVariable->GetRasterizerState( 0, &state );
	state->GetDesc( &desc );

	desc.CullMode = mode;

	state->Release( );
	pDevice->CreateRasterizerState( &desc, &state );
	if ( state )
	{
		m_pRasterizerStateVariable->SetRasterizerState( 0, state );
	}
}

void Effect::SetWorldMatrix( const float* data )
{
	m_pMatWorldVariable->SetMatrix( data );
}

void Effect::SetCameraPosition( const float* pCameraPosition )
{
	m_pCameraPositionVariable->SetFloatVector( pCameraPosition );
}

void Effect::SetDiffuseMap( ID3D11ShaderResourceView* pMap )
{
	if ( pMap != nullptr )
	{
		m_pDiffuseMapVariable->SetResource( pMap );
	}
}

void Effect::SetSpecularMap( ID3D11ShaderResourceView* pMap )
{
	if ( pMap != nullptr )
	{
		m_pSpecularMapVariable->SetResource( pMap );
	}
}

void Effect::SetNormalMap( ID3D11ShaderResourceView* pMap )
{
	if ( pMap != nullptr )
	{
		m_pNormalMapVariable->SetResource( pMap );
	}
}

void Effect::SetGlossMap( ID3D11ShaderResourceView* pMap )
{
	if ( pMap != nullptr )
	{
		m_pGlossMapVariable->SetResource( pMap );
	}
}
