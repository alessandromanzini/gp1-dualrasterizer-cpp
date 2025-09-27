// +---------------------------------+
// | Globals			             |
// +---------------------------------+
float4x4 gMatWorld : WORLD;
float4x4 gMatWorldViewProj : WORLD_VIEW_PROJ;

float3 gCameraPosition : CAMERA;

Texture2D gDiffuseMap : DIFFUSE;
Texture2D gSpecularMap : SPECULAR;
Texture2D gNormalMap : NORMAL;
Texture2D gGlossMap : GLOSS;

// +---------------------------------+
// | Constants                       |
// +---------------------------------+
float PI = 3.14159265359f;
float3 LIGHT_DIRECTION = float3(0.577f, -0.577f, 0.577f);
float KD = 7.f;
float SHININESS = 25.f;

float3 AMBIENT_LIGHT = float3(.025f, .025f, .025f);

// +---------------------------------+
// | States                          |
// +---------------------------------+
SamplerState gSampler
{
    Filter = MIN_MAG_MIP_POINT; // Point by default
    AddressU = Wrap; // Wrap, Mirror, Clamp, Border
    AddressV = Wrap; // Wrap, Mirror, Clamp, Border
};

RasterizerState gRasterizerState
{
    CullMode = Back;
    FrontCounterClockwise = false;
};

BlendState gBlendState
{
    AlphaToCoverageEnable = false;
    BlendEnable[0] = false;
    SrcBlend = one;
    DestBlend = zero;
    BlendOp = add;
    SrcBlendAlpha = one;
    DestBlendAlpha = zero;
    BlendOpAlpha = add;
    RenderTargetWriteMask[0] = 0x0F;
};

DepthStencilState gDepthStencilState
{
    DepthEnable = true;
    DepthWriteMask = all; // Allow writing to the depth buffer
    DepthFunc = less; // Pass if the pixel's depth is less than the current depth buffer value
    StencilEnable = true;
    
    StencilReadMask = 0x0F;
    StencilWriteMask = 0x0F;

    FrontFaceStencilFunc = always;
    FrontFaceStencilFunc = always;

    FrontFaceStencilDepthFail = keep;
    BackFaceStencilDepthFail = keep;

    FrontFaceStencilPass = keep;
    BackFaceStencilPass = keep;

    FrontFaceStencilFail = keep;
    BackFaceStencilFail = keep;
};

// +---------------------------------+
// | Input/Output structs            |
// +---------------------------------+
struct VS_INPUT
{
	float3 position : POSITION;
    float2 uv : TEXCOORD;
    float3 normal : NORMAL;
    float3 tangent : TANGENT;
};

struct VS_OUTPUT
{
	float4 position : SV_POSITION;
    float4 worldPosition : WORLD;
    float2 uv : TEXCOORD;
    float3 normal : NORMAL;
    float3 tangent : TANGENT;
};

// +---------------------------------+
// | Normal Sampling                 |
// +---------------------------------+
float3 SampleNormal( const VS_OUTPUT input )
{
	// Create tangent space matrix
    const float3 binormal = cross(input.normal, input.tangent);

    // Define tangent space matrix
    const float4x4 tangentSpaceMatrix = float4x4(
        float4(input.tangent.xyz, 0.f),
        float4(binormal.xyz, 0.f),
        float4(input.normal.xyz, 0.f),
        float4(0.f, 0.f, 0.f, 1.f)
    );
    
    // Sample normal from map and transform to range [-1, 1]
    const float3 sampledNormal = 2.f * gNormalMap.Sample(gSampler, input.uv.xy).xyz - float3(1.f, 1.f, 1.f);
    
    // Transform normal to world space and normalize
    return normalize(mul(float4(sampledNormal, 0.f), tangentSpaceMatrix)).xyz;
};

// +----------------------------------------+
// | Vertex Shader							|
// +----------------------------------------+
VS_OUTPUT VS( VS_INPUT input )
{
	VS_OUTPUT output = (VS_OUTPUT)0;
    output.position = mul(float4(input.position, 1.f), gMatWorldViewProj);
    output.worldPosition = mul(float4(input.position, 1.f), gMatWorld);
    output.uv = input.uv;
    output.normal = mul(input.normal, (float3x3) gMatWorld);
    output.tangent = mul(input.tangent, (float3x3) gMatWorld);
	return output;
}

// +----------------------------------------+
// | Pixel Shader							|
// +----------------------------------------+
float4 PS(VS_OUTPUT input) : SV_TARGET
{
    // Sample normal from map and calculate cosine law
    const float3 normal = SampleNormal(input);
    const float observedArea = saturate(dot(normal, -LIGHT_DIRECTION));
    
    // Calculate lambert diffuse
    const float3 diffuse = (KD / PI) * gDiffuseMap.Sample(gSampler, input.uv.xy).xyz;
    
    // Calculate phong specular
    const float3 reflection = reflect(LIGHT_DIRECTION, normal);
    const float exp = gGlossMap.Sample(gSampler, input.uv.xy).x * SHININESS;
    const float3 invViewDirection = normalize(gCameraPosition - input.worldPosition.xyz);
    
    const float3 specular = gSpecularMap.Sample(gSampler, input.uv.xy).xyz * pow(abs(dot(invViewDirection, reflection)), exp);
    
    return float4(observedArea * (diffuse + specular) + AMBIENT_LIGHT, 1.f);
}

// +----------------------------------------+
// | Technique								|
// +----------------------------------------+
technique11 DefaultTechnique
{
	pass P0
	{
        // Set shader state
        SetRasterizerState(gRasterizerState);
        SetDepthStencilState(gDepthStencilState, 0);
        SetBlendState(gBlendState, float4(0.0f, 0.0f, 0.0f, 0.0f), 0xFFFFFFFF);

        // Set shader pipeline
        SetVertexShader(CompileShader(vs_5_0, VS()));
        SetGeometryShader(NULL);
        SetPixelShader(CompileShader(ps_5_0, PS()));
	}
}
