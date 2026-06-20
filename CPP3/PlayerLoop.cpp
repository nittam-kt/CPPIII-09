#include <chrono>
#include <SimpleMath.h>
#include <SpriteFont.h>
#include <directxmath.h>

#include "PlayerLoop.h"
#include "D3DManager.h"
#include "Shader.h"
#include "Input.h"
#include "Cube.h"


using namespace std;
using namespace DirectX;
using namespace SimpleMath;
using namespace UniDx;

// 描画物
Cube cube;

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


static const float fov = 60.0f;
static const float nearClip = 0.1f;
static const float farClip = 1000.0f;
static const float aspect = 16.0f / 9.0f;

Vector3 position = Vector3::Zero;
Quaternion rotation = Quaternion::Identity;
Vector3 scale = Vector3::One;

float pitch = 0.0f;
float yaw = 0.0f;
float targetDistance = 1.0f;


Matrix GetProjectionMatrix()
{
    return XMMatrixPerspectiveFovLH(XMConvertToRadians(fov), aspect, nearClip, farClip);
}

Matrix GetWorldMatrix()
{
    Matrix S = XMMatrixScaling(scale.x, scale.y, scale.z);
    Matrix R = XMMatrixRotationQuaternion(rotation);
    Matrix T = XMMatrixTranslation(position.x, position.y, position.z);
    return S * R * T;
}

Matrix GetCameraMatrix()
{
    Matrix R = XMMatrixRotationRollPitchYaw(pitch, yaw, 0.0f);
    Matrix T = XMMatrixTranslation(0, 0, -targetDistance);
    Matrix cameraToWorld = T * R;

    XMVECTOR det;
    return XMMatrixInverse(&det, cameraToWorld);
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

    // フレームごとにGPUで共通利用する定数バッファ
    D3D11_BUFFER_DESC desc{};
    desc.ByteWidth = sizeof(ConstantBuffer);
    desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    desc.CPUAccessFlags = 0;
    desc.Usage = D3D11_USAGE_DEFAULT;
    D3DManager::getInstance()->GetDevice()->CreateBuffer(&desc, nullptr, constantBuffer.GetAddressOf());

    // 有効化
    cube.OnEnable();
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
        position.x -= 0.01f;
    }
    if(Input::GetKey(Keyboard::D))
    {
        position.x += 0.01f;
    }
    if(Input::GetKey(Keyboard::W))
    {
        position.y += 0.01f;
    }
    if(Input::GetKey(Keyboard::S))
    {
        position.y -= 0.01f;
    }
    if(Input::GetKey(Keyboard::Up))
    {
        position.z += 0.01f;
    }
    if(Input::GetKey(Keyboard::Down))
    {
        position.z -= 0.01f;
    }
    if(Input::GetKey(Keyboard::Q))
    {
        auto r = XMQuaternionRotationAxis(
            Vector3::Up, 0.01f);
        rotation *= r;
    }
    if(Input::GetKey(Keyboard::E))
    {
        auto r = XMQuaternionRotationAxis(
            Vector3::Up, -0.01f);
        rotation *= r;
    }
    if(Input::GetKey(Keyboard::Z))
    {
        scale = Vector3(scale.x + 0.1f, scale.y + 0.1f, scale.z + 0.1f);
    }
    if(Input::GetKey(Keyboard::X))
    {
        scale = Vector3(scale.x - 0.1f, scale.y - 0.1f, scale.z - 0.1f);
    }
    if(Input::GetKey(Keyboard::I))
    {
        pitch -= 0.01f;
    }
    if(Input::GetKey(Keyboard::K))
    {
        pitch += 0.01f;
    }
    if(Input::GetKey(Keyboard::J))
    {
        yaw += 0.01f;
    }
    if(Input::GetKey(Keyboard::L))
    {
        yaw -= 0.01f;
    }
}


// 画面の描画処理
void PlayerLoop::render()
{
    // 定数バッファ
    ConstantBuffer cb{};
    cb.world = GetWorldMatrix();
    cb.view = GetCameraMatrix();
    cb.projection = GetProjectionMatrix();
    D3DManager::getInstance()->GetContext()->UpdateSubresource(constantBuffer.Get(), 0, nullptr, &cb, 0, 0);

    // 定数バッファ更新
    ID3D11Buffer* cbs[1] = { constantBuffer.Get() };
    D3DManager::getInstance()->GetContext()->VSSetConstantBuffers(ConstantBufferSlot, 1, cbs);
    D3DManager::getInstance()->GetContext()->PSSetConstantBuffers(ConstantBufferSlot, 1, cbs);

    // シェーダーをセット
    spriteShader.SetToContext();

    // 描画
    cube.Render();
}


// UIの描画処理
void PlayerLoop::renderUI()
{
    // 文字の描画
    g_spriteBatch->Begin();

    std::wstring str1 = std::to_wstring(position.z);
    std::wstring str2 = std::to_wstring(position.x);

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


