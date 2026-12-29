#pragma once

#include <SFML/Graphics.hpp>
#include <string>
#include "Network.h"

class Player
{
public:

	Player(std::string id, float x = 0, float y = 0);
	~Player();

	void UpdateInput();
	void UpdateIncomingInput(const GameEvent& event);
	void Update(const sf::RenderTarget& target);
	void UpdateWindowBoundsCollision(const sf::RenderTarget& target);
	void UpdateAttack();

	void Render(sf::RenderTarget& target);

	void Move(const float x, const float y);
	bool GetShooting() const { return shooting; }
	void SetShooting(const bool shoot) { shooting = shoot; }
	bool CanAttack() const { return attackCooldown >= attackCooldownMax; }
	void ResetAttackCooldown() { attackCooldown = 0.f; }

	const std::string GetPlayerId() const { return playerId; }
	const sf::Sprite& GetSprite() const { return *sprite; }
	const sf::Texture& GetTexture() const { return texture; }
	void SetPoints(const int p) { points = p; }
	int GetPoints() const { return points; }
	void SetHealth(const int h) { hp = h; }
	int GetHealth() const { return hp; }
	int GetMaxHealth() const { return hpMax; }
	sf::FloatRect GetHealthBarBounds() const { return { hpBar.getPosition(), hpBar.getSize() }; }
	sf::FloatRect GetHealthBarBackgroundBounds() const { return { hpBarBack.getPosition(), hpBarBack.getSize() }; }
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
	std::string playerId;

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

	bool shooting = false;
	bool movingLeft = false;
	bool movingRight = false;
	bool movingUp = false;
	bool movingDown = false;
};

