#pragma once
#include "BaseShader.h"

class Effect final : public BaseShader
{
public:
	explicit Effect( ID3D11Device* pDevice, const std::wstring& assetFile );

	void SetCullMode( ID3D11Device* pDevice, D3D11_CULL_MODE mode ) override;

	void SetWorldMatrix( const float* data ) override;

	void SetCameraPosition( const float* pCameraPosition ) override;

	void SetDiffuseMap( ID3D11ShaderResourceView* pMap ) override;
	void SetSpecularMap( ID3D11ShaderResourceView* pMap ) override;
	void SetNormalMap( ID3D11ShaderResourceView* pMap ) override;
	void SetGlossMap( ID3D11ShaderResourceView* pMap ) override;

private:
	// DirectX Matrices
	d3d11_unique_ptr<ID3DX11EffectMatrixVariable> m_pMatWorldVariable{ nullptr };

	// Lighting inputs
	d3d11_unique_ptr<ID3DX11EffectVectorVariable> m_pCameraPositionVariable{ nullptr };

	// Texture maps
	d3d11_unique_ptr<ID3DX11EffectShaderResourceVariable> m_pDiffuseMapVariable{ nullptr };
	d3d11_unique_ptr<ID3DX11EffectShaderResourceVariable> m_pSpecularMapVariable{ nullptr };
	d3d11_unique_ptr<ID3DX11EffectShaderResourceVariable> m_pNormalMapVariable{ nullptr };
	d3d11_unique_ptr<ID3DX11EffectShaderResourceVariable> m_pGlossMapVariable{ nullptr };

	// Rasterizer state
	d3d11_unique_ptr<ID3DX11EffectRasterizerVariable> m_pRasterizerStateVariable{ nullptr };

};
