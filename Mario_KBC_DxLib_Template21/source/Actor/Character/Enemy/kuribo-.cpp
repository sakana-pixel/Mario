#include "kuribo-.h"
#include "../../../File/StageData.h" // ※環境に合わせてパスを調整してください
#include"../../../File/AssetContainer.h"
#include <DxLib.h>

#define D_GRAVITY 1000.0f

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
		return true;
	default:
		return false;
	}
}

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

Kuribo::Kuribo()
	: Character()
	, move_animation(nullptr)
	, animation_time(0.0f)
	, animation_num(0)
	, move_direction(-1)
	, is_crushed(false)
	, delete_timer(0.0f)
	, is_blown_away(false)
	, se_stepon_handle(-1)
	, se_kick_handle(-1)
{
}

Kuribo::Kuribo(const Vector2& spawn_pos)
	: Kuribo()
{
	location = spawn_pos;
}

Kuribo::~Kuribo()
{
	Finalize();
}

void Kuribo::Initialize()
{
	speed = 60.0f;
	radius = 10.0f;
	direction = FALSE; // 左向き

	move_animation = new DivSprite("Enemy/kuribo.png", 3, 1);
	if (move_animation != nullptr)
	{
		image = (*move_animation)[0];

		int w = 0, h = 0;
		GetGraphSize(image, &w, &h);
		if (w > 0)
		{
			scale = (768.0f / 14.0f) / static_cast<double>(w);
		}
	}

	se_stepon_handle = AssetContainer::Get()->GetSound("SE_StepOn.wav");                // 敵を踏みつけた時のSEのハンドル
	se_kick_handle = AssetContainer::Get()->GetSound("SE_Kick.wav");                  // 甲羅などを蹴った時のSEのハンドル
}

void Kuribo::Update(float delta_second)
{
	// 踏まれて潰れた後
	if (is_crushed)
	{
		
		delete_timer += delta_second;
		if (delete_timer >= 0.5f)
		{
			// 削除フラグがあればここで立てる（例: is_dead = true;）
		}
		return;
	}
	if (is_blown_away)
	{
		
		velocity.y += 1000.0f * delta_second; // 重力で落下
		location += velocity * delta_second;
		return; // 壁や床の当たり判定はスキップして画面外へ落とす
	}

	const float draw_chip_size = 768.0f / 14.0f;
	int w = 0, h = 0;
	GetGraphSize(image, &w, &h);
	float half_w = (w * 0.5f) * static_cast<float>(scale);
	float half_h = (h * 0.5f) * static_cast<float>(scale);

	// 1. 横移動と壁・土管の当たり判定
	velocity.x = static_cast<float>(move_direction);
	location.x += velocity.x * speed * delta_second;

	// 足元の床に引っかからないよう、上下少し内側の2点で壁チェック
	float check_top = location.y - half_h * 0.6f;
	float check_bottom = location.y + half_h * 0.6f;

	if (move_direction < 0)
	{
		float left_edge = location.x - half_w;
		if (CheckStageSolid(left_edge, check_top) || CheckStageSolid(left_edge, check_bottom))
		{
			int gx = static_cast<int>(left_edge / draw_chip_size);
			location.x = (gx + 1) * draw_chip_size + half_w;
			move_direction = 1;
			direction = TRUE;
		}
	}
	else if (move_direction > 0)
	{
		float right_edge = location.x + half_w;
		if (CheckStageSolid(right_edge, check_top) || CheckStageSolid(right_edge, check_bottom))
		{
			int gx = static_cast<int>(right_edge / draw_chip_size);
			location.x = gx * draw_chip_size - half_w;
			move_direction = -1;
			direction = FALSE;
		}
	}

	// 2. 重力・縦移動と床・穴の当たり判定
	velocity.y += D_GRAVITY * delta_second;
	location.y += velocity.y * delta_second;

	// 横の壁に誤反応しないよう、左右少し内側の2点で足元チェック
	float foot_y = location.y + half_h;
	float foot_left = location.x - half_w * 0.7f;
	float foot_right = location.x + half_w * 0.7f;

	if (velocity.y >= 0.0f && (CheckStageSolid(foot_left, foot_y) || CheckStageSolid(foot_right, foot_y)))
	{
		int gy = static_cast<int>(foot_y / draw_chip_size);
		location.y = gy * draw_chip_size - half_h;
		velocity.y = 0.0f;
	}

	// 歩行アニメーション（0番と1番を交互に切り替え）
	if (move_animation != nullptr)
	{
		animation_time += delta_second;
		if (animation_time >= 0.2f)
		{
			animation_num = (animation_num == 0) ? 1 : 0;
			image = (*move_animation)[animation_num];
			animation_time = 0.0f;
		}
	}
}

void Kuribo::Finalize()
{
	if (move_animation != nullptr)
	{
		delete move_animation;
		move_animation = nullptr;
	}
}

eActorTag Kuribo::GetActorTag() const
{
	return eActorTag::eEnemy;
}

void Kuribo::OnHitCollisionEnter(Actor* actor)
{
	if (actor == nullptr || is_crushed) return;

	eActorTag tag = actor->GetActorTag();
	if (tag == eActorTag::eWall || tag == eActorTag::eEnemy)
	{
		// 壁や他の敵に当たったら反転
		move_direction *= -1;
		direction = (move_direction > 0) ? TRUE : FALSE;
	}
}

void Kuribo::Crush()
{
	if (is_crushed) return;

	is_crushed = true;
	delete_timer = 0.0f; // 0.5秒間つぶれた画像を表示してから消す
	velocity = Vector2(0.0f, 0.0f);
	if (move_animation != nullptr)
	{
		image = (*move_animation)[2]; // 潰れ画像
	}
	if (se_stepon_handle != -1)
	{
		PlaySoundMem(se_stepon_handle, DX_PLAYTYPE_BACK);
	}
}

void Kuribo::BlowAway(float shell_vx)
{
	if (is_crushed || is_blown_away) return;

	is_blown_away = true;
	if (move_animation != nullptr)
	{
		image = (*move_animation)[0];
	}
	velocity.x = (shell_vx >= 0.0f) ? 120.0f : -120.0f;
	velocity.y = -350.0f;

	if (se_kick_handle != -1)
	{
		PlaySoundMem(se_kick_handle, DX_PLAYTYPE_BACK);
	}
}

void Kuribo::Draw() const
{
	Draw(0.0f);
}

void Kuribo::Draw(float camera_x) const
{
	if (is_blown_away)
	{
		// 上下逆さま（3.141592f = 180度回転）で描画
		DrawRotaGraphF(location.x - camera_x, location.y, scale, 3.14159265, image, TRUE);
	}
	else
	{
		// 通常時は親クラスの描画処理をそのまま使う
		Character::Draw(camera_x);
	}
}