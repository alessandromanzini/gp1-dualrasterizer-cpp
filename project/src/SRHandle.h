#pragma once

// +--------------------------------+
// | Standard Headers				|
// +--------------------------------+
#include <memory>

// +--------------------------------+
// | Forward Declarations			|
// +--------------------------------+
class SoftwareRasterizer;

enum class ShadingMode
{
	OA,
	diffuse,
	specular,
	combined
};

class SRHandle final
{
public:
	SRHandle( SoftwareRasterizer* pRasterizer ) noexcept;

	void CycleShadingMode( );
	void SetShadingMode( ShadingMode shadingMode );
	ShadingMode GetShadingMode( ) const;

	void ToggleShowNormalMap( );
	void SetShowNormalMap( bool show );
	bool GetShowNormalMap( ) const;

	void ToggleShowDepthBuffer( );
	void SetShowDepthBuffer( bool show );
	bool GetShowDepthBuffer( ) const;

	void ToggleShowBoundingBox( );
	void SetShowBoundingBox( bool show );
	bool GetShowBoundingBox( ) const;

	void ToggleClipping( );
	void SetClipping( bool clipping );
	bool GetClipping( ) const;

private:
	SoftwareRasterizer* m_pSoftwareRasterizer{};

};
