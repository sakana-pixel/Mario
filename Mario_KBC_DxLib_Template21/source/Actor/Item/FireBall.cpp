#include <DxLib.h>
#include "FireBall.h"
#include "../../File/StageData.h"
#include <cmath>

// ステージの壁・床判定（Mario.cppと同じ判定）
static bool IsFireBallSolid(float wx, float wy)
{
    const float draw_chip_size = 768.0f / 14.0f;
    int gx = static_cast<int>(std::floor(wx / draw_chip_size));
    int gy = static_cast<int>(std::floor(wy / draw_chip_size));

    if (gy < 0 || gy >= 14 || gx < 0) return false;

    const auto& map = StageData::Get()->GetAll();
    if (gy >= static_cast<int>(map.size()) || gx >= static_cast<int>(map[gy].size())) return false;

    ePanelID id = map[gy][gx];
    return (id != ePanelID::eNone && id != ePanelID::eFlag && id != ePanelID::ePole && id != ePanelID::ePoleTop && id != ePanelID::eCoin);
}

FireBall::FireBall()
    : Actor()
    , sprite("Mario/fireball.png")
{
}

FireBall::~FireBall()
{
}

void FireBall::Initialize()
{
    radius = 12.0f;
    scale = 2.0f;
    actor_state = eActorState::eActive;
    image = sprite.GetHandle();
}

void FireBall::Spawn(float x, float y, bool is_left)
{
    location = Vector2(x, y);
    speed_x = is_left ? -450.0f : 450.0f;
    velocity_y = 200.0f; // 少し斜め下に向かって発射
}

void FireBall::Update(float delta_second)
{
    if (actor_state == eActorState::eDead) return;

    // 寿命カウント（画面外に飛んでいったまま残るのを防止）
    life_time -= delta_second;
    if (life_time <= 0.0f || location.y > 800.0f)
    {
        actor_state = eActorState::eDead;
        return;
    }

    // 1. 横移動と「横壁ヒット時の消滅判定」
    location.x += speed_x * delta_second;
    float check_x = location.x + (speed_x > 0.0f ? radius : -radius);
    if (IsFireBallSolid(check_x, location.y))
    {
        // 壁や土管の側面に当たったら消える
        actor_state = eActorState::eDead;
        return;
    }

    // 2. 重力と「地面ヒット時のバウンド判定」
    velocity_y += gravity * delta_second;
    location.y += velocity_y * delta_second;

    if (velocity_y > 0.0f && IsFireBallSolid(location.x, location.y + radius))
    {
        const float draw_chip_size = 768.0f / 14.0f;
        int gy = static_cast<int>(std::floor((location.y + radius) / draw_chip_size));
        location.y = gy * draw_chip_size - radius;
        velocity_y = -bounce_power; // 地面でピョンと跳ねる！
    }
}

void FireBall::Finalize()
{
}

void FireBall::Draw(float camera_x) const
{
    if (actor_state == eActorState::eDead) return;
    Actor::Draw(camera_x);
}

void FireBall::OnHitCollisionEnter(Actor* actor)
{
    // 敵などに当たったら消滅
    actor_state = eActorState::eDead;
}

eActorTag FireBall::GetActorTag() const
{
    return eActorTag::eFireBall;
}