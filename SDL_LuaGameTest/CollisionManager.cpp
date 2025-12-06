#include"CollisionManager.hpp"
#include <algorithm>

CollisionManager::CollisionManager()
{
    printf("[C++] CollisionManager 对象已创建.\n");
}

CollisionManager::~CollisionManager()
{
    printf("[C++] CollisionManager 已被析构.\n");

    clearDeadBox();
}

static void SDL_RenderDrawCircle(SDL_Renderer* renderer, int32_t centreX, int32_t centreY, int32_t radius)
{
    const int32_t diameter = (radius * 2);

    int32_t x = (radius - 1);
    int32_t y = 0;
    int32_t tx = 1;
    int32_t ty = 1;
    int32_t error = (tx - diameter);

    while (x >= y)
    {
        // 每个圆有8个对称部分
        SDL_RenderDrawPoint(renderer, centreX + x, centreY - y);
        SDL_RenderDrawPoint(renderer, centreX + x, centreY + y);
        SDL_RenderDrawPoint(renderer, centreX - x, centreY - y);
        SDL_RenderDrawPoint(renderer, centreX - x, centreY + y);
        SDL_RenderDrawPoint(renderer, centreX + y, centreY - x);
        SDL_RenderDrawPoint(renderer, centreX + y, centreY + x);
        SDL_RenderDrawPoint(renderer, centreX - y, centreY - x);
        SDL_RenderDrawPoint(renderer, centreX - y, centreY + x);

        if (error <= 0)
        {
            ++y;
            error += ty;
            ty += 2;
        }

        if (error > 0)
        {
            --x;
            tx += 2;
            error += (tx - diameter);
        }
    }
}

void CollisionManager::clearDeadBox()
{
    for (auto& box : BoxContainer)
    {
        delete box;
    }
    BoxContainer.clear();
}

CollisionBox* CollisionManager::createBox(
    SDL_FPoint position,
    float height,
    float width,
    CollisionLayer CoLayer,
    CollisionBox::CallbackType callback
)
{
    CollisionBox* Box = new CollisionBox(position, height, width, CoLayer,callback);

    BoxContainer.push_back(Box);

    return Box;
}

bool CollisionManager::is_collide(CollisionBox* box1, CollisionBox* box2)
{
    return SDL_HasIntersectionF(&box1->get_rect(), &box2->get_rect());
}

void CollisionManager::update(float delta)
{
    auto it = std::remove_if(BoxContainer.begin(), BoxContainer.end(), [](CollisionBox* box) {
        if (box->checkBoxDead()) {
            delete box; 
            return true;
        }
        return false;
        });
    BoxContainer.erase(it, BoxContainer.end());

    size_t count = BoxContainer.size();
    if (count < 2) return;

    for (size_t i = 0; i < count; ++i)
    {
        for (size_t j = i + 1; j < count; ++j)
        {
            CollisionBox* box1 = BoxContainer[i];
            CollisionBox* box2 = BoxContainer[j];

            if (box1->get_collisionLayer() == box2->get_collisionLayer())
                continue;

            if (is_collide(box1, box2))
            {
                box1->on_collision(box2);
                box2->on_collision(box1);
            }
        }
    }


}


int lua_CollisionManager_update(lua_State* L)
{
    CollisionManager* tm = *(CollisionManager**)luaL_checkudata(L, 1, "CollisionManager_mt");

    float delta = (float)luaL_checknumber(L, 2);

    tm->update(delta);

    return 0;
}

int lua_CollisionManager_createBox(lua_State* L)
{
    CollisionManager* manager = *(CollisionManager**)luaL_checkudata(L, 1, "CollisionManager_mt");

    float x = (float)luaL_checknumber(L, 2);
    float y = (float)luaL_checknumber(L, 3);
    float h = (float)luaL_checknumber(L, 4);
    float w = (float)luaL_checknumber(L, 5);
    CollisionLayer layer = (CollisionLayer)luaL_checkinteger(L, 6);

    int callbackRef = LUA_NOREF;
    if (lua_isfunction(L, 7))
    {
        lua_pushvalue(L, 7);
        callbackRef = luaL_ref(L, LUA_REGISTRYINDEX);
    }

    CollisionBox::CallbackType cppCallback = nullptr;

    if (callbackRef != LUA_NOREF)
    {
        cppCallback = [L, callbackRef](CollisionBox* other) {

            lua_rawgeti(L, LUA_REGISTRYINDEX, callbackRef);

            CollisionBox** udata = (CollisionBox**)lua_newuserdata(L, sizeof(CollisionBox*));
            *udata = other;

            luaL_getmetatable(L, "CollisionBox_mt");
            lua_setmetatable(L, -2);

            if (lua_pcall(L, 1, 0, 0) != 0)
            {
                printf("Lua Collision Callback Error: %s\n", lua_tostring(L, -1));
                lua_pop(L, 1);
            }

            };
    }

    CollisionBox* newBox = manager->createBox({ x, y }, h, w, layer, cppCallback);

    if (callbackRef != LUA_NOREF)
    {
        newBox->setLuaRef(L, callbackRef);
    }

    CollisionBox** udata = (CollisionBox**)lua_newuserdata(L, sizeof(CollisionBox*));
    *udata = newBox; 

    luaL_getmetatable(L, "CollisionBox_mt");
    lua_setmetatable(L, -2);

    return 1; 
}

void CollisionManager::drawAllBox(SDL_Renderer* renderer)
{
    Uint8 oldR, oldG, oldB, oldA;
    SDL_GetRenderDrawColor(renderer, &oldR, &oldG, &oldB, &oldA);

    for (CollisionBox* box : BoxContainer)
    {
        if (box->checkBoxDead()) continue;

        SDL_FRect rect = box->get_rect();

        CollisionLayer layer = box->get_collisionLayer();

        if (layer == CollisionLayer::Player) {
            SDL_SetRenderDrawColor(renderer, 0, 255, 0, 255); // 玩家：绿色
        }
        else if (layer == CollisionLayer::Item) {
            SDL_SetRenderDrawColor(renderer, 0, 0, 255, 255); // 道具：蓝色
        }
        else if (layer == CollisionLayer::Enemy) {
            SDL_SetRenderDrawColor(renderer, 255, 0, 0, 255); // 敌人：红色
        }
        else {
            SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255); // 其他：白色
        }

        SDL_RenderDrawRectF(renderer, &rect);
    }

    SDL_SetRenderDrawColor(renderer, 255, 255, 0, 255);

    int radius = 15; 

    SDL_RenderDrawCircle(renderer, 350, 0, radius);

    SDL_RenderDrawCircle(renderer, 700, 235, radius);

    SDL_RenderDrawCircle(renderer, 350, 470, radius);

    SDL_RenderDrawCircle(renderer, 0, 235, radius);

    SDL_SetRenderDrawColor(renderer, oldR, oldG, oldB, oldA);
}

int lua_CollisionManager_gc(lua_State* L)
{
    printf("[C++ binding] CollisionManager userdata 被 Lua 垃圾回收.\n");
    CollisionManager** udata = (CollisionManager**)luaL_checkudata(L, 1, "CollisionManager_mt");
    if (udata && *udata) {
        delete* udata;
        *udata = nullptr;
    }
    return 0;
}

int lua_CollisionManager_new(lua_State* L)
{
    CollisionManager** udata = (CollisionManager**)lua_newuserdata(L, sizeof(CollisionManager*));
    *udata = new CollisionManager();

    luaL_getmetatable(L, "CollisionManager_mt");
    lua_setmetatable(L, -2);

    return 1;
}

int lua_CollisionManager_draw(lua_State* L)
{
    lua_getfield(L, LUA_REGISTRYINDEX, "g_renderer_ptr");
    SDL_Renderer* renderer = (SDL_Renderer*)lua_touserdata(L, -1);
    lua_pop(L, 1);

    CollisionManager* cm = *(CollisionManager**)luaL_checkudata(L, 1, "CollisionManager_mt");
    
    cm->drawAllBox(renderer);

    return 0;
}

static const struct luaL_Reg CollisionManager_methods[] = {
    { "createBox", lua_CollisionManager_createBox},
    { "update", lua_CollisionManager_update},
    { "draw", lua_CollisionManager_draw},
    { NULL, NULL }
};

void registerCollisionManager(lua_State* L)
{
    // 先注册 Box 的定义
    registerCollisionBox(L);

    luaL_newmetatable(L, "CollisionManager_mt");
    lua_pushvalue(L, -1);
    lua_setfield(L, -2, "__index");
    luaL_setfuncs(L, CollisionManager_methods,0);
    lua_pushcfunction(L, lua_CollisionManager_gc);
    lua_setfield(L, -2, "__gc");
    lua_pop(L, 1);

    lua_newtable(L);
    lua_pushcfunction(L, lua_CollisionManager_new);

    lua_setfield(L, -2, "new");
    lua_setglobal(L, "CollisionManager");
}