#include "primitive.hlsli"
#include "scene_constant_buffer.hlsli"

VS_OUT main(VS_IN vin)
{
	VS_OUT vout;
	vout.position = mul(vin.position, view_projection);
	vout.color = vin.color;

	return vout;
}