#pragma once
// +----------------------------------------+
// | Standard Headers						|
// +----------------------------------------+
#include <d3dx11effect.h>
#include <string>
#include <vector>
#include <memory>
#include <functional>

// +----------------------------------------+
// | Project Headers						|
// +----------------------------------------+
#include "DirectXHelper.h"

#include "BaseShader.h"

#include "Vector2.h"
#include "Vector3.h"
#include "Vector4.h"

#include "Timer.h"
#include "Texture.h"
#include "Matrix.h"
#include "Texture.h"

using namespace dae;
using D3D11Helper::Memory::d3d11_unique_ptr;

// +----------------------------------------+
// | Structs								|
// +----------------------------------------+
struct Vertex_In
{
	Vector3 position;
	Vector2 uv;
	Vector3 normal;
	Vector3 tangent;
};

struct Vertex_Out
{
	Vector4 position{};
	Vector2 uv;
	Vector3 normal;
	Vector3 tangent;
	Vector3 viewDirection;
};

enum class PrimitiveTopology
{
	TriangleList,
	TriangleStrip
};

struct RenderData
{
	Matrix viewProjMatrix;
	Vector3 cameraPosition;
};

// +----------------------------------------+
// | State Defines							|
// +----------------------------------------+
#define _SHADER_PHONG	0
#define _SHADER_FLAT	1

class Mesh
{
public:
	Mesh( std::vector<Vertex_In> vertices_in, std::vector<uint32_t> indices ) noexcept;

	void InitializeEffect( ID3D11Device* pDevice, uint8_t shaderType );

	void Render( ID3D11DeviceContext* pDeviceContext, const RenderData& data );

	void SetPrimitiveTopology( PrimitiveTopology primitiveTopology );
	void SetSamplerType( ID3D11Device* pDevice, uint8_t samplerType );
	void SetCullMode( ID3D11Device* pDevice, D3D11_CULL_MODE cullMode );

	void SetCameraPosition( const Vector3& cameraPosition );

	void SetDiffuseMap( std::shared_ptr<Texture> map );
	void SetSpecularMap( std::shared_ptr<Texture> map );
	void SetNormalMap( std::shared_ptr<Texture> map );
	void SetGlossMap( std::shared_ptr<Texture> map );

	Matrix GetWorldMatrix( ) const;
	const std::vector<Vertex_In>& GetVerticesIn( ) const;
	const std::vector<uint32_t>& GetIndices( ) const;
	PrimitiveTopology GetPrimitiveTopology( ) const;
	uint8_t GetShaderType( ) const;
	D3D11_CULL_MODE GetCullMode( ) const;

	Texture* GetDiffuseMap( ) const;
	Texture* GetSpecularMap( ) const;
	Texture* GetNormalMap( ) const;
	Texture* GetGlossMap( ) const;

	void Translate( const Vector3& translation );
	void Rotate( const Vector3& rotation );

private:
	Vector3 m_Rotation;
	Vector3 m_Translation;
	Matrix m_WorldMatrix{ { Vector3::UnitX, 0.f }, { Vector3::UnitY, 0.f }, { Vector3::UnitZ, 0.f }, { 0.f, 0.f, 0.f, 1.f } };

#pragma region Software
	PrimitiveTopology m_PrimitiveTopology{ PrimitiveTopology::TriangleList };
	D3D11_CULL_MODE m_CullMode{ D3D11_CULL_BACK };

	std::vector<Vertex_In> m_VerticesIn;
	std::vector<uint32_t> m_Indices;
	
	// Textures
	std::shared_ptr<Texture> m_pDiffuseMap{ nullptr };
	std::shared_ptr<Texture> m_pSpecularMap{ nullptr };
	std::shared_ptr<Texture> m_pNormalMap{ nullptr };
	std::shared_ptr<Texture> m_pGlossMap{ nullptr };
#pragma endregion

#pragma region Hardware
	uint8_t m_ShaderType{};

	// Shader base class
	std::unique_ptr<BaseShader> m_pEffect{ nullptr };

	// DirectX Buffers
	d3d11_unique_ptr<ID3D11Buffer> m_pVertexBuffer{ nullptr };
	uint32_t m_NumIndices{};

	d3d11_unique_ptr<ID3D11Buffer> m_pIndexBuffer{ nullptr };

	// DirectX Input Layout
	d3d11_unique_ptr<ID3D11InputLayout> m_pInputLayout{ nullptr };

	void InputAssemblerStage( ID3D11DeviceContext* pDeviceContext );
	void VertexShaderStage( ID3D11DeviceContext* pDeviceContext );
#pragma endregion

	void UpdateWorldMatrix( );

};
