#pragma once
#include <SFML/Graphics.hpp>
#include <ctime>
#include <sstream>
#include <map>
#include <queue>
#include <vector>

#include "Player.h"
#include "Bullet.h"
#include "Enemy.h"
#include "Network.h"

// Game engine class
class Game
{
public:
	Game();
	virtual ~Game();

	void PollEvents();
	void Update(const std::queue<GameEvent>& gameEvents);
	void Render();

	const bool IsRunning() const;
	const bool GetEndGame() const;

	sf::Vector2u GetCanvasSize() const { return window->getSize(); }
	sf::FloatRect GetPlayerBounds() const { return player.GetBounds(); }
	int GetPlayerPoints() const { return player.GetPoints(); }
	int GetPlayerHealth() const { return player.GetHealth(); }
	int GetPlayerMaxHealth() const { return player.GetMaxHealth(); }
	sf::FloatRect GetHealthBarBounds() const { return player.GetHealthBarBounds(); }
	sf::FloatRect GetHealthBarBackgroundBounds() const { return player.GetHealthBarBackgroundBounds(); }
	const sf::Texture& GetPlayerTexture() const { return player.GetTexture(); }
	const sf::Texture& GetBulletTexture() const { return *textures.at("BULLET"); }
	const sf::Texture& GetEnemyTexture() const { return *textures.at("ENEMY"); }
	const sf::Texture& GetBackgroundTexture() const { return *textures.at("BACKGROUND"); }
	sf::Vector2f GetBulletSize() const
	{
		const auto size = textures.at("BULLET")->getSize();
		return { static_cast<float>(size.x), static_cast<float>(size.y) };
	}
	sf::Vector2f GetEnemySize() const { return Enemy::GetSize(*textures.at("ENEMY")); }
	std::vector<sf::FloatRect> GetBulletBounds() const
	{
		std::vector<sf::FloatRect> bounds;
		bounds.reserve(bullets.size());
		for (const auto* bullet : bullets)
			bounds.push_back(bullet->GetBounds());
		return bounds;
	}
	std::vector<sf::FloatRect> GetEnemyBounds() const
	{
		std::vector<sf::FloatRect> bounds;
		bounds.reserve(enemies.size());
		for (const auto* enemy : enemies)
			bounds.push_back(enemy->GetBounds());
		return bounds;
	}

private:
	void InitVariables();
	void InitWindow();
	void InitFonts();
	void InitTextures();
	void CreateBullet();

	void UpdateMousePositions();
	void UpdateCollision();
	void UpdatePlayer(sf::RenderTarget& target, const std::queue<GameEvent>& gameEvents);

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
	bool browserShooting = false;

	// Game objects:
	std::vector<Enemy*> enemies;
	std::vector<Bullet*> bullets;
	std::map<std::string, sf::Texture*> textures;
	Player player;
};

