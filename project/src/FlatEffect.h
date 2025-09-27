#pragma once
#include "BaseShader.h"

class FlatEffect final : public BaseShader
{
public:
	explicit FlatEffect( ID3D11Device* pDevice, const std::wstring& assetFile );

	void SetDiffuseMap( ID3D11ShaderResourceView* pMap ) override;

private:
	// Texture maps
	d3d11_unique_ptr<ID3DX11EffectShaderResourceVariable> m_pDiffuseMapVariable{ nullptr };

};
