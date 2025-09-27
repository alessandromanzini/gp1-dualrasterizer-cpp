#include "FlatEffect.h"

FlatEffect::FlatEffect( ID3D11Device* pDevice, const std::wstring& assetFile )
	: BaseShader( pDevice, assetFile )
{
	// Load texture maps
	m_pDiffuseMapVariable = GetShaderResource( "gDiffuseMap" );

}

void FlatEffect::SetDiffuseMap( ID3D11ShaderResourceView* pMap )
{
	if ( pMap != nullptr )
	{
		m_pDiffuseMapVariable->SetResource( pMap );
	}
}
