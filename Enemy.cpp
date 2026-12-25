#include "Enemy.h"
#include <iostream>
#include <numbers>

Enemy::Enemy(const sf::RenderTarget& target)
	: texture(std::make_unique<sf::Texture>())
{
	InitVariables();
	InitShape();
	InitSprite(target);
	//shape.setPosition({ x, y });
	//shape.setFillColor(sf::Color(rand() % 255, rand() % 255, rand() % 255, 255));

	const float x = static_cast<float>(rand() % static_cast<int>(target.getSize().x - GetBounds().size.x) + GetBounds().size.x);
	const float y = -100.f;// static_cast<float>(rand() % static_cast<int>(window->getSize().y));
	sprite->setPosition({ x, y });
}

Enemy::~Enemy()
{
}

void Enemy::Update()
{
	//shape.move({ 0.f, speed});
	sprite->move({ 0.f, speed});
}

void Enemy::Render(sf::RenderTarget& target)
{
	//target.draw(shape);
	target.draw(*sprite);
}

void Enemy::InitShape()
{
	//shape.setRadius(rand() % 10 + 20);
	//shape.setPointCount(rand() % 20 + 3);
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

void Enemy::InitSprite(const sf::RenderTarget& target)
{
	const char* texturePath = "Textures/Wraith_up.png";

	if (!texture->loadFromFile(texturePath))
		std::cout << "Error: Could not load enemy texture: " << texturePath << std::endl;

	sprite = std::make_unique<sf::Sprite>(*texture);
	//const float x = static_cast<float>(rand() % static_cast<int>(target.getSize().x - sprite->getGlobalBounds().size.x));
	//const float y = static_cast<float>(rand() % static_cast<int>(target.getSize().y - sprite->getGlobalBounds().size.y));
	//sprite->setPosition({ x, y });
	
	sprite->setScale({ scale, scale });
	sprite->setRotation(sf::radians(std::numbers::pi));
}
