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
	const bool IsAnyPlayerDead() const;
	const bool GetEndGame() const;

	sf::Vector2u GetCanvasSize() const { return window->getSize(); }
	Player* GetFirstPlayer() const;
	sf::FloatRect GetPlayerBounds() const { return players[0]->GetBounds(); }
	int GetPlayerPoints(const std::string& playerId) const { return FindPlayer(playerId)->GetPoints(); }
	int GetPlayerHealth(const std::string& playerId) const { return FindPlayer(playerId)->GetHealth(); }
	int GetPlayerMaxHealth(const std::string& playerId) const { return FindPlayer(playerId)->GetMaxHealth(); }
	bool HasPlayer(const std::string& playerId) const;
	sf::FloatRect GetHealthBarBounds() const { return players[0]->GetHealthBarBounds(); }
	sf::FloatRect GetHealthBarBackgroundBounds() const { return players[0]->GetHealthBarBackgroundBounds(); }
	const sf::Texture& GetPlayerTexture() const { return players[0]->GetTexture(); }
	const sf::Texture& GetBulletTexture() const { return *textures.at("BULLET"); }
	const sf::Texture& GetEnemyTexture() const { return *textures.at("ENEMY"); }
	const sf::Texture& GetBackgroundTexture() const { return *textures.at("BACKGROUND"); }
	sf::Vector2f GetBulletSize() const
	{
		const auto size = textures.at("BULLET")->getSize();
		return { static_cast<float>(size.x), static_cast<float>(size.y) };
	}
	sf::Vector2f GetEnemySize() const { return Enemy::GetSize(*textures.at("ENEMY")); }

	std::vector<sf::FloatRect> GetBulletsBounds() const;
	std::vector<sf::FloatRect> GetEnemiesBounds() const;
	std::vector<sf::FloatRect> GetPlayersBounds() const;

private:
	void InitVariables();
	void InitWindow();
	void InitFonts();
	void InitTextures();
	void InitBackground();
	void InitPlayer(const std::string& id);
	void RemovePlayer(const std::string& id);
	Player* FindPlayer(const std::string& id) const;

	void CreateBullet(const Player* player);

	void UpdateMousePositions();
	void UpdateCollision();
	void UpdateNetworkEvents(const std::queue<GameEvent>& gameEvents);
	void UpdatePlayers(sf::RenderTarget& target);
	void RenderPlayers(sf::RenderTarget& target);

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
	std::vector<Player*> players;
};

