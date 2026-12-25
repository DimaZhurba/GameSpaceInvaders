#pragma once

#include <SFML/Graphics.hpp>


class Enemy
{
public:

	Enemy(const sf::RenderTarget& target);
	virtual ~Enemy();

	void Update();
	void Render(sf::RenderTarget& target);

	sf::FloatRect GetBounds() const { return sprite->getGlobalBounds(); }
	const sf::Sprite& GetSprite() const { return *sprite; }

private:
	void InitShape();
	void InitVariables();
	void InitSprite(const sf::RenderTarget& target);

private:
	//sf::CircleShape shape;
	std::unique_ptr<sf::Texture> texture;
	std::unique_ptr<sf::Sprite> sprite;
	int type;
	int hp;
	int hpMax;
	int damage;
	int points;	
	float speed;
	const float scale = 1.2f;
};

