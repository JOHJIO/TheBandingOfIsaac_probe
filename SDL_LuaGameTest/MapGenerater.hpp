#pragma once
#include <iostream>
#include <vector>
#include <SDL.h>
#include <ctime>
#include <cstdlib>
#include<lua.hpp>
       
struct Point {
    int x;
    int y;
};

class MapGenerater
{
public:
    MapGenerater();
    ~MapGenerater();

    void generate(int max_slot);

    // 获取生成的地图数据的接口  
    int (*getMap())[9][4]{ return map; }

    SDL_Point getPlayerPosition();
    void setPlayerPosition(int x, int y);

private:
    bool isValid(int x, int y);
    int getOppositeDir(int dir);
    void connectDoor(int x, int y, int dir);
    // 4 4 锚点
    // 0  1  2  3
    // 上 右 下 左
    int map[9][9][4] = { 0 };
    const int dx[4] = { 0, 1, 0, -1 };
    const int dy[4] = { -1, 0, 1, 0 };
    int loop_chance = 30;

    SDL_Point centerPosition = { 4, 4};

    SDL_Point playerPosition = { 4, 4 };
};

void registerMapGenerater(lua_State* L);