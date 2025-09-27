#pragma once

// +----------------------------+
// | DirectX includes			|
// +----------------------------+
#include <d3d11.h>
#include <d3dx11effect.h>

// +----------------------------+
// | Standard includes			|
// +----------------------------+
#include <string>
#include <sstream>
#include <cassert>

// +----------------------------+
// | Helpers					|
// +----------------------------+
#include "DirectXHelper.h"
using D3D11Helper::Memory::d3d11_unique_ptr;

#include "LoadResourceFailed.h"

// +----------------------------+
// | State defines				|
// +----------------------------+
// Since theres quite a bunch of filters, I use my own defines to make it easier to read
#define _ID3D11_SHADER_SAM_POINT 0
#define _ID3D11_SHADER_SAM_LINEAR 1
#define _ID3D11_SHADER_SAM_ANISOTROPIC 2

class BaseShader
{
public:
	ID3DX11EffectTechnique* GetTechnique( ) const
	{
		return m_pTechnique.get( );
	}

	void SetWorldViewProjMatrix( const float* data )
	{
		m_pMatWorldViewProjVariable->SetMatrix( data );
	}

	virtual void SetWorldMatrix( const float* data )
	{
		throw std::logic_error( "Method not implemented." );
	}
	virtual void SetCameraPosition( const float* pCameraPosition )
	{
		throw std::logic_error( "Method not implemented." );
	}
	virtual void SetDiffuseMap( ID3D11ShaderResourceView* pMap )
	{
		throw std::logic_error( "Method not implemented." );
	}
	virtual void SetSpecularMap( ID3D11ShaderResourceView* pMap )
	{
		throw std::logic_error( "Method not implemented." );
	}
	virtual void SetNormalMap( ID3D11ShaderResourceView* pMap )
	{
		throw std::logic_error( "Method not implemented." );
	}
	virtual void SetGlossMap( ID3D11ShaderResourceView* pMap )
	{
		throw std::logic_error( "Method not implemented." );
	}
	virtual void SetCullMode( ID3D11Device* pDevice, D3D11_CULL_MODE mode )
	{
		throw std::logic_error( "Method not implemented." );
	}

	void SetSamplerType( ID3D11Device* pDevice, uint8_t samplerType )
	{
		ID3D11SamplerState* pState{};
		D3D11_SAMPLER_DESC desc{};

		m_pSamplerHandle->GetSampler( 0, &pState );
		pState->GetDesc( &desc );

		switch ( samplerType )
		{
		case _ID3D11_SHADER_SAM_POINT:
			desc.Filter = D3D11_FILTER_MIN_MAG_MIP_POINT;
			break;
		case _ID3D11_SHADER_SAM_LINEAR:
			desc.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
			break;
		case _ID3D11_SHADER_SAM_ANISOTROPIC:
			desc.Filter = D3D11_FILTER_ANISOTROPIC;
			break;
		}

		// Release old sampler
		pState->Release( );

		// Create sampler with the new filter and load it into the sampler handle
		pDevice->CreateSamplerState( &desc, &pState );
		if ( pState )
		{
			m_pSamplerHandle->SetSampler( 0, pState );
			pState->Release( );
		}
	}

protected:
	BaseShader( ID3D11Device* pDevice, const std::wstring& assetFile )
	{
		// Load effect and technique
		m_pEffect.reset( BaseShader::LoadEffect( pDevice, assetFile ) );
		m_pTechnique = GetTechnique( "DefaultTechnique" );

		// Get sample handle
		m_pSamplerHandle = GetSampler( "gSampler" );

		// Get WorldViewProj variable
		m_pMatWorldViewProjVariable = GetMatrix( "gMatWorldViewProj" );
	}

	d3d11_unique_ptr<ID3DX11EffectTechnique> GetTechnique( LPCSTR description )
	{
		return ValidateResource( m_pEffect->GetTechniqueByName( description ), description );
	}

	d3d11_unique_ptr<ID3DX11EffectSamplerVariable> GetSampler( LPCSTR description )
	{
		return ValidateResource( m_pEffect->GetVariableByName( description )->AsSampler( ), description );
	}

	d3d11_unique_ptr<ID3DX11EffectMatrixVariable> GetMatrix( LPCSTR description )
	{
		return ValidateResource( m_pEffect->GetVariableByName( description )->AsMatrix( ), description );
	}

	d3d11_unique_ptr<ID3DX11EffectVectorVariable> GetVector( LPCSTR description )
	{
		return ValidateResource( m_pEffect->GetVariableByName( description )->AsVector( ), description );
	}

	d3d11_unique_ptr<ID3DX11EffectShaderResourceVariable> GetShaderResource( LPCSTR description )
	{
		return ValidateResource( m_pEffect->GetVariableByName( description )->AsShaderResource( ), description );
	}

	d3d11_unique_ptr<ID3DX11EffectRasterizerVariable> GetRasterizerState( LPCSTR description )
	{
		return ValidateResource( m_pEffect->GetVariableByName( description )->AsRasterizer( ), description );
	}

private:
	// DirectX Effect interface
	d3d11_unique_ptr<ID3DX11Effect> m_pEffect{ nullptr };

	// DirectX Technique and Sampler
	d3d11_unique_ptr<ID3DX11EffectTechnique> m_pTechnique{ nullptr };
	d3d11_unique_ptr<ID3DX11EffectSamplerVariable> m_pSamplerHandle{ nullptr };

	// WorldViewProj Matrix GPU handle
	d3d11_unique_ptr<ID3DX11EffectMatrixVariable> m_pMatWorldViewProjVariable{ nullptr };

	//************************************
	// Method:		LoadEffect
	// FullName:	BaseShader::LoadEffect
	// Access:		private static 
	// Returns:		ID3DX11Effect*
	// Qualifier:	Load effect from file.
	// Parameter:	ID3D11Device * pDevice
	// Parameter:	const std::wstring& assetFile
	//************************************
	static ID3DX11Effect* LoadEffect( ID3D11Device* pDevice, const std::wstring& assetFile )
	{
		HRESULT result{};
		ID3D10Blob* pErrorBlob{ nullptr };
		ID3DX11Effect* pEffect{ nullptr };

		DWORD shaderFlags{ 0 };

#if defined(DEBUG) || defined(_DEBUG)
		shaderFlags |= D3DCOMPILE_DEBUG;
		shaderFlags |= D3DCOMPILE_SKIP_OPTIMIZATION;
#endif

		result = D3DX11CompileEffectFromFile( assetFile.c_str( ), nullptr, nullptr,
											  shaderFlags, 0, pDevice,
											  &pEffect, &pErrorBlob );

		if ( FAILED( result ) )
		{
			std::wstringstream ss;

			if ( pErrorBlob != nullptr )
			{
				const auto* pErrors = static_cast<const char*>( pErrorBlob->GetBufferPointer( ) );

				ss << L"EffectLoader: Failed to create effect from file: " << assetFile << std::endl;
				for ( SIZE_T i = 0; i < pErrorBlob->GetBufferSize( ); ++i )
				{
					ss << pErrors[i];
				}

				OutputDebugStringW( ss.str( ).c_str( ) );
				pErrorBlob->Release( );
				pErrorBlob = nullptr;
			}
			else
			{
				ss << "EffectLoader: Failed to create effect from file: " << assetFile;
			}
			throw LoadResourceFailed( ss.str( ) );
		}

		return pEffect;
	}

	template <class resource_t>
	d3d11_unique_ptr<resource_t> ValidateResource( resource_t* pResource, LPCSTR description ) const
	{
		if ( pResource == nullptr || !pResource->IsValid( ) )
		{
			std::stringstream ss;
			ss << "Error while fetching resource: " << description << " not valid!\n";
			throw LoadResourceFailed( ss.str( ) );
		}
		return d3d11_unique_ptr<resource_t>( pResource );
	}

};
