#include "Game.h"
#include <iostream>

Game::Game()
{
	InitVariables();
	InitWindow();
    InitTextures();
    InitFonts();
	InitText();

    background = new sf::Sprite(*textures["BACKGROUND"]);
    background->setScale({ static_cast<float>(window->getSize().x) / background->getGlobalBounds().size.x,
        static_cast<float>(window->getSize().y) / background->getGlobalBounds().size.y });

	player.SetPosition({ static_cast<float>(window->getSize().x) / 2.f - player.GetSprite().getGlobalBounds().size.x / 2.f,
		static_cast<float>(window->getSize().y) - player.GetSprite().getGlobalBounds().size.y - 10.f });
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
    UpdatePlayer(*window, gameEvents);
    UpdateBullets();
    UpdateEnemies();
    UpdateGui();

    if (player.GetHealth() <= 0)
        endGame = true;
}

void Game::Render()
{
	if (IsRunning())
	{
		window->clear();
        window->draw(*background);
            
		player.Render(*window);
        RenderBullets(*window);
        RenderEnemies(*window);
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

const bool Game::GetEndGame() const
{
	return endGame;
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

void Game::CreateBullet()
{
	sf::Vector2f startPos = player.GetBulletStartPosition();
    auto bullet = new Bullet(textures["BULLET"], startPos.x, startPos.y, 0.f, -1.f, 10.f);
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

void Game::UpdatePlayer(sf::RenderTarget& target, const std::queue<GameEvent>& gameEvents)
{
    std::queue<GameEvent> localEvents = gameEvents;
    while (!localEvents.empty())
    {
        auto event = localEvents.front();
        if (event.type == "quit")
        {
            window->close();
            return;
        }
        if (event.type == "shoot")
            browserShooting = event.pressed;
        player.UpdateIncomingInput(event);

        localEvents.pop();
    }

    if (window->hasFocus())
    {
        player.UpdateInput();

        if (sf::Mouse::isButtonPressed(sf::Mouse::Button::Left) && player.CanAttack())
        {
            CreateBullet();
            player.ResetAttackCooldown();
        }
    }

    if (browserShooting && player.CanAttack())
    {
        CreateBullet();
        player.ResetAttackCooldown();
    }

    player.Update(target);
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

        if (enemies[i]->GetBounds().position.y > window->getSize().y
            || enemies[i]->GetBounds().findIntersection(player.GetBounds()))
        {
            delete enemies[i];
            enemies.erase(enemies.begin() + i);

            player.TakeDamage(1);
            continue;
        }

        for (int j = bullets.size() - 1; j >= 0; --j)
        {
            if (bullets[j]->GetBounds().findIntersection(enemies[i]->GetBounds()))
            {
                delete enemies[i];
                enemies.erase(enemies.begin() + i);

                delete bullets[j];
                bullets.erase(bullets.begin() + j);

                player.SetPoints(player.GetPoints() + 1);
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
    ss << "Points: " << player.GetPoints() << "\n"
        << "Health: " << player.GetHealth() << "/" << player.GetMaxHealth();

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

