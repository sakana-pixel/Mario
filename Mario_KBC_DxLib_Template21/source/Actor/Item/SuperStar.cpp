#include "SuperStar.h"
#include "../../File/AssetContainer.h"
#include "../../File/stageData.h"

namespace
{
	const float CHIP_DRAW_SIZE = 768.0f / 14.0f;

	bool IsSolidPanel(ePanelID id)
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

	bool IsSolidAt(float wx, float wy)
	{
		int gx = static_cast<int>(wx / CHIP_DRAW_SIZE);
		int gy = static_cast<int>(wy / CHIP_DRAW_SIZE);
		if (gy < 0 || gy >= 14 || gx < 0) return false;

		const auto& map = StageData::Get()->GetAll();
		if (gy >= static_cast<int>(map.size()) || gx >= static_cast<int>(map[gy].size()))
		{
			return false;
		}
		return IsSolidPanel(map[gy][gx]);
	}
}

SuperStar::SuperStar()
	: Actor()
	, vx(2.0f)
	, vy(0.0f)
	, bouncePower(-8.0f)
	, width(32)
	, height(32)
	, state(0)
	, startY(0.0f)
	, groundY(600.0f)
	, imageHandle(-1)
	, animFrame(0)
	, currentFrame(0)
{
	radius = 16.0f;
}

void SuperStar::Initialize()
{
	imageHandle = AssetContainer::Get()->GetImages("Item/star.png");
}

void SuperStar::Spawn(float startX, float startYPos)
{
	location.x = startX;
	location.y = startYPos;
	startY = startYPos;

	vx = 140.0f;           // 横移動速度
	vy = -240.0f;          // せり出し直後の初速
	bouncePower = -520.0f; // 地面・ブロックでのバウンド強さ

	state = 0;
	actor_state = eActorState::eActive;
}

void SuperStar::Update(float delta_second)
{
	if (actor_state != eActorState::eActive) return;

	// パラパラアニメーション（約0.08秒ごとにコマ送り）
	static float animTimer = 0.0f;
	animTimer += delta_second;
	if (animTimer >= 0.08f)
	{
		animTimer = 0.0f;
		currentFrame = (currentFrame + 1) % 4;
	}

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
		// 横移動と壁反転（土管やブロックに当たったら反転）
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

		// 重力と床・ブロックでのバウンド
		const float gravity = 1500.0f;
		vy += gravity * delta_second;
		float next_y = location.y + vy * delta_second;

		// 落下中に地面またはブロック上面に触れたらバウンド！
		if (vy > 0.0f && (IsSolidAt(location.x - half * 0.7f, next_y + draw_half) ||
			IsSolidAt(location.x + half * 0.7f, next_y + draw_half)))
		{
			int gy = static_cast<int>((next_y + draw_half) / CHIP_DRAW_SIZE);
			location.y = gy * CHIP_DRAW_SIZE - draw_half;
			vy = bouncePower;
		}
		// 上昇中に天井（上のブロック）に頭をぶつけたら下へ跳ね返る
		else if (vy < 0.0f && (IsSolidAt(location.x - half * 0.7f, next_y - draw_half) ||
			IsSolidAt(location.x + half * 0.7f, next_y - draw_half)))
		{
			int gy = static_cast<int>((next_y - draw_half) / CHIP_DRAW_SIZE);
			location.y = (gy + 1) * CHIP_DRAW_SIZE + draw_half;
			vy = 0.0f;
		}
		else
		{
			location.y = next_y;
		}

		// 穴に落ちたら消去
		if (location.y > 768.0f + 100.0f)
		{
			Deactivate();
		}
	}
}

void SuperStar::Draw() const
{
	Draw(0.0f);
}

void SuperStar::Draw(float camera_x) const
{
	if (actor_state != eActorState::eActive || imageHandle == -1) return;

	float half = CHIP_DRAW_SIZE * 0.5f;
	int x1 = static_cast<int>(location.x - half - camera_x);
	int y1 = static_cast<int>(location.y - half);
	int x2 = static_cast<int>(location.x + half - camera_x);
	int y2 = static_cast<int>(location.y + half);

	int texW = 0, texH = 0;
	GetGraphSize(imageHandle, &texW, &texH);
	if (texW > texH && texW >= 4)
	{
		int frameW = texW / 4;
		DrawRectExtendGraph(
			x1, y1, x2, y2,
			currentFrame * frameW, 0, frameW, texH,
			imageHandle, TRUE
		);
	}
	else
	{
		DrawExtendGraph(x1, y1, x2, y2, imageHandle, TRUE);
	}
}

void SuperStar::OnHitCollisionEnter(Actor* actor)
{
	if (!actor) return;
	if (actor->GetActorTag() == eActorTag::ePlayer)
	{
		Deactivate();
		DestroyActor(this);
	}
}

void SuperStar::Deactivate()
{
	actor_state = eActorState::eDead;
}