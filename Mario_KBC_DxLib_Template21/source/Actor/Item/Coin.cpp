#include "Coin.h"
#include "../../File/AssetContainer.h"

// コンストラクタ：元の画像（UI/uicoin_1.png）の1コマサイズ 16x16 に合わせる
Coin::Coin()
    : Actor()
    , state(CoinState::Floating)
    , vy(0.0f)
    , width(16)
    , height(16)
    , startY(0.0f)
    , imageHandle(-1)
    , animTimer(0.0f)
    , currentFrame(0)
{
    radius = 16.0f;
}

void Coin::Initialize()
{
    // InGameScene と同じ存在するコイン画像パスを指定
    imageHandle = AssetContainer::Get()->GetImages("Item/coin.png");
}

// パターン1：ステージ上に浮いているコインとして配置
void Coin::Spawn(float startX, float startYPos)
{
    location.x = startX;
    location.y = startYPos;
    startY = startYPos;
    vy = 0.0f;

    state = CoinState::Floating;
    actor_state = eActorState::eActive;
}

// パターン2：ハテナブロックから飛び出すコインとして出現
void Coin::SpawnFromBlock(float startX, float startYPos)
{
    location.x = startX;
    location.y = startYPos;
    startY = startYPos;

    // 上方向に勢いよく飛び出す初速（ピクセル/秒）
    vy = -700.0f;

    state = CoinState::Popping;
    actor_state = eActorState::eActive;

    // ※ここでコイン取得数やスコアの加算、SE（効果音）の再生を行うと自然な挙動になります
}

void Coin::Update(float delta_second)
{
    if (actor_state != eActorState::eActive) return;

    // 回転アニメーション（飛び出し中は少し速く回転させるとマリオらしくなります）
    float animInterval = (state == CoinState::Popping) ? 0.04f : 0.10f;
    animTimer += delta_second;
    if (animTimer >= animInterval)
    {
        animTimer = 0.0f;
        currentFrame = (currentFrame + 1) % 4;
    }

    // ブロックから飛び出し中の物理挙動
    if (state == CoinState::Popping)
    {
        // 重力加速度を適用して放物線を描くように動かす
        float gravity = 1800.0f;
        vy += gravity * delta_second;
        location.y += vy * delta_second;

        // 落下中に元の出現位置（ブロックの位置）付近まで戻ってきたら消滅
        if (vy > 0.0f && location.y >= startY - (height * 0.5f))
        {
            Deactivate();
            DestroyActor(this);
        }
    }
}

void Coin::Draw(float camera_x) const
{
    if (actor_state != eActorState::eActive || imageHandle == -1) return;

    // 画面上に表示するコインの大きさ（ブロック1マスが約55pxなので、40x40くらいがちょうど良いサイズです）
    const int drawSize = 40;

    int x1 = static_cast<int>(location.x - camera_x);
    int y1 = static_cast<int>(location.y);

    // 画像全体のサイズを取得し、1枚絵か複数コマ（スプライトシート）かを自動判別する
    int texW = 0, texH = 0;
    GetGraphSize(imageHandle, &texW, &texH);

    if (texW > texH && texH > 0)
    {
        // 横並びの複数コマ画像（1コマの幅＝高さとみなして切り抜き描画）
        int frameCount = texW / texH;
        int frame = (frameCount > 0) ? (currentFrame % frameCount) : 0;

        DrawRectExtendGraph(
            x1, y1,                                     // 描画先の左上座標
            x1 + drawSize, y1 + drawSize,               // 描画先の右下座標
            frame * texH, 0,                            // 画像内の切り抜き開始座標 (X, Y)
            texH, texH,                                 // 切り抜く元サイズ
            imageHandle, TRUE
        );
    }
    else
    {
        // 1枚絵（アニメーションなし）の場合はそのまま全体を描画
        DrawExtendGraph(x1, y1, x1 + drawSize, y1 + drawSize, imageHandle, TRUE);
    }
}

void Coin::OnHitCollisionEnter(Actor* actor)
{
    if (!actor) return;

    // ブロックから飛び出し中のコインは、すでに取得済み演出なので当たり判定を無視する
    if (state == CoinState::Popping) return;

    // 浮いているコインにプレイヤーが触れたら取得して消滅
    if (actor->GetActorTag() == eActorTag::ePlayer)
    {
        // ※ここでコイン取得数やスコアの加算、SE（効果音）の再生を行う

        Deactivate();
        DestroyActor(this);
    }
}

void Coin::Deactivate()
{
    actor_state = eActorState::eDead;
}