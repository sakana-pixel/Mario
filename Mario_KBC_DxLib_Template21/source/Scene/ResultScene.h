#pragma once

#include "SceneBase.h"

class Sprite;
class DivSprite;

class ResultScene : public SceneBase
{
private:

    // 背景・マリオ・キノコ
    DivSprite* marioSprite;

    // UI画像アセット
    Sprite* nameMarioSprite;
    Sprite* worldSprite;
    Sprite* timeSprite;
    DivSprite* coinSprite; // uicoin.png (4分割)

    // 文字フォントスプライト
    DivSprite* fontAlphaSprite;
    DivSprite* fontNumSprite;


    // === メンバ変数 ===
    int stock;
    int coin_count;
    int score;
    int font_handle;   ///< フォント描画用のハンドル
    float time;
    float blink_time;  ///< 点滅エフェクトの経過時間カウント
    bool is_blink;     ///< 現在文字を表示する（点滅のON/OFF）フラグ
    void DrawStringCustom(int x, int y, const char* str, double scale = 2.0, int charWidth = 32) const;
    float transition_timer = 0.0f; // 画面遷移用タイマー


public:
    // === コンストラクタ / デストラクタ ===
    ResultScene();
    virtual ~ResultScene();

public:
    // === シーン制御オーバーライド関数 ===

    virtual void Initialize() override;

    virtual eSceneType Update(float delta_second) override;
    virtual void Draw() const override;

    virtual void Finalize() override;

public:
    // === 情報取得関数 ===

    virtual eSceneType GetNowSceneType() const override;
};