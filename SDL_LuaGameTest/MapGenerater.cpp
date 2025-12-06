#include "MapGenerater.hpp"
#include <algorithm>

MapGenerater::MapGenerater()
{
    printf("[C++] MapGenerater 对象已创建.\n");
    // 初始化随机数种子
    std::srand(static_cast<unsigned int>(std::time(nullptr)));
}

MapGenerater::~MapGenerater()
{
    printf("[C++] MapGenerater 对象已析构.\n");
}

static MapGenerater* checkMapGenerater(lua_State* L, int index)
{
    MapGenerater** mg = (MapGenerater**)luaL_checkudata(L, index, "MapGenerater_mt");
    
    return *mg;
}

bool MapGenerater::isValid(int x, int y)
{
    return (x >= 0 && x < 9 && y >= 0 && y < 9);
}

int MapGenerater::getOppositeDir(int dir)
{
    return (dir + 2) % 4;
}

SDL_Point MapGenerater::getPlayerPosition()
{
    return playerPosition;
}

void MapGenerater::setPlayerPosition(int x, int y)
{
    if (!isValid(x, y)) { return; }

    playerPosition.x = x;
    playerPosition.y = y;
}

void MapGenerater::connectDoor(int x, int y, int dir)
{
    map[y][x][dir] = 1;

    int nx = x + dx[dir];
    int ny = y + dy[dir];

    if (isValid(nx, ny)) {
        map[ny][nx][getOppositeDir(dir)] = 1;
    }
}

void MapGenerater::generate(int max_slot)
{
    //重置地图数据
    for (int y = 0; y < 9; ++y) {
        for (int x = 0; x < 9; ++x) {
            for (int i = 0; i < 4; ++i) {
                map[y][x][i] = 0;
            }
        }
    }

    // 防止 max_slot 超过最大格子数
    if (max_slot > 81) max_slot = 81;
    if (max_slot < 1) return;

    // 辅助记录哪个格子已经被创建了
    bool occupied[9][9] = { false };

    // 候选列表：存储待扩张的空地坐标
    std::vector<Point> candidates;

    // 初始化中心点 (4,4)
    int current_count = 0;
    int startX = centerPosition.x;
    int startY = centerPosition.y;

    occupied[startY][startX] = true;
    current_count++;

    // 将中心点周围合法的邻居加入候选列表
    for (int i = 0; i < 4; ++i) {
        int nx = startX + dx[i];
        int ny = startY + dy[i];
        if (isValid(nx, ny)) {
            candidates.push_back({ nx, ny });
        }
    }

    // 循环扩张
    while (current_count < max_slot && !candidates.empty())
    {
        // 从候选列表中随机选择一个点
        int randIndex = std::rand() % candidates.size();
        Point current = candidates[randIndex];

        // 从列表中移除该点（使用 swap-pop）
        candidates[randIndex] = candidates.back();
        candidates.pop_back();

        // 如果这个点已经被占领了（可能被多次加入列表），直接跳过
        if (occupied[current.y][current.x]) {
            continue;
        }

        // 寻找连接点：
        // 这个候选点肯定毗邻至少一个已经存在的房间。
        // 我们需要找出它周围所有的“已存在房间”，并随机选一个连通。
        std::vector<int> valid_neighbors_dir; // 存储有效邻居的方向

        for (int i = 0; i < 4; ++i) {
            int nx = current.x + dx[i];
            int ny = current.y + dy[i];

            // 如果邻居在地图内，且已经被占领
            if (isValid(nx, ny) && occupied[ny][nx]) {
                valid_neighbors_dir.push_back(i);
            }
        }

        if (!valid_neighbors_dir.empty()) {

            // 必须连接至少一个邻居，保证地图连通性
            int main_index = std::rand() % valid_neighbors_dir.size();
            int main_dir = valid_neighbors_dir[main_index];

            connectDoor(current.x, current.y, main_dir);

            // 尝试连接剩余的已存在邻居
            for (int i = 0; i < valid_neighbors_dir.size(); ++i) {
                // 跳过刚才已经连过的那个主邻居
                if (i == main_index) continue;

                // 摇色子决定是否打通这个额外的方向
                if ((std::rand() % 100) < loop_chance) {
                    int extra_dir = valid_neighbors_dir[i];
                    connectDoor(current.x, current.y, extra_dir);
                }
            }

            // 标记当前点为已占领并计数
            occupied[current.y][current.x] = true;
            current_count++;

            // 将当前点周围新的未知区域加入候选列表
            for (int i = 0; i < 4; ++i) {
                int next_x = current.x + dx[i];
                int next_y = current.y + dy[i];
                // 只有未被占领的合法邻居才加入
                if (isValid(next_x, next_y) && !occupied[next_y][next_x]) {
                    candidates.push_back({ next_x, next_y });
                }
            }
        }
    }

    for (int y = 0; y < 9; ++y) {
        for (int x = 0; x < 9; ++x) {

            bool isRoom = false;
            for (int i = 0; i < 4; ++i) {
                if (map[y][x][i] == 1) {
                    isRoom = true;
                    break;
                }
            }

            if (isRoom) {
                if (x == playerPosition.x && y == playerPosition.y)
                    printf("P "); 
                else
                    printf("1 ");
            }
            else {
                printf("0 ");
            }
        }
        printf("\n"); 
    }

    std::cout << "生成了" << current_count << " 房间" << std::endl;
}


int lua_MapGenerater_generate(lua_State* L)
{
    MapGenerater* mg = checkMapGenerater(L, 1);

    int max_slot = (int)luaL_checkinteger(L, 2);

    mg->generate(max_slot);

    return 0;
}

int lua_MapGenerater_setPlayerPosition(lua_State* L)
{
    MapGenerater* mg = checkMapGenerater(L, 1);
    int x = (int)luaL_checkinteger(L, 2);
    int y = (int)luaL_checkinteger(L, 3);

    mg->setPlayerPosition(x, y);

    return 0;
}

int lua_MapGenerater_getPlayerPosition(lua_State* L)
{
    MapGenerater* mg = checkMapGenerater(L, 1);
    
    SDL_Point pos = mg->getPlayerPosition();

    lua_pushinteger(L, pos.x);
    lua_pushinteger(L, pos.y);

    return 2;
}

int lua_MapGenerater_getPositionDoors(lua_State* L)
{
    MapGenerater* mg = checkMapGenerater(L, 1);
    int x = (int)luaL_checkinteger(L, 2);
    int y = (int)luaL_checkinteger(L, 3);

    if (x < 0 || x >= 9 || y < 0 || y >= 9) {
        lua_pushnil(L); 
        return 1;
    }

    // 在栈顶创建一个空表
    lua_newtable(L);

    int* doors = mg->getMap()[y][x];

    for (int i = 0; i < 4; i++) {
        lua_pushinteger(L, doors[i]); 

        // 设置表索引: table[i+1] = value
        lua_rawseti(L, -2, i + 1); 
    }

    return 1; 
}

int lua_MapGenerater_gc(lua_State* L)
{
    MapGenerater** mg = (MapGenerater**)luaL_checkudata(L, 1, "MapGenerater_mt");
    if (mg && *mg) {
        printf("[C++ binding] MapGenerater userdata 被 Lua 垃圾回收.\n");
        delete* mg;  
        *mg = nullptr; 
    }

    return 0;
}

int lua_MapGenerater_new(lua_State* L)
{
    MapGenerater** mg = (MapGenerater**)lua_newuserdata(L, sizeof(MapGenerater*));

    *mg = new MapGenerater();

    luaL_getmetatable(L, "MapGenerater_mt");

    lua_setmetatable(L, -2);

    return 1;
}

static const struct luaL_Reg MapGenerater_methods[] = {
    { "generate", lua_MapGenerater_generate},
    { "setPlayerPosition", lua_MapGenerater_setPlayerPosition},
    { "getPositionDoors", lua_MapGenerater_getPositionDoors},
    { "getPlayerPosition", lua_MapGenerater_getPlayerPosition},
    { NULL, NULL }
};

void registerMapGenerater(lua_State* L)
{
    luaL_newmetatable(L, "MapGenerater_mt");

    lua_pushvalue(L, -1);

    lua_setfield(L, -2, "__index");

    luaL_setfuncs(L, MapGenerater_methods, 0);

    //垃圾回收
    lua_pushcfunction(L, lua_MapGenerater_gc);
    lua_setfield(L, -2, "__gc");
    lua_pop(L, 1);

    //存放构造函数
    lua_newtable(L);
    lua_pushcfunction(L, lua_MapGenerater_new);
    lua_setfield(L, -2, "new");
    lua_setglobal(L, "MapGenerater");
}