#include"InGameScene.h"
#include"../File/AssetContainer.h"
#include"../File/StageData.h"
#include"../Input/InputManager.h"
#include"../Actor/Actor.h"

#include"../Actor/Character/Mario.h"
#include"../Actor/Character/Enemy/kuribo-.h"
#include"../Actor/Character/Enemy/nokonoko.h"
#include"../Actor/Item/OneUpMushroom.h"
#include"../Actor/Item/FireFlower.h"
#include"../Actor/Item/Mushroom.h"
#include"../Actor/Item/SuperStar.h"
#include"../Actor/Item/Coin.h"
#include"../Actor/Item/FireBall.h"

#include <DxLib.h>
#include <fstream>
#include <sstream>
#include <cstring> // strlen 用
#include <cstdio>  // sprintf_s 用
#include <cmath>

int InGameScene::stock = 3;
int InGameScene::score = 0;
int InGameScene::coin_count = 0;

InGameScene::InGameScene()
    :SceneBase()
    , player(nullptr)
    , enemy(nullptr)
    , font_handle(NULL)
    , camera_x(0.0f)
    , floor(-1)
    , hatena(nullptr)
    , block(-1)
    , hard_block(-1)
    , dokan_lu(-1)
    , dokan_ru(-1)
    , dokan_ld(-1)
    , dokan_rd(-1)
    , pole(-1)
    , pole_top(-1)
    , flag(-1)
    , fort(-1)
    , cloud0(-1), cloud1(-1), cloud2(-1), cloud3(-1), cloud4(-1), cloud5(-1)
    , ha0(-1), ha1(-1), ha2(-1)
    , Mt0(-1), Mt1(-1), Mt2(-1), Mt3(-1), Mt4(-1), Mt5(-1)
    , sky(-1)
    , is_underground(false)
    , animation_time(0)
    , animation_num(0)
    , nameMarioSprite(nullptr)
    , worldSprite(nullptr)
    , timeSprite(nullptr)
    , coinSprite(nullptr)
    , fontAlphaSprite(nullptr)
    , fontNumSprite(nullptr)
    , firework_handle(nullptr)
    , disp_timer(0.0f)
    , is_disp(true)
    , coinAnimFrame(0)
    , coinCurrentFrame(0)
    , num(nullptr)
    , time_limit(401.0f)// 制限時間の初期値（400秒などステージに合わせて設定）
    , is_time_up(false)
    , coin_se_handle(-1)
{

}

InGameScene::~InGameScene()
{
    Finalize();
}

void InGameScene::Initialize()
{
    //画像アセット読み込み
    floor = AssetContainer::Get()->GetImages("Block/floor.png");
    block = AssetContainer::Get()->GetImages("Block/block.png");
    hard_block = AssetContainer::Get()->GetImages("Block/kai_block.png");
    under_floor = AssetContainer::Get()->GetImages("Block/tika_floor.png");
    under_block = AssetContainer::Get()->GetImages("Block/blackblock.png");
    kara_block = AssetContainer::Get()->GetImages("Block/kara_block.png");

    dokan_lu = AssetContainer::Get()->GetImages("dokan_left_up.png");
    dokan_ru = AssetContainer::Get()->GetImages("dokan_right_up.png");
    dokan_ld = AssetContainer::Get()->GetImages("dokan_left_down.png");
    dokan_rd = AssetContainer::Get()->GetImages("dokan_right_down.png");
    yokodokan_up = AssetContainer::Get()->GetImages("yokodokan_left_up.png");
    yokodokan_down = AssetContainer::Get()->GetImages("yokodokan_left_down.png");
    yokodokan_fork_up = AssetContainer::Get()->GetImages("yokodokan_right_up.png");
    yokodokan_fork_down = AssetContainer::Get()->GetImages("yokodokan_right_down.png");
    yokodokan_pipe_up = AssetContainer::Get()->GetImages("yokodokan_middle_up.png");
    yokodokan_pipe_down = AssetContainer::Get()->GetImages("yokodokan_middle_down.png");

    pole = AssetContainer::Get()->GetImages("pole_down.png");
    pole_top = AssetContainer::Get()->GetImages("pole.png");
    flag = AssetContainer::Get()->GetImages("flag.png");
    fort = AssetContainer::Get()->GetImages("siro1.png");
    fort_flag_handle = AssetContainer::Get()->GetImages("flag_siro.png");
    is_fort_flag_active = false;

    hatena = new DivSprite("Block/hatena.png", 4, 1);
    //coin = new DivSprite("UI/uicoin_1.png", 4, 1);
    coin = new DivSprite("Item/mukidasitika_coin.png", 4, 1);
    firework_handle = new DivSprite("bakuha.png", 3, 1);

    cloud0 = AssetContainer::Get()->GetImages("cloud1.png");
    cloud1 = AssetContainer::Get()->GetImages("cloud2.png");
    cloud2 = AssetContainer::Get()->GetImages("cloud3.png");
    cloud3 = AssetContainer::Get()->GetImages("cloud4.png");
    cloud4 = AssetContainer::Get()->GetImages("cloud5.png");
    cloud5 = AssetContainer::Get()->GetImages("cloud6.png");

    ha0 = AssetContainer::Get()->GetImages("ha0.png");
    ha1 = AssetContainer::Get()->GetImages("ha1.png");
    ha2 = AssetContainer::Get()->GetImages("ha2.png");

    Mt0 = AssetContainer::Get()->GetImages("mountain_left.png");
    Mt1 = AssetContainer::Get()->GetImages("mountain_right.png");
    Mt2 = AssetContainer::Get()->GetImages("mountain_surface.png");
    Mt3 = AssetContainer::Get()->GetImages("mountain_surface1.png");
    Mt4 = AssetContainer::Get()->GetImages("mountain_surface2.png");
    Mt5 = AssetContainer::Get()->GetImages("mountain_up.png");

    sky = AssetContainer::Get()->GetImages("sora.png");

    block_piece = AssetContainer::Get()->GetImages("Block/bloak_1.png");

    // UIアセット（AssetContainer経由で "assets/Images/" + "UI/..."）
    nameMarioSprite = new Sprite("UI/name_mario.png");
    worldSprite = new Sprite("UI/world.png");
    timeSprite = new Sprite("UI/time.png");
    topSprite = new Sprite("UI/top.png");
    coinSprite = new DivSprite("UI/uicoin.png", 4, 1);

    // フォント
    fontAlphaSprite = new DivSprite("UI/string.png", 26, 1);
    fontNumSprite = new DivSprite("UI/num.png", 15, 1);
    num = new DivSprite("UI/num.png", 15, 1);

    //ステージデータの初期化とCSV読み込み
    StageData::Get();
    is_underground = false;
    LoadBackgroundData();
    LoadStageData("assets/data/mario_stage_2d_array.csv");

    player = new Mario();
    player->Initialize();
    owned_actors.push_back(player);

   

    // 効果音の読み込み（例：assets/Sounds/coin.wav など）
    coin_se_handle = LoadSoundMem("assets/Sounds/SE_CoinPickUp.wav");
    bgm_handle = AssetContainer::Get()->GetSound("BGM_MarioGround.wav");// BGMハンドル保持用
    PlaySoundMem(bgm_handle, DX_PLAYTYPE_LOOP);//BGMループ再生
    se_1up_handle = AssetContainer::Get()->GetSound("SE_1Up.wav");                   // 1UP（残機増加）SEのハンドル
    se_6consecutivefireworks_handle = AssetContainer::Get()->GetSound("SE_6ConsecutiveFireworks.wav"); // 6連続花火SEのハンドル
    se_block_handle = AssetContainer::Get()->GetSound("SE_Block.wav");                 // ブロックを叩いた時のSEのハンドル
    se_blockbreak_handle = AssetContainer::Get()->GetSound("SE_BlockBreak.wav");            // ブロック破壊SEのハンドル
    se_death_handle = AssetContainer::Get()->GetSound("SE_Death.wav");                 // プレイヤー死亡（ミス）SEのハンドル
    se_degeneration_handle = AssetContainer::Get()->GetSound("SE_Degeneration.wav");          // パワーダウン（縮む）SEのハンドル
    se_fireball_handle = AssetContainer::Get()->GetSound("SE_FireBall.wav");              // ファイアボール発射SEのハンドル
    se_gameover_handle = AssetContainer::Get()->GetSound("SE_GameOver.wav");              // ゲームオーバーSEのハンドル
    se_goal_handle = AssetContainer::Get()->GetSound("SE_Goal.wav");                  // ステージクリア（ゴール）SEのハンドル
    se_hitpipe_handle = AssetContainer::Get()->GetSound("SE_HitPipe.wav");               // 土管接触（壁当たり）SEのハンドル
    se_itemappearance_handle = AssetContainer::Get()->GetSound("SE_ItemAppearance.wav");        // アイテム出現SEのハンドル
    se_kick_handle = AssetContainer::Get()->GetSound("SE_Kick.wav");                  // 甲羅などを蹴った時のSEのハンドル
    se_minijump_handle = AssetContainer::Get()->GetSound("SE_MiniJump.wav");              // ちびマリオのジャンプSEのハンドル
    se_pipeln_handle = AssetContainer::Get()->GetSound("SE_PipeIn.wav");                // 土管に入る時のSEのハンドル
    se_poletouch_handle = AssetContainer::Get()->GetSound("SE_PoleTouch.wav");             // ゴールポールに掴まった時のSEのハンドル
    se_powerup_handle = AssetContainer::Get()->GetSound("SE_PowerUp.wav");               // パワーアップ（キノコ・フラワー取得）SEのハンドル
    se_star_handle = AssetContainer::Get()->GetSound("SE_Star.wav");                  // スターのBGM・SEのハンドル
    se_stepon_handle = AssetContainer::Get()->GetSound("SE_StepOn.wav");                // 敵を踏みつけた時のSEのハンドル
    se_superjump_handle = AssetContainer::Get()->GetSound("SE_SuperJump.wav");             // スーパー（デカ）マリオのジャンプSEのハンドル
    se_touch_handle = AssetContainer::Get()->GetSound("SE_Touch.wav");// 接触・決定など汎用タッチSEのハンドル

}

eSceneType InGameScene::Update(float delta_second)
{
    PlayUpdate(delta_second);

    // ゴール演出完了後（お城の旗が上がりきったあと）にタイトル画面へ遷移
    if (state == eGameState::eResult)
    {
        // 次のプレイに備えて残機・スコア・コインを初期値にリセット
        stock = 3;
        score = 0;
        coin_count = 0;

        return eSceneType::eTitle;
    }

    // コインのパラパラアニメーション更新
    coinAnimFrame++;
    if (coinAnimFrame >= 12) // 回転スピード調整
    {
        coinAnimFrame = 0;
        coinCurrentFrame = (coinCurrentFrame + 1) % 4;
    }

    // 決定操作（キーボードのP、またはコントローラーのSTARTボタン）を検知
    if (InputManager::GetKeyState(KEY_INPUT_P) == eInputState::ePressed ||
        InputManager::GetButtonState(XINPUT_BUTTON_START) == eInputState::ePressed)
    {
        return eSceneType::eResult;
    }

    // ゴール演出中は制限時間を減らさない（重複していた2回目の減算を削除）
    if (player == nullptr || !player->IsGoal())
    {
        time_limit -= delta_second * 0.5f;

        if (time_limit <= 0.0f)
        {
            time_limit = 0.0f;
            is_time_up = true;
            return eSceneType::eResult;
        }
    }

    // マリオの死亡アニメーションが終わったらストックを減らして画面遷移
    if (player != nullptr && player->IsDead())
    {
        stock--;
        return eSceneType::eResult;
    }

    Vector2 coinPos;
    if (player != nullptr && player->ConsumeHatenaHit(coinPos))
    {

        const float draw_chip_size = 768.0f / 14.0f;

        int gx = static_cast<int>((coinPos.x + draw_chip_size * 0.25f) / draw_chip_size);
        int gy = static_cast<int>((coinPos.y + draw_chip_size * 0.25f) / draw_chip_size);

        float spawnX = (gx + 0.5f) * draw_chip_size;
        float spawnY = (gy + 0.5f) * draw_chip_size;

        if (gx == 21)
        {
            Mushroom* item = new Mushroom();
            item->Initialize();
            item->Spawn(spawnX, spawnY);
            owned_actors.push_back(item);
            score += 200;
        }
        else if (gx == 64)
        {
            OneUpMushroom* item = new OneUpMushroom();
            item->Initialize();
            item->Spawn(spawnX, spawnY);
            owned_actors.push_back(item);
            score += 200;
        }
        else if (gx == 78 || gx == 109)
        {
            FireFlower* item = new FireFlower();
            item->Initialize();
            item->Spawn(spawnX, spawnY);
            owned_actors.push_back(item);
            score += 200;
        }
        else if (gx == 100)
        {
            SuperStar* item = new SuperStar();
            item->Initialize();
            item->Spawn(spawnX, spawnY);
            owned_actors.push_back(item);
            score += 200;
        }
        else
        {
            Coin* spawnCoin = new Coin();
            spawnCoin->Initialize();
            spawnCoin->SpawnFromBlock(coinPos.x, coinPos.y);
            owned_actors.push_back(spawnCoin);

            coin_count++;
            score += 200;
            PlaySoundMem(coin_se_handle, DX_PLAYTYPE_BACK);
        }
    }

    Vector2 breakPos;
    if (player != nullptr && player->ConsumeBlockBreak(breakPos))
    {
        //4方向に飛び散らせる
        const float offset = 12.0f;
        block_pieces.push_back({ Vector2(breakPos.x - offset,breakPos.y - offset),Vector2(-140.0f,-480.0f),0.0,-8.0 });
        block_pieces.push_back({ Vector2(breakPos.x - offset,breakPos.y - offset),Vector2(140.0f,-480.0f),0.0,8.0 });
        block_pieces.push_back({ Vector2(breakPos.x - offset,breakPos.y - offset),Vector2(-110.0f,-320.0f),0.0,-8.0 });
        block_pieces.push_back({ Vector2(breakPos.x - offset,breakPos.y - offset),Vector2(110.0f,-320.0f),0.0,8.0 });
    }

    Vector2 firePos;
    bool fireLeft = false;
    if (player != nullptr && player->ConsumeFireBall(firePos, fireLeft))
    {
        // 画面上のファイヤーボール数を数える（本家仕様：同時に2発まで）
        int fireball_count = 0;
        for (Actor* a : owned_actors)
        {
            if (a && a->GetActorTag() == eActorTag::eFireBall && a->GetActorState() != eActorState::eDead)
            {
                fireball_count++;
            }
        }

        if (fireball_count < 2)
        {
            FireBall* fb = new FireBall();
            fb->Initialize();
            fb->Spawn(firePos.x, firePos.y, fireLeft);
            owned_actors.push_back(fb);
        }
    }

    // 地下などのマップ上のコイン（ePanelID::eCoin）を取ったときの処理
    if (player != nullptr)
    {
        int got_coins = player->ConsumeCollectedCoins();
        if (got_coins > 0)
        {
            coin_count += got_coins;        // コインのカウントを増やす
            score += 200 * got_coins;       // スコアを加算（1枚あたり200点）

            // 100枚たまったら1UPする処理
            if (coin_count >= 100)
            {
                coin_count -= 100;
                stock++;
                if (se_1up_handle != -1)
                {
                    PlaySoundMem(se_1up_handle, DX_PLAYTYPE_BACK);
                }
            }

            // コイン獲得SEを再生
            if (coin_se_handle != -1)
            {
                PlaySoundMem(coin_se_handle, DX_PLAYTYPE_BACK);
            }
        }
    }

    // イベントがなければ現在のシーン（インゲーム）を維持
    return GetNowSceneType();
}


void InGameScene::DrawStringCustom(int x, int y, const char* str, double scale, int charWidth) const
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

void InGameScene::Draw() const
{
    const float draw_chip_size = 768.0f / 14.0f;

    if (!is_underground)
    {
        //全体を空画像で埋めつくす
        if (sky != -1)
        {
            for (int y = 0; y < 14; ++y)
            {
                for (int x = 0; x <= static_cast<int>(1024.0f / draw_chip_size) + 1; ++x)
                {
                    int x1 = static_cast<int>(x * draw_chip_size);
                    int y1 = static_cast<int>(y * draw_chip_size);
                    int x2 = static_cast<int>((x + 1) * draw_chip_size);
                    int y2 = static_cast<int>((y + 1) * draw_chip_size);
                    DrawExtendGraph(x1, y1, x2, y2, sky, TRUE);
                }
            }
        }

        //先に背景を描画する
        for (size_t y = 0; y < bg_data.size(); ++y)
        {
            for (size_t x = 0; x < bg_data[y].size(); ++x)
            {
                const std::string& cell = bg_data[y][x];
                if (cell == "0" || cell.empty())
                {
                    continue;
                }

                //背景描画の座標設定（camera_x を引く）
                int x1 = static_cast<int>(x * draw_chip_size - camera_x);
                int y1 = static_cast<int>(y * draw_chip_size);
                int x2 = static_cast<int>((x + 1) * draw_chip_size - camera_x);
                int y2 = static_cast<int>((y + 1) * draw_chip_size);

                // 画面外のタイルは描画をスキップ（処理負荷の軽減）
                if (x2 < 0 || x1 > 1024) continue;

                int handle = -1;

                if (cell == "z")
                {
                    handle = cloud0;
                }
                else if (cell == "h")
                {
                    handle = cloud1;
                }
                else if (cell == "i")
                {
                    handle = cloud2;
                }
                else if (cell == "j")
                {
                    handle = cloud3;
                }
                else if (cell == "k")
                {
                    handle = cloud4;
                }
                else if (cell == "l")
                {
                    handle = cloud5;
                }
                else if (cell == "x")
                {
                    handle = ha1;
                }
                else if (cell == "a")
                {
                    handle = ha0;
                }
                else if (cell == "b")
                {
                    handle = ha2;
                }
                else if (cell == "y")
                {
                    handle = Mt2;
                }
                else if (cell == "c")
                {
                    handle = Mt0;
                }
                else if (cell == "d")
                {
                    handle = Mt1;
                }
                else if (cell == "e")
                {
                    handle = Mt5;
                }
                else if (cell == "f")
                {
                    handle = Mt3;
                }
                else if (cell == "g")
                {
                    handle = Mt4;
                }


                if (handle != -1)
                {
                    DrawExtendGraph(x1, y1, x2, y2, handle, TRUE);
                }
            }
        }
    }
    // アイテム・飛び出しコインの描画（ステージより奥に描画する）
    for (Actor* actor : owned_actors)
    {
        if (!actor) continue;
        eActorTag tag = actor->GetActorTag();
        if (tag == eActorTag::eItem_Mushroom ||
            tag == eActorTag::eItem_FireFlower ||
            tag == eActorTag::eItem_SuperStar ||
            tag == eActorTag::eItem_OneUpMushroom ||
            dynamic_cast<Coin*>(actor) != nullptr)
        {
            actor->Draw(camera_x);
        }
    }

    // お城から出るクリア旗の描画（ステージ描画より先に書くことでお城の屋根の裏から出てくる）
    if (is_fort_flag_active)
    {
        int draw_flag = (fort_flag_handle != -1) ? fort_flag_handle : flag;
        if (draw_flag != -1)
        {
            int half_chip = static_cast<int>(draw_chip_size * 0.5f);
            int fx1 = static_cast<int>(fort_flag_pos.x - camera_x) - half_chip;
            int fy1 = static_cast<int>(fort_flag_pos.y);
            int fx2 = fx1 + static_cast<int>(draw_chip_size);
            int fy2 = fy1 + static_cast<int>(draw_chip_size);

            DrawExtendGraph(fx1, fy1, fx2, fy2, draw_flag, TRUE);
        }
    }

    //ステージを描画する
    const auto& stage_map = StageData::Get()->GetAll();
    for (size_t y = 0; y < stage_map.size(); ++y)
    {
        for (size_t x = 0; x < stage_map[y].size(); ++x)
        {
            ePanelID id = stage_map[y][x];
            if (id == ePanelID::eNone || id == ePanelID::eFlag)
            {
                continue;
            }

            //ステージ描画の座標設定（camera_x を引く）
            int x1 = static_cast<int>(x * draw_chip_size - camera_x);
            int y1 = static_cast<int>(y * draw_chip_size);
            int x2 = static_cast<int>((x + 1) * draw_chip_size - camera_x);
            int y2 = static_cast<int>((y + 1) * draw_chip_size);

            //城画像の場合は5*5マス分のサイズに描画領域を広げる
            if (id == ePanelID::eFort)
            {
                int fort_scale = static_cast<int>(StageData::FORT_CHIP_SIZE / StageData::CHIP_SIZE);
                x2 = static_cast<int>((x + fort_scale) * draw_chip_size - camera_x);
                y2 = static_cast<int>((y + fort_scale) * draw_chip_size);
            }


            // 画面外のタイルは描画をスキップ
            if (x2 < 0 || x1 > 1024) continue;


            int Stage_handle = -1;

            switch (id)
            {
            case ePanelID::eWall:
                Stage_handle = floor;
                break;

            case ePanelID::eBlock:
                Stage_handle = block;
                break;

            case ePanelID::eHatena:
                Stage_handle = (*hatena)[animation_num];
                break;

            case ePanelID::eHardBlock:
                Stage_handle = hard_block;
                break;

            case ePanelID::eHiddenBlock:
                Stage_handle = -1;
                break;

            case ePanelID::ekaraBlock:
                Stage_handle = kara_block;
                break;

            case ePanelID::eDokan_a:
                Stage_handle = dokan_lu;
                break;

            case ePanelID::eDokan_b:
                Stage_handle = dokan_ru;
                break;

            case ePanelID::eDokan_c:
                Stage_handle = dokan_ld;
                break;

            case ePanelID::eDokan_d:
                Stage_handle = dokan_rd;
                break;

            case ePanelID::ePole:
                Stage_handle = pole;
                break;

            case ePanelID::eFort:
                Stage_handle = fort;
                break;

            case ePanelID::ePoleTop:
                Stage_handle = pole_top;
                break;

            case ePanelID::eCoin:
                Stage_handle = (*coin)[animation_num];
                break;

            case ePanelID::eUnderWall:
                Stage_handle = under_floor;
                break;

            case ePanelID::eUnderBlock:
                Stage_handle = under_block;
                break;

            case ePanelID::eYokoDokan_up:
                Stage_handle = yokodokan_up;
                break;

            case ePanelID::eYokoDokan_down:
                Stage_handle = yokodokan_down;
                break;

            case ePanelID::eYokoDokan_fork_up:
                Stage_handle = yokodokan_fork_up;
                break;

            case ePanelID::eYokoDokan_fork_down:
                Stage_handle = yokodokan_fork_down;
                break;

            case ePanelID::ePipe_up:
                Stage_handle = yokodokan_pipe_up;
                break;

            case ePanelID::ePipe_down:
                Stage_handle = yokodokan_pipe_down;
                break;
            case ePanelID::ekara_block:
                Stage_handle = kara_block;
                break;

            case ePanelID::eSky:
                Stage_handle = sky;
                break;

            default:
                Stage_handle = floor;
                break;
            }

            if (Stage_handle != -1)
            {
                DrawExtendGraph(x1, y1, x2, y2, Stage_handle, TRUE);
            }

        }
    }

    for (size_t y = 0; y < stage_map.size(); ++y)
    {
        for (size_t x = 0; x < stage_map[y].size(); ++x)
        {
            if (stage_map[y][x] == ePanelID::eFlag && flag != -1)
            {
                int half_chip = static_cast<int>(draw_chip_size * 0.5f);
                int x1 = static_cast<int>(x * draw_chip_size - camera_x) + half_chip;
                int y1 = static_cast<int>(y * draw_chip_size);
                int x2 = static_cast<int>((x + 1) * draw_chip_size - camera_x) + half_chip;
                int y2 = static_cast<int>((y + 1) * draw_chip_size);

                if (x2 < 0 || x1>1024)
                {
                    continue;
                }

                DrawExtendGraph(x1, y1, x2, y2, flag, TRUE);
            }
        }
    }

    //キャラクターの描画（camera_x を渡す）
    for (Actor* actor : owned_actors)
    {
        if (!actor) continue;
        eActorTag tag = actor->GetActorTag();
        if (tag == eActorTag::eItem_Mushroom ||
            tag == eActorTag::eItem_FireFlower ||
            tag == eActorTag::eItem_SuperStar ||
            tag == eActorTag::eItem_OneUpMushroom ||
            dynamic_cast<Coin*>(actor) != nullptr)
        {
            continue; // すでにステージより奥に描画済みなのでスキップ
        }
        actor->Draw(camera_x);
    }

    //ブロックの破片描画
    if (block_piece != -1)
    {
        for (const auto& piece : block_pieces)
        {
            int drawX = static_cast<int>(piece.pos.x - camera_x);
            int drawY = static_cast<int>(piece.pos.y);
            DrawRotaGraph(drawX, drawY, 2.0, piece.angle, block_piece, TRUE);
        }
    }

    // MARIO & スコア (X: 200 -> 250, Y: 60/95 -> 30/60)
    if (nameMarioSprite && nameMarioSprite->GetHandle() != -1)
    {
        DrawRotaGraph(150, 30, 1.8, 0.0, nameMarioSprite->GetHandle(), TRUE);
    }
    //DrawStringCustom(93, 60, "000000");

    // アニメーションコイン & コイン枚数 (X: 420/450 -> 420/450, Y: 95 -> 60)
    if (coinSprite && coinSprite->GetSize() > 0)
    {
        DrawRotaGraph(380, 60, 1.8, 0.0, (*coinSprite)[coinCurrentFrame], TRUE);
    }

    // WORLD & ステージ (X: 650 -> 610, Y: 60/95 -> 30/60)
    if (worldSprite && worldSprite->GetHandle() != -1)
    {
        DrawRotaGraph(650, 30, 1.8, 0.0, worldSprite->GetHandle(), TRUE);
    }
    //DrawStringCustom(615, 60, "1-1");

    // TIME (X: 850 -> 760, Y: 60 -> 30)
    if (timeSprite && timeSprite->GetHandle() != -1)
    {
        DrawRotaGraph(850, 30, 1.8, 0.0, timeSprite->GetHandle(), TRUE);
    }

    char buf[32];

    int display_time = (int)time_limit; // 整数に変換
    sprintf_s(buf, "%03d", display_time); // 3桁ゼロ埋め文字列にする（例: 400 → "400"、5 → "005"）
    DrawStringCustom(930, 30, buf, 2.0);  // まとめて1回で描画！

    // ① コイン枚数（デフォルトの scale = 2.0, charWidth = 32 なので3引数でOK！）
    sprintf_s(buf, "x%02d", coin_count);
    DrawStringCustom(410, 65, buf);

    // ② スコア（拡大率だけ 1.93 に指定、間隔はデフォルトの 32）
    sprintf_s(buf, "%06d", score);
    DrawStringCustom(92, 59, buf, 1.93);

    // ③ ワールド表記（間隔だけ 40 に指定）
    DrawStringCustom(615, 60, "1-1", 2.0);

    if (player != nullptr)
    {
        int player_gx = static_cast<int>(player->GetLocation().x / draw_chip_size);
        sprintf_s(buf, "GX:%d", player_gx);
        DrawStringCustom(20, 100, buf, 2.0);
    }

    // 花火の描画（3コマアニメーション）
    if (is_firework_active)
    {
        int cx = static_cast<int>(firework_pos.x - camera_x);
        int cy = static_cast<int>(firework_pos.y);

        if (firework_handle != nullptr)
        {
            // 0.45秒を3コマ（0, 1, 2）に均等割り当て
            int frame = static_cast<int>((firework_anim_timer / 0.45f) * 3.0f);
            if (frame < 0) frame = 0;
            if (frame > 2) frame = 2;

            // 画像サイズに合わせて拡大率（scale）を調整してください（例: 2.0 〜 3.0）
            double scale = 2.5;
            DrawRotaGraph(cx, cy, scale, 0.0, (*firework_handle)[frame], TRUE);
        }
        else
        {
            // 画像が読み込まれていない場合のバックアップ描画
            float progress = firework_anim_timer / 0.45f;
            int radius = static_cast<int>(10 + progress * 45);
            unsigned int color = (static_cast<int>(firework_anim_timer * 20) % 2 == 0)
                ? GetColor(255, 220, 80)
                : GetColor(255, 100, 80);

            for (int i = 0; i < 8; i++)
            {
                double angle = i * (3.14159265 / 4.0);
                int px = cx + static_cast<int>(std::cos(angle) * radius);
                int py = cy + static_cast<int>(std::sin(angle) * radius);
                DrawBox(px - 4, py - 4, px + 4, py + 4, color, TRUE);
            }


        }
    }

}

void InGameScene::Finalize()
{
    //アクタを解放する
    for (auto actor : owned_actors)
    {
        delete actor;
    }
    owned_actors.clear();

    if (hatena)
    {
        delete hatena;
        hatena = nullptr;
    }

    if (coin_se_handle != -1)
    {
        DeleteSoundMem(coin_se_handle);
        coin_se_handle = -1;
    }

    if (coin)
    {
        delete coin;
        coin = nullptr;
    }

    if (bgm_handle != -1)
    {
        StopSoundMem(bgm_handle);
    }
    if (se_1up_handle != -1)
    {
        StopSoundMem(se_1up_handle);
    }
    if (se_6consecutivefireworks_handle != -1)
    {
        StopSoundMem(se_6consecutivefireworks_handle);
    }
    if (se_block_handle != -1)
    {
        StopSoundMem(se_block_handle);
    }
    if (se_blockbreak_handle != -1)
    {
        StopSoundMem(se_blockbreak_handle);
    }
    if (se_death_handle != -1)
    {
        StopSoundMem(se_death_handle);
    }
    if (se_degeneration_handle != -1)
    {
        StopSoundMem(se_degeneration_handle);
    }
    if (se_fireball_handle != -1)
    {
        StopSoundMem(se_fireball_handle);
    }
    if (se_gameover_handle != -1)
    {
        StopSoundMem(se_gameover_handle);
    }
    if (se_goal_handle != -1)
    {
        StopSoundMem(se_goal_handle);
    }
    if (se_hitpipe_handle != -1)
    {
        StopSoundMem(se_hitpipe_handle);
    }
    if (se_itemappearance_handle != -1)
    {
        StopSoundMem(se_itemappearance_handle);
    }
    if (se_kick_handle != -1)
    {
        StopSoundMem(se_kick_handle);
    }
    if (se_minijump_handle != -1)
    {
        StopSoundMem(se_minijump_handle);
    }
    if (se_pipeln_handle != -1)
    {
        StopSoundMem(se_pipeln_handle);
    }
    if (se_poletouch_handle != -1)
    {
        StopSoundMem(se_poletouch_handle);
    }
    if (se_powerup_handle != -1)
    {
        StopSoundMem(se_powerup_handle);
    }
    if (se_star_handle != -1)
    {
        StopSoundMem(se_star_handle);
    }
    if (se_stepon_handle != -1)
    {
        StopSoundMem(se_stepon_handle);
    }
    if (se_superjump_handle != -1)
    {
        StopSoundMem(se_superjump_handle);
    }
    if (se_touch_handle != -1)
    {
        StopSoundMem(se_touch_handle);
    }
}

eSceneType InGameScene::GetNowSceneType() const
{
    return eSceneType::eInGame;
}

void InGameScene::LoadStageData(const std::string& csv_path)
{
    std::ifstream file(csv_path);
    //何もなかったらやり直し
    if (!file.is_open())
    {
        return;
    }

    StageData::Get()->Clear();
    for (auto it = owned_actors.begin(); it != owned_actors.end();)
    {
        if (*it != player)
        {
            delete* it;
            it = owned_actors.erase(it);
        }
        else
        {
            ++it;
        }
    }

    // LoadStageData() のループより前に描画チップサイズを定義
    const float draw_chip_size = 768.0f / 14.0f;

    //CSVの行を1行ずつ読み込む
    std::string line;
    int y = 0;
    int max_x = 0;

    while (std::getline(file, line))
    {
        //空行はスキップ
        if (line.empty())
        {
            continue;
        }
        //CSVの行をカンマ分割で処理
        std::stringstream ss(line);
        std::string cell;
        int x = 0;

        //CSVのセルを1つずつ処理
        while (std::getline(ss, cell, ','))
        {
            if (!cell.empty())
            {
                //ステージデータの座標計算
                Vector2 pos(
                    StageData::STAGE_OFFSET_X + x * StageData::CHIP_SIZE,
                    StageData::STAGE_OFFSET_Y + y * StageData::CHIP_SIZE
                    //x*StageData::CHIP_SIZE,
                    //y*StageData::CHIP_SIZE
                );

                if (cell == "1")
                {
                    StageData::Get()->SetPanelData(ePanelID::eWall, pos, 1, 1);
                }
                else if (cell == "2" || cell == "e")
                {
                    StageData::Get()->SetPanelData(ePanelID::eHatena, pos, 1, 1);
                }
                else if (cell == "3" || cell == "i")
                {
                    StageData::Get()->SetPanelData(ePanelID::eBlock, pos, 1, 1);
                }
                else if (cell == "4")
                {
                    StageData::Get()->SetPanelData(ePanelID::eHardBlock, pos, 1, 1);
                }
                else if (cell == "5")
                {
                    // マスの中心座標を計算してクリボーを生成
                    Vector2 enemy_pos(
                        (x + 0.5f) * draw_chip_size,
                        (y + 0.5f) * draw_chip_size
                    );
                    Kuribo* new_enemy = new Kuribo(enemy_pos);
                    new_enemy->Initialize();
                    owned_actors.push_back(new_enemy);
                }
                else if (cell == "6")
                {
                    // マスの中心座標を計算してノコノコを生成
                    Vector2 enemy_pos(
                        (x + 0.5f) * draw_chip_size,
                        (y + 0.5f) * draw_chip_size
                    );
                    Nokonoko* new_enemy = new Nokonoko(enemy_pos);
                    new_enemy->Initialize();
                    owned_actors.push_back(new_enemy);
                }

                else if (cell == "a" || cell == "j")
                {
                    StageData::Get()->SetPanelData(ePanelID::eDokan_a, pos, 1, 1);
                }
                else if (cell == "b" || cell == "k")
                {
                    StageData::Get()->SetPanelData(ePanelID::eDokan_b, pos, 1, 1);
                }
                else if (cell == "c")
                {
                    StageData::Get()->SetPanelData(ePanelID::eDokan_c, pos, 1, 1);
                }
                else if (cell == "d")
                {
                    StageData::Get()->SetPanelData(ePanelID::eDokan_d, pos, 1, 1);
                }
                else if (cell == "7")
                {
                    StageData::Get()->SetPanelData(ePanelID::ePole, pos, 1, 1);
                }
                else if (cell == "8")
                {
                    StageData::Get()->SetPanelData(ePanelID::ePoleTop, pos, 1, 1);
                }
                else if (cell == "f")
                {
                    StageData::Get()->SetPanelData(ePanelID::eFlag, pos, 1, 1);
                }
                else if (cell == "g")
                {
                    StageData::Get()->SetPanelData(ePanelID::eFort, pos, 1, 1);
                }
                else if (cell == "l")
                {
                    StageData::Get()->SetPanelData(ePanelID::eUnderWall, pos, 1, 1);
                }
                else if (cell == "m")
                {
                    StageData::Get()->SetPanelData(ePanelID::eUnderBlock, pos, 1, 1);
                }
                else if (cell == "n")
                {
                    StageData::Get()->SetPanelData(ePanelID::eCoin, pos, 1, 1);
                }
                else if (cell == "o")
                {
                    StageData::Get()->SetPanelData(ePanelID::eYokoDokan_up, pos, 1, 1);
                }
                else if (cell == "p")
                {
                    StageData::Get()->SetPanelData(ePanelID::eYokoDokan_down, pos, 1, 1);
                }
                else if (cell == "q")
                {
                    StageData::Get()->SetPanelData(ePanelID::ePipe_up, pos, 1, 1);
                }
                else if (cell == "r")
                {
                    StageData::Get()->SetPanelData(ePanelID::ePipe_down, pos, 1, 1);
                }
                else if (cell == "s")
                {
                    StageData::Get()->SetPanelData(ePanelID::eYokoDokan_fork_up, pos, 1, 1);
                }
                else if (cell == "t")
                {
                    StageData::Get()->SetPanelData(ePanelID::eYokoDokan_fork_down, pos, 1, 1);
                }
                else if (cell == "u")
                {
                    StageData::Get()->SetPanelData(ePanelID::eHiddenBlock, pos, 1, 1);
                }
            }
            x++;
        }
        //一番長い行の列数を保存
        if (x > max_x)
        {
            max_x = x;
        }
        y++;
    }
    //ステージの横幅を保存
    stage_max_gx = max_x;
}

void InGameScene::LoadBackgroundData()
{
    std::string back_stage = "assets/data/mario_clouds_hills_bushes_only.csv";
    std::ifstream file(back_stage);
    //開けなかったらやり直し
    if (!file.is_open())
    {
        OutputDebugStringA("CSVファイルの読み込みに失敗しました");
        return;
    }
    bg_data.clear();
    std::string line;

    while (std::getline(file, line))
    {
        //空行はスキップ
        if (line.empty())
        {
            continue;
        }
        //CSVの行をカンマ分割で処理
        std::stringstream ss(line);
        //CSVのセルを1つずつ処理
        std::string cell;
        //CSVの行を格納するベクター
        std::vector<std::string> row;

        //SCVのセルを１つずつ処理
        while (std::getline(ss, cell, ','))
        {
            //空セルはスキップ
            row.push_back(cell);
        }
        bg_data.push_back(row);
    }
}

void InGameScene::ChangeGameState(eGameState new_state)
{
    state = new_state;
}

void InGameScene::PlayUpdate(float delta_second)
{
    const float screen_width = 1024.0f;

    animation_time += delta_second;
    Animation();

    if (player != nullptr && !player->IsStar() && !player->IsGoal())
    {
        if (se_star_handle != -1 && CheckSoundMem(se_star_handle) == 1)
        {
            StopSoundMem(se_star_handle);
            if (bgm_handle != -1)
            {
                PlaySoundMem(bgm_handle, DX_PLAYTYPE_LOOP);
            }
        }
    }

    //アクタの更新
    for (auto actor : owned_actors)
    {
        if (actor)
        {
            // 敵キャラはカメラの右端付近に入るまで待機（マリオが近づく前に穴へ落ちるのを防ぐ）
            if (actor->GetActorTag() == eActorTag::eEnemy)
            {
                if (actor->GetLocation().x > camera_x + screen_width + 64.0f)
                {
                    continue;
                }
            }

            actor->Update(delta_second);
        }
    }

    // カメラ追従処理
    if (player != nullptr)
    {
        if (is_underground == true)
        {
            camera_x = 0.0f;
        }
        else
        {
            const float center_x = screen_width * 0.5f;

            // マリオが画面中央より右に進んだらカメラを進める（左スクロールはしない本編仕様）
            if (player->GetLocation().x - camera_x > center_x)
            {
                camera_x = player->GetLocation().x - center_x;
            }

            // ステージ右端のスクロール上限（stage_mapの横幅分まで）
            const float draw_chip_size = 768.0f / 14.0f;
            float max_camera_x = (stage_max_gx * draw_chip_size) - screen_width;
            if (max_camera_x < 0.0f)
            {
                max_camera_x = 0.0f;
            }
            if (camera_x > max_camera_x)
            {
                camera_x = max_camera_x;
            }
           

            // マリオがカメラの左端より後ろに戻れないように制限
            if (player->GetLocation().x < camera_x + 16.0f)
            {
                Vector2 pos = player->GetLocation();
                pos.x = camera_x + 16.0f;
                player->SetLocation(pos);
            }
        }
    }

    //土管に入る判定
    if (!is_underground && player != nullptr)
    {
        const float draw_chip_size = 768.0f / 14.0f;
        Vector2 p_pos = player->GetLocation();

        //プレイヤーの現在位置を取得
        int grid_x = static_cast<int>(p_pos.x / draw_chip_size);

        //地下行きの土管に乗っているか判定
        bool on_target_pipe = (grid_x >= 57 && grid_x <= 58) && (p_pos.y < 10.0f * draw_chip_size);

        //下キーを押したら地下ステージへ
        if (on_target_pipe && (CheckHitKey(KEY_INPUT_DOWN)))
        {
            ChangeStage();
            return;
        }
    }
    else if (is_underground == true && player != nullptr)
    {
        const float draw_under_chip_size = 16.0f / 15.0f;
        Vector2 p_pos = player->GetLocation();

        //プレイヤーの現在位置を取得
        int grid_x = static_cast<int>(p_pos.x / draw_under_chip_size);
        int grid_y = static_cast<int>(p_pos.y / draw_under_chip_size);

        //地上行きの土管に触れているか判定
        bool on_target_pipe = (grid_x == 646) && ((grid_y >= 638 && grid_y <= 639)||(grid_y>=608&&grid_y<=609));

        //右キーを押したら地上へ
        if (on_target_pipe && (CheckHitKey(KEY_INPUT_RIGHT)))
        {
            ChangeStage();
            return;
        }
    }
    CheckCollision();

    // 潰れ終わったクリボー・穴に落ちた敵・取得されたアイテムを削除
    for (auto it = owned_actors.begin(); it != owned_actors.end(); )
    {
        Actor* actor = *it;
        bool should_delete = false;

        if (actor != nullptr)
        {
            eActorTag tag = actor->GetActorTag();

            if (tag == eActorTag::eEnemy)
            {
                // 穴の下へ落ちたら、またはファイヤーボール等で死亡（eDead）したら削除
                if (actor->GetLocation().y > 768.0f + 100.0f || actor->GetActorState() == eActorState::eDead)
                {
                    should_delete = true;
                }
                else
                {
                    // 潰れてタイマーが0になったクリボーを削除
                    Kuribo* k = dynamic_cast<Kuribo*>(actor);
                    if (k != nullptr && k->IsDead())
                    {
                        should_delete = true;
                    }
                }
            }
            // ★追加：取得された・穴に落ちたアイテム（eDead）を削除
            else if (tag == eActorTag::eItem_Mushroom ||
                tag == eActorTag::eItem_FireFlower ||
                tag == eActorTag::eItem_SuperStar ||
                tag == eActorTag::eItem_OneUpMushroom ||
                tag == eActorTag::eFireBall) // ★この1行を追加
            {
                if (actor->GetActorState() == eActorState::eDead)
                {
                    should_delete = true;
                }
            }
        }

        if (should_delete)
        {
            actor->Finalize();
            delete actor;
            it = owned_actors.erase(it);
        }
        else
        {
            ++it;
        }
    }

    //ブロック破片の移動・回転
    for (auto it = block_pieces.begin();it != block_pieces.end();)
    {
        it->vel.y += 1400.0f * delta_second;
        it->pos.x += it->vel.x * delta_second;
        it->pos.y += it->vel.y * delta_second;
        it->angle += it->rot_vel * delta_second;

        //画面外に行ったら消す
        if (it->pos.y > 820.0f)
        {
            it = block_pieces.erase(it);
        }
        else
        {
            ++it;
        }
    }
    // --------------------------------
// ゴール演出＆花火＆お城の旗の更新
// --------------------------------
    if (player != nullptr)
    {
        // 1. ポールに掴まった瞬間のSE再生・スコア加算・花火数の判定
        if (player->ConsumePoleTouch())
        {
            score += 400;
            if (bgm_handle != -1) { StopSoundMem(bgm_handle); }
            if (se_star_handle != -1) { StopSoundMem(se_star_handle); }

            if (se_poletouch_handle != -1)
            {
                PlaySoundMem(se_poletouch_handle, DX_PLAYTYPE_BACK);
            }

            // ゴール時の残り時間の1の位を判定（1, 3, 6 ならその数だけ花火を上げる）
            int last_digit = static_cast<int>(time_limit) % 10;
            if (last_digit == 1 || last_digit == 3 || last_digit == 6)
            {
                firework_total_count = last_digit;
            }
            else
            {
                firework_total_count = 0;
            }
            firework_launched_count = 0;
            firework_timer = 0.0f;
            is_firework_active = false;
        }

        // 2. ポールを降りてお城へ歩き始めた瞬間にクリアファンファーレ再生
        if (player->ConsumeGoalWalk())
        {
            if (se_poletouch_handle != -1) { StopSoundMem(se_poletouch_handle); }

            if (!is_goal_se_played)
            {
                if (se_goal_handle != -1)
                {
                    PlaySoundMem(se_goal_handle, DX_PLAYTYPE_BACK);
                }
                is_goal_se_played = true;
                goal_clear_timer = 0.0f;
                time_bonus_timer = 0.0f;
            }
        }

        // 3. ファンファーレが鳴り始めると同時にタイムボーナス（残り時間カウントダウン）を開始！
        if (is_goal_se_played)
        {
            goal_clear_timer += delta_second;

            if (static_cast<int>(time_limit) > 0)
            {
                time_bonus_timer += delta_second;

                // 0.015秒ごとに1ずつ減らす
                const float count_interval = 0.015f;
                while (time_bonus_timer >= count_interval && static_cast<int>(time_limit) > 0)
                {
                    time_bonus_timer -= count_interval;
                    time_limit -= 1.0f;
                    if (time_limit <= 0.0f)
                    {
                        time_limit = 0.0f;
                    }
                    score += 50; // 1秒（1カウント）につきスコアを50加算
                }
            }
            else
            {
                // 小数点以下の端数も綺麗に0にする
                time_limit = 0.0f;
            }
        }

        // 4. マリオがお城に入った（Goal_Clear）後の演出
        if (player->IsGoalClear())
        {
            // 「ファンファーレ再生終了」かつ「残り時間が0になった」のすべてを満たしたか判定
            bool is_se_finished = (goal_clear_timer >= 1.0f) &&
                (se_goal_handle == -1 || CheckSoundMem(se_goal_handle) == 0);
            bool is_time_bonus_finished = (static_cast<int>(time_limit) <= 0);

            if (is_time_bonus_finished && is_se_finished)
            {
                // --- 花火演出（firework_total_count が 1, 3, 6 の場合） ---
                if (firework_launched_count < firework_total_count || is_firework_active)
                {
                    firework_timer += delta_second;

                    // 0.65秒ごとに次の花火を打ち上げる
                    if (firework_launched_count < firework_total_count && firework_timer >= 0.65f)
                    {
                        firework_timer = 0.0f;
                        firework_launched_count++;
                        is_firework_active = true;
                        firework_anim_timer = 0.0f;

                        // スコア500点加算
                        score += 500;

                        // 花火SEが再生中でなければ鳴らす（音の多重重なり防止）
                        if (se_6consecutivefireworks_handle != -1 &&
                            CheckSoundMem(se_6consecutivefireworks_handle) == 0)
                        {
                            PlaySoundMem(se_6consecutivefireworks_handle, DX_PLAYTYPE_BACK);
                        }

                        // お城の上空の6箇所の候補座標から、打ち上げ番号ごとに違う場所へ出現させる
                        const float draw_chip_size = 768.0f / 14.0f;
                        const float fort_scale = StageData::FORT_CHIP_SIZE / StageData::CHIP_SIZE;
                        const auto& map = StageData::Get()->GetAll();

                        // お城の中心からのオフセットテーブル（6発すべて別々の場所に出る）
                        const float offset_x_table[6] = { -110.0f,  90.0f, -20.0f, -140.0f, 120.0f,  10.0f };
                        const float offset_y_table[6] = { -20.0f, -50.0f, -90.0f,  -70.0f, -10.0f, -40.0f };
                        int idx = (firework_launched_count - 1) % 6;

                        bool found_fort = false;
                        for (int gy = 0; gy < static_cast<int>(map.size()); gy++)
                        {
                            for (int gx = 0; gx < static_cast<int>(map[gy].size()); gx++)
                            {
                                if (map[gy][gx] == ePanelID::eFort)
                                {
                                    firework_pos.x = (gx + fort_scale * 0.5f) * draw_chip_size + offset_x_table[idx];
                                    firework_pos.y = (gy - 2.2f) * draw_chip_size + offset_y_table[idx];
                                    found_fort = true;
                                    break;
                                }
                            }
                            if (found_fort) break;
                        }
                    }

                    // 表示中の花火アニメーション更新（0.50秒間表示して消える）
                    if (is_firework_active)
                    {
                        firework_anim_timer += delta_second;
                        if (firework_anim_timer >= 0.50f)
                        {
                            is_firework_active = false;

                            // 最後の1発の表示が終わったら、連続花火SEの残りを止める
                            if (firework_launched_count >= firework_total_count &&
                                se_6consecutivefireworks_handle != -1)
                            {
                                StopSoundMem(se_6consecutivefireworks_handle);
                            }
                        }
                    }
                }
                // --- 花火がすべて終わったあとにお城の旗を出す ---
                else
                {
                    // 最初に1回だけお城（eFort）の位置を探して旗の初期座標をセット
                    if (!is_fort_flag_active)
                    {
                        is_fort_flag_active = true;
                        const float draw_chip_size = 768.0f / 14.0f;
                        const float fort_scale = StageData::FORT_CHIP_SIZE / StageData::CHIP_SIZE; // 5.0f
                        const auto& map = StageData::Get()->GetAll();

                        bool found_fort = false;
                        for (int gy = 0; gy < static_cast<int>(map.size()); gy++)
                        {
                            for (int gx = 0; gx < static_cast<int>(map[gy].size()); gx++)
                            {
                                if (map[gy][gx] == ePanelID::eFort)
                                {
                                    // お城（5×5マス）の横方向ど真ん中のX座標
                                    fort_flag_pos.x = (gx + fort_scale * 0.5f) * draw_chip_size;
                                    // 最初は屋根の中に隠しておく（少し下の位置）
                                    fort_flag_pos.y = (gy + 0.8f) * draw_chip_size;
                                    // 屋根のてっぺん（gy）より1マス上に出た高さをゴールにする
                                    fort_flag_goal_y = (gy - 0.8f) * draw_chip_size;
                                    found_fort = true;
                                    break;
                                }
                            }
                            if (found_fort) break;
                        }

                        // 万が一 eFort が見つからなかった場合の安全策
                        if (!found_fort && player != nullptr)
                        {
                            fort_flag_pos.x = player->GetLocation().x;
                            fort_flag_pos.y = player->GetLocation().y;
                            fort_flag_goal_y = fort_flag_pos.y - 100.0f;
                        }

                        goal_clear_timer = 100.0f; // 旗上昇後の余韻計測用にリセット
                    }

                    // お城の旗を目標の高さまで少しずつ上へせり上げる
                    if (fort_flag_pos.y > fort_flag_goal_y)
                    {
                        fort_flag_pos.y -= 80.0f * delta_second; // 上昇スピード（px/秒）
                        if (fort_flag_pos.y < fort_flag_goal_y)
                        {
                            fort_flag_pos.y = fort_flag_goal_y;
                        }
                    }
                    else
                    {
                        // 5. 旗が完全に上がりきってから1.2秒の余韻をおいてタイトルへ遷移
                        goal_clear_timer += delta_second;
                        if (goal_clear_timer >= 103.2f)
                        {
                            ChangeGameState(eGameState::eResult);
                        }
                    }
                }
            }
        }
    }

    
}

void InGameScene::CheckCollision()
{
    const float draw_chip_size = 768.0f / 14.0f;
    // ==========================================
    // 1. マリオと敵の当たり判定（スター体当たり・踏みつけ・ダメージ）
    // ==========================================
    if (player != nullptr)
    {
        float p_left, p_top, p_right, p_bottom;
        player->GetCollisionRect(p_left, p_top, p_right, p_bottom);

        float prev_bottom = player->GetPreviousLocation().y + (p_bottom - p_top) * 0.5f;
        float vy = player->GetVelocity().y;

        for (Actor* actor : owned_actors)
        {
            if (!actor || actor->GetActorState() == eActorState::eDead || actor->GetActorTag() != eActorTag::eEnemy) continue;

            Kuribo* kuribo = dynamic_cast<Kuribo*>(actor);
            Nokonoko* nokonoko = dynamic_cast<Nokonoko*>(actor);

            if (kuribo != nullptr && (kuribo->IsCrushed() || kuribo->IsBlownAway())) continue;
            if (nokonoko != nullptr && nokonoko->IsBlownAway()) continue;

            float half_w = draw_chip_size * 0.42f;
            float half_h = (nokonoko != nullptr && nokonoko->GetState() == eNokonokoState::eWalk)
                ? draw_chip_size * 0.6f
                : draw_chip_size * 0.45f;

            Vector2 e_pos = actor->GetLocation();
            float e_left = e_pos.x - half_w;
            float e_right = e_pos.x + half_w;
            float e_top = e_pos.y - half_h;
            float e_bottom = e_pos.y + half_h;

            if (p_right > e_left && p_left < e_right && p_bottom > e_top && p_top < e_bottom)
            {
                // ★スター無敵状態なら踏みつけ・接触に関わらず敵を吹っ飛ばして倒す
                if (player->IsStar())
                {
                    score += 200;
                    float dir = (e_pos.x >= player->GetLocation().x) ? 1.0f : -1.0f;
                    if (kuribo != nullptr)
                    {
                        kuribo->BlowAway(dir);
                    }
                    else if (nokonoko != nullptr)
                    {
                        nokonoko->BlowAway(dir);
                    }
                    continue;
                }

                bool is_stomp = (vy > 0.0f) && (prev_bottom <= e_pos.y);

                if (is_stomp)
                {
                    score += 100;
                    if (kuribo != nullptr)
                    {
                        kuribo->Crush();
                    }
                    else if (nokonoko != nullptr)
                    {
                        nokonoko->OnStomped(player->GetLocation().x);
                    }
                    player->OnStompEnemy();
                }
                else
                {
                    if (nokonoko != nullptr && nokonoko->GetState() == eNokonokoState::eShellStop)
                    {
                        nokonoko->OnStomped(player->GetLocation().x);
                    }
                    else
                    {
                        PlaySoundMem(se_degeneration_handle, DX_PLAYTYPE_BACK);
                        player->OnDamage();
                    }
                }
            }
        }
    }

    // ==========================================
    // 2. マリオとアイテムの当たり判定
    // ==========================================
    if (player != nullptr)
    {
        float p_left, p_top, p_right, p_bottom;
        player->GetCollisionRect(p_left, p_top, p_right, p_bottom);

        for (Actor* actor : owned_actors)
        {
            if (actor == nullptr || actor->GetActorState() == eActorState::eDead) continue;

            eActorTag tag = actor->GetActorTag();

            if (tag != eActorTag::eItem_Mushroom &&
                tag != eActorTag::eItem_FireFlower &&
                tag != eActorTag::eItem_SuperStar &&
                tag != eActorTag::eItem_OneUpMushroom)
            {
                continue;
            }

            Vector2 item_pos = actor->GetLocation();
            float item_radius = actor->GetRadius();

            float i_left = item_pos.x - item_radius;
            float i_right = item_pos.x + item_radius;
            float i_top = item_pos.y - item_radius;
            float i_bottom = item_pos.y + item_radius;

            if (p_right > i_left && p_left < i_right && p_bottom > i_top && p_top < i_bottom)
            {
                player->OnHitCollisionEnter(actor);
                actor->OnHitCollisionEnter(player);

                // ★1UPキノコ取得時は残機を増やす
                if (tag == eActorTag::eItem_OneUpMushroom)
                {
                    stock++;
                    if (se_1up_handle != -1)
                    {
                        PlaySoundMem(se_1up_handle, DX_PLAYTYPE_BACK);
                    }
                }
                // ★スター取得時にスターBGMへ切り替え
                else if (tag == eActorTag::eItem_SuperStar && se_star_handle != -1)
                {
                    if (bgm_handle != -1) StopSoundMem(bgm_handle);
                    if (CheckSoundMem(se_star_handle) == 0)
                    {
                        PlaySoundMem(se_star_handle, DX_PLAYTYPE_LOOP);
                    }
                }
            }
        }
    }

    // ==========================================
    // 3. 敵同士の当たり判定（反転・滑走甲羅のなぎ倒し）
    // ==========================================
    const float hit_dist = draw_chip_size * 0.85f;

    for (size_t i = 0; i < owned_actors.size(); ++i)
    {
        Actor* a = owned_actors[i];
        if (!a || a->GetActorState() == eActorState::eDead || a->GetActorTag() != eActorTag::eEnemy) continue;

        Kuribo* ka = dynamic_cast<Kuribo*>(a);
        Nokonoko* na = dynamic_cast<Nokonoko*>(a);
        if (ka != nullptr && (ka->IsCrushed() || ka->IsBlownAway())) continue;
        if (na != nullptr && na->IsBlownAway()) continue;

        for (size_t j = i + 1; j < owned_actors.size(); ++j)
        {
            Actor* b = owned_actors[j];
            if (!b || b->GetActorState() == eActorState::eDead || b->GetActorTag() != eActorTag::eEnemy) continue;

            Kuribo* kb = dynamic_cast<Kuribo*>(b);
            Nokonoko* nb = dynamic_cast<Nokonoko*>(b);
            if (kb != nullptr && (kb->IsCrushed() || kb->IsBlownAway())) continue;
            if (nb != nullptr && nb->IsBlownAway()) continue;

            Vector2 posA = a->GetLocation();
            Vector2 posB = b->GetLocation();

            float dx = posB.x - posA.x;
            float dy = posB.y - posA.y;

            if (std::abs(dx) < hit_dist && std::abs(dy) < draw_chip_size * 0.8f)
            {
                bool a_spin = (na != nullptr && na->GetState() == eNokonokoState::eShellSpin);
                bool b_spin = (nb != nullptr && nb->GetState() == eNokonokoState::eShellSpin);

                if (a_spin && !b_spin)
                {
                    if (kb != nullptr) kb->BlowAway(dx >= 0.0f ? 1.0f : -1.0f);
                    if (nb != nullptr) nb->BlowAway(dx >= 0.0f ? 1.0f : -1.0f);
                    continue;
                }
                if (b_spin && !a_spin)
                {
                    if (ka != nullptr) ka->BlowAway(dx <= 0.0f ? 1.0f : -1.0f);
                    if (na != nullptr) na->BlowAway(dx <= 0.0f ? 1.0f : -1.0f);
                    continue;
                }

                float overlap = (hit_dist - std::abs(dx)) * 0.5f;
                if (dx >= 0.0f)
                {
                    posA.x -= overlap;
                    posB.x += overlap;
                }
                else
                {
                    posA.x += overlap;
                    posB.x -= overlap;
                }
                a->SetLocation(posA);
                b->SetLocation(posB);

                a->OnHitCollisionEnter(b);
                b->OnHitCollisionEnter(a);
            }
        }
    }

    // ==========================================
    // 4. ファイヤーボールと敵の当たり判定
    // ==========================================
    for (Actor* fb : owned_actors)
    {
        if (!fb || fb->GetActorTag() != eActorTag::eFireBall || fb->GetActorState() == eActorState::eDead) continue;

        Vector2 f_pos = fb->GetLocation();
        float f_rad = fb->GetRadius();

        for (Actor* enemy_actor : owned_actors)
        {
            if (!enemy_actor || enemy_actor->GetActorState() == eActorState::eDead || enemy_actor->GetActorTag() != eActorTag::eEnemy) continue;

            Kuribo* k = dynamic_cast<Kuribo*>(enemy_actor);
            Nokonoko* n = dynamic_cast<Nokonoko*>(enemy_actor);

            if (k != nullptr && (k->IsCrushed() || k->IsBlownAway())) continue;
            if (n != nullptr && n->IsBlownAway()) continue;

            Vector2 e_pos = enemy_actor->GetLocation();
            float hit_range = draw_chip_size * 0.5f + f_rad;

            if (std::abs(f_pos.x - e_pos.x) < hit_range && std::abs(f_pos.y - e_pos.y) < hit_range)
            {
                fb->OnHitCollisionEnter(enemy_actor);
                score += 100;

                float dir = (f_pos.x <= e_pos.x) ? 1.0f : -1.0f;
                if (k != nullptr)
                {
                    k->BlowAway(dir);
                }
                else if (n != nullptr)
                {
                    n->BlowAway(dir);
                }
                break;
            }
        }
    }
}

void InGameScene::ChangeStage()
{
    if (is_underground == false)
    {
        is_underground = true;
        camera_x = 0.0f;

        //地下ステージCSV読み込み
        LoadStageData("assets/data/mario_underground_2d_array.csv");

        //プレイヤーを地下の開始位置へ
        const float draw_chip_size = 768.0f / 14.0f;
        if (player != nullptr)
        {
            player->SetLocation(Vector2(2.5f * draw_chip_size, 2.0f * draw_chip_size));
        }
    }
    else if (is_underground == true)
    {
        is_underground = false;
        // camera_x=0.0f

         //地上ステージ読み込み
        LoadStageData("assets/data/mario_stage_2d_array.csv");

        //プレイヤーを地上の出口土管へ
        const float draw_chip_size = 768.0f / 14.0f;
        if (player != nullptr)
        {
            player->SetLocation(Vector2(163.5f * draw_chip_size, 9.0f * draw_chip_size));
        }
    }

}

void InGameScene::Animation()
{
    const float frame_duration = 0.20f;//1コマ当たりの描画時間

    //アニメーションのフレーム数を計算
    int total_frames = static_cast<int>(animation_time / frame_duration);
    animation_num = total_frames % 4;
}