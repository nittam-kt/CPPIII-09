// ----------------------------------------------------------
// 頂点
// ----------------------------------------------------------
cbuffer ConstantBuffer : register(b0)
{
    row_major float4x4 world;
    row_major float4x4 view;
    row_major float4x4 projection;
};

// 頂点シェーダーへ入力するデータ
struct VSInput
{
    float3 pos : POSITION;
    float4 color : COLOR0;
};

// 頂点シェーダーから出力し、ピクセルシェーダに入力するデータ
struct PSInput
{
    float4 pos : SV_POSITION; // 頂点の座標(射影座標系)
    float4 color : COLOR0;
};

 
// ----------------------------------------------------------
// 頂点シェーダー
// ----------------------------------------------------------
PSInput VS(VSInput vin)
{
    PSInput Out;
    float4 p = float4(vin.pos.xyz, 1);
    p = mul(p, world);
    p = mul(p, view);
    p = mul(p, projection);
    Out.pos = p;
    Out.color = vin.color;
    return Out;
}
 

// ----------------------------------------------------------
// ピクセルシェーダー
// ----------------------------------------------------------
float4 PS(PSInput In) : SV_Target0
{
    return In.color;
}
