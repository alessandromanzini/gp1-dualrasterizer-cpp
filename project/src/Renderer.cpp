#include "pch.h"
#include "Renderer.h"

// +--------------------------------+
// | Standard Headers				|
// +--------------------------------+
#include <cassert>
#include <span>

// +--------------------------------+
// | Project Headers				|
// +--------------------------------+
#include "Utils.h"

#include "DirectXHelper.h"

// +--------------------------------+
// | Exceptions						|
// +--------------------------------+
#include "LoadResourceFailed.h"

namespace dae
{
	Renderer::Renderer( SDL_Window* pWindow )
		: m_pWindow( pWindow )
	{
		//Initialize
		SDL_GetWindowSize( pWindow, &m_Width, &m_Height );

		//Initialize Camera
		m_Camera.Initialize( 45.f, { 0.f, 0.f, 0.f }, static_cast<float>( m_Width ) / m_Height );
		m_Camera.SetPlanes( 0.1f, 100.f );

		// Initialize pipelines and resources
		if ( m_HardwareRasterizer.InitializePipeline( m_Width, m_Height, m_pWindow ) &&
			 m_SoftwareRasterizer.InitializePipeline( m_Width, m_Height, m_pWindow ) &&
			 InitializeResources( ) )
		{
			m_IsInitialized = true;
			std::cerr << "Rasterizers and resources are initialized and ready!\n";
		}
		else
		{
			std::cerr << "Rasterizers and resources failed to initialize!\n";
		}
	}

	void Renderer::Update( const Timer* pTimer )
	{
		m_Camera.Update( pTimer );

		if ( m_IsRotating )
		{
			const float rotationAngle = pTimer->GetElapsed( ) * static_cast<float>(M_PI) / 4.f;
			for ( auto& mesh : m_Meshes )
			{
				mesh->Rotate( { 0.f, rotationAngle, 0.f } );
			}
		}
	}

	void Renderer::Render( )
	{
		if ( !m_IsInitialized )
		{
			return;
		}

		// Load mesh data to GPU
		RenderData data{ m_Camera.GetViewMatrix( ) * m_Camera.GetProjectionMatrix( ), m_Camera.GetOrigin( ) };

		std::span<std::unique_ptr<Mesh>> meshes{ m_Meshes.data( ), static_cast<size_t>( m_ShowFireFX * m_Meshes.size( ) + !m_ShowFireFX ) };
		if ( m_DualToggle )
		{
			m_SoftwareRasterizer.Render( meshes, data );
		}
		else
		{
			m_HardwareRasterizer.Render( meshes, data );
		}
	}

	bool Renderer::GetIsInitialized( ) const
	{
		return m_IsInitialized;
	}

	bool Renderer::GetDualToggle( ) const
	{
		return m_DualToggle;
	}

	D3D11_CULL_MODE Renderer::GetCullMode( ) const
	{
		return m_CullMode;
	}

	bool Renderer::GetUniformColor( ) const
	{
		return m_HardwareRasterizer.GetUniformClear( ) && m_SoftwareRasterizer.GetUniformClear( );
	}

	bool Renderer::GetShowFireFX( ) const
	{
		return m_ShowFireFX;
	}

	bool Renderer::GetMeshRotation( ) const
	{
		return m_IsRotating;
	}

	void Renderer::ToggleRasterizer( )
	{
		m_DualToggle = !m_DualToggle;
	}

	void Renderer::ToggleRotation( )
	{
		m_IsRotating = !m_IsRotating;
	}

	void Renderer::ToggleShowFireFX( )
	{
		m_ShowFireFX = !m_ShowFireFX;
	}

	void Renderer::ToggleUniformColor( )
	{
		bool uniform = !m_HardwareRasterizer.GetUniformClear( ) && !m_HardwareRasterizer.GetUniformClear( );
		m_HardwareRasterizer.SetUniformClear( uniform );
		m_SoftwareRasterizer.SetUniformClear( uniform );
	}

	void Renderer::ToggleCullMode( )
	{
		switch ( m_CullMode )
		{
		case D3D11_CULL_BACK:
			m_CullMode = D3D11_CULL_FRONT;
			break;
		case D3D11_CULL_FRONT:
			m_CullMode = D3D11_CULL_NONE;
			break;
		case D3D11_CULL_NONE:
			m_CullMode = D3D11_CULL_BACK;
			break;
		}

		for ( auto& pMesh : m_Meshes )
		{
			pMesh->SetCullMode( m_HardwareRasterizer.GetDevice( ), m_CullMode );
		}
	}

	HRHandle Renderer::GetHRHandle( )
	{
		return HRHandle{ &m_HardwareRasterizer, m_Meshes };
	}

	SRHandle Renderer::GetSRHandle( )
	{
		return SRHandle{ &m_SoftwareRasterizer };
	}

	bool Renderer::InitializeResources( )
	{
		try
		{
			// +--------------------------------+
			// | Create Vehicle and Fire mesh	|
			// +--------------------------------+
			{
				std::vector<Vertex_In> vertices{};
				std::vector<uint32_t> indices{};
				Utils::ParseOBJ( "resources/vehicle.obj", vertices, indices );
				auto pVehicleMesh = std::make_unique<Mesh>( std::move(vertices), std::move(indices ) );
				pVehicleMesh->Translate( { 0.f, 0.f, 50.f } );
				pVehicleMesh->SetPrimitiveTopology( PrimitiveTopology::TriangleList );

				vertices.clear( );
				indices.clear( );
				Utils::ParseOBJ( "resources/fireFX.obj", vertices, indices );
				auto pFireFXMesh = std::make_unique<Mesh>( vertices, indices );
				pFireFXMesh->Translate( { 0.f, 0.f, 50.f } );
				pFireFXMesh->SetPrimitiveTopology( PrimitiveTopology::TriangleList );

				m_Meshes.push_back( std::move( pVehicleMesh ) );
				m_Meshes.push_back( std::move( pFireFXMesh ) );
			}

			// +--------------------------------+
			// | Load textures					|
			// +--------------------------------+
			auto pDevice = m_HardwareRasterizer.GetDevice( );
			auto pDeviceContext = m_HardwareRasterizer.GetDeviceContext( );
			m_pVehicleDiffuseMap.reset( Texture::LoadFromFile( pDevice, pDeviceContext, "resources/vehicle_diffuse.png" ) );
			m_pVehicleSpecularMap.reset( Texture::LoadFromFile( pDevice, pDeviceContext, "resources/vehicle_specular.png" ) );
			m_pVehicleNormalMap.reset( Texture::LoadFromFile( pDevice, pDeviceContext, "resources/vehicle_normal.png" ) );
			m_pVehicleGlossMap.reset( Texture::LoadFromFile( pDevice, pDeviceContext, "resources/vehicle_gloss.png" ) );

			m_pFireFXDiffuseMap.reset( Texture::LoadFromFile( pDevice, pDeviceContext, "resources/fireFX_diffuse.png" ) );

			// +--------------------------------+
			// | Initialize mesh effect			|
			// +--------------------------------+
			m_Meshes[0]->InitializeEffect( pDevice, _SHADER_PHONG );
			m_Meshes[1]->InitializeEffect( pDevice, _SHADER_FLAT );

			m_Meshes[0]->SetDiffuseMap( m_pVehicleDiffuseMap );
			m_Meshes[0]->SetSpecularMap( m_pVehicleSpecularMap );
			m_Meshes[0]->SetNormalMap( m_pVehicleNormalMap );
			m_Meshes[0]->SetGlossMap( m_pVehicleGlossMap );

			m_Meshes[1]->SetDiffuseMap( m_pFireFXDiffuseMap );
		}
		catch ( const LoadResourceFailed& e )
		{
			std::cerr << e.what( ) << '\n';
			return false;
		}

		return true;
	}

}
