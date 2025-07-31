#pragma once

#include <d3d11.h>
#include <wrl.h>
#include <directxmath.h>

#include <vector>

#include "Graphics/Common/gpu_resource.h"

class particle_system
{
private:
	struct vertex
	{
		DirectX::XMFLOAT3 position;	//	位置
		DirectX::XMFLOAT2 texcoord;	//	UV
		DirectX::XMFLOAT4 color;	//	頂点色		
		DirectX::XMFLOAT4 param;	//	汎用パラメータ
	};

	struct particle_data
	{
		float x, y, z;
		float w, h;
		float aw, ah;
		float vx, vy, vz;
		float ax, ay, az;
		float alpha;
		float timer;
		float anime_timer;
		float type;

		bool anime;
		float anime_speed;
	};

	//	定数バッファのデータ定義
	struct particle_constant_buffer
	{
		DirectX::XMFLOAT2 size;
		DirectX::XMFLOAT2 dummy;
	};

public:
	particle_system(ID3D11Device* device, Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> shader_resource_view, int komax = 1, int komay = 1, int num = 1000);

	~particle_system();
	void update(float elapsed_time);

	void render(ID3D11DeviceContext* immediate_context);

	void set(
		int type,
		float timer,
		DirectX::XMFLOAT3 p,
		DirectX::XMFLOAT3 v = DirectX::XMFLOAT3(0.0f, 0.0f, 0.0f),
		DirectX::XMFLOAT3 f = DirectX::XMFLOAT3(0.0f, 0.0f, 0.0f),
		DirectX::XMFLOAT2 size = DirectX::XMFLOAT2(1.0f, 1.0f),
		bool anime = false,
		float anime_speed = 40.0f
	);

private:
	particle_data* data;    //	パーティクル情報
	vertex* v;				//	頂点バッファ書き込み情報
	int num_particles = 0;	//	パーティクル数
	int komax, komay;		//	Textureの縦横分割数

	Microsoft::WRL::ComPtr<ID3D11Buffer> vertex_buffer;
	Microsoft::WRL::ComPtr<ID3D11Buffer> constant_buffer;

	Microsoft::WRL::ComPtr<ID3D11VertexShader>   vertex_shader;
	Microsoft::WRL::ComPtr<ID3D11InputLayout>    input_layout;
	Microsoft::WRL::ComPtr<ID3D11GeometryShader> geometry_shader;
	Microsoft::WRL::ComPtr<ID3D11PixelShader>    pixel_shader;

	Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> shader_resource_view;
};

