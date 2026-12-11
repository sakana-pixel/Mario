#include "InGameScene.h"
#include "ResultScene.h"
#include "../File/Sprite.h"
#include "../Input/InputManager.h"
#include <DxLib.h>

#include <cstring> // strlen 用
#include <cstdio>  // sprintf_s 用


ResultScene::ResultScene()
    : SceneBase()
    , marioSprite(nullptr)
    , nameMarioSprite(nullptr)
    , worldSprite(nullptr)
    , timeSprite(nullptr)
    , coinSprite(nullptr)
    , fontAlphaSprite(nullptr)
    , fontNumSprite(nullptr)
    , coin_count(0)
    , score(0)
    , time(0.0f)
    , font_handle(NULL)
    , blink_time(0.0f)
    , is_blink(true)
{
    // 処理なし
}

ResultScene::~ResultScene()
{
    // 処理なし
}

void ResultScene::Initialize()
{
    coin_count = InGameScene::coin_count;
    stock = InGameScene::stock;
    score = InGameScene::score;
    time = 10.0f;
    transition_timer = 0.0f;

    // 背景・マリオ・キノコ
    marioSprite = new DivSprite("Mario/mario.png", 9, 1);

    // UIアセット（AssetContainer経由で "assets/Images/" + "UI/..."）
    nameMarioSprite = new Sprite("UI/name_mario.png");
    worldSprite = new Sprite("UI/world.png");
    timeSprite = new Sprite("UI/time.png");
    coinSprite = new DivSprite("UI/uicoin.png", 4, 1);

    // フォント
    fontAlphaSprite = new DivSprite("UI/string.png", 26, 1);
    fontNumSprite = new DivSprite("UI/num.png", 15, 1);

}

void ResultScene::DrawStringCustom(int x, int y, const char* str, double scale, int charWidth) const
{
    if (!fontAlphaSprite || !fontNumSprite) return;

    int len = (int)strlen(str);

    for (int i = 0; i < len; i++)
    {
        char c = str[i];
        int drawX = x + (i * charWidth);
        int handle = -1;

        if (c >= 'A' && c <= 'Z')
        {
            handle = (*fontAlphaSprite)[c - 'A'];
        }
        else if (c >= 'a' && c <= 'z')
        {
            handle = (*fontAlphaSprite)[c - 'a'];
        }
        else if (c >= '0' && c <= '9')
        {
            handle = (*fontNumSprite)[c - '0'];
        }
        else if (c == '-') handle = (*fontNumSprite)[10];
        else if (c == 'x') handle = (*fontNumSprite)[11];
        else if (c == '!') handle = (*fontNumSprite)[12];
        else if (c == '.') handle = (*fontNumSprite)[14];

        if (handle != -1)
        {
            DrawRotaGraph(drawX, y, scale, 0.0, handle, TRUE);
        }
    }
}


eSceneType ResultScene::Update(float delta_second)
{
    // 残機がまだ残っている場合（タイトルからの開始時、またはミス後の再開時）
    if (InGameScene::stock > 0)
    {
        transition_timer += delta_second;

        // 2.5秒経過したら自動的にインゲーム画面へ遷移する
        if (transition_timer >= 2.5f)
        {
            return eSceneType::eInGame;
        }
    }

    // タイトル画面へ戻る操作（Rキー / STARTボタン）
    if (InputManager::GetKeyState(KEY_INPUT_R) == eInputState::ePressed ||
        InputManager::GetButtonState(XINPUT_BUTTON_START) == eInputState::ePressed)
    {
        // 次のプレイに備えて残機・スコア・コインを初期値にリセット
        InGameScene::stock = 3;
        InGameScene::score = 0;
        InGameScene::coin_count = 0;

        return eSceneType::eTitle;
    }

    // イベントがなければ現在のシーン（リザルト）を維持
    return GetNowSceneType();
}

/**

@brief 描画処理
@details 背景画像と、点滅するゲームオーバーテキストを画面に描画します。*/
void ResultScene::Draw() const
{
    // 1. タイトル背景描画
    DrawBox(0, 0, 1024, 768, GetColor(0, 0, 0), TRUE);

    // ==========================================
    // 2. 最上部ヘッダーUI（座標一括調整版）
    // ==========================================

    // MARIO & スコア (X: 200 -> 250, Y: 60/95 -> 30/60)
    if (nameMarioSprite && nameMarioSprite->GetHandle() != -1)
    {
        DrawRotaGraph(150, 30, 1.8, 0.0, nameMarioSprite->GetHandle(), TRUE);
    }

    // アニメーションコイン & コイン枚数 (X: 420/450 -> 420/450, Y: 95 -> 60)
    if (coinSprite && coinSprite->GetHandle() != -1)
    {
        DrawRotaGraph(380, 60, 1.8, 0.0, (*coinSprite)[0], TRUE);
    }

    // WORLD & ステージ (X: 650 -> 610, Y: 60/95 -> 30/60)
    if (worldSprite && worldSprite->GetHandle() != -1)
    {
        DrawRotaGraph(650, 30, 1.8, 0.0, worldSprite->GetHandle(), TRUE);
        DrawRotaGraph(412, 304, 1.8, 0.0, worldSprite->GetHandle(), TRUE);
    }
    DrawStringCustom(530, 304, "1-1");

    // TIME (X: 850 -> 760, Y: 60 -> 30)
    if (timeSprite && timeSprite->GetHandle() != -1)
    {
        DrawRotaGraph(850, 30, 1.8, 0.0, timeSprite->GetHandle(), TRUE);
    }
    //マリオ描画
    if (marioSprite && marioSprite->GetSize() > 0)
    {
        DrawRotaGraph(412, 384, 2.0, 0.0, (*marioSprite)[0], TRUE);
    }

    char buf[32];

    // ① コイン枚数（デフォルトの scale = 2.0, charWidth = 32 なので3引数でOK！）
    sprintf_s(buf, "x%02d", coin_count);
    DrawStringCustom(410, 65, buf);

    sprintf_s(buf, "x%01d", stock);
    DrawStringCustom(512, 384, buf, 3.0, 90);

    // ② スコア（拡大率だけ 1.93 に指定、間隔はデフォルトの 32）
    sprintf_s(buf, "%06d", score);
    DrawStringCustom(92, 59, buf, 1.93);

    // ③ ワールド表記（間隔だけ 40 に指定）
    DrawStringCustom(615, 60, "1-1", 2.0);

    // ④ ゲームオーバー / タイムアップ（拡大率 2.5、間隔 40）
    if (stock == 0 || time <= 0.0f)
    {
        DrawBox(312, 200, 1000, 600, GetColor(0, 0, 0), TRUE);

        const char* text = (stock == 0) ? "GAME OVER" : "TIME UP";
        DrawStringCustom(352, 384, text, 2.5, 40);
    }

}

void ResultScene::Finalize()
{
    // 必要に応じてDeleteFontToHandleなどの解放処理をここに記述
}

eSceneType ResultScene::GetNowSceneType() const
{
    return eSceneType::eResult;
}