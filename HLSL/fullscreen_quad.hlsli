struct VS_OUT
{
    float4 position : SV_POSITION;
    float2 texcoord : TEXCOORD;
};

//カラーフィルター用定数バッファ
cbuffer color_filter_constant_buffer : register(b3)
{
	float	hueShift;	// 色相調整
	float	saturation;	// 彩度調整
	float	brightness;	// 明度調整
	float	color_filter_dummy; // パディング
};

// ヴィネット用定数バッファ
cbuffer vignette_constant_buffer : register(b4)
{
	float4 vignette_color;      // ヴィネットの色
	float  vignette_intensity;  // ヴィネットの強度
	float  vignette_smoothness; // ヴィネットの滑らかさ 
    float2 vignette_dummy;      // パディング
};