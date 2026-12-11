#pragma once

#include "../Character.h"

class Kuribo : public Character
{
private:
	DivSprite* move_animation;
	float animation_time;
	int animation_num;
	int move_direction; // -1: ¶, 1: ‰E
	bool is_crushed;    // “¥‚Ü‚ê‚½‚©
	float delete_timer; // “¥‚Ü‚ê‚Ä‚©‚çÁ‚¦‚é‚Ü‚Å‚ÌŽžŠÔ
	bool is_blown_away; // b—…‚È‚Ç‚Å‚Á”ò‚Î‚³‚ê‚½‚©

	int se_stepon_handle;// “G‚ð“¥‚Ý‚Â‚¯‚½Žž‚ÌSE‚Ìƒnƒ“ƒhƒ‹
	int se_kick_handle;                  // b—…‚È‚Ç‚ðR‚Á‚½Žž‚ÌSE‚Ìƒnƒ“ƒhƒ‹

public:
	Kuribo();
	Kuribo(const Vector2& spawn_pos);
	virtual ~Kuribo();

	virtual void Initialize() override;
	virtual void Update(float delta_second) override;
	virtual void Draw() const override;
	virtual void Draw(float camera_x) const override;
	virtual void Finalize() override;
	virtual eActorTag GetActorTag() const override;
	virtual void OnHitCollisionEnter(Actor* actor) override;
	void BlowAway(float shell_vx); // b—…‚É“–‚½‚Á‚½‚Æ‚«‚ÉŒÄ‚ÔŠÖ”
	bool IsBlownAway() const { return is_blown_away; }

	void Crush();
	bool IsCrushed() const { return is_crushed; }
	bool IsDead() const { return is_crushed && delete_timer >= 0.5f; }
};