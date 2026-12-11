// OneUpMushroom.cpp
#include "OneUpMushroom.h"
#include "../../File/AssetContainer.h"
#include "../../File/StageData.h"

namespace
{
	const float CHIP_DRAW_SIZE = 768.0f / 14.0f;

	// 指定座標に床・ブロックがあるか判定
	// 指定座標に床・ブロックがあるか判定
	bool IsSolidAt(float x, float y)
	{
		const auto& map = StageData::Get()->GetAll();
		if (map.empty()) return false;

		int gx = static_cast<int>(x / CHIP_DRAW_SIZE);
		int gy = static_cast<int>(y / CHIP_DRAW_SIZE);

		if (gy < 0 || gy >= static_cast<int>(map.size())) return false;
		if (gx < 0 || gx >= static_cast<int>(map[gy].size())) return false;

		ePanelID id = map[gy][gx];
		return (id == ePanelID::eWall ||
			id == ePanelID::eBlock ||
			id == ePanelID::eHatena ||
			id == ePanelID::eHardBlock ||
			id == ePanelID::ekaraBlock ||    // ★追加：叩かれた後の空ブロック
			id == ePanelID::ekara_block ||   // ★追加：叩かれた後の空ブロック
			id == ePanelID::eUnderWall ||
			id == ePanelID::eUnderBlock ||
			id == ePanelID::eDokan_a ||
			id == ePanelID::eDokan_b ||
			id == ePanelID::eDokan_c ||
			id == ePanelID::eDokan_d);
	}
}

OneUpMushroom::OneUpMushroom()
	: Actor()
	, vx(120.0f)
	, vy(0.0f)
	, width(static_cast<int>(CHIP_DRAW_SIZE))
	, height(static_cast<int>(CHIP_DRAW_SIZE))
	, state(0)
	, startY(0.0f)
	, groundY(658.0f)
	, imageHandle(-1)
{
	radius = CHIP_DRAW_SIZE * 0.45f;
}

void OneUpMushroom::Initialize()
{
	// ※実際のファイル名に合わせてください（例: "Item/1up.png" など）
	imageHandle = AssetContainer::Get()->GetImages("Item/1up_mushroom.png");
	image = imageHandle;
}

void OneUpMushroom::Spawn(float startX, float startYPos)
{
	location.x = startX;
	location.y = startYPos;
	startY = startYPos;
	vx = 120.0f;
	vy = 0.0f;
	state = 0;
	actor_state = eActorState::eActive;
}

void OneUpMushroom::Update(float delta_second)
{
	if (actor_state != eActorState::eActive) return;

	const float half = CHIP_DRAW_SIZE * 0.45f;
	const float draw_half = CHIP_DRAW_SIZE * 0.5f;

	if (state == 0)
	{
		// ブロックから1マス分せり出す
		location.y -= 60.0f * delta_second;
		if (startY - location.y >= CHIP_DRAW_SIZE)
		{
			location.y = startY - CHIP_DRAW_SIZE;
			state = 1;
		}
	}
	else if (state == 1)
	{
		// 1. 横移動と壁反転（足元のブロックを誤検知しないよう少し上を判定）
		float next_x = location.x + vx * delta_second;
		float check_x = (vx > 0.0f) ? (next_x + half) : (next_x - half);
		if (IsSolidAt(check_x, location.y - 4.0f))
		{
			vx = -vx;
		}
		else
		{
			location.x = next_x;
		}

		// 2. 重力と床着地（描画と同じ draw_half でピッタリ上に乗せる）
		vy += 1000.0f * delta_second;
		float next_y = location.y + vy * delta_second;

		// 足元（少し内側：0.85倍）の左右どちらかがブロックの上にあれば支える
		float foot_y = next_y + draw_half;
		if (vy > 0.0f && (IsSolidAt(location.x - draw_half * 0.85f, foot_y) ||
			IsSolidAt(location.x + draw_half * 0.85f, foot_y)))
		{
			int gy = static_cast<int>(foot_y / CHIP_DRAW_SIZE);
			location.y = gy * CHIP_DRAW_SIZE - draw_half;
			vy = 0.0f;
		}
		else
		{
			location.y = next_y;

			// ★追加：落下中にブロックの角に横からめり込むのを防止する押し出し処理
			float side_check_y = location.y + draw_half * 0.6f;
			if (vx > 0.0f && IsSolidAt(location.x - draw_half, side_check_y))
			{
				int gx = static_cast<int>((location.x - draw_half) / CHIP_DRAW_SIZE);
				location.x = (gx + 1) * CHIP_DRAW_SIZE + draw_half;
			}
			else if (vx < 0.0f && IsSolidAt(location.x + draw_half, side_check_y))
			{
				int gx = static_cast<int>((location.x + draw_half) / CHIP_DRAW_SIZE);
				location.x = gx * CHIP_DRAW_SIZE - draw_half;
			}
		}

		// 画面下へ落ちたら消去状態にする
		if (location.y > 768.0f + 100.0f)
		{
			Deactivate();
		}
	}
}
void OneUpMushroom::Draw() const
{
	Draw(0.0f);
}

void OneUpMushroom::Draw(float camera_x) const
{
	if (actor_state != eActorState::eActive || imageHandle == -1) return;

	float half = CHIP_DRAW_SIZE * 0.5f;
	int x1 = static_cast<int>(location.x - half - camera_x);
	int y1 = static_cast<int>(location.y - half);
	int x2 = static_cast<int>(location.x + half - camera_x);
	int y2 = static_cast<int>(location.y + half);

	DrawExtendGraph(x1, y1, x2, y2, imageHandle, TRUE);
}

void OneUpMushroom::OnHitCollisionEnter(Actor* actor)
{
	if (!actor) return;
	if (actor->GetActorTag() == eActorTag::ePlayer)
	{
		Deactivate();
		DestroyActor(this);
	}
}

void OneUpMushroom::Deactivate()
{
	actor_state = eActorState::eDead;
}