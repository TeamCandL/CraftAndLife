#include "UITransform.hlsli"
#include "Material/SpriteRendererMaterial.hlsli"

Texture2D g_texture : register(t0);
SamplerState g_sampler : register(s0);

cbuffer UIImageCircleMaterial : register(b1)
{
	// x: 矩形の左端
	// y: 矩形の上端
	// z: 矩形の右端
	// w: 矩形の下端
	float4 RenderableRect;
	float4 Rotation;
}

struct VSInput
{
	float4 pos : POSITION;
	float2 uv : TEXCOORD0;
};

struct VSOutput
{
	float4 pos : SV_Position; // 頂点座標
	float2 uv : TEXCOORD0; // UV座標
};

VSOutput VS(VSInput input)
{
	VSOutput output;
	float3 localPos = input.pos.xyz;
	float pivotY = 0.5f;
	localPos.y -= pivotY;

	float s, c;
	sincos(Rotation.x, s, c);
	float y = localPos.y * c - localPos.z * s;
	float z = localPos.y * s + localPos.z * c;
	localPos.y = y;
	localPos.z = z;
	localPos.y += pivotY;
	
	float4 pos = float4(localPos, 1.0f);

	pos = mul(pos, UITransform_NDC);
	
	output.pos = pos;
	output.uv = input.uv;
	return output;
}

float4 PS(VSOutput input) : SV_Target0
{
	float2 pos = input.pos;
	if(pos.x > RenderableRect.x && pos.x < RenderableRect.z  && pos.y > RenderableRect.y && pos.y < RenderableRect.w)
		{
		float4 diffuse;
		if (SpriteRendererMaterial_HasTexture.x)
		{
			diffuse = g_texture.Sample(g_sampler, input.uv);
		// テクスチャがある場合は baseColor で乗算してアルファや色を調整する
			diffuse.rgb *= SpriteRendererMaterial_BaseColor.rgb;
			diffuse.a *= SpriteRendererMaterial_BaseColor.a;
		}
		else
		{
			diffuse = SpriteRendererMaterial_BaseColor;
		}
		diffuse.rgb += SpriteRendererMaterial_AddColor.rgb;
	
		return diffuse;
	}
	return float4(0.0f, 0.0f, 0.0f, 0.0f);
}
