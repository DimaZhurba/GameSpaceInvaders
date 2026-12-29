#pragma once

#include <SFML/Graphics.hpp>

class Bullet
{
public:
	Bullet(sf::Texture* texture, float x, float y, float dirX, float dirY, float speed);
	~Bullet();

	void Update();
	void Render(sf::RenderTarget& target);

	sf::FloatRect GetBounds() const { return sprite->getGlobalBounds(); }
	sf::Vector2f GetPosition() const { return sprite->getPosition(); }

private:
	void InitSprite(sf::Texture* texture, const float x, const float y);

private:
	sf::Sprite* sprite = nullptr;
	sf::Vector2f direction;
	float movementSpeed;
};

