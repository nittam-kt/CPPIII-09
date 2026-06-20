#include <chrono>
#include <SimpleMath.h>
#include <SpriteFont.h>
#include <directxmath.h>

#include "PlayerLoop.h"
#include "D3DManager.h"
#include "Shader.h"
#include "Input.h"


using namespace std;
using namespace DirectX;
using namespace SimpleMath;
using namespace UniDx;

D3D11_BUFFER_DESC vbDesc;

// シェーダー
Shader spriteShader;

// シェーダー側と共有する定数バッファ
struct ConstantBuffer
{
    Matrix world;
    Matrix view;
    Matrix projection;
};
ComPtr<ID3D11Buffer> constantBuffer;
static const int ConstantBufferSlot = 0;

// フォント描画用
std::unique_ptr<SpriteBatch> g_spriteBatch;
std::unique_ptr<SpriteFont>  g_spriteFont;


// １頂点の形式
struct VertexType
{
    Vector3 Pos;	// 座標
    Vector4 Color;  // 色
};

// 三角形を作るため、頂点を３つ作る
VertexType v[3] = {
    { {-0.5,-0.5,0.5}, {0,1,0,1} },
    { {-0.5,0.5,0.5}, {1,0,0,1 }},
    { {0.5,-0.5,0.5}, {0,0,1,1} }
};

static const float fov = 60.0f;
static const float nearClip = 0.1f;
static const float farClip = 1000.0f;
static const float aspect = 16.0f / 9.0f;


Matrix GetProjectionMatrix()
{
    return XMMatrixPerspectiveFovLH(XMConvertToRadians(fov), aspect, nearClip, farClip);
}

//   Initialize(HWND hWnd)
void PlayerLoop::Initialize(HWND hWnd)
{
    // Direct3Dインスタンス作成
    D3DManager::create();

    // Direct3D初期化
    D3DManager::getInstance()->Initialize(hWnd, 1280, 720);

    // 入力の初期化
    Input::initialize();

    // シェーダーコンパイル
    spriteShader.Compile(L"SpriteShader.hlsl");

    // フォント初期化
    g_spriteBatch = std::make_unique<SpriteBatch>(D3DManager::getInstance()->GetContext().Get());
    g_spriteFont = std::make_unique<SpriteFont>(D3DManager::getInstance()->GetDevice().Get(), L"M PLUS 1.spritefont");

    // 作成するバッファの仕様を決める    
    vbDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;	// デバイスにバインドするときの種類(頂点バッファ、インデックスバッファ、定数バッファなど)
    vbDesc.ByteWidth = sizeof(v);					// 作成するバッファのバイトサイズ
    vbDesc.MiscFlags = 0;							// その他のフラグ
    vbDesc.StructureByteStride = 0;					// 構造化バッファの場合、その構造体のサイズ
    vbDesc.Usage = D3D11_USAGE_DEFAULT;				// 作成するバッファの使用法
    vbDesc.CPUAccessFlags = 0;

    // フレームごとにGPUで共通利用する定数バッファ
    D3D11_BUFFER_DESC desc{};
    desc.ByteWidth = sizeof(ConstantBuffer);
    desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    desc.CPUAccessFlags = 0;
    desc.Usage = D3D11_USAGE_DEFAULT;
    D3DManager::getInstance()->GetDevice()->CreateBuffer(&desc, nullptr, constantBuffer.GetAddressOf());
}


// -----------------------------------------------------------------------------
// ゲーム全体のメインループ
// -----------------------------------------------------------------------------
int PlayerLoop::MainLoop()
{
    MSG msg;

    // メイン メッセージ ループ:
    while (true)
    {
        if (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE))
        {
            // Windowsのメッセージ処理
            // 終了メッセージがきた
            if (msg.message == WM_QUIT) {
                break;
            }
            else
            {
                TranslateMessage(&msg);
                DispatchMessage(&msg);
            }
        }

        // 画面を塗りつぶす
        D3DManager::getInstance()->Clear(0.35f, 0.55f, 0.9f, 1.0f);

        // 入力更新
        input();

        // 更新処理
        update();

        // 描画処理
        render();

        // UI描画
        renderUI();

        // バックバッファの内容を画面に表示
        D3DManager::getInstance()->Present();
    }

    // 終了処理
    finalize();

    return (int)msg.wParam;
}


// 入力更新
void PlayerLoop::input()
{
    Input::update();
}


//  更新処理
void PlayerLoop::update()
{
    Input::update();
    if(Input::GetKey(Keyboard::A))
    {
        v[0].Pos.x -= 0.01f;
        v[1].Pos.x -= 0.01f;
        v[2].Pos.x -= 0.01f;
    }
    if(Input::GetKey(Keyboard::D))
    {
        v[0].Pos.x += 0.01f;
        v[1].Pos.x += 0.01f;
        v[2].Pos.x += 0.01f;
    }
    if(Input::GetKey(Keyboard::W))
    {
        v[0].Pos.y += 0.01f;
        v[1].Pos.y += 0.01f;
        v[2].Pos.y += 0.01f;
    }
    if(Input::GetKey(Keyboard::S))
    {
        v[0].Pos.y -= 0.01f;
        v[1].Pos.y -= 0.01f;
        v[2].Pos.y -= 0.01f;
    }
    if(Input::GetKey(Keyboard::Up))
    {
        v[0].Pos.z += 0.01f;
        v[1].Pos.z += 0.01f;
        v[2].Pos.z += 0.01f;
    }
    if(Input::GetKey(Keyboard::Down))
    {
        v[0].Pos.z -= 0.01f;
        v[1].Pos.z -= 0.01f;
        v[2].Pos.z -= 0.01f;
    }
}


// 画面の描画処理
void PlayerLoop::render()
{
    // 定数バッファ
    ConstantBuffer cb{};
    cb.world = Matrix::Identity;
    cb.view = Matrix::Identity;
    cb.projection = Matrix::Identity;
    D3DManager::getInstance()->GetContext()->UpdateSubresource(constantBuffer.Get(), 0, nullptr, &cb, 0, 0);

    // 定数バッファ更新
    ID3D11Buffer* cbs[1] = { constantBuffer.Get() };
    D3DManager::getInstance()->GetContext()->VSSetConstantBuffers(ConstantBufferSlot, 1, cbs);
    D3DManager::getInstance()->GetContext()->PSSetConstantBuffers(ConstantBufferSlot, 1, cbs);

    // 頂点バッファの作成
    ComPtr<ID3D11Buffer> vb;
    D3D11_SUBRESOURCE_DATA initData = { &v[0], sizeof(v), 0 };	// 書き込むデータ
    D3DManager::getInstance()->GetDevice()->CreateBuffer(&vbDesc, &initData, &vb);

    // 頂点バッファを描画で使えるようにセットする
    UINT stride = sizeof(VertexType);
    UINT offset = 0;
    D3DManager::getInstance()->GetContext()->IASetVertexBuffers(0, 1, vb.GetAddressOf(), &stride, &offset);

    // プロミティブ・トポロジーをセット
    D3DManager::getInstance()->GetContext()->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);

    //-----------------------------
    // シェーダーをセット
    //-----------------------------
    spriteShader.SetToContext();

    //-----------------------------
    // 描画実行
    //-----------------------------
    // デバイスコンテキスト、上記のセットした内容で描画する
    D3DManager::getInstance()->GetContext()->Draw(3, 0);
}


// UIの描画処理
void PlayerLoop::renderUI()
{
    // 文字の描画
    g_spriteBatch->Begin();

    std::wstring str1 = std::to_wstring(v[0].Pos.z);
    std::wstring str2 = std::to_wstring(2);

    g_spriteFont->DrawString(g_spriteBatch.get(),
        str1.c_str(),
        DirectX::XMFLOAT2{ 100, 100 });
    g_spriteFont->DrawString(g_spriteBatch.get(),
        str2.c_str(),
        DirectX::XMFLOAT2{ 100, 150 });

    g_spriteBatch->End();
}


// 終了処理
void PlayerLoop::finalize()
{
    D3DManager::destroy();
}


