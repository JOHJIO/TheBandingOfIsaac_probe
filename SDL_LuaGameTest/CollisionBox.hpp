#pragma once

#include <iostream>
#include <SDL.h>
#include<functional>
#include <lua.hpp>

enum CollisionLayer
{
    Player, //0
    Enemy,  //1
    Wall,   //2
    Door,   //3
    Item,   //4
    Bullet, //5
    None    //6
};

class CollisionBox
{
public:

    using CallbackType = std::function<void(CollisionBox* other)>;
    
    // 构造函数
    CollisionBox(
        SDL_FPoint position,
        float height,
        float width,
        CollisionLayer CoLayer,
        CallbackType callback = nullptr
    );

    ~CollisionBox();

    void setLuaRef(lua_State* L, int ref);

    SDL_FPoint get_position() const
    {
        return{ rect.x,rect.y };
    }

    void set_position(SDL_FPoint pos)
    {
        rect.x = pos.x;
        rect.y = pos.y;
    }

    CollisionLayer get_collisionLayer() const
    {
        return layer;
    }

    const SDL_FRect& get_rect() const
    {
        return rect;
    }

    void on_collision(CollisionBox* other)
    {
        if (onCollisionCallback)
        {
            onCollisionCallback(other);
        }
    }

    bool checkBoxDead() const
    {
        return invalid;
    }

    void destoryBox()
    {
        invalid = true;
    }

private:
    SDL_FRect rect; 
    CollisionLayer layer = None;

    CallbackType onCollisionCallback;

    bool invalid = false;

    lua_State* m_L = nullptr;   // 保存 Lua 虚拟机指针
    int m_luaRef = LUA_NOREF;   // 保存 Lua 注册表索引
};

void registerCollisionBox(lua_State* L);
