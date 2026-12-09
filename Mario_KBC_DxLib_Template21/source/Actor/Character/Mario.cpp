#define NOMINMAX
#include <algorithm>
#include <cmath>
#include "Mario.h"

#include "../../File/AssetContainer.h"
#include "../../File/stageData.h"
#include "../../Input/InputManager.h"
#include <DxLib.h>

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

Mario::Mario()
	: Character()
	, animation_time()
	, animation_num()
	, state(tibi)
	, level(0)
	, Tibi_a("Mario/mario.png", 9, 1) // 9コマ×1行のスプライトシートを読み込み
	, Deka_a("Mario/dekamario.png",10,1)
	, Fire_a("Mario/faiyamario.png", 9, 1)
	, animation(Tibi_a)
	, is_animation(false)
	, is_Ground(true)
	, is_jumptrigger(false)
	, is_jumpheld(false)
	, is_dash(false)
	, animation_flag(true)
{

}

Mario::~Mario()
{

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

	// 状態フラグ・初期画像設定
	flag = 0.0f;
	star_mode = false;
	image = animation[0];
}

void Mario::Update(float delta_second)
{
	// 移動前の位置を保存（壁めり込み判定などで使用）
	previousLocation = location;

	// ユーザー入力の取得と速度計算
	InputCheck(delta_second);

	// ジャンプ処理
	Jump(delta_second);

	// 重力による落下速度の加算
	velocity.y += gravity * delta_second;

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

	// 移動アニメーションの更新
	MoveAnimation(delta_second);
}

void Mario::Finalize()
{

}

void Mario::OnHitCollisionEnter(Actor* actor)
{
	if (actor == nullptr) return;

	eActorTag tag = actor->GetActorTag();

	if (tag == eActorTag::eItem_Mushroom)
	{
		// キノコを取得した際の処理
		if (state == tibi)
		{
			state = deka; // デカマリオに変身
			level = 1; // スーパーマリオに変身
		}
	}
	if (tag == eActorTag::eItem_FireFlower)
	{
		// ファイアマリオ
		if (state == tibi)
		{
			state = deka;
			level = 1; // スーパーマリオに変身
		}
		else if (state == deka)
		{
			state = fire; // ファイアマリオに変身
			level = 2; // ファイアマリオに変身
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
	if (state == tibi)
	{
		// 小マリオの状態でダメージを受けた場合、ゲームオーバー処理などを行う
	}
	else if (state == deka)
	{
		// スーパーマリオの状態でダメージを受けた場合、小マリオに戻る
		state = tibi;
		level = 0;
	}
	else if (state == fire)
	{
		// ファイアマリオの状態でダメージを受けた場合、スーパーマリオに戻る
		state = deka;
		level = 1;
	}
}

void Mario::deth()
{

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
	// 頭上のブロックとの当たり判定
	// --------------------------------

	else if (velocity.y < 0.0f)
	{
		float headLeft = location.x - halfW * 0.7f;
		float headRight = location.x + halfW * 0.7f;

		if (CheckStageSolid(headLeft, top) ||
			CheckStageSolid(headRight, top))
		{
			int gy = static_cast<int>(std::floor(top / draw_chip_size));
			location.y = (gy + 1) * draw_chip_size + halfH;
			velocity.y = 0.0f;

			//当たったX座標のマス番号を特定
			int HitGx = -1;
			if (CheckStageSolid(headLeft, top))
			{
				HitGx = static_cast<int>(std::floor(headLeft / draw_chip_size));
			}
			else
			{
				HitGx = static_cast<int>(std::floor(headRight / draw_chip_size));
			}

			//ブロックを叩いたときの処理
			HitBlock(HitGx,gy);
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

	// ★ハテナブロック、または隠しブロック、そしてアイテム入りのレンガブロック（gx == 100 のスター）を叩いた場合
	bool is_item_block = (map[gy][gx] == ePanelID::eHatena) ||
		(map[gy][gx] == ePanelID::eBlock && gx == 100)||
		(map[gy][gx]==ePanelID::eHiddenBlock);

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
}

void Mario::MoveAnimation(float delta_second)
{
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
