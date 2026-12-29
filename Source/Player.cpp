#include "Player.h"

#include <iostream>

static int hpDefault = 20000;

Player::Player(std::string id, float x, float y)
{
	playerId = id;
	InitVariables();
	InitTexture();
	InitSprite(x, y);
}

Player::~Player()
{
	delete sprite;
}

void Player::UpdateInput()
{
	movingLeft = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A);
	movingRight = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D);
	movingUp = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::W);
	movingDown = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::S);
	SetShooting(sf::Mouse::isButtonPressed(sf::Mouse::Button::Left));
}

void Player::UpdateIncomingInput(const GameEvent& event)
{
	if (event.type == "shoot")
	{
		SetShooting(event.pressed);
	}
	else if (event.type == "move")
	{
		if (event.direction == MoveDirection::Left)
			movingLeft = event.pressed;
		if (event.direction == MoveDirection::Right)
			movingRight = event.pressed;
		if (event.direction == MoveDirection::Up)
			movingUp = event.pressed;
		if (event.direction == MoveDirection::Down)
			movingDown = event.pressed;
	}
}

void Player::Update(const sf::RenderTarget& target)
{
	if (movingLeft)
		Move(-1.f, 0.f);
	if (movingRight)
		Move(1.f, 0.f);
	if (movingUp)
		Move(0.f, -1.f);
	if (movingDown)
		Move(0.f, 1.f);

	UpdateWindowBoundsCollision(target);
	UpdateAttack();

	float healthPercentage = static_cast<float>(hp) / static_cast<float>(hpMax);
	float width = hpBarBack.getGlobalBounds().size.x;
	float height = hpBarBack.getGlobalBounds().size.y;
	hpBar.setSize({ width * healthPercentage, height });
}

void Player::UpdateWindowBoundsCollision(const sf::RenderTarget& target)
{
	sf::FloatRect bounds = sprite->getGlobalBounds();
	float xPos = bounds.position.x;
	float yPos = bounds.position.y;
	bool collisionDetected = false;

	// Left
	if (bounds.position.x < 0)
	{
		xPos = 0;
		collisionDetected = true;
	}
	// Right
	if (bounds.position.x + bounds.size.x > target.getSize().x)
	{
		xPos = target.getSize().x - bounds.size.x;
		collisionDetected = true;
	}
	// Top
	if (bounds.position.y < 0)
	{
		yPos = 0;
		collisionDetected = true;
	}
	// Bottom
	if (bounds.position.y + bounds.size.y > target.getSize().y)
	{
		yPos = target.getSize().y - bounds.size.y;
		collisionDetected = true;
	}

	if (collisionDetected)
		sprite->setPosition({ xPos, yPos });
}

void Player::UpdateAttack()
{
	if (attackCooldown < attackCooldownMax)
		attackCooldown += 1.f;
}

void Player::Render(sf::RenderTarget& target)
{
	target.draw(*sprite);
	target.draw(hpBarBack);
	target.draw(hpBar);
}

void Player::Move(const float x, const float y)
{
	sprite->move({ speed * x, speed * y });
}

void Player::TakeDamage(int damage)
{
	hp -= damage;
	if (hp < 0)
		hp = 0;
}

void Player::GainHealth(int health)
{
	hp += health;
	if (hp > hpMax)
		hp = hpMax;
}

sf::Vector2f Player::GetBulletStartPosition() const
{	
	sf::Vector2f pos = sprite->getPosition();
	return sf::Vector2f(pos.x + sprite->getGlobalBounds().size.x / 2.f, pos.y);
}

void Player::InitVariables()
{
	speed = 15.f;
	hp = hpDefault;
	hpMax = hp;
	points = 0;

	attackCooldownMax = 5.f;
	attackCooldown = attackCooldownMax;
}

void Player::InitTexture()
{
	if (!texture.loadFromFile("Textures/Battlecruiser_up.png"))
	{
		std::cout << "Error: Could not load player texture!" << std::endl;
	}
}

void Player::InitSprite(const float x, const float y)
{
	sprite = new sf::Sprite(texture);

	const float xPos = x - sprite->getGlobalBounds().size.x / 2.f;
	const float yPos = y - sprite->getGlobalBounds().size.y - 10.f;
	sprite->setPosition({ xPos, yPos });

	hpBar.setPosition({ 10.f, 70.f });
	hpBar.setSize({ 200.f, 10.f });
	hpBar.setFillColor(sf::Color::Red);

	hpBarBack.setOutlineColor(sf::Color(125, 125, 125, 255));
	hpBarBack.setOutlineThickness(3.f);
	hpBarBack.setPosition({ 10.f + hpBarBack.getOutlineThickness(), 70.f + hpBarBack.getOutlineThickness()});
	hpBarBack.setSize({ 200.f, 10.f });
	hpBarBack.setFillColor(sf::Color(25, 25, 25, 255));
}