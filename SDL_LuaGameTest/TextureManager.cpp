#include "TextureManager.hpp"
#include <SDL_image.h>
#include <filesystem>
#include <iostream>

namespace fs = std::filesystem;

TextureManager::TextureManager(SDL_Renderer* renderer) : m_renderer(renderer) {
    printf("[C++] TextureManager 对象已创建.\n");
}

TextureManager::~TextureManager() {
    printf("[C++] TextureManager 对象已析构.\n");
    for (auto const& [name, texture] : m_textures) {
        if (texture) {
            SDL_DestroyTexture(texture);
        }
    }
    m_textures.clear();
}
// 新的加载函数：自动扫描文件夹
int TextureManager::loadTexturesFromAssets(const std::string& category, const std::string& sub_folder) {
    // 拼凑路径：resources/tobiassets/bodys/dressbody_idle
    // 注意：请确保你的 exe 旁边有 resources 文件夹，路径要对应
    std::string path_str = "TBOI_assets/" + category + "/" + sub_folder;
    fs::path dir_path(path_str);

    // 1. 检查文件夹是否存在
    if (!fs::exists(dir_path) || !fs::is_directory(dir_path)) {
        std::cerr << "[C++] Error: Directory not found: " << path_str << std::endl;
        return false;
    }

    int loaded_count = 0;

    // 遍历文件夹中的所有文件
    for (const auto& entry : fs::directory_iterator(dir_path)) {
        const auto& path = entry.path();

        // 只处理 .png 文件
        if (entry.is_regular_file() && path.extension() == ".png") {
            // 获取文件名（不带后缀），例如 "dressbody_idle_0"
            // 这个 stem 就是我们在 Lua 里引用它时要用的 key
            std::string texture_name = path.stem().string();
            std::string filepath = path.string();

            // 加载图片 (SDL_Image)
            SDL_Surface* surface = IMG_Load(filepath.c_str());
            if (!surface) {
                std::cerr << "[C++] IMG_Load failed: " << IMG_GetError() << " (" << filepath << ")" << std::endl;
                continue;
            }

            SDL_Texture* new_texture = SDL_CreateTextureFromSurface(m_renderer, surface);
            SDL_FreeSurface(surface);

            if (!new_texture) {
                std::cerr << "[C++] CreateTexture failed: " << SDL_GetError() << std::endl;
                continue;
            }

            // 存入 Map
            // 如果存在旧的同名纹理，先释放
            if (m_textures.count(texture_name)) {
                SDL_DestroyTexture(m_textures[texture_name]);
            }
            m_textures[texture_name] = new_texture;

            loaded_count++;
        }
    }

    if (loaded_count > 0) {
        std::cout << "[C++] Loaded " << loaded_count << " textures from " << sub_folder << std::endl;
    }
    else {
        std::cout << "[C++] Warning: No PNGs found in " << path_str << std::endl;
    }

    return loaded_count; // 返回张数 (0 表示失败)
}

// 绘制图片
void TextureManager::draw(const std::string& name, int x, int y, bool flip) {
    auto it = m_textures.find(name);

    // 如果找不到这个名字的纹理
    if (it == m_textures.end()) {
        std::cout << "[C++ Error] Texture missing: " << name << std::endl;
        return;
    }

    SDL_Texture* texture = it->second;

    // 初始化 x, y，宽高先设为0
    SDL_Rect destRect = { x, y, 0, 0 };

    // 获取纹理的原始宽 (w) 和高 (h)
    SDL_QueryTexture(texture, NULL, NULL, &destRect.w, &destRect.h);

    // 在这里将宽高放大
    destRect.w *= 1.5;
    destRect.h *= 1.5;

    // 直接绘制
    SDL_RendererFlip flip_flag = flip ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE;
    SDL_RenderCopyEx(m_renderer, texture, NULL, &destRect, 0.0, NULL, flip_flag);
}


// Lua 绑定实现
// 对应 Lua 中的 TextureManager.new()
int lua_TextureManager_new(lua_State* L) {

    // 从注册表中安全地取出 SDL_Renderer 指针
    lua_getfield(L, LUA_REGISTRYINDEX, "g_renderer_ptr");
    SDL_Renderer* renderer = (SDL_Renderer*)lua_touserdata(L, -1);
    lua_pop(L, 1);

    if (!renderer) {
        return luaL_error(L, "C++ 未能将 renderer 指针传递给 Lua 环境");
    }

    // 创建一个 userdata 来存放 C++ 对象指针
    TextureManager** udata = (TextureManager**)lua_newuserdata(L, sizeof(TextureManager*));
    *udata = new TextureManager(renderer);

    // 关联元表，让 Lua 知道这个 userdata 有哪些方法
    luaL_getmetatable(L, "TextureManager_mt");
    lua_setmetatable(L, -2);

    return 1; // 将创建的 userdata 返回给 Lua
}

// 对应 Lua 中 userdata 被垃圾回收时
int lua_TextureManager_gc(lua_State* L) {
    printf("[C++ binding] TextureManager userdata 被 Lua 垃圾回收.\n");
    TextureManager** udata = (TextureManager**)luaL_checkudata(L, 1, "TextureManager_mt");
    if (udata && *udata) {
        delete* udata; // 调用 C++ 析构函数
        *udata = nullptr;
    }
    return 0;
}

// 对应 Lua 中的 tm:loadTexturesFromFolder()
int lua_TextureManager_loadAssets(lua_State* L) {
    TextureManager* tm = *(TextureManager**)luaL_checkudata(L, 1, "TextureManager_mt");
    const char* category = luaL_checkstring(L, 2);
    const char* sub_folder = luaL_checkstring(L, 3);

    // 接收 int
    int count = tm->loadTexturesFromAssets(category, sub_folder);

    // 推入 int 给 Lua
    lua_pushinteger(L, count);
    return 1;
}

// 对应 Lua 中的 tm:draw()
int lua_TextureManager_draw(lua_State* L) {
    TextureManager* tm = *(TextureManager**)luaL_checkudata(L, 1, "TextureManager_mt");
    const char* name = luaL_checkstring(L, 2);
    int x = (int)luaL_checkinteger(L, 3);
    int y = (int)luaL_checkinteger(L, 4);
    bool flip = lua_toboolean(L, 5);

    tm->draw(name, x, y, flip);
    return 0;
}

// 定义了 Lua 中可以调用的所有成员方法
static const struct luaL_Reg TextureManager_methods[] = {
    { "loadAssets", lua_TextureManager_loadAssets },
    { "draw",                   lua_TextureManager_draw },
    { NULL, NULL } // 数组结尾
};

// 注册整个类的函数
void registerTextureManager(lua_State* L) {
    // 1. 创建元表
    luaL_newmetatable(L, "TextureManager_mt");
    // 设置 index 为自身，这样 tm.draw 就会在元表中查找 draw()
    lua_pushvalue(L, -1);// 复制元表再压入栈
    lua_setfield(L, -2, "__index");//把栈顶的元表设置到原元表的 index 字段中，会自动释放设置的对象
    // 注册成员方法
    luaL_setfuncs(L, TextureManager_methods, 0);
    // 注册垃圾回收方法
    lua_pushcfunction(L, lua_TextureManager_gc);
    lua_setfield(L, -2, "__gc");
    lua_pop(L, 1); // 弹出元表

    // 2. 创建一个全局的 TextureManager 表，用来存放构造函数 new
    lua_newtable(L);//栈底-2新表
    lua_pushcfunction(L, lua_TextureManager_new);//栈顶-1
    lua_setfield(L, -2, "new");//设置到new字段里
    lua_setglobal(L, "TextureManager");//新表命名
}