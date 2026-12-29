#include "Bullet.h"

Bullet::Bullet(sf::Texture* texture, float x, float y, float dirX, float dirY, float speed, const std::string& id)
{
	InitSprite(texture, x, y);
	direction = { dirX, dirY };
	movementSpeed = speed;
	playerId = id;
}

Bullet::~Bullet()
{
	delete sprite;
}

void Bullet::Update()
{
	if (sprite)
		sprite->move(direction * movementSpeed);
}

void Bullet::Render(sf::RenderTarget& target)
{
	if (sprite)
		target.draw(*sprite);
}

void Bullet::InitSprite(sf::Texture* texture, const float x, const float y)
{
	sprite = new sf::Sprite(*texture);
	sprite->setPosition({ x - sprite->getGlobalBounds().size.x / 2.f, y });
}
