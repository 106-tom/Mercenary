#include "debug_renderer_primitive.h"
#include "Graphics/Common/gpu_resource.h"

#include "System/Common/misc.h"

debug_renderer_primitive::debug_renderer_primitive(ID3D11Device* device)
{
	D3D11_INPUT_ELEMENT_DESC input_element_desc[]
	{
		{ "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT,    0, D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA, 0 },
		{ "COLOR",    0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA, 0 },
	};
	// 頂点シェーダー作成
	gpu_resource::create_vs_from_cso(
		device,
		"Asset/Shader/primitive_vs.cso",
		vertex_shader.GetAddressOf(),
		input_layout.GetAddressOf(),
		input_element_desc,
		_countof(input_element_desc));

	// ピクセルシェーダー作成
	gpu_resource::create_ps_from_cso(
		device,
		"Asset/Shader/primitive_ps.cso",
		pixel_shader.GetAddressOf());

	// 定数バッファ作成
	gpu_resource::create_constant_buffer(
		device,
		sizeof(scene_constants),
		constant_buffer.GetAddressOf());

	// 頂点バッファ作成
	D3D11_BUFFER_DESC desc;
	desc.ByteWidth = sizeof(vertex) * vertex_capacity;
	desc.Usage = D3D11_USAGE_DYNAMIC;
	desc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
	desc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
	desc.MiscFlags = 0;
	desc.StructureByteStride = 0;
	HRESULT hr = device->CreateBuffer(&desc, nullptr, vertex_buffer.GetAddressOf());
	_ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));
}

// 頂点追加
void debug_renderer_primitive::add_vertex(const DirectX::XMFLOAT3& position, const DirectX::XMFLOAT4& color)
{
	vertex& v = vertices.emplace_back();
	v.position = position;
	v.color = color;
}

// 軸描画
void debug_renderer_primitive::draw_axis(const DirectX::XMFLOAT4X4& transform, const DirectX::XMFLOAT4& color)
{
	DirectX::XMMATRIX W = DirectX::XMLoadFloat4x4(&transform);
	DirectX::XMFLOAT3 p, x, y, z;
	DirectX::XMStoreFloat3(&p, W.r[3]);
	DirectX::XMStoreFloat3(&x, DirectX::XMVector3Transform(DirectX::XMVectorSet(1, 0, 0, 0), W));
	DirectX::XMStoreFloat3(&y, DirectX::XMVector3Transform(DirectX::XMVectorSet(0, 1, 0, 0), W));
	DirectX::XMStoreFloat3(&z, DirectX::XMVector3Transform(DirectX::XMVectorSet(0, 0, 1, 0), W));
	add_vertex(p, { 1, 0, 0, 1 });
	add_vertex(x, { 1, 0, 0, 1 });
	add_vertex(p, { 0, 1, 0, 1 });
	add_vertex(y, { 0, 1, 0, 1 });
	add_vertex(p, { 0, 0, 1, 1 });
	add_vertex(z, { 0, 0, 1, 1 });
}

// グリッド描画
void debug_renderer_primitive::draw_grid(int subdivisions, float scale)
{
	int num_lines = (subdivisions + 1) * 2;
	int vertex_count = num_lines * 2;

	float corner = 0.5f;
	float step = 1.0f / static_cast<float>(subdivisions);

	int index = 0;
	float s = -corner;

	const DirectX::XMFLOAT4 white = DirectX::XMFLOAT4(1, 1, 1, 1);

	// Create vertical lines
	float scaling = static_cast<float>(subdivisions) * scale;
	DirectX::XMMATRIX M = DirectX::XMMatrixScaling(scaling, scaling, scaling);
	DirectX::XMVECTOR V, P;
	DirectX::XMFLOAT3 position;
	for (int i = 0; i <= subdivisions; i++)
	{
		V = DirectX::XMVectorSet(s, 0, corner, 0);
		P = DirectX::XMVector3TransformCoord(V, M);
		DirectX::XMStoreFloat3(&position, P);
		add_vertex(position, white);

		V = DirectX::XMVectorSet(s, 0, -corner, 0);
		P = DirectX::XMVector3TransformCoord(V, M);
		DirectX::XMStoreFloat3(&position, P);
		add_vertex(position, white);

		s += step;
	}

	// Create horizontal lines
	s = -corner;
	for (int i = 0; i <= subdivisions; i++)
	{
		V = DirectX::XMVectorSet(corner, 0, s, 0);
		P = DirectX::XMVector3TransformCoord(V, M);
		DirectX::XMStoreFloat3(&position, P);
		add_vertex(position, white);

		V = DirectX::XMVectorSet(-corner, 0, s, 0);
		P = DirectX::XMVector3TransformCoord(V, M);
		DirectX::XMStoreFloat3(&position, P);
		add_vertex(position, white);

		s += step;
	}

	// X軸
	{
		const DirectX::XMFLOAT4 red = DirectX::XMFLOAT4(1, 0, 0, 1);
		V = DirectX::XMVectorSet(0, 0, 0, 0);
		P = DirectX::XMVector3TransformCoord(V, M);
		DirectX::XMStoreFloat3(&position, P);
		add_vertex(position, red);

		V = DirectX::XMVectorSet(corner, 0, 0, 0);
		P = DirectX::XMVector3TransformCoord(V, M);
		DirectX::XMStoreFloat3(&position, P);
		add_vertex(position, red);
	}

	// Y軸
	{
		const DirectX::XMFLOAT4 green = DirectX::XMFLOAT4(0, 1, 0, 1);
		V = DirectX::XMVectorSet(0, 0, 0, 0);
		P = DirectX::XMVector3TransformCoord(V, M);
		DirectX::XMStoreFloat3(&position, P);
		add_vertex(position, green);

		V = DirectX::XMVectorSet(0, corner, 0, 0);
		P = DirectX::XMVector3TransformCoord(V, M);
		DirectX::XMStoreFloat3(&position, P);
		add_vertex(position, green);
	}

	// Z軸
	{
		const DirectX::XMFLOAT4 blue = DirectX::XMFLOAT4(0, 0, 1, 1);
		V = DirectX::XMVectorSet(0, 0, 0, 0);
		P = DirectX::XMVector3TransformCoord(V, M);
		DirectX::XMStoreFloat3(&position, P);
		add_vertex(position, blue);

		V = DirectX::XMVectorSet(0, 0, corner, 0);
		P = DirectX::XMVector3TransformCoord(V, M);
		DirectX::XMStoreFloat3(&position, P);
		add_vertex(position, blue);
	}
}

// 描画
void debug_renderer_primitive::render(
    ID3D11DeviceContext* dc, 
    const DirectX::XMFLOAT4X4& view, 
    const DirectX::XMFLOAT4X4& projection, 
    D3D11_PRIMITIVE_TOPOLOGY primitive_topology)
{
	// シェーダー設定
	dc->VSSetShader(vertex_shader.Get(), nullptr, 0);
	dc->PSSetShader(pixel_shader.Get(), nullptr, 0);
	dc->IASetInputLayout(input_layout.Get());

	// 定数バッファ設定
	dc->VSSetConstantBuffers(0, 1, constant_buffer.GetAddressOf());

	// ビュープロジェクション行列作成
	DirectX::XMMATRIX V = DirectX::XMLoadFloat4x4(&view);
	DirectX::XMMATRIX P = DirectX::XMLoadFloat4x4(&projection);
	DirectX::XMMATRIX VP = V * P;

	// 定数バッファ更新
	scene_constants scene_data;
	DirectX::XMStoreFloat4x4(&scene_data.view_projection, VP);
	dc->UpdateSubresource(constant_buffer.Get(), 0, 0, &scene_data, 0, 0);

	// 頂点バッファ設定
	UINT stride = sizeof(vertex);
	UINT offset = 0;
	dc->IASetPrimitiveTopology(primitive_topology);
	dc->IASetVertexBuffers(0, 1, vertex_buffer.GetAddressOf(), &stride, &offset);

	// 描画
	UINT total_vertex_count = static_cast<UINT>(vertices.size());
	UINT start = 0;
	UINT count = (total_vertex_count < vertex_capacity) ? total_vertex_count : vertex_capacity;

	while (start < total_vertex_count)
	{
		D3D11_MAPPED_SUBRESOURCE mapped_subresource;
		HRESULT hr = dc->Map(vertex_buffer.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped_subresource);
		_ASSERT_EXPR(SUCCEEDED(hr), hr_trace(hr));

		memcpy(mapped_subresource.pData, &vertices[start], sizeof(vertex) * count);

		dc->Unmap(vertex_buffer.Get(), 0);

		dc->Draw(count, 0);

		start += count;
		if ((start + count) > total_vertex_count)
		{
			count = total_vertex_count - start;
		}
	}

	// 頂点群クリア
	vertices.clear();
}