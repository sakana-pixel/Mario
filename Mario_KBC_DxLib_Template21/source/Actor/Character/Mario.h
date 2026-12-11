#pragma once
#include "Character.h"
#include <algorithm>
#include <vector>

enum eState
{
	tibi,
	deka,
	fire,
};

enum eGoalPhase
{
	Goal_None,	// 通常時
	Goal_Slide,	// ポールを滑り降り中
	Goal_Turn,	// ポールの反対側でポーズ中
	Goal_Walk,	// お城へ向かって歩行中
	Goal_Clear	// ゴール演出完了
};

enum eDethState
{
	None,
	Up,
	Fall,
	Dead,
};

class Mario : public Character
{
private:
	Vector2 previousLocation;	//前回の位置情報
	DivSprite Tibi_a;	//ちびマリオのアニメーション画像
	DivSprite Deka_a;	//でかマリオのアニメーション画像
	DivSprite Fire_a;	//ファイアマリオのアニメーション画像
	DivSprite animation;		//アニメーション
	DivSprite PowerUp_animation;	//パワーアップ時のアニメーション
	DivSprite PowerUp_fire_animation;	//パワーアップ時(deka→fire)・スター時のアニメーション
	DivSprite Tibi_star_animation;     //ちびマリオのスターアニメーション
	Sprite Fireball;
	float animation_time;		//アニメーション時間
	float PowerUp_animation_time;	//パワーアップ時のアニメーション時間
	int animation_num;			//アニメーション番号
	int PowerUp_animation_num;	//パワーアップ時のアニメーション番号
	eState state;				//状態
	eDethState DethState;		//死亡状態
	float walkAcceleration;		//歩き加速度
	float dashAcceleration;		//ダッシュ加速度
	float walkMaxSpeed;			//歩き最大速度
	float dashMaxSpeed;			//ダッシュ最大速度
	float friction;				//慣性
	float airFriction;			//空中慣性
	float acceleration;			//加速度
	float maxSpeed;				//最大速度
	float jump;					//ジャンプ初速
	float jumpBoost;			//ジャンプ加速
	float jumpheldtime;			//ジャンプ加速時間
	float maxjumpheldtime;		//ジャンプ加速最大時間

	float collisionWidth;		//衝突判定幅
	float collisionHeight;		//衝突判定高さ

	float collisionLeft;		//衝突判定左端
	float collisionRight;		//衝突判定右端
	float collisionTop;			//衝突判定上端
	float collisionBottom;		//衝突判定下端

	float gravity;				//重力加速度

	float flag;
	bool star_mode;
	float star_timer;           // ★追加：スター無敵の残り時間
	bool is_Ground;
	bool is_animation;
	bool is_jumptrigger;
	bool is_jumpheld;
	bool is_dash;
	bool is_deth;
	bool is_PowerUp;
	bool animation_flag;

	int se_block_handle;                 // ブロックを叩いた時のSEのハンドル
	int se_blockbreak_handle;            // ブロック破壊SEのハンドル
	int se_degeneration_handle;          // パワーダウン（縮む）SEのハンドル
	int se_fireball_handle;              // ファイアボール発射SEのハンドル
	int se_powerup_handle;               // パワーアップ（キノコ・フラワー取得）SEのハンドル
	int se_superjump_handle;             // スーパー（デカ）マリオのジャンプSEのハンドル

	// 無敵時間
	bool is_invincible;
	float invincible_time;
	float invincible_duration;

	// 被弾アニメーション
	bool is_damage_animation;
	float damage_animation_time;
	eState damage_before_state;

	bool is_hit_hatena = false;							//ハテナブロックを叩いたか
	bool is_block_broken = false;//ブロックを壊したか
	Vector2 hatena_spawn_pos = Vector2(0.0f, 0.0f);		//アイテム・コインの出現座標
	Vector2 broken_block_pos = Vector2(0.0f, 0.0f);//破片の出現座標
	int collected_coin_count = 0;						//取得したマップ上のコイン枚数
	int multi_coin_left = 10;							//10コインブロックの残り枚数

	// ファイヤーボール発射用
	bool is_fire_trigger = false;
	Vector2 fire_spawn_pos = Vector2(0.0f, 0.0f);
	bool fire_is_left = false;

	eGoalPhase goal_phase = Goal_None;	// ゴール演出の進行状態
	float goal_pole_x = 0.0f;			// 掴まったポールのX座標
	float goal_ground_y = 0.0f;			// ポール根元（着地先）のY座標
	float goal_timer = 0.0f;			// 演出用タイマー
	bool is_pole_touched_trigger = false; // ポールに掴まった瞬間フラグ（SE再生用）

	int goal_pole_gx = -1;				// ポールのXマス番号
	int goal_flag_gx = -1;				// 旗（eFlag）のXマス番号
	int goal_flag_gy = -1;				// 現在の旗（eFlag）のYマス番号
	float goal_flag_y = 0.0f;			// 旗の滑降用Y座標（ワールド座標）
	int goal_bottom_gy = -1;			// ポール一番下（土台の1つ上）のYマス番号
	bool is_goal_walk_trigger = false; // お城へ向かって歩き始めた瞬間フラグ（ファンファーレ再生用）

public:
	Mario();
	virtual ~Mario();

	// ゴール演出の開始（ポールに接触したときに呼ぶ）
	void StartGoal(float poleX, float groundY);

	// ゴール中かどうか
	bool IsGoal() const { return goal_phase != Goal_None; }

	// ゴール演出がすべて完了したか（シーン遷移判定用）
	bool IsGoalClear() const { return goal_phase == Goal_Clear; }

	// 死亡アニメーションが完了したか（シーン遷移判定用）
	bool IsDead() const { return DethState == Dead; }

	// スター無敵状態かどうか
	bool IsStar() const { return star_mode; }

	// ポールに掴まった瞬間を1回だけ受け取る（インゲームシーンでのSE再生用）
	bool ConsumePoleTouch()
	{
		if (is_pole_touched_trigger)
		{
			is_pole_touched_trigger = false;
			return true;
		}
		return false;
	}

	// お城へ向かって歩き始めた瞬間を1回だけ受け取る（ファンファーレ再生用）
	bool ConsumeGoalWalk()
	{
		if (is_goal_walk_trigger)
		{
			is_goal_walk_trigger = false;
			return true;
		}
		return false;
	}

	// マップ上のコインを取った枚数を受け取り、リセットする
	int ConsumeCollectedCoins()
	{
		int count = collected_coin_count;
		collected_coin_count = 0;
		return count;
	}

	// ファイヤーボールを発射したか確認し、座標と向きを受け取る
	bool ConsumeFireBall(Vector2& outPos, bool& outIsLeft)
	{
		if (is_fire_trigger)
		{
			is_fire_trigger = false;
			outPos = fire_spawn_pos;
			outIsLeft = fire_is_left;
			return true;
		}
		return false;
	}

	void UpdateGoal(float delta_second);

public:
	virtual void Initialize() override;
	virtual void Update(float delta_second) override;
	virtual void Finalize() override;
	void Draw() const override;

public:
	virtual void OnHitCollisionEnter(Actor* actor) override;
	eActorTag GetActorTag() const override;

public:
	void SetGround(bool ground);
	Vector2 GetVelocity() const;
	void SetVelocityY(float value);
	void SetVelocityX(float value);
	Vector2 GetPreviousLocation() const;
	bool GetPowerUp();

	void GetCollisionRect(float& left, float& top, float& right, float& bottom) const;		// 当たり判定範囲を取得
	void OnStompEnemy();		// 敵を踏んだとき
	void OnDamage();			// 敵にぶつかったとき
	bool deth();				// マリオが死亡したときの処理

	// ハテナブロックを叩いたか確認し、出現座標を受け取る
	bool ConsumeHatenaHit(Vector2& outPos)
	{
		if (is_hit_hatena)
		{
			is_hit_hatena = false;
			outPos = hatena_spawn_pos;
			return true;
		}
		return false;
	}

	//レンガブロックを叩いたか確認し、出現座標を受け取る
	bool ConsumeBlockBreak(Vector2& outPos)
	{
		if (is_block_broken)
		{
			is_block_broken = false;
			outPos = broken_block_pos;
			return true;
		}
		return false;
	}

private:
	void InputCheck(float delta_second);
	void CheckBlockCollision();
	void HitBlock(int gx, int gy);
	void MoveAnimation(float delta_second);
	void PowerUpAnimation(float delta_second);
	void DethAnimation(float delta_second);
	void UpdateCollision();
	void Tibi();
	void Deka();
	void Fire();
	void Jump(float delta_second);
	void Dash(float delta_second);
	bool isStar();
};