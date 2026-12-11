#pragma once
#include "../Actor.h"
#include "../../File/Sprite.h"

class FireBall : public Actor
{
private:
    Sprite sprite;
    float anim_time = 0.0f;
    int anim_num = 0;

    float speed_x = 450.0f;
    float velocity_y = 0.0f;
    float gravity = 1200.0f;
    float bounce_power = 320.0f;
    float life_time = 3.0f;

public:
    FireBall();
    virtual ~FireBall();

    void Spawn(float x, float y, bool is_left);

    virtual void Initialize() override;
    virtual void Update(float delta_second) override;
    virtual void Finalize() override;
    virtual void Draw(float camera_x) const override;

    virtual void OnHitCollisionEnter(Actor* actor) override;
    virtual eActorTag GetActorTag() const override;
};