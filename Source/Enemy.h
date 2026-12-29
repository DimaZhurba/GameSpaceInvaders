#pragma once

#include <SFML/Graphics.hpp>


class Enemy
{
public:

	Enemy(sf::Texture* texture, const sf::RenderTarget& target);
	virtual ~Enemy();

	static sf::Vector2f GetSize(const sf::Texture& texture)
	{
		const auto size = texture.getSize();
		return { static_cast<float>(size.x) * scale, static_cast<float>(size.y) * scale };
	}

	void Update();
	void Render(sf::RenderTarget& target);

	sf::FloatRect GetBounds() const { return sprite->getGlobalBounds(); }
	sf::Vector2f GetPosition() const { return sprite->getPosition(); }
	const sf::Sprite& GetSprite() const { return *sprite; }

private:
	void InitShape();
	void InitVariables();
	void InitSprite(sf::Texture* texture);

private:
	//sf::CircleShape shape;
	std::unique_ptr<sf::Sprite> sprite;
	int type;
	int hp;
	int hpMax;
	int damage;
	int points;	
	float speed;
	static constexpr float scale = 1.2f;
};

