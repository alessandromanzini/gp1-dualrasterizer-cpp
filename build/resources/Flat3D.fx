// +---------------------------------+
// | Globals			             |
// +---------------------------------+
float4x4 gMatWorldViewProj : WORLD_VIEW_PROJ;

Texture2D gDiffuseMap : DIFFUSE;

float4 AMBIENT_LIGHT = float4(.025f, .025f, .025f, 0.f);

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
    CullMode = none;
    FrontCounterClockwise = false;
};

BlendState gBlendState
{
    BlendEnable[0] = true;
    SrcBlend = src_alpha;
    DestBlend = inv_src_alpha;
    BlendOp = add;
    SrcBlendAlpha = zero;
    DestBlendAlpha = zero;
    BlendOpAlpha = add;
    RenderTargetWriteMask[0] = 0x0F;
};

DepthStencilState gDepthStencilState
{
    DepthEnable = true;
    DepthWriteMask = zero;
    DepthFunc = less;
    StencilEnable = false;
};

// +---------------------------------+
// | Input/Output Structs            |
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
    float2 uv : TEXCOORD;
};

// +----------------------------------------+
// | Vertex Shader							|
// +----------------------------------------+
VS_OUTPUT VS(VS_INPUT input)
{
    VS_OUTPUT output = (VS_OUTPUT) 0;
    output.position = mul(float4(input.position, 1.f), gMatWorldViewProj);
    output.uv = input.uv;
    return output;
}

// +----------------------------------------+
// | Pixel Shader							|
// +----------------------------------------+
float4 PS(VS_OUTPUT input) : SV_TARGET
{
    return gDiffuseMap.Sample(gSampler, input.uv.xy) + AMBIENT_LIGHT;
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
