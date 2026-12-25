#pragma once

#include <SFML/Graphics.hpp>

class Player
{
public:

	Player(float x = 0, float y = 0);
	~Player();

	void UpdateInput();
	void Update(const sf::RenderTarget& target);
	void UpdateWindowBoundsCollision(const sf::RenderTarget& target);
	void UpdateAttack();

	void Render(sf::RenderTarget& target);

	void Move(const float x, const float y);
	bool CanAttack() { return attackCooldown >= attackCooldownMax; }
	void ResetAttackCooldown() { attackCooldown = 0.f; }

	const sf::Sprite& GetSprite() const { return *sprite; }
	void SetPoints(const int p) { points = p; }
	int GetPoints() const { return points; }
	void SetHealth(const int h) { hp = h; }
	int GetHealth() const { return hp; }
	int GetMaxHealth() const { return hpMax; }
	void TakeDamage(int damage);
	void GainHealth(int health);
	sf::FloatRect GetBounds() const { return sprite->getGlobalBounds(); }

	void SetPosition(const sf::Vector2f& pos) { sprite->setPosition(pos); }
	sf::Vector2f GetPosition() const { return sprite->getPosition(); }
	sf::Vector2f GetBulletStartPosition() const;

private:
	void InitVariables();
	void InitTexture();
	void InitSprite(const float x, const float y);

private:
	sf::Sprite* sprite;
	sf::Texture texture;

	sf::RectangleShape hpBar;
	sf::RectangleShape hpBarBack;

	float speed;
	int hp;
	int hpMax;
	int points;

	float attackCooldown;
	float attackCooldownMax;

};

