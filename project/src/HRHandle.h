#pragma once

// +--------------------------------+
// | Standard Headers				|
// +--------------------------------+
#include <vector>
#include <memory>

// +--------------------------------+
// | Forward Declarations			|
// +--------------------------------+
class HardwareRasterizer;
class Mesh;

class HRHandle final
{
public:
	HRHandle( HardwareRasterizer* pRasterizer, std::vector<std::unique_ptr<Mesh>>& pMeshes ) noexcept;

	void ToggleSamplerType( );
	void SetSamplerType( uint8_t samplerType );
	uint8_t GetSamplerType( ) const;

private:
	HardwareRasterizer* m_pHardwareRasterizer{};

	std::vector<std::unique_ptr<Mesh>>& m_pMeshes;

};
