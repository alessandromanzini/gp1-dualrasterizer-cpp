#pragma once

// +--------------------------------+
// | Standard Headers				|
// +--------------------------------+
#include <memory>
#include <span>

// +--------------------------------+
// | Resources Headers				|
// +--------------------------------+
class Mesh;
struct RenderData;
struct SDL_Window;

class BaseRasterizer
{
public:
	virtual bool InitializePipeline( uint32_t viewWidth, uint32_t viewHeight, SDL_Window* pWindow ) = 0;

	virtual void Render( const std::span<std::unique_ptr<Mesh>>& meshes, const RenderData& data ) = 0;

	bool GetUniformClear( ) const
	{
		return m_UniformClear;
	}

	void SetUniformClear( bool uniClear )
	{
		m_UniformClear = uniClear;
	}

protected:
	struct DualRGBA
	{
		float r;
		float g;
		float b;
		float a;

		operator const float* ( ) const
		{
			return &r;
		}

		operator uint32_t( ) const
		{
			return ( static_cast<uint32_t>( a * 255 ) << 24 ) | // Alpha
				( static_cast<uint32_t>( r * 255 ) << 16 ) |	// Red
				( static_cast<uint32_t>( g * 255 ) << 8 ) |		// Green
				static_cast<uint32_t>( b * 255 );				// Blue
		}
	};

	static constexpr DualRGBA m_UniformClearColor{ .1f, .1f, .1f, 1.f };

private:
	bool m_UniformClear{ false };
};
