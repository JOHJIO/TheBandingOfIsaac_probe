#include <stdio.h>
#include <string.h>
#include <stdbool.h>

#include <iostream>

#include <SDL.h>
#include <SDL_image.h>
#include <lua.hpp>

#include "TextureManager.hpp"

#include "CollisionManager.hpp"

#include "MapGenerater.hpp"

#define SCREEN_WIDTH 700
#define SCREEN_HEIGHT 470

// 全局变量
SDL_Window* g_window = nullptr;
SDL_Renderer* g_renderer = nullptr;
lua_State* L = nullptr;

// Lua 错误信息返回堆栈
int lua_pcall_with_traceback(lua_State* L, int nargs, int nresults) {
    lua_getglobal(L, "debug");
    lua_getfield(L, -1, "traceback");
    lua_remove(L, -2);
    int traceback_index = lua_gettop(L) - nargs - 1;
    lua_insert(L, traceback_index);

    int status = lua_pcall(L, nargs, nresults, traceback_index);
    if (status != LUA_OK) {
        fprintf(stderr, "Lua Error: %s\n", lua_tostring(L, -1));
        lua_pop(L, 1);
    }
    lua_remove(L, traceback_index);
    return status;
}

// C++ 返回按键scan检测
static int c_is_key_down(lua_State* L) {
    const char* key_str = luaL_checkstring(L, 1);
    const Uint8* state = SDL_GetKeyboardState(nullptr);
    SDL_Scancode scancode = SDL_GetScancodeFromName(key_str);
    lua_pushboolean(L, scancode != SDL_SCANCODE_UNKNOWN && state[scancode]);
    return 1;
}

// C++ 返回屏幕宽高
static int c_get_screen_width(lua_State* L) {
    lua_pushinteger(L, SCREEN_WIDTH);
    return 1;
}
static int c_get_screen_height(lua_State* L) {
    lua_pushinteger(L, SCREEN_HEIGHT);
    return 1;
}

// SDL/Lua 初始化
bool initialize() {
    SDL_Init(SDL_INIT_VIDEO);

    g_window = SDL_CreateWindow("C++/Lua",SDL_WINDOWPOS_UNDEFINED,SDL_WINDOWPOS_UNDEFINED,SCREEN_WIDTH, SCREEN_HEIGHT,SDL_WINDOW_SHOWN);

    g_renderer = SDL_CreateRenderer(g_window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);

    if (!(IMG_Init(IMG_INIT_PNG) & IMG_INIT_PNG)) {
        fprintf(stderr, "IMG_Init failed: %s\n", IMG_GetError());
        return false;
    }

    // Lua 初始化
    L = luaL_newstate();
    luaL_openlibs(L);

    // 在 Lua 注册函数
    lua_register(L, "c_is_key_down", c_is_key_down);
    lua_register(L, "c_get_screen_width", c_get_screen_width);
    lua_register(L, "c_get_screen_height", c_get_screen_height);

    // 交付 renderer 裸指针
    lua_pushlightuserdata(L, g_renderer);
    lua_setfield(L, LUA_REGISTRYINDEX, "g_renderer_ptr");

    // 注册图片管理器
    registerTextureManager(L);

    // 注册碰撞管理器
    registerCollisionManager(L);

    // 注册地图生成器
    registerMapGenerater(L);

    return true;
}

//清理函数
void cleanup() {
    if (L) {
        // 将 Lua 中的 g_texture_manager 设置为 nil，释放其引用
        lua_pushnil(L);
        lua_setglobal(L, "g_texture_manager");

        lua_pushnil(L);
        lua_setglobal(L, "g_collision_manager");

        lua_pushnil(L);
        lua_setglobal(L, "g_map_generater");

        printf("[C++] 强制执行 Lua 垃圾回收.\n");
        lua_gc(L, LUA_GCCOLLECT, 0);

        lua_close(L);
        L = nullptr;
    }
    if (g_renderer) {
        SDL_DestroyRenderer(g_renderer);
        g_renderer = nullptr;
    }
    if (g_window) {
        SDL_DestroyWindow(g_window);
        g_window = nullptr;
    }
    IMG_Quit();
    SDL_Quit();
}

int main(int argc, char* args[]) {
    if (!initialize()) {
        cleanup();
        return 1;
    }

    if (luaL_loadfile(L, "GamePlay.lua") != LUA_OK) {
        fprintf(stderr, "加载 Lua 脚本失败: %s\n", lua_tostring(L, -1));
        cleanup();
        return 1;
    }

    if (lua_pcall_with_traceback(L, 0, 0) != LUA_OK) {
        cleanup();
        return 1;
    }

    lua_getglobal(L, "Game_Init");
    if (!lua_isfunction(L, -1) || lua_pcall_with_traceback(L, 0, 0) != LUA_OK) {
        cleanup();
        return 1;
    }

    bool quit = false;
    SDL_Event e;
    Uint32 last_time = SDL_GetTicks();

    while (!quit) {
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) quit = true;
        }

        Uint32 current_time = SDL_GetTicks();
        float dt = (current_time - last_time) / 1000.0f;
        last_time = current_time;

        lua_getglobal(L, "Game_Update");
        if (lua_isfunction(L, -1)) {
            lua_pushnumber(L, dt);
            if (lua_pcall_with_traceback(L, 1, 0) != LUA_OK)
                quit = true;
        }

        SDL_SetRenderDrawColor(g_renderer, 34, 34, 34, 255);
        SDL_RenderClear(g_renderer);

        lua_getglobal(L, "Game_Draw");
        if (lua_isfunction(L, -1)) {
            if (lua_pcall_with_traceback(L, 0, 0) != LUA_OK)
                quit = true;
        }


        SDL_RenderPresent(g_renderer);
    }

    cleanup();

    std::cin.get();

    return 0;
}
