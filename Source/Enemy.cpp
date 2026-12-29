#include "Enemy.h"
#include <iostream>
#include <numbers>

Enemy::Enemy(sf::Texture* texture, const sf::RenderTarget& target)
{
	InitVariables();
	InitSprite(texture);

	const float x = static_cast<float>(rand() % static_cast<int>(target.getSize().x - GetBounds().size.x) + GetBounds().size.x);
	const float y = -100.f;
	sprite->setPosition({ x, y });
}

Enemy::~Enemy()
{
}

void Enemy::Update()
{
	sprite->move({ 0.f, speed});
}

void Enemy::Render(sf::RenderTarget& target)
{
	target.draw(*sprite);
}

void Enemy::InitVariables()
{
	type = 0;
	hpMax;
	hp = hpMax;
	damage = 1;
	points = 1;
	speed = 3.f;
}

void Enemy::InitSprite(sf::Texture* texture)
{
	sprite = std::make_unique<sf::Sprite>(*texture);
	sprite->setScale({ scale, scale });
	sprite->setRotation(sf::radians(std::numbers::pi));
}
