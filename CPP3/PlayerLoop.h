/**
 * @file PlayerLoop.h
 * @brief フレームワーク全体のループ処理を行うクラス
 */
#pragma once

#include <windows.h>
#include <Keyboard.h>



/**
 * @brief フレームワーク全体のループ処理を行うクラス。
 */
class PlayerLoop
{
public:
    // インスタンスの取得
    static PlayerLoop* getInstance() { return instance_.get(); }

    // このクラスをインスタンスとして作成
    static void create()
    {
        instance_ = std::make_unique<PlayerLoop>();
    }

    // インスタンスの破棄
    static void destroy()
    {
        instance_.reset();
    }

    /**
     * @brief プレイヤーループの初期化。
     * @param CreateWindowW()で生成するウィンドウハンドル
     */
    virtual void Initialize(HWND hWnd);

    /// @brief ゲーム全体のメインループ
    virtual int MainLoop();

    void ProcessKeyboardMessage(UINT message, WPARAM wParam, LPARAM lParam)
    {
        DirectX::Keyboard::ProcessMessage(message, wParam, lParam);
    }

protected:
    virtual void input();
    virtual void update();
    virtual void render();
    virtual void renderUI();
    virtual void finalize();

private:
    static std::unique_ptr<PlayerLoop> instance_;
};

inline std::unique_ptr <PlayerLoop> PlayerLoop::instance_ = nullptr;


