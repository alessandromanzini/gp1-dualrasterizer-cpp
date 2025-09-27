#pragma once

// +--------------------------------+
// | Standard Headers				|
// +--------------------------------+
#include <memory>

// +--------------------------------+
// | Project Headers				|
// +--------------------------------+
#include "Camera.h"
#include "Texture.h"
#include "Mesh.h"

// +--------------------------------+
// | Renderers						|
// +--------------------------------+
#include "HardwareRasterizer.h"
#include "SoftwareRasterizer.h"

// +--------------------------------+
// | Forward Declarations			|
// +--------------------------------+
struct SDL_Window;
struct SDL_Surface;

namespace dae
{
	class Renderer final
	{
	public:
		Renderer( SDL_Window* pWindow );
		~Renderer( ) noexcept = default;

		Renderer( const Renderer& ) = delete;
		Renderer( Renderer&& ) noexcept = delete;
		Renderer& operator=( const Renderer& ) = delete;
		Renderer& operator=( Renderer&& ) noexcept = delete;

		void Update( const Timer* pTimer );
		void Render( );

		bool GetIsInitialized( ) const;

		bool GetDualToggle( ) const;
		D3D11_CULL_MODE GetCullMode( ) const;
		bool GetUniformColor( ) const;
		bool GetShowFireFX( ) const;
		bool GetMeshRotation( ) const;

		void ToggleRasterizer( );
		void ToggleRotation( );
		void ToggleShowFireFX( );
		void ToggleUniformColor( );
		void ToggleCullMode( );

		HRHandle GetHRHandle( );
		SRHandle GetSRHandle( );

	private:
		SDL_Window* m_pWindow{};

		int m_Width{};
		int m_Height{};

		bool m_IsInitialized{ false };
		bool m_ShowFireFX{ true };
		bool m_IsRotating{ true };
		D3D11_CULL_MODE m_CullMode{ D3D11_CULL_BACK };

		Camera m_Camera;

		bool m_DualToggle{ false };
		HardwareRasterizer m_HardwareRasterizer{};
		SoftwareRasterizer m_SoftwareRasterizer{};

		std::vector<std::unique_ptr<Mesh>> m_Meshes{};

		std::shared_ptr<Texture> m_pVehicleDiffuseMap{ nullptr };
		std::shared_ptr<Texture> m_pVehicleSpecularMap{ nullptr };
		std::shared_ptr<Texture> m_pVehicleNormalMap{ nullptr };
		std::shared_ptr<Texture> m_pVehicleGlossMap{ nullptr };

		std::shared_ptr<Texture> m_pFireFXDiffuseMap{ nullptr };

		bool InitializeResources( );
		
	};
}
