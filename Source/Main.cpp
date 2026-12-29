#include <SFML/Graphics.hpp>
#include "Game.h"
#include "Network.h"

#include <ixwebsocket/IXNetSystem.h>
#include <ixwebsocket/IXHttpServer.h>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <mutex>
#include <nlohmann/json.hpp>
#include <queue>
#include <sstream>
#include <stdexcept>
#include <string>
#include <thread>
#include <chrono>
#include <vector>

#pragma comment(lib, "crypt32.lib")
#pragma comment(lib, "bcrypt.lib")

namespace
{
    std::string EncodeBase64(const std::vector<std::uint8_t>& data)
    {
        constexpr char alphabet[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
        std::string encoded;
        encoded.reserve(((data.size() + 2) / 3) * 4);

        for (std::size_t i = 0; i < data.size(); i += 3)
        {
            const std::uint32_t first = data[i];
            const std::uint32_t second = i + 1 < data.size() ? data[i + 1] : 0;
            const std::uint32_t third = i + 2 < data.size() ? data[i + 2] : 0;
            const std::uint32_t block = (first << 16) | (second << 8) | third;

            encoded.push_back(alphabet[(block >> 18) & 0x3F]);
            encoded.push_back(alphabet[(block >> 12) & 0x3F]);
            encoded.push_back(i + 1 < data.size() ? alphabet[(block >> 6) & 0x3F] : '=');
            encoded.push_back(i + 2 < data.size() ? alphabet[block & 0x3F] : '=');
        }

        return encoded;
    }

    std::string TextureDataUri(const sf::Texture& texture)
    {
        const auto png = texture.copyToImage().saveToMemory("png");
        if (!png)
            throw std::runtime_error("Failed to encode game texture as PNG");

        return "data:image/png;base64," + EncodeBase64(*png);
    }

    std::string FontDataUri(const std::string& path)
    {
        std::ifstream fontFile(path, std::ios::binary);
        if (!fontFile)
            throw std::runtime_error("Failed to read game font: " + path);

        const std::vector<std::uint8_t> fontData(
            (std::istreambuf_iterator<char>(fontFile)), std::istreambuf_iterator<char>());
        if (fontFile.bad())
            throw std::runtime_error("Failed while reading game font: " + path);

        return "data:font/ttf;base64," + EncodeBase64(fontData);
    }
}

int main() {
    std::srand(static_cast<unsigned int>(time(NULL)));


    // 1. Обов'язкова ініціалізація Winsock на Windows
    ix::initNetSystem();

    const int port = 30000;
    const std::string host = "0.0.0.0";
    ix::HttpServer server(port, host);
    Game game;

    const auto canvasSize = game.GetCanvasSize();
    const auto playerBounds = game.GetPlayerBounds();
    const auto bulletSize = game.GetBulletSize();
    const auto enemySize = game.GetEnemySize();
    const nlohmann::json initialSync = {
        {"type", "initialSync"},
        {"canvas", {{"width", canvasSize.x}, {"height", canvasSize.y}}},
        {"sizes", {
            {"player", {{"width", playerBounds.size.x}, {"height", playerBounds.size.y}}},
            {"bullet", {{"width", bulletSize.x}, {"height", bulletSize.y}}},
            {"enemy", {{"width", enemySize.x}, {"height", enemySize.y}}}
        }},
        {"textures", {
            {"background", TextureDataUri(game.GetBackgroundTexture())},
            {"player", TextureDataUri(game.GetPlayerTexture())},
            {"bullet", TextureDataUri(game.GetBulletTexture())},
            {"enemy", TextureDataUri(game.GetEnemyTexture())}
        }},
        {"font", FontDataUri("Fonts/Super Messypop.ttf")}
    };
    const std::string initialSyncMessage = initialSync.dump();

    // Черга подій та м'ютекс для синхронізації потоків
    std::queue<ClientEvent> eventQueue;
    std::mutex queueMutex;
    std::map<const ix::WebSocket*, std::string> clientIds;

    // Helper to read local files (index.html, game.js, style.css)
    auto readFile = [](const std::string& path, std::string& outContent) -> bool {
        std::ifstream file(path, std::ios::binary);
        if (!file.is_open()) return false;
        std::ostringstream ss;
        ss << file.rdbuf();
        outContent = ss.str();
        return true;
        };

    // Serve the browser client over HTTP; HttpServer also handles WebSocket upgrades.
    server.setOnConnectionCallback(
        [&readFile](ix::HttpRequestPtr request, std::shared_ptr<ix::ConnectionState> connectionState) -> ix::HttpResponsePtr {
            std::string uri = request->uri;
            std::string filePath;
            std::string contentType;

            if (uri == "/" || uri == "/index.html") {
                filePath = "Web/index.html";
                contentType = "text/html; charset=utf-8";
            }
            else if (uri == "/game.js") {
                filePath = "Web/game.js";
                contentType = "application/javascript; charset=utf-8";
            }
            else if (uri == "/style.css") {
                filePath = "Web/style.css";
                contentType = "text/css; charset=utf-8";
            }
            else {
                return std::make_shared<ix::HttpResponse>(404, "Not Found", ix::HttpErrorCode::Ok, ix::WebSocketHttpHeaders(), "404 Not Found");
            }

            std::string body;
            if (!readFile(filePath, body)) {
                return std::make_shared<ix::HttpResponse>(404, "Not Found", ix::HttpErrorCode::Ok, ix::WebSocketHttpHeaders(), "File not found on server");
            }

            ix::WebSocketHttpHeaders headers;
            headers["Content-Type"] = contentType;
            headers["Cache-Control"] = "no-cache";

            return std::make_shared<ix::HttpResponse>(200, "OK", ix::HttpErrorCode::Ok, headers, body);
        }
    );

    // 2. Налаштування обробника подій від клієнтів (працює у фонових потоках)
    server.setOnClientMessageCallback(
        [&eventQueue, &queueMutex, &clientIds, &initialSyncMessage](std::shared_ptr<ix::ConnectionState> connectionState,
            ix::WebSocket& webSocket,
            const ix::WebSocketMessagePtr& msg) {
                std::lock_guard<std::mutex> lock(queueMutex);
                std::string id = connectionState->getId();

                if (msg->type == ix::WebSocketMessageType::Open) {
                    clientIds[&webSocket] = id;
                    webSocket.send(initialSyncMessage);
                    eventQueue.push({ id, "", true, false });
                }
                else if (msg->type == ix::WebSocketMessageType::Close) {
                    clientIds.erase(&webSocket);
                    eventQueue.push({ id, "", false, true });
                }
                else if (msg->type == ix::WebSocketMessageType::Message) {
                    // Отримали текст (наприклад, JSON) або бінарні дані від гравця
                    eventQueue.push({ id, msg->str, false, false });
                }
        }
    );

    // 3. Запуск сервера
    auto res = server.listen();
    if (!res.first) {
        std::cerr << "Server start error: " << res.second << std::endl;
        ix::uninitNetSystem();
        return 1;
    }
    server.start();
    std::cout << "WebSocket server listening on " << host << ":" << port
        << " (public endpoint: ws://arlindis.pp.ua:" << port << ")" << std::endl;

    // 4. Імітація головного ігрового циклу (Game Loop)
    while (game.IsRunning()) {

        game.PollEvents();

        // Крок А: Забираємо всі накопичені мережеві події в головний потік
        std::queue<ClientEvent> localEvents;
        {
            std::lock_guard<std::mutex> lock(queueMutex);
            std::swap(localEvents, eventQueue);
        }

        // Крок Б: Обробляємо команди гравців без ризику гонки потоків
        auto gameEventQueue = Network::ParseEventQueue(localEvents);
        while (!localEvents.empty()) {
            const auto& ev = localEvents.front();
            if (ev.isConnect) {
                std::cout << "[+] Player connected: ID = " << ev.clientId << std::endl;
            }
            else if (ev.isDisconnect) {
                std::cout << "[-] Player disconnected: ID = " << ev.clientId << std::endl;
            }
            else {
                std::cout << "[Player " << ev.clientId << "]: " << ev.payload << std::endl;
            }
            localEvents.pop();
        }

        game.Update(gameEventQueue);

        const auto canvasSize = game.GetCanvasSize();
        const auto playerBounds = game.GetPlayerBounds();
        const auto healthBarBounds = game.GetHealthBarBounds();
        const auto healthBarBackgroundBounds = game.GetHealthBarBackgroundBounds();
        const auto bulletSize = game.GetBulletSize();
        const auto enemySize = game.GetEnemySize();
        nlohmann::json gameState = {
            {"canvas", {{"width", canvasSize.x}, {"height", canvasSize.y}}},
            {"gameOver", game.GetEndGame()},
            {"sizes", {
                {"player", {{"width", playerBounds.size.x}, {"height", playerBounds.size.y}}},
                {"bullet", {{"width", bulletSize.x}, {"height", bulletSize.y}}},
                {"enemy", {{"width", enemySize.x}, {"height", enemySize.y}}}
            }},
            {"hud", {
                {"healthBar", {
                    {"x", healthBarBounds.position.x},
                    {"y", healthBarBounds.position.y},
                    {"width", healthBarBounds.size.x},
                    {"height", healthBarBounds.size.y}
                }},
                {"healthBarBackground", {
                    {"x", healthBarBackgroundBounds.position.x},
                    {"y", healthBarBackgroundBounds.position.y},
                    {"width", healthBarBackgroundBounds.size.x},
                    {"height", healthBarBackgroundBounds.size.y}
                }}
            }},
            {"bullets", nlohmann::json::array()}, 
            {"enemies", nlohmann::json::array()},
            {"players", nlohmann::json::array()}
        };
        for (const auto& bounds : game.GetBulletsBounds()) {
            gameState["bullets"].push_back({ {"x", bounds.position.x}, {"y", bounds.position.y} });
        }
        for (const auto& bounds : game.GetEnemiesBounds()) {
            gameState["enemies"].push_back({ {"x", bounds.position.x}, {"y", bounds.position.y} });
        }
        for (const auto& bounds : game.GetPlayersBounds()) {
            gameState["players"].push_back({ { "x", bounds.position.x }, { "y", bounds.position.y } });
        }

        for (auto& client : server.getClients()) {
            if (client->getReadyState() == ix::ReadyState::Open) {
                std::string clientId;
                {
                    std::lock_guard<std::mutex> lock(queueMutex);
                    const auto clientIdEntry = clientIds.find(client.get());
                    if (clientIdEntry == clientIds.end())
                        continue;
                    clientId = clientIdEntry->second;
                }
                if (!game.HasPlayer(clientId))
                    continue;

                nlohmann::json clientGameState = gameState;
                clientGameState["hud"]["points"] = game.GetPlayerPoints(clientId);
                clientGameState["hud"]["health"] = game.GetPlayerHealth(clientId);
                clientGameState["hud"]["maxHealth"] = game.GetPlayerMaxHealth(clientId);
                client->send(clientGameState.dump());
            }
        }

        game.Render();

        std::this_thread::sleep_for(std::chrono::milliseconds(16)); // ~60 FPS
    }

    // 5. Коректне завершення роботи
    server.stop();
    ix::uninitNetSystem();
    return 0;
}