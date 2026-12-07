#pragma once
#include <DxLib.h>
#include "../Actor.h"

/// <summary>
/// コインの状態を表す列挙型
/// </summary>
enum class CoinState
{
    Floating,   // ステージ上に浮いている（プレイヤーが触れると取得）
    Popping     // ハテナブロックから飛び出し中（当たり判定なし・頂点から落ちて消える）
};

/// <summary>
/// コインクラス
/// ステージ上に浮いているコインと、ハテナブロックから飛び出すコインの両方を管理します。
/// </summary>
class Coin : public Actor
{
private:
    // 移動・状態パラメータ
    CoinState state;    // 現在のコインの状態
    float vy;           // Y軸方向の移動速度（ブロックから飛び出す演出用）
    int width;          // 当たり判定および描画の幅
    int height;         // 当たり判定および描画の高さ
    float startY;       // 出現開始時のY座標（飛び出し演出の終了判定用）

    // 描画・アニメーション関連
    int imageHandle;    // 画像ハンドル（AssetContainerから取得）
    float animTimer;    // アニメーション切り替え用の経過時間タイマー
    int currentFrame;   // 現在表示中のアニメーションコマ番号 (0〜3)

public:
    Coin();
    virtual ~Coin() override = default;

    // Actor基底クラスからのオーバーライド関数
    virtual void Initialize() override;                         // 初期化処理
    virtual void Update(float delta_second) override;           // 更新処理（回転アニメーション・飛び出し演出）
    virtual void Draw(float camera_x) const override;                        // 描画処理
    virtual void OnHitCollisionEnter(Actor* actor) override;    // プレイヤーと衝突した際の取得処理
    virtual eActorTag GetActorTag() const override { return eActorTag::eCoin; } // アクター識別タグの取得

    // 固有の制御関数
    void Spawn(float startX, float startYPos);          // ステージ上に浮いているコインとして配置する
    void SpawnFromBlock(float startX, float startYPos); // ハテナブロックから飛び出すコインとして出現させる
    void Deactivate();                                  // コインを非アクティブ（消滅）状態にする
};