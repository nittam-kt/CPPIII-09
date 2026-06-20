#include "Cube.h"

#include <SimpleMath.h>

using namespace DirectX;
using namespace SimpleMath;
using namespace UniDx;


// １頂点の形式
struct VertexType
{
    Vector3 Pos;	// 座標
    Vector4 Color;  // 色
};


namespace
{
    const VertexType vertex[] = {
        { {-0.5,-0.5, 0.5}, {  0,0.8,  0, 1} },
        { {-0.5, 0.5, 0.5}, {  1,  0,  0, 1} },
        { { 0.5,-0.5, 0.5}, {  0,  0,  1, 1} },

        { { 0.5,-0.5, 0.5}, {  0,  0,  1, 1} },
        { {-0.5, 0.5, 0.5}, {  1,  0,  0, 1} },
        { { 0.5, 0.5, 0.5}, {0.8,0.8,  0, 1} },
    };
}


void Cube::OnEnable()
{
    D3D11_BUFFER_DESC vbDesc;

    // 作成するバッファの仕様を決める    
    vbDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;	// デバイスにバインドするときの種類(頂点バッファ、インデックスバッファ、定数バッファなど)
    vbDesc.ByteWidth = sizeof(vertex);				// 作成するバッファのバイトサイズ
    vbDesc.MiscFlags = 0;							// その他のフラグ
    vbDesc.StructureByteStride = 0;					// 構造化バッファの場合、その構造体のサイズ
    vbDesc.Usage = D3D11_USAGE_DEFAULT;				// 作成するバッファの使用法
    vbDesc.CPUAccessFlags = 0;

    // 頂点バッファの作成
    D3D11_SUBRESOURCE_DATA initData = { &vertex[0], sizeof(vertex), 0 };	// 書き込むデータ
    D3DManager::getInstance()->GetDevice()->CreateBuffer(&vbDesc, &initData, &vertexBuffer);
}


void Cube::Render()
{
    // プロミティブ・トポロジーをセット
    D3DManager::getInstance()->GetContext()->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

    // 頂点バッファを描画で使えるようにセットする
    UINT stride = sizeof(VertexType);
    UINT offset = 0;
    D3DManager::getInstance()->GetContext()->IASetVertexBuffers(0, 1, vertexBuffer.GetAddressOf(), &stride, &offset);

    // デバイスコンテキスト、上記のセットした内容で描画する
    D3DManager::getInstance()->GetContext()->Draw(6, 0);
}