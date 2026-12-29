#include "Network.h"
#include <nlohmann/json.hpp>
#include <iostream>

using json = nlohmann::json;

std::queue<GameEvent> Network::ParseEventQueue(const std::queue<ClientEvent>& eventQueue)
{
	std::queue<GameEvent> gameEvents;
	auto pendingEvents = eventQueue;
	while (!pendingEvents.empty())
	{
		gameEvents.push(ParseEvent(pendingEvents.front()));
		pendingEvents.pop();
	}
	return gameEvents;
}

GameEvent Network::ParseEvent(const ClientEvent& event)
{
	GameEvent gameEvent;
	gameEvent.clientId = event.clientId;
	gameEvent.type = "None";
	gameEvent.isConnect = event.isConnect;
	gameEvent.isDisconnect = event.isDisconnect;

	try
	{
		json data = json::parse(event.payload);
		std::string type = data.value("type", "");
		if (type == "move")
		{
			std::string direction = data.value("direction", "");
			if (direction == "left")
				gameEvent.direction = MoveDirection::Left;
			else if (direction == "right")
				gameEvent.direction = MoveDirection::Right;
			else if (direction == "up")
				gameEvent.direction = MoveDirection::Up;
			else if (direction == "down")
				gameEvent.direction = MoveDirection::Down;
			else
				return gameEvent;

			gameEvent.type = type;
			gameEvent.pressed = data.value("pressed", false);
		}
		else if (type == "shoot" || type == "quit")
		{
			gameEvent.type = type;
			gameEvent.pressed = data.value("pressed", false);
		}
	}
	catch (const json::parse_error& e)
	{
		std::cerr << "Wrong json: " << e.what() << std::endl;
	}

	return gameEvent;
}