#pragma once
#include <string>
#include <queue>

// A structure to pass messages from network to game loop
struct ClientEvent
{
    std::string clientId;
    std::string payload;
    bool isConnect = false;
    bool isDisconnect = false;
};

enum class MoveDirection
{
    Up,
    Down,
    Left,
    Right
};

struct GameEvent
{
    std::string clientId;
    std::string type;
    MoveDirection direction = MoveDirection::Up;
    bool pressed = false;
    bool isConnect = false;
    bool isDisconnect = false;
};

class Network
{
public:
    static std::queue<GameEvent> ParseEventQueue(const std::queue<ClientEvent>& eventQueue);
    static GameEvent ParseEvent(const ClientEvent& event);
};