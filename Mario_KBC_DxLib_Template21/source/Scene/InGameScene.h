#pragma once

#include"SceneBase.h"
#include"../Actor/Actor.h"
#include"../File/Sprite.h"

#include<vector>
#include<string>
#include<stdexcept>

/// <summary>
/// インゲーム画面
/// </summary>
class InGameScene :public SceneBase
{
private:
	/// <summary>
	/// ゲームの状態設定
	/// </summary>
	enum eGameState :unsigned char
	{
		ePlay,//待機
		ePause,//遊ぶ
		eResult,//リザルト遷移
		eTitle,
	};

private:
	std::vector<Actor*>owned_actors;//所有するアクタ
	class Mario* player;//プレイヤー情報
	class Enemy* enemy;//敵情報
	int bgm;//BGM
	int font_handle;//フォントハンドル
	eGameState state;//ゲームの状態
	bool is_underground;//地下ステージ判定
	int animation_num;//アニメーション番号
	float animation_time;//アニメーション時間

	std::vector<std::vector<std::string>>bg_data;//背景データ

	int floor;//床
	DivSprite* hatena;//ハテナブロック
	int block;//レンガブロック
	int hard_block;//固いブロック
	int kara_block;//空のブロック
	int dokan_lu;//土管　左上
	int dokan_ru;//土管　右上
	int dokan_ld;//土管　左下
	int dokan_rd;//土管　右下
	int pole;//ゴールポール
	int pole_top;//ゴールポールのてっぺん
	int flag;//ゴール旗
	int fort;//砦
	int under_floor;//地下の床
	int under_block;//地下のブロック
	DivSprite* coin;//コイン
	int yokodokan_up;//横向き土管入口・上
	int yokodokan_down;//横向き土管入口・下
	int yokodokan_fork_up;//横向き土管分かれ道・上
	int yokodokan_fork_down;//横向き土管分かれ道・下
	int yokodokan_pipe_up;//横向き土管パイプ・上
	int yokodokan_pipe_down;//横向き土管パイプ・下
	int block_piece = -1;//ブロックの破片

	int cloud0, cloud1, cloud2, cloud3, cloud4, cloud5;//雲画像達
	int ha0, ha1, ha2;//葉っぱ画像達
	int Mt0, Mt1, Mt2, Mt3, Mt4, Mt5;//山画像達
	int sky;//空画像

	float camera_x;//カメラのX座標（スクロール量）

	int stage_max_gx=250;//ステージの有効な横マス数(CSV数)

	float time_limit;   // 制限時間（秒）※追加
	bool is_time_up;    // タイムアップ判定フラグ ※追加

	// 文字フォントスプライト
	DivSprite* fontAlphaSprite;
	DivSprite* fontNumSprite;

	Sprite* nameMarioSprite;
	Sprite* worldSprite;
	Sprite* timeSprite;
	Sprite* topSprite;
	DivSprite* coinSprite; 
	DivSprite* uicoinSprite;// uicoin.png (4分割)
	DivSprite* num;//スコアとコインカウント用
	DivSprite* firework_handle;           // 花火画像ハンドル（画像がない場合は図形で自動描画）

	// タイマー・アニメーション
	float disp_timer;
	bool is_disp;
	int coinAnimFrame;
	int coinCurrentFrame;

	int coin_se_handle;		// コイン獲得SEのハンドル
	int bgm_handle = -1;                      // BGMハンドル保持用
	int se_1up_handle = -1;                   // 1UP（残機増加）SEのハンドル
	int se_6consecutivefireworks_handle = -1; // 6連続花火SEのハンドル
	int se_block_handle = -1;                 // ブロックを叩いた時のSEのハンドル
	int se_blockbreak_handle = -1;            // ブロック破壊SEのハンドル
	int se_death_handle = -1;                 // プレイヤー死亡（ミス）SEのハンドル
	int se_degeneration_handle = -1;          // パワーダウン（縮む）SEのハンドル
	int se_fireball_handle = -1;              // ファイアボール発射SEのハンドル
	int se_gameover_handle = -1;              // ゲームオーバーSEのハンドル
	int se_goal_handle = -1;                  // ステージクリア（ゴール）SEのハンドル
	int se_hitpipe_handle = -1;               // 土管接触（壁当たり）SEのハンドル
	int se_itemappearance_handle = -1;        // アイテム出現SEのハンドル
	int se_kick_handle = -1;                  // 甲羅などを蹴った時のSEのハンドル
	int se_minijump_handle = -1;              // ちびマリオのジャンプSEのハンドル
	int se_pipeln_handle = -1;                // 土管に入る時のSEのハンドル
	int se_poletouch_handle = -1;             // ゴールポールに掴まった時のSEのハンドル
	int se_powerup_handle = -1;               // パワーアップ（キノコ・フラワー取得）SEのハンドル
	int se_star_handle = -1;                  // スターのBGM・SEのハンドル
	int se_stepon_handle = -1;                // 敵を踏みつけた時のSEのハンドル
	int se_superjump_handle = -1;             // スーパー（デカ）マリオのジャンプSEのハンドル
	int se_touch_handle = -1;                 // 接触・決定など汎用タッチSEのハンドル
	bool is_goal_se_played = false;
	float goal_clear_timer = 0.0f;
	float time_bonus_timer = 0.0f; // 残り時間→スコア変換用の間隔タイマー

	// お城（砦）から出るクリア旗の演出用
	int fort_flag_handle = -1;          // お城の旗画像（別画像を使う場合。flagを流用するなら不要）
	bool is_fort_flag_active = false;   // お城の旗が出現開始したか
	Vector2 fort_flag_pos;              // お城の旗の現在座標（ワールド座標）
	float fort_flag_goal_y = 0.0f;      // 旗が上がりきる目標Y座標

	// 花火演出用
	int firework_total_count = 0;       // 打ち上げる花火の総数（0, 1, 3, 6）
	int firework_launched_count = 0;    // すでに打ち上げた数
	float firework_timer = 0.0f;        // 花火の間隔タイマー
	bool is_firework_checked = false;   // 残り時間の1の位をチェック済みか
	bool is_firework_active = false;    // 現在画面に花火が表示中か
	Vector2 firework_pos;               // 現在の花火の座標（ワールド座標）
	float firework_anim_timer = 0.0f;   // 花火の広がりアニメーション用タイマー

	// カスタム文字描画関数
	//void DrawStringCustom(int x, int y, const char* str) const;
	void DrawStringCustom(int x, int y, const char* str, double scale = 2.0, int charWidth = 32) const;

	struct BlockPiece
	{
		Vector2 pos;
		Vector2 vel;
		double angle;
		double rot_vel;
	};

	std::vector<BlockPiece> block_pieces;
	

public:                                              
	InGameScene();
	virtual ~InGameScene();
	static int stock;
	static int score;
	static int coin_count;

public:
	virtual void Initialize() override;//初期化
	virtual eSceneType Update(float delta_second) override;//更新
	virtual void Draw() const override;//描画
	virtual void Finalize() override;//終了時処理
	virtual void Animation();

public:
	virtual eSceneType GetNowSceneType() const override;

private:
	void LoadStageData(const std::string& csv_path);//ステージ読み込み
	void LoadBackgroundData();//背景画像読み込み
	void ChangeGameState(eGameState new_state);//ゲーム状態の変更
	void PlayUpdate(float delta_second);//遊んでいる最中の更新処理
	void CheckCollision();//当たり判定を行う
	void ChangeStage();//地下ステージへの遷移

public:
	
	
};
