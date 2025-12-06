local Item = require("item")
local Enemy = require("enemy")
local Map = require("map")
local Player = require("player")


-- 全局变量
g_texture_manager = nil

-- 碰撞管理器 & 碰撞依赖
g_collision_manager = nil
collision_layer = { Player=0, Enemy=1, Wall=2, Door=3, Item=4, Bullet=5, None=6 }

-- 地图生成器
g_map_generater = nil

-- 玩家 & 玩家的地图坐标
g_player = nil
g_player_mappos = { x = 4, y = 4}

-- 图片缓存表存名称和帧数
g_anim_counts = {}

-- 子弹容器
bullets_container = {}

-- 道具容器
items_container = {}

-- 敌人容器
enemys_container = {}

-- 地图容器
maps_container = {}

function Game_Init()
    -- 图片管理器
    g_texture_manager = TextureManager.new()

    -- 生成碰撞管理器
    g_collision_manager = CollisionManager.new()

    --生成房间
    g_map_generater = MapGenerater.new()
    g_map_generater:generate(10)

    -- 初始化各部分
    Item:Init()
    Enemy:Init()
    Map:Init()
    Player:Init()
    
    -- 生成一个玩家
    g_player = Player:new()
    print("[Lua] 已生成一名玩家.")

    -- 生成一个地图
    local map = Map:new(3, 2, 1, 1)
    table.insert(maps_container, map)

end


function Game_Update(dt)
    -- 更新玩家
    if g_player then g_player:update(dt) end

    --更新碰撞箱
    g_collision_manager:update(dt)

    --更新子弹
    if bullets_container then
        -- 从后往前遍历 步长 -1 
        for i = #bullets_container, 1, -1 do
            local bullet = bullets_container[i]
            
            if bullet.invalid then
                table.remove(bullets_container, i)
            else
                bullet:update(dt)
            end
        end
    end

    --更新道具
    if items_container then
        -- 从后往前遍历 步长 -1 
        for i = #items_container, 1, -1 do
            local item = items_container[i]
            
            if item.invalid then
                table.remove(items_container, i)
            else
                item:update(dt)
            end
        end
    end

    --更新敌人
    if enemys_container then
        -- 从后往前遍历 步长 -1 
        for i = #enemys_container, 1, -1 do
            local enemy = enemys_container[i]
            
            if enemy.invalid then
                table.remove(enemys_container, i)
            else
                enemy:update(dt)
            end
        end
    end

    --更新地图
    if maps_container then
        -- 从后往前遍历 步长 -1 
        for i = #maps_container, 1, -1 do
            local map = maps_container[i]
            
            if map.invalid then
                table.remove(maps_container, i)
            else
                map:update(dt)
            end
        end
    end
end

function Game_Draw()
    -- 画地图
    if maps_container then
        for _, map in pairs(maps_container) do
            if map ~= nil then
                map:draw(g_texture_manager)
            end
        end
    end
    
    --碰撞箱debug
    --g_collision_manager:draw()

    -- 画道具
    if items_container then
        for _, item in pairs(items_container) do
            if item ~= nil then 
                item:draw(g_texture_manager)
            end
        end
    end

    -- 画身体
    if g_texture_manager and g_player then g_player:drawBody(g_texture_manager) end

    -- 画子弹
    if bullets_container then
        for _, bullet in pairs(bullets_container) do
            if bullet ~= nil then
                bullet:draw(g_texture_manager)
            end
        end
    end

    -- 画身子
    if g_texture_manager and g_player then g_player:drawHead(g_texture_manager) end
    

    -- 画敌人
    if enemys_container then
        for _, enemy in pairs(enemys_container) do
            if enemy ~= nil then 
                enemy:draw(g_texture_manager)
            end
        end
    end
end