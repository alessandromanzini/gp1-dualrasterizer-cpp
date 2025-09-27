#include "HRHandle.h"

// +--------------------------------+
// | Handles Headers				|
// +--------------------------------+
#include "HardwareRasterizer.h"

#include "Mesh.h"

HRHandle::HRHandle( HardwareRasterizer* pRasterizer, std::vector<std::unique_ptr<Mesh>>& pMeshes ) noexcept
	: m_pHardwareRasterizer{ pRasterizer }
	, m_pMeshes{ pMeshes }
{

}

void HRHandle::ToggleSamplerType( )
{
	SetSamplerType( ( m_pHardwareRasterizer->GetSamplerType( ) + 1 ) % 3 );
}

void HRHandle::SetSamplerType( uint8_t samplerType )
{
	m_pHardwareRasterizer->m_SamplerType = samplerType;

	for ( auto& pMesh : m_pMeshes )
	{
		pMesh->SetSamplerType( m_pHardwareRasterizer->GetDevice( ), samplerType );
	}
}

uint8_t HRHandle::GetSamplerType( ) const
{
	return m_pHardwareRasterizer->GetSamplerType( );
}
