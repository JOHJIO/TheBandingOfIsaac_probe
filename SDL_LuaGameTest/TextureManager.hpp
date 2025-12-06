#pragma once

#include <SDL.h>
#include <string>
#include <map>
#include <lua.hpp>


class TextureManager {
public:
    TextureManager(SDL_Renderer* renderer);
    ~TextureManager();

    //加载图片
    int loadTexturesFromAssets(const std::string& category, const std::string& sub_folder);
    //绘制
    void draw(const std::string& name, int x, int y, bool flip);
private:
    SDL_Renderer* m_renderer;

    //纹理池
    std::map<std::string, SDL_Texture*> m_textures;
};

//将这个class注册到lua环境中
void registerTextureManager(lua_State* L);