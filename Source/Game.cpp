#include "Game.h"
#include <iostream>

Game::Game()
{
	InitVariables();
	InitWindow();
    InitTextures();
    InitFonts();
	InitText();
    InitBackground();
    InitPlayer("host");
}

Game::~Game()
{
    delete background;
	delete window;
    delete uiText;
    delete endGameText;

    for (auto& bullet : bullets)
    {
        delete bullet;
    }

    for (auto& pair : textures)
    {
        delete pair.second;
    }

    for (auto& enemy : enemies)
    {
        delete enemy;
    }

    for (auto& player : players)
    {
        delete player;
    }
}

void Game::PollEvents()
{
    if (IsRunning())
    {
        while (const std::optional event = window->pollEvent())
        {
            if (event->is<sf::Event::Closed>())
            {
                window->close();
                break;
            }
            if (const auto* keyEvent = event->getIf<sf::Event::KeyPressed>())
            {
                if (keyEvent->code == sf::Keyboard::Key::Escape)
                {
                    window->close();
                }
                break;
            }
        }
    }
}

void Game::Update(const std::queue<GameEvent>& gameEvents)
{
    if (GetEndGame())
        return;

    UpdateMousePositions();
    UpdateCollision();
    UpdateNetworkEvents(gameEvents);
    UpdatePlayers(*window);
    UpdateBullets();
    UpdateEnemies();
    UpdateGui();

    if (IsAnyPlayerDead())
        endGame = true;
}

void Game::Render()
{
	if (IsRunning())
	{
		window->clear();
        window->draw(*background);
            
        RenderBullets(*window);
        RenderEnemies(*window);
        RenderPlayers(*window);
		RenderGui(*window);

        if (GetEndGame())
            window->draw(*endGameText);

		window->display();
	}
}

const bool Game::IsRunning() const
{
	return window && window->isOpen()/* && !GetEndGame()*/;
}

const bool Game::IsAnyPlayerDead() const
{
    for (auto& player : players)
    {
        if (player && player->GetHealth() <= 0)
            return true;
    }
    return false;
}

const bool Game::GetEndGame() const
{
	return endGame;
}

Player* Game::GetFirstPlayer() const
{
    return players[0];
}

bool Game::HasPlayer(const std::string& playerId) const
{
    for (const auto* player : players)
    {
        if (player->GetPlayerId() == playerId)
            return true;
    }
    return false;
}

std::vector<sf::FloatRect> Game::GetBulletsBounds() const
{
    std::vector<sf::FloatRect> bounds;
    bounds.reserve(bullets.size());
    for (const auto* bullet : bullets)
        bounds.push_back(bullet->GetBounds());
    return bounds;
}

std::vector<sf::FloatRect> Game::GetEnemiesBounds() const
{
    std::vector<sf::FloatRect> bounds;
    bounds.reserve(enemies.size());
    for (const auto* enemy : enemies)
        bounds.push_back(enemy->GetBounds());
    return bounds;
}

std::vector<sf::FloatRect> Game::GetPlayersBounds() const
{
    std::vector<sf::FloatRect> bounds;
    bounds.reserve(players.size());
    for (const auto* player : players)
        bounds.push_back(player->GetBounds());
    return bounds;
}

void Game::InitVariables()
{
	window = nullptr;
	spawnTimer = 0.f;
	spawnTimerMax = 20.f;
    maxEnemies = 100;
    endGame = false;
}

void Game::InitWindow()
{
	videoMode.size = sf::Vector2u(800, 600);
	window = new sf::RenderWindow(videoMode, "Space Invaders", sf::Style::Titlebar | sf::Style::Close);
	window->setFramerateLimit(60);
	window->setVerticalSyncEnabled(false);
}

void Game::InitFonts()
{
    if (!font.openFromFile("Fonts/Super Messypop.ttf"))
    {
        std::cout << "Error: Failed to load font" << std::endl;
    }
}

void Game::InitTextures()
{
    textures["BULLET"] = new sf::Texture();
    if (!textures["BULLET"]->loadFromFile("Textures/Battlecruiser_bullet.png"))
    {
	    std::cout << "Error: Could not load bullet texture!" << std::endl;
    }

    textures["BACKGROUND"] = new sf::Texture();
    if (!textures["BACKGROUND"]->loadFromFile("Textures/Background.jpg"))
    {
        std::cout << "Error: Could not load background texture!" << std::endl;
    }

    textures["ENEMY"] = new sf::Texture();
    if (!textures["ENEMY"]->loadFromFile("Textures/Wraith_up.png"))
    {
        std::cout << "Error: Could not load enemy texture: Textures/Wraith_up.png" << std::endl;
    }
}

void Game::InitBackground()
{
    background = new sf::Sprite(*textures["BACKGROUND"]);
    background->setScale({ static_cast<float>(window->getSize().x) / background->getGlobalBounds().size.x,
        static_cast<float>(window->getSize().y) / background->getGlobalBounds().size.y });
}

void Game::InitPlayer(const std::string& id)
{
    const float xPos = static_cast<float>(window->getSize().x) / 2.f;
    const float yPos = static_cast<float>(window->getSize().y);

    Player* player = new Player(id, xPos, yPos);
    players.push_back(player);
}

void Game::RemovePlayer(const std::string& id)
{
    players.erase(std::remove_if(players.begin(), players.end(), [id](Player* player)
        {
            if (player->GetPlayerId() == id)
            {
                delete player;
                return true;
            }
            return false;
        }), players.end());
}

Player* Game::FindPlayer(const std::string& id) const
{
    for (auto* player : players)
    {
        if (player->GetPlayerId() == id)
            return player;
    }
    std::cerr << "Player with id " << id << " not found!" << std::endl;
    return nullptr;
}

void Game::CreateBullet(const Player* player)
{
	sf::Vector2f startPos = player->GetBulletStartPosition();
    auto bullet = new Bullet(textures["BULLET"], startPos.x, startPos.y, 0.f, -1.f, 10.f, player->GetPlayerId());
    bullets.push_back(bullet);
}

void Game::UpdateMousePositions()
{
	mousePosWindow = sf::Mouse::getPosition(*window);
	mousePosView = window->mapPixelToCoords(mousePosWindow);
}

void Game::UpdateCollision()
{
}

void Game::UpdateNetworkEvents(const std::queue<GameEvent>& gameEvents)
{
    std::queue<GameEvent> localEvents = gameEvents;
    while (!localEvents.empty())
    {
        auto event = localEvents.front();
        /*if (event.type == "quit")
        {
            window->close();
            return;
        }*/
        if (event.isConnect)
        {
            InitPlayer(event.clientId);
        }
        else if (event.isDisconnect)
        {
            RemovePlayer(event.clientId);
        }
        else
        {
            Player* player = FindPlayer(event.clientId);
            player->UpdateIncomingInput(event);
        }

        localEvents.pop();
    }
}

void Game::UpdatePlayers(sf::RenderTarget& target)
{
    if (window->hasFocus())
        GetFirstPlayer()->UpdateInput();

    for (const auto& player : players)
    {
        if (player->GetShooting() && player->CanAttack())
        {
            CreateBullet(player);
            player->ResetAttackCooldown();
        }

        player->Update(target);
    }
}

void Game::RenderPlayers(sf::RenderTarget& target)
{
    for (const auto& player : players)
    {
        player->Render(*window);
    }
}

void Game::UpdateBullets()
{
    for (int i = 0; i < bullets.size(); ++i)
    {
        auto& bullet = bullets[i];
        bullet->Update();
        if (bullet->GetBounds().size.y + bullet->GetPosition().y < 0)
        {
            delete bullet;
            bullets.erase(bullets.begin() + i);
            --i;

			//std::cout << "Bullet removed. Remaining bullets: " << bullets.size() << std::endl;
        }
    }
}

void Game::RenderBullets(sf::RenderTarget& target)
{
	for (auto& bullet : bullets)
	{
		bullet->Render(target);
	}
}

void Game::SpawnEnemy()
{

    auto enemy = new Enemy(textures["ENEMY"], *window);
    enemies.push_back(enemy);
}

void Game::UpdateEnemies()
{
    if (enemies.size() < maxEnemies)
    {
        if (spawnTimer >= spawnTimerMax)
        {
            SpawnEnemy();
            spawnTimer = 0.f;
        }
        else
        {
            spawnTimer += 1.f;
        }
    }

    for (int i = enemies.size() - 1; i >= 0; --i)
    {
        enemies[i]->Update();

        if (enemies[i]->GetBounds().position.y > window->getSize().y)
        {
            delete enemies[i];
            enemies.erase(enemies.begin() + i);

            for (auto* player : players)
                player->TakeDamage(1);

            continue;
        }
        
        bool playerDamaged = false;
        for (auto* player : players)
        {
            if (enemies[i]->GetBounds().findIntersection(player->GetBounds()))
            {
                delete enemies[i];
                enemies.erase(enemies.begin() + i);

                player->TakeDamage(1);
                break;
            }
        }
        if (playerDamaged)
            continue;

        for (int j = bullets.size() - 1; j >= 0; --j)
        {
            if (bullets[j]->GetBounds().findIntersection(enemies[i]->GetBounds()))
            {
                const std::string playerId = bullets[j]->GetPlayerId();

                delete enemies[i];
                enemies.erase(enemies.begin() + i);

                delete bullets[j];
                bullets.erase(bullets.begin() + j);

                if (Player* player = FindPlayer(playerId))
                    player->SetPoints(player->GetPoints() + 1);
                else
                    std::cerr << "Couldn`t find bullet owner by id " << playerId << std::endl;
                break;
            }
        }
    }

    //std::cout << "Enemy count: " << enemies.size() << std::endl;
}

void Game::RenderEnemies(sf::RenderTarget& target)
{
    for (auto& enemy : enemies)
    {
        enemy->Render(target);
    }
}

void Game::InitText()
{
    uiText = new sf::Text(font);
    uiText->setCharacterSize(24);
    uiText->setFillColor(sf::Color::White);
    uiText->setString("None");

	endGameText = new sf::Text(font);
	endGameText->setCharacterSize(48);
	endGameText->setFillColor(sf::Color::Red);
	endGameText->setString("Game Over");
    endGameText->setPosition({ static_cast<float>(videoMode.size.x) / 2.f - endGameText->getGlobalBounds().size.x / 2.f,
        static_cast<float>(videoMode.size.y) / 2.f - endGameText->getGlobalBounds().size.y / 2.f });
}

void Game::UpdateText()
{
    std::stringstream ss;
    ss << "Points: " << GetFirstPlayer()->GetPoints() << "\n"
        << "Health: " << GetFirstPlayer()->GetHealth() << "/" << GetFirstPlayer()->GetMaxHealth();

    uiText->setString(ss.str());
}

void Game::RenderText(sf::RenderTarget& target)
{
    target.draw(*uiText);
}

void Game::UpdateGui()
{
    UpdateText();
}

void Game::RenderGui(sf::RenderTarget& target)
{
    RenderText(target);
}

