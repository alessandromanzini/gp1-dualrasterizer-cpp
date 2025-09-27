#include "Mesh.h"

#include <cassert>

#include "LoadResourceFailed.h"
#include "FlatEffect.h"
#include "Effect.h"

Mesh::Mesh( std::vector<Vertex_In> vertices_in, std::vector<uint32_t> indices ) noexcept
	: m_VerticesIn{ vertices_in }
	, m_Indices{ indices }
{
	
}

void Mesh::InitializeEffect( ID3D11Device* pDevice, uint8_t shaderType )
{
	m_ShaderType = shaderType;
	switch ( shaderType )
	{
	case _SHADER_PHONG:
		m_pEffect = std::make_unique<Effect>( pDevice, L"resources/PosCol3D.fx" );
		break;
	case _SHADER_FLAT:
		m_pEffect = std::make_unique<FlatEffect>( pDevice, L"resources/Flat3D.fx" );
		m_CullMode = D3D11_CULL_NONE;
		break;
	}

	// Render pipeline and vertex description
	constexpr uint32_t elementsCount{ 4 };
	D3D11_INPUT_ELEMENT_DESC vertexDesc[elementsCount]{};

	// Create Vertex layout
	vertexDesc[0].SemanticName = "POSITION";
	vertexDesc[0].Format = DXGI_FORMAT_R32G32B32_FLOAT;
	vertexDesc[0].AlignedByteOffset = 0;
	vertexDesc[0].InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;

	vertexDesc[1].SemanticName = "TEXCOORD";
	vertexDesc[1].Format = DXGI_FORMAT_R32G32_FLOAT;
	vertexDesc[1].AlignedByteOffset = 12;
	vertexDesc[1].InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;

	vertexDesc[2].SemanticName = "NORMAL";
	vertexDesc[2].Format = DXGI_FORMAT_R32G32B32_FLOAT;
	vertexDesc[2].AlignedByteOffset = 20;
	vertexDesc[2].InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;

	vertexDesc[3].SemanticName = "TANGENT";
	vertexDesc[3].Format = DXGI_FORMAT_R32G32B32_FLOAT;
	vertexDesc[3].AlignedByteOffset = 32;
	vertexDesc[3].InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;

	try
	{
		// Create Layout and buffers
		D3D11Helper::Shader::CreateInputLayout( pDevice, m_pEffect->GetTechnique( ), vertexDesc, elementsCount, reinterpret_cast<ID3D11InputLayout**>( &m_pInputLayout ) );
		D3D11Helper::Shader::CreateVertexBuffer( pDevice, sizeof( Vertex_In ) * static_cast<uint32_t>( m_VerticesIn.size( ) ), m_VerticesIn.data( ), reinterpret_cast<ID3D11Buffer**>( &m_pVertexBuffer ) );

		m_NumIndices = static_cast<uint32_t>( m_Indices.size( ) );
		D3D11Helper::Shader::CreateIndexBuffer( pDevice, sizeof( uint32_t ) * m_NumIndices, m_Indices.data( ), reinterpret_cast<ID3D11Buffer**>( &m_pIndexBuffer ) );
	}
	catch ( const D3D11Helper::BadHResultException& e )
	{
		std::stringstream ss;
		ss << "Mesh Shader initialization failed: " << e.what( );
		throw LoadResourceFailed( ss.str( ) );
	}

	UpdateWorldMatrix( );
}

void Mesh::Render( ID3D11DeviceContext* pDeviceContext, const RenderData& data )
{
	// 0. Provide render variables
	m_pEffect->SetWorldViewProjMatrix( m_WorldMatrix * data.viewProjMatrix );

	if ( m_ShaderType == _SHADER_PHONG )
	{
		m_pEffect->SetCameraPosition( data.cameraPosition );
	}

	// 1-4. Input Assembler
	InputAssemblerStage( pDeviceContext );

	// 5. Vertex Shader
	VertexShaderStage( pDeviceContext );
}

void Mesh::SetPrimitiveTopology( PrimitiveTopology primitiveTopology )
{
	m_PrimitiveTopology = primitiveTopology;
}

//************************************
// Method:    SetSamplerType
// FullName:  Mesh::SetSamplerType
// Access:    public 
// Returns:   void
// Qualifier:
// Parameter: uint8_t samplerType [_ID3D11_SHADER_SAM_POINT, _ID3D11_SHADER_SAM_LINEAR, _ID3D11_SHADER_SAM_ANISOTROPIC]
//************************************
void Mesh::SetSamplerType( ID3D11Device* pDevice, uint8_t samplerType )
{
	m_pEffect->SetSamplerType( pDevice, samplerType );
}

void Mesh::SetCullMode( ID3D11Device* pDevice, D3D11_CULL_MODE cullMode )
{
	if ( m_ShaderType != _SHADER_FLAT )
	{
		m_CullMode = cullMode;
		m_pEffect->SetCullMode( pDevice, cullMode );
	}
}

void Mesh::SetCameraPosition( const Vector3& cameraPosition )
{
	m_pEffect->SetCameraPosition( cameraPosition );
}

void Mesh::SetDiffuseMap( std::shared_ptr<Texture> map )
{
	m_pDiffuseMap = std::move( map );

	if ( m_pDiffuseMap != nullptr )
	{
		m_pEffect->SetDiffuseMap( m_pDiffuseMap->GetShaderResourceView( ) );
	}
}

void Mesh::SetSpecularMap( std::shared_ptr<Texture> map )
{
	m_pSpecularMap = std::move( map );

	if ( m_pSpecularMap != nullptr )
	{
		m_pEffect->SetSpecularMap( m_pSpecularMap->GetShaderResourceView( ) );
	}
}

void Mesh::SetNormalMap( std::shared_ptr<Texture> map )
{
	m_pNormalMap = std::move( map );

	if ( m_pNormalMap != nullptr )
	{
		m_pEffect->SetNormalMap( m_pNormalMap->GetShaderResourceView( ) );
	}
}

void Mesh::SetGlossMap( std::shared_ptr<Texture> map )
{
	m_pGlossMap = std::move( map );

	if ( m_pGlossMap != nullptr )
	{
		m_pEffect->SetGlossMap( m_pGlossMap->GetShaderResourceView( ) );
	}
}

Matrix Mesh::GetWorldMatrix( ) const
{
	return m_WorldMatrix;
}

const std::vector<Vertex_In>& Mesh::GetVerticesIn( ) const
{
	return m_VerticesIn;
}

const std::vector<uint32_t>& Mesh::GetIndices( ) const
{
	return m_Indices;
}

PrimitiveTopology Mesh::GetPrimitiveTopology( ) const
{
	return m_PrimitiveTopology;
}

uint8_t Mesh::GetShaderType( ) const
{
	return m_ShaderType;
}

D3D11_CULL_MODE Mesh::GetCullMode( ) const
{
	return m_CullMode;
}

dae::Texture* Mesh::GetDiffuseMap( ) const
{
	return m_pDiffuseMap.get( );
}

dae::Texture* Mesh::GetSpecularMap( ) const
{
	return m_pSpecularMap.get( );
}

dae::Texture* Mesh::GetNormalMap( ) const
{
	return m_pNormalMap.get( );
}

dae::Texture* Mesh::GetGlossMap( ) const
{
	return m_pGlossMap.get( );
}

void Mesh::Translate( const Vector3& translation )
{
	m_Translation += translation;
	UpdateWorldMatrix( );
}

void Mesh::Rotate( const Vector3& rotation )
{
	m_Rotation += rotation;
	UpdateWorldMatrix( );
}

void Mesh::InputAssemblerStage( ID3D11DeviceContext* pDeviceContext )
{
	// 1. Set primitive topology
	pDeviceContext->IASetPrimitiveTopology( D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST );

	// 2. Set input layout
	pDeviceContext->IASetInputLayout( m_pInputLayout.get( ) );

	// 3. Set vertex buffer
	constexpr UINT stride{ sizeof( Vertex_In ) };
	constexpr UINT offset{ 0 };
	pDeviceContext->IASetVertexBuffers( 0, 1, reinterpret_cast<ID3D11Buffer**>( &m_pVertexBuffer ), &stride, &offset );

	// 4. Set index buffer
	pDeviceContext->IASetIndexBuffer( m_pIndexBuffer.get( ), DXGI_FORMAT_R32_UINT, 0 );
}

void Mesh::VertexShaderStage( ID3D11DeviceContext* pDeviceContext )
{
	D3DX11_TECHNIQUE_DESC techDesc{};
	m_pEffect->GetTechnique( )->GetDesc( &techDesc );
	for ( UINT p = 0; p < techDesc.Passes; ++p )
	{
		m_pEffect->GetTechnique( )->GetPassByIndex( p )->Apply( 0, pDeviceContext );
		pDeviceContext->DrawIndexed( m_NumIndices, 0, 0 );
	}
}

void Mesh::UpdateWorldMatrix( )
{
	m_WorldMatrix = Matrix::CreateRotation( m_Rotation ) * Matrix::CreateTranslation( m_Translation );
	if ( m_pEffect && m_ShaderType != _SHADER_FLAT )
	{
		m_pEffect->SetWorldMatrix( m_WorldMatrix );
	}
}
