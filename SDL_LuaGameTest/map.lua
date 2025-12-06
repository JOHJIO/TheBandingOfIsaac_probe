local Enemy = require("enemy")
local Item = require("item")

local Map = {}
Map.__index = Map

local SKINS = {
    "floor",
}

local INDEX = {
    "1",
    "2",
    "3",
}

local DOORSKINS = {
    "door_close",
    "door_open",
}

local ACTIONS = {
    "down",
    "left",
    "right",
    "up",
}

function Map:Init()
    local function load_maps_category(category_folder, skin_prefix, index_list)
        for _, idx_str in ipairs(index_list) do

            local folder_name = skin_prefix .. "_" .. idx_str
            
            if g_texture_manager then
                local count = g_texture_manager:loadAssets(category_folder, folder_name)
                
                if count > 0 then
                    g_anim_counts[folder_name] = count
                else
                    g_anim_counts[folder_name] = 1
                end
            end
        end
    end

    load_maps_category("maps", SKINS[1], INDEX)
    load_maps_category("door_close", DOORSKINS[1], ACTIONS)
    load_maps_category("door_open", DOORSKINS[2], ACTIONS)
    
end


function Map:new(map_index, enemy_index, item_index1, item_index2)
    local o = {}
    setmetatable(o, self)

    o.map_index = map_index
    o.enemy_index = enemy_index
    o.item_index1 = item_index1
    o.item_index2 = item_index2

    o.map_name = SKINS[1] .. "_" .. (o.map_index or "1")
    o.map_flip = false

    o.x, o.y = g_map_generater:getPlayerPosition()
    local doors = g_map_generater:getPositionDoors(o.x, o.y)
    o.up, o.right, o.down, o.left = table.unpack(doors)

    o.doorpos = {
        up    = {x = 300, y = 16 },
        right = {x = 600, y = 200},
        down  = {x = 300, y = 378},
        left  = {x = 4 , y = 200},
    }

    o.isLocked = true

    o.trigger_radius = 90

    o.invalid = false

    -- 生成一个敌人
    local enemy = Enemy:new(self.enemy_index, 100, 400)
    table.insert(enemys_container,enemy)

    -- 生成一个道具
    local item = Item:new(self.item_index1, self.item_index2, 350, 235)
    table.insert(items_container, item)

    print(o.up)
    print(o.right)
    print(o.down)
    print(o.left)

    local px,py = g_map_generater:getPlayerPosition()
    print(px .."-" .. py)

    return o
end

function Map:update(dt)
    
    local function setup_next_room()
        self.map_index    = self.map_index % 3 + 1
        self.enemy_index  = self.enemy_index % 3 + 1
        self.item_index1  = self.item_index1 % 3 + 1
        self.item_index2  = self.item_index2 % 3 + 1

        self.map_name = SKINS[1] .. "_" .. self.map_index
        self.isLocked = true 

        for i = #bullets_container, 1, -1 do
            local bullet = bullets_container[i]

            bullet.collision_box:destroy()

            table.remove(bullets_container, i)
        end

        print("进入新图" .. self.map_name)

        local enemy = Enemy:new(self.enemy_index, 100, 400)
        table.insert(enemys_container, enemy)

        local item = Item:new(self.item_index1, self.item_index2, 350, 235)
        table.insert(items_container, item)
    end

    local function check_door(door_flag, door_pos, direction_name)
        if not door_flag or door_flag == 0 then return end

        local p_center_x = g_player.x
        local p_center_y = g_player.y + 10 

        local dx = p_center_x - door_pos.x
        local dy = p_center_y - door_pos.y

        local dist_sq = (dx * dx) + (dy * dy)
        local radius_sq = self.trigger_radius * self.trigger_radius

        if dist_sq < radius_sq then
            print("碰到" .. direction_name .. "门")

            setup_next_room()

            if direction_name == "up" then
                g_player.x = 350
                g_player.y = 350 
                g_player_mappos.y = g_player_mappos.y - 1

            elseif direction_name == "right" then
                g_player.x = 100
                g_player.y = 245 
                g_player_mappos.x = g_player_mappos.x + 1

            elseif direction_name == "down" then
                g_player.x = 350
                g_player.y = 100
                g_player_mappos.y = g_player_mappos.y + 1

            elseif direction_name == "left" then
                g_player.x = 600
                g_player.y = 235
                g_player_mappos.x = g_player_mappos.x - 1
            end

            g_map_generater:setPlayerPosition(g_player_mappos.x, g_player_mappos.y)
            local px,py = g_map_generater:getPlayerPosition()
            print(px .."-" .. py)
            local doors = g_map_generater:getPositionDoors(g_player_mappos.x, g_player_mappos.y)
            self.up, self.right, self.down, self.left = table.unpack(doors)
        end
    end

    if #enemys_container == 0 and #items_container == 0 then
        self.isLocked = false

        check_door(self.up,    { x = 350, y = -10 },   "up")
        check_door(self.right, { x = 697, y = 235}, "right")
        check_door(self.down,  { x = 350, y = 450},  "down")
        check_door(self.left,  { x = 2  , y = 235},  "left")
    end
end

function Map:draw(tm)
    if not tm then return end

    tm:draw(self.map_name, 0, 0, self.map_flip)

    if self.isLocked == true then
        if self.up == 1 then
            tm:draw("door_close_up", self.doorpos.up.x, self.doorpos.up.y, self.map_flip); 
        end

        if self.right == 1 then
            tm:draw("door_close_right", self.doorpos.right.x, self.doorpos.right.y, self.map_flip);
        end

        if self.down == 1 then
            tm:draw("door_close_down", self.doorpos.down.x, self.doorpos.down.y, self.map_flip);
        end

        if self.left == 1 then
            tm:draw("door_close_left", self.doorpos.left.x, self.doorpos.left.y, self.map_flip);
        end
    else
        if self.up == 1 then
            tm:draw("door_open_up", self.doorpos.up.x, self.doorpos.up.y, self.map_flip); 
        end

        if self.right == 1 then
            tm:draw("door_open_right", self.doorpos.right.x, self.doorpos.right.y, self.map_flip);
        end

        if self.down == 1 then
            tm:draw("door_open_down", self.doorpos.down.x, self.doorpos.down.y, self.map_flip);
        end

        if self.left == 1 then
            tm:draw("door_open_left", self.doorpos.left.x, self.doorpos.left.y, self.map_flip);
        end
    end


end

return Map