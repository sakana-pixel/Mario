#pragma once

#include "SceneBase.h"

class Sprite;
class DivSprite;

class ResultScene : public SceneBase
{
private:

    // UI用スプライト
    Sprite* world_image;
    Sprite* time_image;


    // 分割スプライト
    DivSprite* mario_image;
    DivSprite* mario_stock;
    DivSprite* mario_name;
    DivSprite* stage_number;
    DivSprite* score_image;
    DivSprite* coin_image;


    // === メンバ変数 ===
    int stock;
    int coin_count;
    int score;
    int font_handle;   ///< フォント描画用のハンドル
    float blink_time;  ///< 点滅エフェクトの経過時間カウント
    bool is_blink;     ///< 現在文字を表示する（点滅のON/OFF）フラグ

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