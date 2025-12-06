#pragma once

#include"CollisionBox.hpp"
#include<lua.hpp>
#include<vector>


class CollisionManager
{
public:
	CollisionManager();
	~CollisionManager();

	CollisionBox* createBox(
		SDL_FPoint position,
		float height,
		float width,
		CollisionLayer CoLayer,
		CollisionBox::CallbackType callback = nullptr
	);

	bool is_collide(CollisionBox* box1, CollisionBox* box2);
	void update(float delta);

	void clearDeadBox();

	void drawAllBox(SDL_Renderer* renderer);

private:
	std::vector<CollisionBox*> BoxContainer;
};

void registerCollisionManager(lua_State* L);

