#pragma once
#include <SFML/Graphics.hpp>
#include <ctime>
#include <sstream>
#include <map>

#include "Player.h"
#include "Bullet.h"
#include "Enemy.h"

// Game engine class
class Game
{
public:
	Game();
	virtual ~Game();

	void PollEvents();
	void Update();
	void Render();

	const bool IsRunning() const;
	const bool GetEndGame() const;

private:
	void InitVariables();
	void InitWindow();
	void InitFonts();
	void InitTextures();
	void CreateBullet();

	void UpdateMousePositions();
	void UpdateCollision();
	void UpdateBullets();
	void RenderBullets(sf::RenderTarget& target);

	void SpawnEnemy();
	void UpdateEnemies();
	void RenderEnemies(sf::RenderTarget& target);

	void InitText();
	void UpdateText();
	void RenderText(sf::RenderTarget& target);

	void UpdateGui();
	void RenderGui(sf::RenderTarget& target);

private:
	sf::RenderWindow* window;
	sf::VideoMode videoMode;

	sf::Vector2i mousePosWindow;
	sf::Vector2f mousePosView;

	sf::Sprite* background;

	sf::Font font;
	sf::Text* uiText;
	sf::Text* endGameText;

	float spawnTimer;
	float spawnTimerMax;
	unsigned int maxEnemies;
	bool endGame;

	// Game objects:
	std::vector<Enemy*> enemies;
	std::vector<Bullet*> bullets;
	std::map<std::string, sf::Texture*> textures;
	Player player;
};

