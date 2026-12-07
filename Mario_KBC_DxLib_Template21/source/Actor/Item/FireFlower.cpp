#include "FireFlower.h"
#include "../../File/AssetContainer.h"
#include "../../File/Sprite.h"

FireFlower::FireFlower()
    : Actor()
    , width(32)
    , height(32)
    , state(0)
    , startY(0.0f)
    , animFrame(0)
    , currentFrame(0)
{
    radius = 16.0f;
    for (int i = 0; i < 4; ++i)
    {
        imageHandles[i] = -1;
    }
}

void FireFlower::Initialize()
{
    // AssetContainer / DivSprite を経由して分割スプライトを取得
    DivSprite sprite("Item/flower.png", 4, 1);
    for (int i = 0; i < 4 && i < sprite.GetSize(); ++i)
    {
        imageHandles[i] = sprite[i]; // int型のハンドルを取り出して配列に格納
    }
}

void FireFlower::Spawn(float startX, float startYPos)
{
    location.x = startX;
    location.y = startYPos;
    startY = startYPos;
    state = 0;
    actor_state = eActorState::eActive;
}

void FireFlower::Update(float delta_second)
{
    if (actor_state != eActorState::eActive) return;

    // パラパラアニメーション (4コマを順に切り替え)
    animFrame++;
    if (animFrame >= 8)
    {
        animFrame = 0;
        currentFrame = (currentFrame + 1) % 4;
    }

    const float CHIP_DRAW_SIZE = 768.0f / 14.0f;

    if (state == 0)
    {
        location.y -= 60.0f * delta_second;
        if (startY - location.y >= CHIP_DRAW_SIZE)
        {
            location.y = startY - CHIP_DRAW_SIZE;
            state = 1;
        }
    }
}

void FireFlower::Draw() const
{
    Draw(0.0f);
}

void FireFlower::Draw(float camera_x) const
{
    if (actor_state != eActorState::eActive) return;

    int handle = imageHandles[currentFrame];
    if (handle == -1) return;

    const float CHIP_DRAW_SIZE = 768.0f / 14.0f;
    float half = CHIP_DRAW_SIZE * 0.5f;
    int x1 = static_cast<int>(location.x - half - camera_x);
    int y1 = static_cast<int>(location.y - half);
    int x2 = static_cast<int>(location.x + half - camera_x);
    int y2 = static_cast<int>(location.y + half);

    DrawExtendGraph(x1, y1, x2, y2, handle, TRUE);
}

void FireFlower::OnHitCollisionEnter(Actor* actor)
{
    if (!actor) return;
    if (actor->GetActorTag() == eActorTag::ePlayer)
    {
        Deactivate();
        DestroyActor(this);
    }
}

void FireFlower::Deactivate()
{
    actor_state = eActorState::eDead;
}