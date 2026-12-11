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
	const float draw_chip_size = 768.0f / 14.0f;

	int gx = static_cast<int>(wx / draw_chip_size);
	int gy = static_cast<int>(wy / draw_chip_size);

	if (gy < 0 || gy >= 14 || gx < 0)
	{
		return false;
	}

	const auto& map = StageData::Get()->GetAll();

	if (gy >= static_cast<int>(map.size()) || gx >= static_cast<int>(map[gy].size()))
	{
		return false;
	}

	return IsSolidPanel(map[gy][gx]);
}

static bool CheckBlockSolid(float wx, float wy)
{
	const float draw_chip_size = 768.0f / 14.0f;
	int gx = static_cast<int>(wx / draw_chip_size);
	int gy = static_cast<int>(wy / draw_chip_size);

	if (gy < 0 || gy >= 14 || gx < 0)
	{
		return false;
	}

	const auto& map = StageData::Get()->GetAll();
	if (gy >= static_cast<int>(map.size()) || gx >= static_cast<int>(map[gy].size()))
	{
		return false;
	}

	ePanelID id = map[gy][gx];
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
	, Tibi_a("Mario/mario.png", 9, 1)
	, Deka_a("Mario/dekamario.png", 10, 1)
	, Fire_a("Mario/faiyamario.png", 9, 1)
	, PowerUp_animation("Mario/dekamarimation.png", 3, 1)
	, PowerUp_fire_animation("Mario/starmario.png", 9, 4)
	, Tibi_star_animation("Mario/starsmallmario.png", 8, 4)
	, Fireball("Mario/fireball.png")
	, animation(Tibi_a)
	, star_mode(false)
	, star_timer(0.0f)
	, is_animation(false)
	, is_Ground(true)
	, is_jumptrigger(false)
	, is_jumpheld(false)
	, is_dash(false)
	, is_deth(false)
	, is_PowerUp(false)
	, animation_flag(true)
	, se_block_handle(-1)
	, se_blockbreak_handle(-1)
	, se_degeneration_handle(-1)
	, se_fireball_handle(-1)
	, se_powerup_handle(-1)
	, se_superjump_handle(-1)
{
}

Mario::~Mario()
{
}

void Mario::StartGoal(float poleX, float groundY)
{
	if (goal_phase != Goal_None) return;

	goal_phase = Goal_Slide;
	goal_pole_x = poleX;
	goal_ground_y = groundY;
	goal_timer = 0.0f;
	is_pole_touched_trigger = true;

	velocity = Vector2(0.0f, 0.0f);
	location.x = poleX - collisionWidth * 0.25f;
	direction = FALSE;
	is_animation = false;
}

void Mario::UpdateGoal(float delta_second)
{
	const float halfH = collisionHeight / 2.0f;

	switch (goal_phase)
	{
	case Goal_Slide:
	{
		const float draw_chip_size = 768.0f / 14.0f;
		const float slideSpeed = 90.0f;

		location.y += slideSpeed * delta_second;
		if (location.y + halfH >= goal_ground_y)
		{
			location.y = goal_ground_y - halfH;
			animation_num = 9;
		}
		else
		{
			animation_num = 8;
		}

		if (goal_flag_gx != -1 && goal_flag_gy != -1 && goal_flag_gy < goal_bottom_gy)
		{
			goal_flag_y += slideSpeed * delta_second;
			int nextFlagGy = static_cast<int>(std::floor(goal_flag_y / draw_chip_size));

			if (nextFlagGy > goal_flag_gy)
			{
				ePanelID emptyId = (goal_flag_gx == goal_pole_gx) ? ePanelID::ePole : ePanelID::eNone;
				StageData::Get()->ChangePanel(goal_flag_gx, goal_flag_gy, emptyId);
				goal_flag_gy++;
				StageData::Get()->ChangePanel(goal_flag_gx, goal_flag_gy, ePanelID::eFlag);
			}
		}

		bool isMarioLanded = (location.y + halfH >= goal_ground_y);
		bool isFlagBottom = (goal_flag_gx == -1 || goal_flag_gy == -1 || goal_flag_gy >= goal_bottom_gy);

		if (isMarioLanded && isFlagBottom)
		{
			goal_timer += delta_second;

			if (goal_timer >= 0.5f)
			{
				goal_phase = Goal_Turn;
				goal_timer = 0.0f;

				location.x = goal_pole_x + collisionWidth * 0.5f;
				direction = TRUE;
				animation_num = 9;
			}
		}
		break;
	}

	case Goal_Turn:
		goal_timer += delta_second;
		if (goal_timer >= 0.8f)
		{
			goal_phase = Goal_Walk;
			goal_timer = 0.0f;
			direction = FALSE;
			is_animation = true;
			is_goal_walk_trigger = true;
		}
		break;

	case Goal_Walk:
	{
		const float draw_chip_size = 768.0f / 14.0f;

		location.x += 120.0f * delta_second;

		velocity.y += gravity * delta_second;
		location.y += velocity.y * delta_second;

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

		if (goal_timer >= 2.5f)
		{
			is_animation = false;
			goal_phase = Goal_Clear;
			image = -1;
		}
		break;
	}

	case Goal_Clear:
		image = -1;
		break;

	default:
		break;
	}
}

void Mario::Initialize()
{
	AssetContainer* container = AssetContainer::Get();
	const float chip = 768.0f / 14.0f; // ステージの1マスサイズ（約54.86px）

	location = Vector2(155.0f, 626.0f);
	previousLocation = location;
	scale = 2.0f;

	speed = 1.0f;
	gravity = 1100.0f;
	walkAcceleration = 400.0f;
	dashAcceleration = 700.0f;
	walkMaxSpeed = 250.0f;
	dashMaxSpeed = 300.0f;
	friction = 600.0f;
	airFriction = 50.0f;

	jump = 450.0f;
	jumpBoost = 1500.0f;
	jumpheldtime = 0.0f;
	maxjumpheldtime = 0.25f;

	radius = 10.0f;
	collisionWidth = chip * 0.8f;
	collisionHeight = chip; // ちびマリオは1マス分（約54.86px）

	is_invincible = false;
	invincible_time = 0.0f;
	invincible_duration = 2.0f;

	is_damage_animation = false;
	damage_animation_time = 0.0f;

	flag = 0.0f;
	star_mode = false;
	star_timer = 0.0f;
	image = animation[0];

	se_block_handle = container->GetSound("SE_Block.wav");
	se_blockbreak_handle = AssetContainer::Get()->GetSound("SE_BlockBreak.wav");
	se_superjump_handle = AssetContainer::Get()->GetSound("SE_SuperJump.wav");
}

void Mario::Update(float delta_second)
{
	if (is_deth != true)
	{
		if (goal_phase != Goal_None)
		{
			UpdateGoal(delta_second);
			UpdateCollision();
			MoveAnimation(delta_second);
			return;
		}

		previousLocation = location;

		if (!is_damage_animation)
		{
			InputCheck(delta_second);
			Jump(delta_second);
		}
		else
		{
			damage_animation_time += delta_second;
			if (damage_animation_time >= 0.8f)
			{
				is_damage_animation = false;
				damage_animation_time = 0.0f;
			}
		}

		velocity.y += gravity * delta_second;

		PowerUpAnimation(delta_second);

		// 無敵時間の管理（被弾後）
		if (is_invincible)
		{
			invincible_time += delta_second;

			if (invincible_time >= invincible_duration)
			{
				is_invincible = false;
				invincible_time = 0.0f;
			}
		}

		// スター無敵時間の管理
		if (star_mode)
		{
			star_timer -= delta_second;
			if (star_timer <= 0.0f)
			{
				star_mode = false;
				star_timer = 0.0f;
			}
		}

		if (is_PowerUp && state == tibi)
		{
			collisionWidth = 48.0f;
			collisionHeight = 134.0f;
		}
		else
		{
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
		}

		Movement(delta_second);

		is_Ground = false;

		CheckBlockCollision();
		UpdateCollision();

		if (location.y >= 900)
		{
			deth();
		}

		MoveAnimation(delta_second);

		if (is_damage_animation)
		{
			int frame = static_cast<int>(damage_animation_time / 0.1f) % 2;

			if (damage_before_state == deka)
			{
				
				image = (frame == 0) ? Deka_a[0] : Tibi_a[0];
			}
			else if (damage_before_state == fire)
			{
				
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

	// ダメージ縮小点滅中（デカ→ちび）の大きいコマ表示時
	if (is_damage_animation &&
		damage_before_state == deka)
	{
		int frame = static_cast<int>(
			damage_animation_time / 0.1f) % 2;

		if (frame == 0)
		{
			drawY -= 38.0f;
		}
	}

	// 進化アニメーション中（tibi → deka）の足元位置補正
	if (is_PowerUp && state == tibi)
	{
		drawY -= 38.0f;
	}

	Actor::DrawAtY(drawY);
}

void Mario::OnHitCollisionEnter(Actor* actor)
{
	if (actor == nullptr) return;

	eActorTag tag = actor->GetActorTag();

	if (tag == eActorTag::eItem_Mushroom)
	{
		if (state == tibi && !is_PowerUp)
		{
			PowerUp_animation_num = 0;
			PowerUp_animation_time = 0.0f;
			is_PowerUp = true;
		}
	}
	if (tag == eActorTag::eItem_FireFlower)
	{
		if (state == tibi || state == deka)
		{
			PowerUp_animation_num = 0;
			PowerUp_animation_time = 0.0f;
			is_PowerUp = true;
		}
	}
	if (tag == eActorTag::eItem_SuperStar)
	{
		// game_speed = 2.0f 環境で実時間10秒にするため 20.0f をセット
		star_mode = true;
		star_timer = 20.0f;
	}
	if (tag == eActorTag::eItem_OneUpMushroom)
	{
		// 1UPキノコ（InGameScene側でstock++）
	}
}

eActorTag Mario::GetActorTag() const
{
	return eActorTag::ePlayer;
}

Vector2 Mario::GetPreviousLocation() const
{
	return previousLocation;
}

bool Mario::GetPowerUp()
{
	return is_PowerUp;
}

void Mario::SetGround(bool ground)
{
	is_Ground = ground;
}

Vector2 Mario::GetVelocity() const
{
	return velocity;
}

void Mario::SetVelocityY(float value)
{
	velocity.y = value;
}

void Mario::SetVelocityX(float value)
{
	velocity.x = value;
}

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
	// スター中・無敵中・被弾アニメ中はダメージ無効
	if (star_mode || is_invincible || is_damage_animation)
	{
		return;
	}

	if (state == tibi)
	{
		deth();
		return;
	}

	const float chip = 768.0f / 14.0f;
	damage_before_state = state;
	float oldHeight = collisionHeight;

	if (state == deka)
	{
		
		state = tibi;
	}
	else if (state == fire)
	{
		
		state = deka;
	}

	float newHeight = (state == tibi) ? chip : (chip * 2.0f);
	location.y += (oldHeight - newHeight) / 2.0f;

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

	is_dash = flag != 0 && (InputManager::GetButtonState(XINPUT_BUTTON_B) == eInputState::eHeld || InputManager::GetKeyState(KEY_INPUT_D) == eInputState::eHeld);

	Dash(delta_second);

	is_animation = (flag != 0);

	if (flag != 0)
	{
		velocity.x += flag * acceleration * delta_second;
	}
	else
	{
		float currentFriction = is_Ground ? friction : airFriction;

		if (velocity.x > 0.0f)
		{
			velocity.x -= currentFriction * delta_second;
			if (velocity.x < 0.0f) velocity.x = 0.0f;
		}
		else if (velocity.x < 0.0f)
		{
			velocity.x += currentFriction * delta_second;
			if (velocity.x > 0.0f) velocity.x = 0.0f;
		}
	}

	if (velocity.x > maxSpeed)
	{
		velocity.x = maxSpeed;
	}
	else if (velocity.x < -maxSpeed)
	{
		velocity.x = -maxSpeed;
	}

	is_jumptrigger =
		InputManager::GetButtonState(XINPUT_BUTTON_A) == eInputState::ePressed ||
		InputManager::GetKeyState(KEY_INPUT_SPACE) == eInputState::ePressed;

	is_jumpheld =
		InputManager::GetButtonState(XINPUT_BUTTON_A) == eInputState::eHeld ||
		InputManager::GetKeyState(KEY_INPUT_SPACE) == eInputState::eHeld;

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

	float previousLeft = previousLocation.x - halfW;
	float previousRight = previousLocation.x + halfW;

	float currentLeft = location.x - halfW;
	float currentRight = location.x + halfW;

	float top = location.y - halfH;
	float bottom = location.y + halfH;

	// 横方向の当たり判定
	int startY = static_cast<int>(std::floor((top + 2.0f) / draw_chip_size));
	int endY = static_cast<int>(std::floor((bottom - 2.0f) / draw_chip_size));

	if (velocity.x > 0.0f)
	{
		int startX = static_cast<int>(std::floor(previousRight / draw_chip_size));
		int endX = static_cast<int>(std::floor(currentRight / draw_chip_size));

		for (int gx = startX; gx <= endX; gx++)
		{
			float blockLeft = gx * draw_chip_size;

			for (int gy = startY; gy <= endY; gy++)
			{
				float blockCenterX = blockLeft + draw_chip_size / 2.0f;
				float blockCenterY = gy * draw_chip_size + draw_chip_size / 2.0f;

				if (CheckStageSolid(blockCenterX, blockCenterY))
				{
					if (previousRight <= blockLeft && currentRight >= blockLeft)
					{
						location.x = blockLeft - halfW;
						velocity.x = 0.0f;
						break;
					}
				}
			}

			if (velocity.x == 0.0f) break;
		}
	}
	else if (velocity.x < 0.0f)
	{
		int startX = static_cast<int>(std::floor(previousLeft / draw_chip_size));
		int endX = static_cast<int>(std::floor(currentLeft / draw_chip_size));

		for (int gx = startX; gx >= endX; gx--)
		{
			float blockRight = (gx + 1) * draw_chip_size;

			for (int gy = startY; gy <= endY; gy++)
			{
				float blockCenterX = gx * draw_chip_size + draw_chip_size / 2.0f;
				float blockCenterY = gy * draw_chip_size + draw_chip_size / 2.0f;

				if (CheckStageSolid(blockCenterX, blockCenterY))
				{
					if (previousLeft >= blockRight && currentLeft <= blockRight)
					{
						location.x = blockRight + halfW;
						velocity.x = 0.0f;
						break;
					}
				}
			}

			if (velocity.x == 0.0f) break;
		}
	}

	// 床との当たり判定
	top = location.y - halfH;
	bottom = location.y + halfH;

	if (velocity.y >= 0.0f)
	{
		float footLeft = location.x - halfW * 0.7f;
		float footRight = location.x + halfW * 0.7f;
		float footY = bottom;

		if (CheckStageSolid(footLeft, footY) || CheckStageSolid(footRight, footY))
		{
			int gy = static_cast<int>(std::floor(footY / draw_chip_size));
			float groundY = gy * draw_chip_size;

			location.y = groundY - halfH;
			velocity.y = 0.0f;
			is_Ground = true;
		}
	}
	// 頭上のブロックとの当たり判定（隠しブロック対応）
	else if (velocity.y < 0.0f)
	{
		float headLeft = location.x - halfW * 0.7f;
		float headRight = location.x + halfW * 0.7f;
		float previousTop = previousLocation.y - halfH;

		const auto& map = StageData::Get()->GetAll();
		int gy = static_cast<int>(std::floor(top / draw_chip_size));
		int gxLeft = static_cast<int>(std::floor(headLeft / draw_chip_size));
		int gxRight = static_cast<int>(std::floor(headRight / draw_chip_size));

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
			int HitGx = hitLeft ? gxLeft : gxRight;
			bool isTargetHidden = hitLeft ? hiddenLeft : hiddenRight;

			if (!isTargetHidden || previousTop >= blockBottom - 2.0f)
			{
				location.y = blockBottom + halfH;
				velocity.y = 0.0f;
				HitBlock(HitGx, gy);
			}
		}
	}

	// ステージ上のコイン（ePanelID::eCoin）との接触判定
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
					StageData::Get()->ChangePanel(gx, gy, ePanelID::eNone);
					collected_coin_count++;
				}
			}
		}
	}

	// ゴールポールとの接触判定
	if (goal_phase == Goal_None)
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

				ePanelID id = map[gy][gx];
				if (id == ePanelID::ePole || id == ePanelID::eFlag || id == ePanelID::ePoleTop)
				{
					int poleGx = gx;
					if (id == ePanelID::eFlag && gx + 1 < static_cast<int>(map[gy].size()))
					{
						ePanelID rightId = map[gy][gx + 1];
						if (rightId == ePanelID::ePole || rightId == ePanelID::ePoleTop)
						{
							poleGx = gx + 1;
						}
					}

					float poleCenterX = poleGx * draw_chip_size + draw_chip_size / 2.0f;

					float groundY = 14.0f * draw_chip_size;
					int bottomGy = static_cast<int>(map.size()) - 1;
					for (int searchY = gy; searchY < static_cast<int>(map.size()); searchY++)
					{
						if (IsSolidPanel(map[searchY][poleGx]))
						{
							groundY = searchY * draw_chip_size;
							bottomGy = searchY - 1;
							break;
						}
					}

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
	const auto& map = StageData::Get()->GetAll();

	if (gy < 0 || gy >= static_cast<int>(map.size()) ||
		gx < 0 || gx >= static_cast<int>(map[gy].size()))
	{
		return;
	}

	if (map[gy][gx] == ePanelID::eBlock && (gx == 93 || gx == 94))
	{
		if (multi_coin_left > 0)
		{
			multi_coin_left--;

			if (multi_coin_left <= 0)
			{
				Vector2 stagePos(
					gx * StageData::CHIP_SIZE + StageData::STAGE_OFFSET.x + 1.0f,
					gy * StageData::CHIP_SIZE + StageData::STAGE_OFFSET.y + 1.0f
				);
				StageData::Get()->SetPanelData(ePanelID::ekaraBlock, stagePos, 1, 1);
			}

			if (!is_hit_hatena)
			{
				hatena_spawn_pos.x = gx * draw_chip_size + (draw_chip_size - 40.0f) / 2.0f;
				hatena_spawn_pos.y = gy * draw_chip_size;
				is_hit_hatena = true;
			}
		}
		return;
	}

	bool is_item_block = (map[gy][gx] == ePanelID::eHatena) ||
		(map[gy][gx] == ePanelID::eBlock && gx == 100) ||
		(map[gy][gx] == ePanelID::eHiddenBlock);

	bool renga = (map[gy][gx] == ePanelID::eBlock) && (gx != 100);

	if (is_item_block)
	{
		Vector2 stagePos(
			gx * StageData::CHIP_SIZE + StageData::STAGE_OFFSET.x + 1.0f,
			gy * StageData::CHIP_SIZE + StageData::STAGE_OFFSET.y + 1.0f
		);
		StageData::Get()->SetPanelData(ePanelID::ekaraBlock, stagePos, 1, 1);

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
			Vector2 stagePos(
				gx * StageData::CHIP_SIZE + StageData::STAGE_OFFSET.x + 1.0f,
				gy * StageData::CHIP_SIZE + StageData::STAGE_OFFSET.y + 1.0f
			);
			StageData::Get()->SetPanelData(ePanelID::eSky, stagePos, 1, 1);

			broken_block_pos.x = (gx + 0.5f) * draw_chip_size;
			broken_block_pos.y = (gy + 0.5f) * draw_chip_size;
			is_block_broken = true;

			if (se_blockbreak_handle != -1)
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
	if (goal_phase == Goal_Clear)
	{
		image = -1;
		return;
	}

	if (goal_phase == Goal_Slide || goal_phase == Goal_Turn)
	{
		int idx = (animation_num == 9) ? 8 : 7;
		image = animation[idx];
		return;
	}

	if (is_PowerUp)
	{
		return;
	}

	const int tibi_frames[4] = { 2, 3, 2, 1 };
	const int deka_frames[4] = { 3, 4, 3, 2 };

	if (!is_animation)
	{
		animation_num = 0;
		animation_time = 0.0f;
	}
	else
	{
		animation_time += delta_second;
		float interval = is_dash ? 0.1f : 0.15f;

		if (animation_time >= interval)
		{
			animation_time = 0.0f;
			animation_num = (animation_num + 1) % 4;
		}
	}

	// スター中の4色点滅・終了予告点滅（game_speed = 2.0f に合わせ残り5.0f＝実時間2.5秒で減速）
	if (star_mode)
	{
		float blink_speed = (star_timer > 5.0f) ? 10.0f : 4.0f;
		int color_row = static_cast<int>(star_timer * blink_speed) % 4;

		if (state == tibi)
		{
			int col = is_animation ? tibi_frames[animation_num] : 0;
			image = Tibi_star_animation[color_row * 8 + col];
		}
		else
		{
			int col = is_animation ? deka_frames[animation_num] : 0;
			image = PowerUp_fire_animation[color_row * 9 + col];
		}
		return;
	}

	if (!is_animation)
	{
		image = animation[0];
		return;
	}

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

		// 進化開始の最初の1回だけ、足元基準で中心座標と当たり判定をデカサイズへ引き上げる
		if (PowerUp_animation_num == 0 && PowerUp_animation_time == 0.0f)
		{
			location.y -= 35.0f; // (134.0f - 64.0f) / 2.0f
		}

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
				Deka();
				UpdateCollision();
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
			PowerUp_animation_num++;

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
	const float chip = 768.0f / 14.0f;
	collisionWidth = chip * 0.8f;
	collisionHeight = chip;
	animation = Tibi_a;
}

void Mario::Deka()
{
	collisionWidth = 48.0f;
	collisionHeight = 128.0f; // 134.0f から 128.0f に変更（3px分だけ靴底を地面へ下ろす）
	animation = Deka_a;
}

void Mario::Fire()
{
	collisionWidth = 48.0f;
	collisionHeight = 128.0f; // 134.0f から 128.0f に変更
	animation = Fire_a;
}


void Mario::Jump(float delta_second)
{
	if (is_jumptrigger && is_Ground)
	{
		if (se_superjump_handle != -1)
		{
			PlaySoundMem(se_superjump_handle, DX_PLAYTYPE_BACK);
		}
		velocity.y = -jump;
		is_Ground = false;
		jumpheldtime = 0.0f;

		is_jumptrigger = false;
	}
	if (is_jumpheld && !is_Ground && velocity.y < 0.0f && jumpheldtime < maxjumpheldtime)
	{
		if (se_superjump_handle != -1)
		{
			PlaySoundMem(se_superjump_handle, DX_PLAYTYPE_BACK);
		}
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
	return star_mode;
}