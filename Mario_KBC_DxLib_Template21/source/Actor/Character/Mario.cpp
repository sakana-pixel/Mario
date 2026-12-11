#define NOMINMAX
#include <algorithm>
#include <cmath>
#include <unordered_map>
#include <string>
#include <vector>
#include <DxLib.h>

#include "Mario.h"
#include "../../File/AssetContainer.h"

#include "../../File/stageData.h"
#include "../../Input/InputManager.h"



//マリオが通れるパネルかどうかを判定する関数(trueなら通れない、falseなら通れる)
static bool IsSolidPanel(ePanelID id)
{
	switch (id)
	{
	case ePanelID::eWall:
	case ePanelID::eBranch:
	case ePanelID::eGate:
	case ePanelID::eBlock:
	case ePanelID::eHardBlock:
	case ePanelID::eHatena:
	case ePanelID::eDokan_a:
	case ePanelID::eDokan_b:
	case ePanelID::eDokan_c:
	case ePanelID::eDokan_d:
	case ePanelID::eFort:
	case ePanelID::ekaraBlock:
	case ePanelID::eUnderWall:
	case ePanelID::eUnderBlock:
	case ePanelID::eYokoDokan_up:
	case ePanelID::eYokoDokan_down:
	case ePanelID::eYokoDokan_fork_up:
	case ePanelID::eYokoDokan_fork_down:
	case ePanelID::ePipe_up:
	case ePanelID::ePipe_down:
		return true;

	default:
		return false;
	}
}

//指定された座標に、当たり判定のあるパネルがあるかどうかを判定する関数(trueなら当たり判定あり、falseなら当たり判定なし)
static bool CheckStageSolid(float wx, float wy)
{
	// 1マスの描画サイズ（画面高さ768pxを14分割）
	const float draw_chip_size = 768.0f / 14.0f;

	// ワールド座標をマップ配列のマス番号(インデックス)に変換
	int gx = static_cast<int>(wx / draw_chip_size);
	int gy = static_cast<int>(wy / draw_chip_size);

	// マップの縦範囲外、または左端より外なら当たり判定なしとする
	if (gy < 0 || gy >= 14 || gx < 0)
	{
		return false;
	}

	// ステージの二次元配列データを取得
	const auto& map = StageData::Get()->GetAll();

	// 配列のインデックス範囲外アクセスを防止
	if (gy >= static_cast<int>(map.size()) || gx >= static_cast<int>(map[gy].size()))
	{
		return false;
	}

	// 該当マスのパネルIDから当たり判定の有無を返す
	return IsSolidPanel(map[gy][gx]);
}

static bool CheckBlockSolid(float wx, float wy)
{
	
	const float draw_chip_size = 768.0f / 14.0f;
	int gx = static_cast<int>(wx / draw_chip_size);
	int gy = static_cast<int>(wy / draw_chip_size);

	//マップの範囲外なら当たり判定ナシ
	if (gy < 0 || gy >= 14 || gx < 0)
	{
		return false;
	}

	//ステージの二次元配列を取得
	const auto& map = StageData::Get()->GetAll();
	//配列のインデックス範囲外アクセス防止
	if (gy >= static_cast<int>(map.size()) || gx >= static_cast<int>(map[gy].size()))
	{
		return false;
	}

	//該当マスのパネルIDを取得
	ePanelID id = map[gy][gx];
	//通常のブロックか、隠しブロックなら当たり判定あり
	return IsSolidPanel(id) || (id == ePanelID::eHiddenBlock);
}

Mario::Mario()
	: Character()
	, animation_time()
	, animation_num()
	, PowerUp_animation_time()
	, PowerUp_animation_num()
	, state(tibi)
	, DethState(None)
	, Tibi_a("Mario/mario.png", 9, 1) // 9コマ×1行のスプライトシートを読み込み
	, Deka_a("Mario/dekamario.png",10,1)
	, Fire_a("Mario/faiyamario.png", 9, 1)
	, PowerUp_animation("Mario/dekamarimation.png",3,1)
	, PowerUp_fire_animation("Mario/starmario.png",9,4)
	, Fireball("Mario/fireball.png")
	, animation(Tibi_a)
	, is_animation(false)
	, is_Ground(true)
	, is_jumptrigger(false)
	, is_jumpheld(false)
	, is_dash(false)
	, is_deth(false)
	, is_PowerUp(false)
	, animation_flag(true)
	,se_block_handle(-1)
	, se_blockbreak_handle(-1)
{

}

Mario::~Mario()
{

}

// ゴール演出を開始する
void Mario::StartGoal(float poleX, float groundY)
{
	if (goal_phase != Goal_None) return;

	goal_phase = Goal_Slide;
	goal_pole_x = poleX;
	goal_ground_y = groundY;
	goal_timer = 0.0f;
	is_pole_touched_trigger = true;

	// 速度をリセットし、ポールの位置にマリオを吸着させる
	velocity = Vector2(0.0f, 0.0f);
	location.x = poleX - collisionWidth * 0.25f;
	direction = FALSE; // 右向き（ポール側を向く）
	is_animation = false;
}

// ゴール演出の毎フレーム更新
void Mario::UpdateGoal(float delta_second)
{
	const float halfH = collisionHeight / 2.0f;

	switch (goal_phase)
	{
	case Goal_Slide:
	{
		const float draw_chip_size = 768.0f / 14.0f;
		const float slideSpeed = 90.0f; // 滑り降りる速度（px/秒）

		// 1. マリオ自身を下に滑り降りさせる
		location.y += slideSpeed * delta_second;
		if (location.y + halfH >= goal_ground_y)
		{
			location.y = goal_ground_y - halfH;
			animation_num = 9; // ポールの一番下に着いたら右から2番目の画像にする
		}
		else
		{
			animation_num = 8; // 落下中は右から3番目の画像にする
		}

		// 2. 旗を上から一定の速度で1マスずつ下へ移動させる
		if (goal_flag_gx != -1 && goal_flag_gy != -1 && goal_flag_gy < goal_bottom_gy)
		{
			goal_flag_y += slideSpeed * delta_second;
			int nextFlagGy = static_cast<int>(std::floor(goal_flag_y / draw_chip_size));

			// 1マス分進んだときだけ、1マス下へ書き換える
			if (nextFlagGy > goal_flag_gy)
			{
				ePanelID emptyId = (goal_flag_gx == goal_pole_gx) ? ePanelID::ePole : ePanelID::eNone;
				StageData::Get()->ChangePanel(goal_flag_gx, goal_flag_gy, emptyId);
				goal_flag_gy++;
				StageData::Get()->ChangePanel(goal_flag_gx, goal_flag_gy, ePanelID::eFlag);
			}
		}

		// 3. 「マリオが地面に着地」かつ「旗も一番下まで降りきった」ら、少し間をおいて反対側へ向く
		bool isMarioLanded = (location.y + halfH >= goal_ground_y);
		bool isFlagBottom = (goal_flag_gx == -1 || goal_flag_gy == -1 || goal_flag_gy >= goal_bottom_gy);

		if (isMarioLanded && isFlagBottom)
		{
			goal_timer += delta_second;

			// 降りきってから0.5秒待ってからポールの反対側へ移動する
			if (goal_timer >= 0.5f)
			{
				goal_phase = Goal_Turn;
				goal_timer = 0.0f;

				// ポールの反対側（右側）へ移動し、左を向く
				location.x = goal_pole_x + collisionWidth * 0.5f;
				direction = TRUE;
				animation_num = 9; // ポーズ中も右から2番目の画像を維持
			}
		}
		break;
	}

	case Goal_Turn:
		// 0.8秒間ポーズをとってから歩き出す
		goal_timer += delta_second;
		if (goal_timer >= 0.8f)
		{
			goal_phase = Goal_Walk;
			goal_timer = 0.0f;
			direction = FALSE; // 右向き
			is_animation = true; // 歩きアニメーションON
			is_goal_walk_trigger = true; // 歩き始めた瞬間を通知！
		}
		break;

	case Goal_Walk:
	{
		const float draw_chip_size = 768.0f / 14.0f;

		// お城に向かって右へ歩く（速度: 120px/秒）
		location.x += 120.0f * delta_second;

		// 段差から降りられるように重力をかけて下へ落とす
		velocity.y += gravity * delta_second;
		location.y += velocity.y * delta_second;

		// 足元が地面（床ブロック）に触れたら着地させる
		float footLeft = location.x - (collisionWidth / 2.0f) * 0.7f;
		float footRight = location.x + (collisionWidth / 2.0f) * 0.7f;
		float footY = location.y + halfH;

		if (CheckStageSolid(footLeft, footY) || CheckStageSolid(footRight, footY))
		{
			int gy = static_cast<int>(std::floor(footY / draw_chip_size));
			location.y = gy * draw_chip_size - halfH;
			velocity.y = 0.0f;
		}

		goal_timer += delta_second;

		// 2.5秒歩いたらクリア完了（お城に入ってマリオの画像を消す）
		if (goal_timer >= 2.5f)
		{
			is_animation = false;
			goal_phase = Goal_Clear;
			image = -1; // マリオの画像を非表示にする
		}
		break;
	}

	case Goal_Clear:
		// クリア後の待機状態（非表示を維持）
		image = -1;
		break;

	default:
		break;
	}
}


void Mario::Initialize()
{
	AssetContainer* container = AssetContainer::Get();

	// 座標・描画スケール設定
	location = Vector2(155.0f, 626.0f);
	previousLocation = location;
	scale = 2.0f;

	// 移動・物理挙動パラメータ
	speed = 1.0f;
	gravity = 1100.0f;          // 重力加速度
	walkAcceleration = 400.0f;  // 通常歩き加速度
	dashAcceleration = 700.0f;  // ダッシュ時加速度
	walkMaxSpeed = 250.0f;      // 通常歩き最高速度
	dashMaxSpeed = 300.0f;      // ダッシュ時最高速度
	friction = 600.0f;          // 地上の摩擦（減速度）
	airFriction = 50.0f;       // 空中の空気抵抗（減速度）

	// ジャンプ関連パラメータ
	jump = 450.0f;              // ジャンプ初速
	jumpBoost = 1500.0f;        // 長押し時の追加上昇力
	jumpheldtime = 0.0f;        // ジャンプボタン長押し経過時間
	maxjumpheldtime = 0.25f;     // 長押し上昇が有効な最大時間

	// 当たり判定サイズ設定
	radius = 10.0f;
	collisionWidth = 48.0f;
	collisionHeight = 64.0f;

	is_invincible = false;
	invincible_time = 0.0f;
	invincible_duration = 2.0f;

	is_damage_animation = false;
	damage_animation_time = 0.0f;

	// 状態フラグ・初期画像設定
	flag = 0.0f;
	star_mode = false;
	image = animation[0];

	se_block_handle = container->GetSound("SE_Block.wav");// ブロックを叩いた時のSEのハンドル
	se_blockbreak_handle = AssetContainer::Get()->GetSound("SE_BlockBreak.wav");// ブロック破壊SEのハンドル
}

void Mario::Update(float delta_second)
{
	if (is_deth != true)
	{
		// ゴール演出中の場合は専用処理だけを実行して抜ける
		if (goal_phase != Goal_None)
		{
			UpdateGoal(delta_second);
			UpdateCollision();
			MoveAnimation(delta_second);
			return;
		}

		// 移動前の位置を保存（壁めり込み判定などで使用）
		previousLocation = location;

		if (!is_damage_animation)
		{
			// ユーザー入力の取得と速度計算
			InputCheck(delta_second);

			// ジャンプ処理
			Jump(delta_second);
		}
		else
		{
			// 被弾アニメーションの時間を進める
			damage_animation_time += delta_second;

			// 0.8秒経過したら終了
			if (damage_animation_time >= 0.8f)
			{
				is_damage_animation = false;
				damage_animation_time = 0.0f;
			}
		}
		// 重力による落下速度の加算
		velocity.y += gravity * delta_second;

		PowerUpAnimation(delta_second);

		// 無敵時間の管理
		if (is_invincible)
		{
			invincible_time += delta_second;

			if (invincible_time >= invincible_duration)
			{
				is_invincible = false;
				invincible_time = 0.0f;
			}
		}

		// マリオの変身状態に応じた処理の分岐
		switch (state)
		{
		case tibi:
			Tibi();
			break;
		case deka:
			Deka();
			break;
		case fire:
			Fire();
			break;
		default:
			break;
		}

		// 速度を座標に反映（親クラスの移動処理）
		Movement(delta_second);

		// ブロック判定前に接地フラグを一旦リセット（床に接していればCheckBlockCollision内でtrueに戻る）
		is_Ground = false;

		// ステージブロックとの当たり判定・押し戻し処理
		CheckBlockCollision();

		// 当たり判定矩形の座標を更新
		UpdateCollision();

		if (location.y >= 900)
		{
			deth();
		}

		// 移動アニメーションの更新
		MoveAnimation(delta_second);

		// 被弾アニメーション
		if (is_damage_animation)
		{
			int frame = static_cast<int>(damage_animation_time / 0.1f) % 2;

			if (damage_before_state == deka)
			{
				// デカマリオ ⇔ ちびマリオ
				image = (frame == 0) ? Deka_a[0] : Tibi_a[0];
			}
			else if (damage_before_state == fire)
			{
				// ファイアマリオ ⇔ デカマリオ
				image = (frame == 0) ? Fire_a[0] : Deka_a[0];
			}
		}
	}
	else if (is_deth == true)
	{
		DethAnimation(delta_second);
	}
}

void Mario::Finalize()
{

}

void Mario::Draw() const
{
	float drawY = location.y;

	// デカマリオからちびマリオになった場合
	if (is_damage_animation &&
		damage_before_state == deka)
	{
		int frame = static_cast<int>(
			damage_animation_time / 0.1f) % 2;

		if (frame == 0)
		{
			drawY -= 32.0f;
		}
	}
	Actor::DrawAtY(drawY);
}

void Mario::OnHitCollisionEnter(Actor* actor)
{
	if (actor == nullptr) return;

	eActorTag tag = actor->GetActorTag();

	if (tag == eActorTag::eItem_Mushroom)
	{
		// キノコを取得した際の処理
		if (state == tibi && !is_PowerUp)
		{

			//state = deka; // デカマリオに変身
			PowerUp_animation_num = 0;
			PowerUp_animation_time = 0.0f;
			is_PowerUp = true;
		}
	}
	if (tag == eActorTag::eItem_FireFlower)
	{
		// ファイアマリオ
		if (state == tibi)
		{
			PowerUp_animation_num = 0;
			PowerUp_animation_time = 0.0f;
			is_PowerUp = true;
		}
		else if (state == deka)
		{
			PowerUp_animation_num = 0;
			PowerUp_animation_time = 0.0f;
			is_PowerUp = true;
		}
	}
	if (tag == eActorTag::eItem_SuperStar)
	{
		// スターマリオ
	}
	if (tag == eActorTag::eItem_OneUpMushroom)
	{
		// 1UPキノコ
	}
}

eActorTag Mario::GetActorTag() const
{
	return eActorTag::ePlayer;
}

//前フレームの位置を取得する関数
Vector2 Mario::GetPreviousLocation() const
{
	return previousLocation;
}

bool Mario::GetPowerUp()
{
	return is_PowerUp;
}

//地面に接地しているかどうかを設定する関数
void Mario::SetGround(bool ground)
{
	is_Ground = ground;
}

//現在の速度を取得する関数
Vector2 Mario::GetVelocity() const
{
	return velocity;
}

//Y方向の速度を設定する関数
void Mario::SetVelocityY(float value)
{
	velocity.y = value;
}

//X方向の速度を設定する関数
void Mario::SetVelocityX(float value)
{
	velocity.x = value;
}

//当たり判定の四辺を取得
void Mario::GetCollisionRect(float& left, float& top, float& right, float& bottom) const
{
	left = location.x - collisionWidth / 2.0f;
	right = location.x + collisionWidth / 2.0f;
	top = location.y - collisionHeight / 2.0f;
	bottom = location.y + collisionHeight / 2.0f;
}

void Mario::OnStompEnemy()
{
	velocity.y = -250.0f;
	is_Ground = false;
}

void Mario::OnDamage()
{
	if (is_invincible || is_damage_animation)
	{
		return;
	}

	if (state == tibi)
	{
		deth();
		return;
	}

	// 被弾前の状態と当たり判定の高さを保存
	damage_before_state = state;
	float oldHeight = collisionHeight;

	// パワーダウン
	if (state == deka)
	{
		state = tibi;
	}
	else if (state == fire)
	{
		state = deka;
	}

	// 高さの変化分だけY座標を補正
	float newHeight = (state == tibi) ? 64.0f : 128.0f;
	location.y += (oldHeight - newHeight) / 2.0f;

	// 被弾アニメーション開始
	is_damage_animation = true;
	damage_animation_time = 0.0f;

	is_invincible = true;
	invincible_time = 0.0f;
	invincible_duration = 2.0f;

	velocity.x = 0.0f;
}

bool Mario::deth()
{
	return is_deth = true;
}

void Mario::InputCheck(float delta_second)
{
	// 左右の入力
	if (InputManager::GetButtonState(XINPUT_BUTTON_DPAD_LEFT) == eInputState::eHeld ||
		InputManager::GetKeyState(KEY_INPUT_LEFT) == eInputState::eHeld)
	{
		flag = -1;
		direction = TRUE;
	}
	else if (InputManager::GetButtonState(XINPUT_BUTTON_DPAD_RIGHT) == eInputState::eHeld ||
		InputManager::GetKeyState(KEY_INPUT_RIGHT) == eInputState::eHeld)
	{
		flag = 1;
		direction = FALSE;
	}
	else
	{
		flag = 0;
	}

	// ダッシュ判定
	is_dash = flag != 0 && (InputManager::GetButtonState(XINPUT_BUTTON_B) == eInputState::eHeld || InputManager::GetKeyState(KEY_INPUT_D) == eInputState::eHeld);

	// 歩き・ダッシュの設定
	Dash(delta_second);

	// 移動アニメーション
	is_animation = (flag != 0);

	// 加速
	if (flag != 0)
	{
		velocity.x += flag * acceleration * delta_second;
	}
	else
	{
		// 地上と空中で摩擦を変更
		float currentFriction;

		if (is_Ground)
		{
			currentFriction = friction;
		}
		else
		{
			currentFriction = airFriction;
		}

		// 慣性による減速
		if (velocity.x > 0.0f)
		{
			velocity.x -= currentFriction * delta_second;

			if (velocity.x < 0.0f)
			{
				velocity.x = 0.0f;
			}
		}
		else if (velocity.x < 0.0f)
		{
			velocity.x += currentFriction * delta_second;

			if (velocity.x > 0.0f)
			{
				velocity.x = 0.0f;
			}
		}
	}

	// 最高速度の制限
	if (velocity.x > maxSpeed)
	{
		velocity.x = maxSpeed;
	}
	else if (velocity.x < -maxSpeed)
	{
		velocity.x = -maxSpeed;
	}

	// ジャンプ入力
	is_jumptrigger =
		InputManager::GetButtonState(XINPUT_BUTTON_A) == eInputState::ePressed ||
		InputManager::GetKeyState(KEY_INPUT_SPACE) == eInputState::ePressed;

	is_jumpheld =
		InputManager::GetButtonState(XINPUT_BUTTON_A) == eInputState::eHeld ||
		InputManager::GetKeyState(KEY_INPUT_SPACE) == eInputState::eHeld;

	// ファイヤー状態なら、ダッシュボタン（Dキー / Bボタン）を押した瞬間に発射
	if (state == fire && !is_PowerUp &&
		(InputManager::GetKeyState(KEY_INPUT_D) == eInputState::ePressed ||
			InputManager::GetButtonState(XINPUT_BUTTON_B) == eInputState::ePressed))
	{
		is_fire_trigger = true;
		fire_is_left = (direction == TRUE);
		float offsetX = fire_is_left ? -30.0f : 30.0f;
		fire_spawn_pos = Vector2(location.x + offsetX, location.y - 10.0f);
	}
}




void Mario::CheckBlockCollision()
{
	const float draw_chip_size = 768.0f / 14.0f;

	const float halfW = collisionWidth / 2.0f;
	const float halfH = collisionHeight / 2.0f;

	// 前回と現在の左右の位置
	float previousLeft = previousLocation.x - halfW;
	float previousRight = previousLocation.x + halfW;

	float currentLeft = location.x - halfW;
	float currentRight = location.x + halfW;

	float top = location.y - halfH;
	float bottom = location.y + halfH;


	// --------------------------------
	// 横方向の当たり判定
	// --------------------------------

	// マリオの上下に重なるマスを調べる
	int startY = static_cast<int>(
		std::floor((top + 2.0f) / draw_chip_size));

	int endY = static_cast<int>(
		std::floor((bottom - 2.0f) / draw_chip_size));

	// 右方向に移動した場合
	if (velocity.x > 0.0f)
	{
		int startX = static_cast<int>(
			std::floor(previousRight / draw_chip_size));

		int endX = static_cast<int>(
			std::floor(currentRight / draw_chip_size));

		for (int gx = startX; gx <= endX; gx++)
		{
			float blockLeft = gx * draw_chip_size;

			for (int gy = startY; gy <= endY; gy++)
			{
				float blockCenterX =
					blockLeft + draw_chip_size / 2.0f;

				float blockCenterY =
					gy * draw_chip_size + draw_chip_size / 2.0f;

				if (CheckStageSolid(blockCenterX, blockCenterY))
				{
					if (previousRight <= blockLeft &&
						currentRight >= blockLeft)
					{
						location.x = blockLeft - halfW;
						velocity.x = 0.0f;
						break;
					}
				}
			}

			if (velocity.x == 0.0f)
			{
				break;
			}
		}
	}

	// 左方向に移動した場合
	else if (velocity.x < 0.0f)
	{
		int startX = static_cast<int>(
			std::floor(previousLeft / draw_chip_size));

		int endX = static_cast<int>(
			std::floor(currentLeft / draw_chip_size));

		for (int gx = startX; gx >= endX; gx--)
		{
			float blockRight = (gx + 1) * draw_chip_size;

			for (int gy = startY; gy <= endY; gy++)
			{
				float blockCenterX =
					gx * draw_chip_size + draw_chip_size / 2.0f;

				float blockCenterY =
					gy * draw_chip_size + draw_chip_size / 2.0f;

				if (CheckStageSolid(blockCenterX, blockCenterY))
				{
					if (previousLeft >= blockRight &&
						currentLeft <= blockRight)
					{
						location.x = blockRight + halfW;
						velocity.x = 0.0f;
						break;
					}
				}
			}

			if (velocity.x == 0.0f)
			{
				break;
			}
		}
	}


	// --------------------------------
	// 床との当たり判定
	// --------------------------------
	top = location.y - halfH;
	bottom = location.y + halfH;

	if (velocity.y >= 0.0f)
	{
		float footLeft = location.x - halfW * 0.7f;
		float footRight = location.x + halfW * 0.7f;

		float footY = bottom;

		if (CheckStageSolid(footLeft, footY) ||
			CheckStageSolid(footRight, footY))
		{
			int gy = static_cast<int>(
				std::floor(footY / draw_chip_size));

			float groundY = gy * draw_chip_size;

			location.y = groundY - halfH;
			velocity.y = 0.0f;
			is_Ground = true;
		}
	}

	// --------------------------------
	// 頭上のブロックとの当たり判定（隠しブロック対応）
	// --------------------------------
	else if (velocity.y < 0.0f)
	{
		float headLeft = location.x - halfW * 0.7f;
		float headRight = location.x + halfW * 0.7f;
		float previousTop = previousLocation.y - halfH;

		const auto& map = StageData::Get()->GetAll();
		int gy = static_cast<int>(std::floor(top / draw_chip_size));
		int gxLeft = static_cast<int>(std::floor(headLeft / draw_chip_size));
		int gxRight = static_cast<int>(std::floor(headRight / draw_chip_size));

		// 左頭上・右頭上がそれぞれ隠しブロックかどうかを判定
		bool hiddenLeft = (gy >= 0 && gy < static_cast<int>(map.size()) &&
			gxLeft >= 0 && gxLeft < static_cast<int>(map[gy].size()) &&
			map[gy][gxLeft] == ePanelID::eHiddenBlock);

		bool hiddenRight = (gy >= 0 && gy < static_cast<int>(map.size()) &&
			gxRight >= 0 && gxRight < static_cast<int>(map[gy].size()) &&
			map[gy][gxRight] == ePanelID::eHiddenBlock);

		bool hitLeft = CheckBlockSolid(headLeft, top) || hiddenLeft;
		bool hitRight = CheckBlockSolid(headRight, top) || hiddenRight;

		if (hitLeft || hitRight)
		{
			float blockBottom = (gy + 1) * draw_chip_size;

			// 当たったX座標のマス番号を特定
			int HitGx = hitLeft ? gxLeft : gxRight;
			bool isTargetHidden = hitLeft ? hiddenLeft : hiddenRight;

			// 隠しブロックの場合は「下から突き上げたとき（前フレームの頭がブロック底面より下）」だけ反応させる
			if (!isTargetHidden || previousTop >= blockBottom - 2.0f)
			{
				location.y = blockBottom + halfH;
				velocity.y = 0.0f;

				// ブロックを叩いたときの処理
				HitBlock(HitGx, gy);
			}
		}
	}


	// --------------------------------
	// ステージ上のコイン（ePanelID::eCoin）との接触判定
	// --------------------------------
	{
		const auto& map = StageData::Get()->GetAll();

		float left = location.x - halfW;
		float right = location.x + halfW;
		float checkTop = location.y - halfH;
		float checkBottom = location.y + halfH;

		int gxStart = static_cast<int>(std::floor(left / draw_chip_size));
		int gxEnd = static_cast<int>(std::floor(right / draw_chip_size));
		int gyStart = static_cast<int>(std::floor(checkTop / draw_chip_size));
		int gyEnd = static_cast<int>(std::floor(checkBottom / draw_chip_size));

		for (int gy = gyStart; gy <= gyEnd; gy++)
		{
			if (gy < 0 || gy >= static_cast<int>(map.size())) continue;

			for (int gx = gxStart; gx <= gxEnd; gx++)
			{
				if (gx < 0 || gx >= static_cast<int>(map[gy].size())) continue;

				if (map[gy][gx] == ePanelID::eCoin)
				{
					// コインのマスを空白（eNone）に変えて消す
					StageData::Get()->ChangePanel(gx, gy, ePanelID::eNone);
					collected_coin_count++;
				}
			}
		}
	}


	// --------------------------------
	// ゴールポールとの接触判定
	// --------------------------------
	if (goal_phase == Goal_None)
	{
		const auto& map = StageData::Get()->GetAll();

		// マリオの現在の四辺座標を再計算
		float left = location.x - halfW;
		float right = location.x + halfW;
		float checkTop = location.y - halfH;
		float checkBottom = location.y + halfH;

		int gxStart = static_cast<int>(std::floor(left / draw_chip_size));
		int gxEnd = static_cast<int>(std::floor(right / draw_chip_size));
		int gyStart = static_cast<int>(std::floor(checkTop / draw_chip_size));
		int gyEnd = static_cast<int>(std::floor(checkBottom / draw_chip_size));

		for (int gy = gyStart; gy <= gyEnd; gy++)
		{
			if (gy < 0 || gy >= static_cast<int>(map.size())) continue;

			for (int gx = gxStart; gx <= gxEnd; gx++)
			{
				if (gx < 0 || gx >= static_cast<int>(map[gy].size())) continue;

				ePanelID id = map[gy][gx];
				if (id == ePanelID::ePole || id == ePanelID::eFlag || id == ePanelID::ePoleTop)
				{
					// 旗（eFlag）に直接触れた場合は、1マス右にあるポール本体（gx + 1）を基準にする
					int poleGx = gx;
					if (id == ePanelID::eFlag && gx + 1 < static_cast<int>(map[gy].size()))
					{
						ePanelID rightId = map[gy][gx + 1];
						if (rightId == ePanelID::ePole || rightId == ePanelID::ePoleTop)
						{
							poleGx = gx + 1;
						}
					}

					// ポールの中心X座標
					float poleCenterX = poleGx * draw_chip_size + draw_chip_size / 2.0f;

					// ポールから真下へ辿って、最初にぶつかる地面（硬いブロック等）の上面Y座標を探す
					float groundY = 14.0f * draw_chip_size;
					int bottomGy = static_cast<int>(map.size()) - 1;
					for (int searchY = gy; searchY < static_cast<int>(map.size()); searchY++)
					{
						if (IsSolidPanel(map[searchY][poleGx]))
						{
							groundY = searchY * draw_chip_size;
							bottomGy = searchY - 1; // 土台の1つ上がポールの最下段
							break;
						}
					}

					// ポールの列（poleGx）またはその1マス左（poleGx - 1）から、旗（eFlag）のYマス番号を探す
					int flagGx = -1;
					int flagGy = -1;
					for (int checkX = poleGx - 1; checkX <= poleGx; checkX++)
					{
						if (checkX < 0 || checkX >= static_cast<int>(map[0].size())) continue;

						for (int searchY = 0; searchY <= bottomGy; searchY++)
						{
							if (map[searchY][checkX] == ePanelID::eFlag)
							{
								flagGx = checkX;
								flagGy = searchY;
								break;
							}
						}
						if (flagGy != -1) break;
					}

					// ゴール演出を開始！
					goal_pole_gx = poleGx;
					goal_flag_gx = flagGx;
					goal_flag_gy = flagGy;
					goal_flag_y = flagGy * draw_chip_size;
					goal_bottom_gy = bottomGy;
					StartGoal(poleCenterX, groundY);
					return;
				}
			}
		}
	}


}

void Mario::HitBlock(int gx, int gy)
{
	const float draw_chip_size = 768.0f / 14.0f;

	// ステージデータを取得
	const auto& map = StageData::Get()->GetAll();

	// 配列の範囲内か安全確認
	if (gy < 0 || gy >= static_cast<int>(map.size()) ||
		gx < 0 || gx >= static_cast<int>(map[gy].size()))
	{
		return;
	}

	// ★連続コインブロック（10コインブロック：gx == 93 または 94 のレンガ）の場合
	if (map[gy][gx] == ePanelID::eBlock && (gx == 93 || gx == 94))
	{
		if (multi_coin_left > 0)
		{
			multi_coin_left--; // 残り枚数を1減らす

			// 最後の1枚（残り0枚）になったときだけ空ブロック（ekaraBlock）に変える
			if (multi_coin_left <= 0)
			{
				Vector2 stagePos(
					gx * StageData::CHIP_SIZE + StageData::STAGE_OFFSET.x + 1.0f,
					gy * StageData::CHIP_SIZE + StageData::STAGE_OFFSET.y + 1.0f
				);
				StageData::Get()->SetPanelData(ePanelID::ekaraBlock, stagePos, 1, 1);
			}

			// コイン出現座標をセットして InGameScene に通知
			if (!is_hit_hatena)
			{
				hatena_spawn_pos.x = gx * draw_chip_size + (draw_chip_size - 40.0f) / 2.0f;
				hatena_spawn_pos.y = gy * draw_chip_size;
				is_hit_hatena = true;
			}
		}
		return;
	}

	// ★ハテナブロック、隠しブロック、アイテム入りのレンガブロック（gx == 100 のスター）を叩いた場合
	bool is_item_block = (map[gy][gx] == ePanelID::eHatena) ||
		(map[gy][gx] == ePanelID::eBlock && gx == 100) ||
		(map[gy][gx] == ePanelID::eHiddenBlock);

	//スター入り以外のレンガたち
	bool renga = (map[gy][gx] == ePanelID::eBlock)&&(gx!=100);

	if (is_item_block)
	{
		// 1. 叩き済みブロック（ekaraBlock）へ変更する
		Vector2 stagePos(
			gx * StageData::CHIP_SIZE + StageData::STAGE_OFFSET.x + 1.0f,
			gy * StageData::CHIP_SIZE + StageData::STAGE_OFFSET.y + 1.0f
		);
		StageData::Get()->SetPanelData(ePanelID::ekaraBlock, stagePos, 1, 1);

		// 2. まだこのフレームでブロック判定を処理していなければ記録する
		if (!is_hit_hatena)
		{
			hatena_spawn_pos.x = gx * draw_chip_size + (draw_chip_size - 40.0f) / 2.0f;
			hatena_spawn_pos.y = gy * draw_chip_size;
			is_hit_hatena = true;
		}
	}

	if (renga)
	{
		if (state == deka || state == fire)
		{
			//Skyに変更する（消す）
			Vector2 stagePos(
				gx * StageData::CHIP_SIZE + StageData::STAGE_OFFSET.x + 1.0f,
				gy * StageData::CHIP_SIZE + StageData::STAGE_OFFSET.y + 1.0f
			);
			StageData::Get()->SetPanelData(ePanelID::eSky, stagePos, 1, 1);

			//破壊したブロックの中心ワールド座標を記録
			broken_block_pos.x = (gx + 0.5f) * draw_chip_size;
			broken_block_pos.y = (gy + 0.5f) * draw_chip_size;
			is_block_broken = true;

			if (se_blockbreak_handle!=-1)
			{
				PlaySoundMem(se_blockbreak_handle, DX_PLAYTYPE_BACK);
			}
		}
		else
		{
			if (se_block_handle != -1)
			{
				PlaySoundMem(se_block_handle, DX_PLAYTYPE_BACK);
			}
		}

	}
}

void Mario::MoveAnimation(float delta_second)
{
	// ゴール完了後（お城に入った後）はマリオの画像を消したままにする
	if (goal_phase == Goal_Clear)
	{
		image = -1;
		return;
	}

	// ゴール掴まり中（滑り降り・反対側ポーズ中）は専用スプライトを表示する
	if (goal_phase == Goal_Slide || goal_phase == Goal_Turn)
	{
		// UpdateGoalでセットした番号（8または9）に合わせて表示（ちび・デカ・ファイア共通）
		int idx = (animation_num == 9) ? 8 : 7;
		image = animation[idx];
		return;
	}

	if (is_PowerUp)
	{
		return;
	}

	if (!is_animation)
	{
		animation_num = 0;
		animation_time = 0.0f;
		image = animation[0];
		return;
	}

	// 再生するコマの順番を定義（4ステップで1周：中→右→中→左）
	const int tibi_frames[4] = { 2, 3, 2, 1 };
	const int deka_frames[4] = { 3, 4, 3, 2 };

	animation_time += delta_second;

	// 速度に応じて間隔を変える
	float interval = 0.15f;
	if (is_dash)
	{
		interval = 0.1f; // ダッシュ時は速くする
	}

	if (animation_time >= interval)
	{
		animation_time = 0.0f;
		animation_num = (animation_num + 1) % 4; // 0 → 1 → 2 → 3 → 0 とループ
	}

	// 現在の状態に合わせて画像をセット（変身した瞬間に即座に正しい画像になる）
	if (state == tibi)
	{
		image = animation[tibi_frames[animation_num]];
	}
	else if (state == deka || state == fire)
	{
		image = animation[deka_frames[animation_num]];
	}
}

void Mario::PowerUpAnimation(float delta_second)
{
	if (is_PowerUp == false)
	{
		return;
	}
	if (state == tibi)
	{
		animation = PowerUp_animation;
		const int PowerUp_frames[7] = { 0, 1, 0, 1, 2, 1, 2 };

		PowerUp_animation_time += delta_second;

		if (PowerUp_animation_time >= 0.15f)
		{
			PowerUp_animation_time = 0.0f;
			PowerUp_animation_num++;

			if (PowerUp_animation_num >= 7)
			{
				PowerUp_animation_num = 0;
				is_PowerUp = false;

				state = deka;
			}
		}
		image = animation[PowerUp_frames[PowerUp_animation_num]];
	}
	if (state == deka)
	{
		animation = PowerUp_fire_animation;
		const int PowerUp_fire_frames[8] = { 0,9,18,27 ,0,9,18,27 };

		PowerUp_animation_time += delta_second;

		if (PowerUp_animation_time >= 0.15f)
		{
			PowerUp_animation_time = 0.0f;
			PowerUp_animation_num ++;

			if (PowerUp_animation_num >= 8)
			{
				PowerUp_animation_num = 0;
				is_PowerUp = false;

				state = fire;
			}
		}
		image = animation[PowerUp_fire_frames[PowerUp_animation_num]];
	}
}

void Mario::DethAnimation(float delta_second)
{
	// 穴に落ちてすでに画面下（900以上）にいる場合は即完了にする
	if (location.y >= 900.0f)
	{
		DethState = Dead;
		return;
	}

	image = animation[6];
	animation_time += delta_second;
	switch (DethState)
	{
	case 0:
		if (animation_time >= 1.5f)
		{
			DethState = Up;
		}
		break;
	case 1:
		location.y -= 5.0f;
		if (location.y <= 486.0f)
		{
			animation_time = 0.0f;
			DethState = Fall;
		}
		break;
	case 2:
		velocity.y += gravity * delta_second;
		velocity.x = 0.0f;
		Movement(delta_second);
		if (location.y >= 900.0f)
		{
			DethState = Dead;
		}
		break;
	default:
		break;
	}
}

void Mario::UpdateCollision()
{
	collisionLeft = location.x - collisionWidth / 2;
	collisionRight = location.x + collisionWidth / 2;

	collisionTop = location.y - collisionHeight / 2;
	collisionBottom = location.y + collisionHeight / 2;
}

void Mario::Tibi()
{
	collisionWidth = 48.0f;
	collisionHeight = 64.0f;
	animation = Tibi_a;
}

void Mario::Deka()
{
	collisionWidth = 48.0f;
	collisionHeight = 128.0f;
	animation = Deka_a;
}

void Mario::Fire()
{
	collisionWidth = 48.0f;
	collisionHeight = 128.0f;
	animation = Fire_a;
}

void Mario::Jump(float delta_second)
{
	if (is_jumptrigger && is_Ground)
	{
		velocity.y = -jump;
		is_Ground = false;
		jumpheldtime = 0.0f;

		is_jumptrigger = false;
	}
	if (is_jumpheld && !is_Ground && velocity.y < 0.0f && jumpheldtime < maxjumpheldtime)
	{
		velocity.y -= jumpBoost * delta_second;
		jumpheldtime += delta_second;
	}
}

void Mario::Dash(float delta_second)
{
	if (is_dash)
	{
		acceleration = dashAcceleration;
		maxSpeed = dashMaxSpeed;
	}
	else
	{
		acceleration = walkAcceleration;
		maxSpeed = walkMaxSpeed;
	}
}

bool Mario::isStar()
{
	return star_mode = false;
}
