#include "SoftwareRasterizer.h"
#include "Utils.h"

// +--------------------------------+
// | SDL Headers					|
// +--------------------------------+
#include <SDL.h>

// +--------------------------------+
// | Standard Headers				|
// +--------------------------------+
#include <algorithm>

SoftwareRasterizer::~SoftwareRasterizer( ) noexcept
{
	delete[] m_pDepthBufferPixels;
}

bool SoftwareRasterizer::GetShowDepthBuffer( ) const
{
	return m_ShowDepthBuffer;
}

ShadingMode SoftwareRasterizer::GetShadingMode( ) const
{
	return m_ShadingMode;
}

bool SoftwareRasterizer::GetNormalMapEnabled( ) const
{
	return m_NormalMapEnabled;
}

bool SoftwareRasterizer::GetClippingEnabled( ) const
{
	return m_ClippingEnabled;
}

bool SoftwareRasterizer::GetShowBoundingBox( ) const
{
	return m_ShowBoundingBox;
}

bool SoftwareRasterizer::InitializePipeline( uint32_t viewWidth, uint32_t viewHeight, SDL_Window* pWindow )
{
	m_Width = viewWidth;
	m_Height = viewHeight;
	m_TotalPixels = m_Width * m_Height;

	// Store Window
	m_pWindow = pWindow;

	m_VerticesScreen.reserve( 6 );
	m_ClippingBuffer.reserve( 6 );

	try
	{
		// Create Buffers
		m_pFrontBuffer = SDL_GetWindowSurface( pWindow );
		m_pBackBuffer = SDL_CreateRGBSurface( 0, viewWidth, viewHeight, 32, 0, 0, 0, 0 );
		m_pBackBufferPixels = (uint32_t*) m_pBackBuffer->pixels;

		m_pDepthBufferPixels = new float[viewWidth * viewHeight];
		ClearDepthBuffer( );
	}
	catch ( ... )
	{
		return false;
	}

	return true;
}

void SoftwareRasterizer::Render( const std::span<std::unique_ptr<Mesh>>& meshes, const RenderData& data )
{
	// @START
	// Lock BackBuffer
	SDL_LockSurface( m_pBackBuffer );

	// Clear render state
	ClearDepthBuffer( );

	// Clear screen from previous render
	SDL_FillRect( m_pBackBuffer, nullptr, GetUniformClear( ) * m_UniformClearColor + !GetUniformClear( ) * m_ClearColor );

	for ( auto& mesh : meshes )
	{
		// PROJECTION and RASTERIZATION STAGE
		VertexTransformationFunction( mesh->GetVerticesIn( ), m_VerticesOut, mesh->GetWorldMatrix( ), data.viewProjMatrix );

		const size_t v_count{ mesh->GetPrimitiveTopology( ) == PrimitiveTopology::TriangleList ? mesh->GetIndices( ).size( ) : mesh->GetIndices( ).size( ) - 2 };
		const size_t v_increment{ mesh->GetPrimitiveTopology( ) == PrimitiveTopology::TriangleList ? size_t( 3 ) : size_t( 1 ) };

		// RENDER LOGIC
		for ( size_t v_idx{}; v_idx < v_count; v_idx += v_increment )
		{
			// Clear vertices screen
			m_VerticesScreen.resize( 3 );
			m_VerticesScreen[0] = m_VerticesOut[mesh->GetIndices( )[v_idx]];
			m_VerticesScreen[1] = m_VerticesOut[mesh->GetIndices( )[v_idx + 1]];
			m_VerticesScreen[2] = m_VerticesOut[mesh->GetIndices( )[v_idx + 2]];

			if ( mesh->GetPrimitiveTopology( ) == PrimitiveTopology::TriangleStrip && ( v_idx & 1 ) == 1 )
			{
				std::swap( m_VerticesScreen[1], m_VerticesScreen[2] );
			}

			//----- FRUSTUM CULLING STAGE -----
			if ( m_ClippingEnabled )
			{
				if ( ClipTriangle( m_VerticesScreen ) )
				{
					continue;
				}
			}
			else if ( !m_ClippingEnabled )
			{
				if ( FrustumCulling( m_VerticesScreen[0].position ) ||
					 FrustumCulling( m_VerticesScreen[1].position ) ||
					 FrustumCulling( m_VerticesScreen[2].position ) )
				{
					continue;
				}
			}

			// ----- RENDER STAGE -----
			RenderVertices( m_VerticesScreen, mesh.get( ), data );
		}
	}

	// @END
	// Update SDL Surface
	SDL_UnlockSurface( m_pBackBuffer );
	SDL_BlitSurface( m_pBackBuffer, 0, m_pFrontBuffer, 0 );
	SDL_UpdateWindowSurface( m_pWindow );
}

void SoftwareRasterizer::ClearDepthBuffer( )
{
	std::fill( m_pDepthBufferPixels, std::next( m_pDepthBufferPixels, m_TotalPixels ), FLT_MAX );
}

void SoftwareRasterizer::VertexTransformationFunction( const std::vector<Vertex_In>& vertices_in, std::vector<Vertex_Out>& vertices_out, const Matrix& worldMatrix, const Matrix& viewProjMatrix ) const
{
	auto worldViewProjMatrix{ worldMatrix * viewProjMatrix };

	vertices_out.clear( );
	// try to reserve in the constructor
	vertices_out.reserve( vertices_in.size( ) );

	for ( const auto& vertex_in : vertices_in )
	{
		// ----- PROJECTION STAGE -----
		// Transform vertices with view matrix
		auto projected_point{ worldViewProjMatrix.TransformPoint( vertex_in.position.ToPoint4( ) ) };

		// Preemptive interpolation
		projected_point.w = 1.f / projected_point.w;

		// Perspective Divide, camera settings and screen size adjustments
		projected_point.x *= ( projected_point.w );
		projected_point.y *= ( projected_point.w );
		projected_point.z *= ( projected_point.w );

		// Transform normal and tangent from from model to world space
		const auto normal{ worldMatrix.TransformVector( vertex_in.normal ) };
		const auto tangent{ worldMatrix.TransformVector( vertex_in.tangent ) };
		const auto worldPosition{ worldMatrix.TransformPoint( vertex_in.position.ToPoint4( ) ) };

		vertices_out.emplace_back( std::move( projected_point ), vertex_in.uv, normal, tangent, worldPosition );
	}
}

void SoftwareRasterizer::PixelShading( const Vertex_Out& v, const Mesh* pMesh, ColorRGB& finalColor ) const
{
	const Vector3 lightDirection{ .577f, -.577f, .577f };
	const float kd{ 7.f };
	const float shininess{ 25.f };

	const auto normal{ m_NormalMapEnabled ? pMesh->GetNormalMap( )->SampleNormal( v.uv, v.normal, v.tangent ) : v.normal };
	const auto observedArea{ Saturate( Vector3::Dot( normal, -lightDirection ) ) };

	const ColorRGB diffuse{ pMesh->GetDiffuseMap( )->Sample( v.uv ) * kd / PI };

	const auto reflect{ Vector3::Reflect( lightDirection, normal ) };
	const float exp{ pMesh->GetGlossMap( )->Sample( v.uv ).r * shininess };
	const ColorRGB specular{ pMesh->GetSpecularMap( )->Sample( v.uv ) * powf( abs( Vector3::Dot( -v.viewDirection.Normalized( ), reflect ) ), exp ) };

	switch ( m_ShadingMode )
	{
	case ShadingMode::OA:
		finalColor = { observedArea, observedArea, observedArea };
		break;
	case ShadingMode::diffuse:
		finalColor = diffuse;
		break;
	case ShadingMode::specular:
		finalColor = specular;
		break;
	case ShadingMode::combined:
		finalColor = observedArea * ( diffuse + specular );
		break;
	}
	finalColor += m_AmbientLight;
}

void SoftwareRasterizer::UnlitDiffusePixelShading( const Vertex_Out& v, const Mesh* pMesh, ColorRGB& finalColor, uint8_t& alpha ) const
{
	const std::pair<ColorRGB, uint8_t> diffuse{ pMesh->GetDiffuseMap( )->SampleA( v.uv ) };

	finalColor += diffuse.first + m_AmbientLight;
	alpha = diffuse.second;
}

void SoftwareRasterizer::RenderVertices( std::vector<Vertex_Out>& vertices_screen, const Mesh* pMesh, const RenderData& data )
{
	ColorRGB finalColor{};

	const uint16_t verticesCount{ uint16_t( vertices_screen.size( ) ) };
	for ( uint16_t idx{}; idx < verticesCount; idx += 3 )
	{
		// ----- RASTERIZATION STAGE -----
		// Convert point to raster space
		NDCToScreenSpace( vertices_screen[idx].position );
		NDCToScreenSpace( vertices_screen[idx + 1].position );
		NDCToScreenSpace( vertices_screen[idx + 2].position );

		const Utils::BoundingBox boundingBox{ &vertices_screen[idx] };

		// We limit the loop to the triangle's bounding box and at most from 0 to Width (same for Height)
		for ( uint32_t py{ (uint32_t) boundingBox.GetMinYOrZero( ) }; py < (uint32_t) boundingBox.GetMaxYOrHeight( m_Height ); ++py )
		{
			for ( uint32_t px{ (uint32_t) boundingBox.GetMinXOrZero( ) }; px < (uint32_t) boundingBox.GetMaxXOrWidth( m_Width ); ++px )
			{
				const uint32_t bufferIdx{ px + ( py * m_Width ) };

				if ( !m_ShowBoundingBox )
				{
					// Get center of the pixel
					const Vector2 P{ float( px ) + .5f, float( py ) + .5f };

					Utils::WeightInfo weightInfo{};
					auto cullMode{ pMesh->GetCullMode( ) };
					int hitCount{ Utils::IsPointInsideEdge( &vertices_screen[idx], P, weightInfo ) };
					if ( ( cullMode == D3D11_CULL_BACK || cullMode == D3D11_CULL_NONE ) && hitCount == 3 ||
						 ( cullMode == D3D11_CULL_FRONT || cullMode == D3D11_CULL_NONE ) && hitCount == 0 )
						// Backface if all comply or Frontface if none comply
						// None if neither or all comply
					{
						weightInfo.Normalize( );

						const float zBuffer{ 1.f /
							( weightInfo.w0 / vertices_screen[idx].position.z +
							  weightInfo.w1 / vertices_screen[idx + 1].position.z +
							  weightInfo.w2 / vertices_screen[idx + 2].position.z ) };
						if ( zBuffer > m_pDepthBufferPixels[bufferIdx] || zBuffer < 0.f || zBuffer > 1.f )
						{
							// Skip if the pixel is behind something.
							// We do not want to overwrite the pixel with color information.
							continue;
						}
						else if ( pMesh->GetShaderType( ) != _SHADER_FLAT )
						{
							m_pDepthBufferPixels[bufferIdx] = zBuffer;
						}

						if ( !m_ShowDepthBuffer )
						{
							weightInfo.Interpolate( &vertices_screen[idx] );

							if ( pMesh->GetShaderType( ) != _SHADER_FLAT )
							{
								PixelShading( { {},
									weightInfo.InterpolateUV( &vertices_screen[idx] ),
									weightInfo.InterpolateNormal( &vertices_screen[idx] ).Normalized( ),
									weightInfo.InterpolateTangent( &vertices_screen[idx] ).Normalized( ),
									Vector3{ weightInfo.InterpolateViewDirection( &vertices_screen[idx] ), data.cameraPosition } }, pMesh, finalColor );

								// Update Color in Buffer
								UpdateBuffer( finalColor, &m_pBackBufferPixels[bufferIdx] );
							}
							else
							{
								uint8_t alpha{};
								const Vertex_Out v{ {}, weightInfo.InterpolateUV( &vertices_screen[idx] ) };
								if ( std::isnan( v.uv.x ) || std::isnan( v.uv.y ) ||
									 v.uv.y > 1.f || v.uv.x > 1.f )
								{
									continue;
								}
								UnlitDiffusePixelShading( v, pMesh, finalColor, alpha );

								// Blend Color in Buffer
								BlendBuffer( finalColor, alpha, &m_pBackBufferPixels[bufferIdx] );
							}
						}
						else
						{
							// depth calculation
							auto depth{ Saturate( dae::Remap( zBuffer, 0.930f, 1.f, 0.f, 1.f ) ) };
							finalColor = ColorRGB{ depth, depth, depth };

							// Update Color in Buffer
							UpdateBuffer( finalColor, &m_pBackBufferPixels[bufferIdx] );
						}
					}
				}
				else
				{
					// Draw Bounding Box
					ColorRGB white{ 1.f, 1.f, 1.f };
					UpdateBuffer( white, &m_pBackBufferPixels[bufferIdx] );
				}
			}
		}
	}
}

bool SoftwareRasterizer::ClipTriangle( std::vector<Vertex_Out>& vertices_screen )
{
	std::vector<Vertex_Out>& input{ vertices_screen };
	std::vector<Vertex_Out>& output{ m_ClippingBuffer };
	output.clear( );

	const int inputCount{ 3 };
	bool culling[inputCount]{ FrustumCulling( input[0].position ),
							  FrustumCulling( input[1].position ),
							  FrustumCulling( input[2].position ) };
	bool fullyOutside{ culling[0] && culling[1] && culling[2] };

	for ( size_t i = 0; i < inputCount; ++i )
	{
		const Vertex_Out& v0 = input[i];
		const Vertex_Out& v1 = input[( i + 1 ) % inputCount];

		if ( !fullyOutside )
		{
			bool v0Inside = !culling[i];
			bool v1Inside = !culling[( i + 1 ) % inputCount];

			if ( v0Inside && v1Inside )
			{
				// Both vertices inside, keep v1
				output.push_back( v1 );
			}
			else if ( v0Inside && !v1Inside )
			{
				// v0 inside, v1 outside, add intersection point
				output.push_back( IntersectFrustum( v0, v1 ) );
			}
			else if ( !v0Inside && v1Inside )
			{
				// v0 outside, v1 inside, add intersection and v1
				output.push_back( IntersectFrustum( v1, v0 ) );
				output.push_back( v1 );
			}
		}
		else
		{
			// This almost works
			//Vertex_Out res0{}, res1{};
			//if ( TryIntersectEdgeFrustum( v0, v1, res0, res1 ) )
			//{
			//	output.push_back( result );
			//	output.push_back( IntersectFrustum( v1, v0 ) );

			//	// Get the closest corner of the frustum and calculate interpolation
			//	const auto closestCorner{ Utils::GetClosestCorner( v0.position, v1.position ) };
			//	Utils::WeightInfo weightInfo{};
			//	Utils::IsPointInsideEdge(&input[0], closestCorner.GetXY(), weightInfo );

			//	weightInfo.Normalize( );
			//	weightInfo.Interpolate( &input[0] );

			//	output.push_back( { weightInfo.InterpolatePosition( &input[0] ),
			//				weightInfo.InterpolateColor( &input[0] ),
			//				weightInfo.InterpolateUV( &input[0] ),
			//				weightInfo.InterpolateNormal( &input[0] ).Normalized( ),
			//				weightInfo.InterpolateTangent( &input[0] ).Normalized( ) } );
			//	break;
			//}
			break;
		}
	}

	// If no vertices remain, the triangle is fully outside
	// We return true to skip the rendering stage
	if ( output.size( ) == 0 )
	{
		return true;
	}
	else if ( output.size( ) == 4 )
	{
		output.push_back( output[0] );
		output.push_back( output[2] );
	}

	// swap input and output buffers
	std::swap( input, output );

	return false;
}

Vertex_Out SoftwareRasterizer::IntersectFrustum( const Vertex_Out& inner, const Vertex_Out& outer ) const
{
	float tx{}, ty{}, tz{};

	if ( outer.position.x > 1.f )
	{
		tx = Utils::PercentageOfInterpolation( 1.f, outer.position.x, inner.position.x );
	}
	else if ( outer.position.x < -1.f )
	{
		tx = Utils::PercentageOfInterpolation( -1.f, outer.position.x, inner.position.x );
	}

	if ( outer.position.y > 1.f )
	{
		ty = Utils::PercentageOfInterpolation( 1.f, outer.position.y, inner.position.y );
	}
	else if ( outer.position.y < -1.f )
	{
		ty = Utils::PercentageOfInterpolation( -1.f, outer.position.y, inner.position.y );
	}

	if ( outer.position.z < 0.f )
	{
		tz = Utils::PercentageOfInterpolation( 0.f, outer.position.z, inner.position.z );
	}
	else if ( outer.position.z > 1.f )
	{
		tz = Utils::PercentageOfInterpolation( 1.f, outer.position.z, inner.position.z );
	}

	float t{ std::max( abs( tx ), abs( ty ) ) };
	t = std::max( t, abs( tz ) );

	// Interpolate the new vertex
	return Vertex_Out{
		Utils::Lerp( outer.position, inner.position, t ),
		Utils::Lerp( outer.uv, inner.uv, t ),
		Utils::Lerp( outer.normal, inner.normal, t ).Normalized( ),
		Utils::Lerp( outer.tangent, inner.tangent, t ).Normalized( )
	};
}

bool SoftwareRasterizer::TryIntersectEdgeFrustum( const Vertex_Out& inner, const Vertex_Out& outer, Vertex_Out& res0, Vertex_Out& res1 ) const
{
	if ( abs( inner.position.x ) > 1.f && abs( outer.position.x ) > 1.f )
	{
		return false;
	}
	if ( abs( inner.position.y ) > 1.f && abs( outer.position.y ) > 1.f )
	{
		return false;
	}
	if ( inner.position.z > 1.f && outer.position.z > 1.f ||
		 inner.position.z < 0.f && outer.position.z < 0.f )
	{
		return false;
	}

	return true;
}

bool SoftwareRasterizer::FrustumCulling( const Vector4& p ) const
{
	return abs( p.x ) > 1.f || abs( p.y ) > 1.f || p.z < 0.f || p.z > 1.f;
}

void SoftwareRasterizer::NDCToScreenSpace( Vector4& p ) const
{
	p.x = ( p.x + 1.f ) * m_Width / 2.f;
	p.y = ( 1.f - p.y ) * m_Height / 2.f;
}

void SoftwareRasterizer::UpdateBuffer( dae::ColorRGB& finalColor, uint32_t* const pBufferHead ) const
{
	// Cap the color to 0-1
	finalColor.MaxToOne( );

	( *pBufferHead ) = SDL_MapRGB( m_pBackBuffer->format,
		static_cast<uint8_t>( finalColor.r * 255 ),
		static_cast<uint8_t>( finalColor.g * 255 ),
		static_cast<uint8_t>( finalColor.b * 255 ) );
}

void SoftwareRasterizer::BlendBuffer( ColorRGB& finalColor, uint8_t alpha, uint32_t* const pBufferHead ) const
{
	const uint8_t minimumAlpha{ 10 };
	if ( alpha <= minimumAlpha )
	{
		return;
	}

	// Cap the color to 0-1
	finalColor.MaxToOne( );

	// Normalize alpha
	auto blend = dae::Saturate( static_cast<float>( alpha ) / 255.f );

	// Read the existing pixel color
	uint8_t existingR, existingG, existingB, existingA;
	SDL_GetRGBA( *pBufferHead, m_pBackBuffer->format, &existingR, &existingG, &existingB, &existingA );

	// Convert input
	uint8_t finalR = static_cast<uint8_t>( finalColor.r * blend * 255 );
	uint8_t finalG = static_cast<uint8_t>( finalColor.g * blend * 255 );
	uint8_t finalB = static_cast<uint8_t>( finalColor.b * blend * 255 );

	uint8_t blendedR = finalR + static_cast<uint8_t>( ( 1.0f - blend ) * existingR );
	uint8_t blendedG = finalG + static_cast<uint8_t>( ( 1.0f - blend ) * existingG );
	uint8_t blendedB = finalB + static_cast<uint8_t>( ( 1.0f - blend ) * existingB );
	uint8_t blendedA = (uint8_t) alpha;

	// Map the blended RGBA values back to a pixel format
	*pBufferHead = SDL_MapRGBA( m_pBackBuffer->format, blendedR, blendedG, blendedB, blendedA );
}
