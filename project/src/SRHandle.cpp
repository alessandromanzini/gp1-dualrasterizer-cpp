#include "SRHandle.h"

// +--------------------------------+
// | Project Headers				|
// +--------------------------------+
#include "SoftwareRasterizer.h"

SRHandle::SRHandle( SoftwareRasterizer* pRasterizer ) noexcept
	: m_pSoftwareRasterizer{ pRasterizer }
{
}

void SRHandle::CycleShadingMode( )
{
	if ( m_pSoftwareRasterizer->GetShadingMode( ) == ShadingMode::combined )
	{
		SetShadingMode( static_cast<ShadingMode>( 0 ) );
	}
	else
	{
		SetShadingMode( static_cast<ShadingMode>( static_cast<int>( m_pSoftwareRasterizer->GetShadingMode( ) ) + 1 ) );
	}
}

void SRHandle::SetShadingMode( ShadingMode shadingMode )
{
	m_pSoftwareRasterizer->m_ShadingMode = shadingMode;
}

ShadingMode SRHandle::GetShadingMode( ) const
{
	return m_pSoftwareRasterizer->GetShadingMode();
}

void SRHandle::ToggleShowNormalMap( )
{
	SetShowNormalMap( !m_pSoftwareRasterizer->GetNormalMapEnabled( ) );
}

void SRHandle::SetShowNormalMap( bool show )
{
	m_pSoftwareRasterizer->m_NormalMapEnabled = show;
}

bool SRHandle::GetShowNormalMap( ) const
{
	return m_pSoftwareRasterizer->GetNormalMapEnabled( );
}

void SRHandle::ToggleShowDepthBuffer( )
{
	SetShowDepthBuffer( !m_pSoftwareRasterizer->GetShowDepthBuffer( ) );
}

void SRHandle::SetShowDepthBuffer( bool show )
{
	m_pSoftwareRasterizer->m_ShowDepthBuffer = show;
}

bool SRHandle::GetShowDepthBuffer( ) const
{
	return m_pSoftwareRasterizer->GetShowDepthBuffer( );
}

void SRHandle::ToggleShowBoundingBox( )
{
	SetShowBoundingBox( !m_pSoftwareRasterizer->GetShowBoundingBox() );
}

void SRHandle::SetShowBoundingBox( bool show )
{
	m_pSoftwareRasterizer->m_ShowBoundingBox = show;
}

bool SRHandle::GetShowBoundingBox( ) const
{
	return m_pSoftwareRasterizer->GetShowBoundingBox( );
}

void SRHandle::ToggleClipping( )
{
	SetClipping( !m_pSoftwareRasterizer->GetClippingEnabled( ) );
}

void SRHandle::SetClipping( bool clipping )
{
	m_pSoftwareRasterizer->m_ClippingEnabled = clipping;
}

bool SRHandle::GetClipping( ) const
{
	return m_pSoftwareRasterizer->GetClippingEnabled( );
}
