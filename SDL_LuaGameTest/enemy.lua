local Enemy = {}
Enemy.__index = Enemy

local SKINS = {
    "clotty",
    "fly",
    "phantom",
}

local ACTIONS = {
    "attack"
}

function Enemy:Init()
    local function load_enemys_category(category_folder, skin_list, action_list)
        for _, skin_str in ipairs(skin_list) do
            for _, act_str in ipairs(action_list) do
                local folder_name = skin_str .. "_" .. act_str
                local count = g_texture_manager:loadAssets(category_folder, folder_name)
                if count > 0 then
                    g_anim_counts[folder_name] = count
                else
                    g_anim_counts[folder_name] = 1
                end
            end
        end
    end

    load_enemys_category("enemys", SKINS, ACTIONS)
end

function Enemy:new(skin_idx, x, y)
    local o = {}
    setmetatable(o,self)

    o.x = x
    o.y = y

    o.vx = 0
    o.vy = 0

    o.skin_idx = skin_idx or 1
    o.skin_act = 1

    o.hp = 3
    o.invalid = false
    o.item_flip = false

    o.attack_ticker = 0
    o.attack_timer = 0
    o.attack_cycle = 1.0

    o.speed = 100
    o.smoothing  = 6.0

    o.map_boundary = {
        up = 70,
        right = 640,
        down = 400,
        left = 90
    }

    o.height = 32
    o.width = 32

    

    o.collision_box = g_collision_manager:createBox(o.x - 16, o.y - 16, 32, 32, collision_layer.Enemy, function(other)
        if o.invalid then return end
        
        -- 撞到人回调暂时不写
        if other:getLayer() == collision_layer.Player then
        end

        if other:getLayer() == collision_layer.Bullet then

            local dir_x = g_player.temporary_shoot_dir.x
            local dir_y = g_player.temporary_shoot_dir.y
                
            o.vx = dir_x * 400
            o.vy = dir_y * 400

            other:destroy()

            o.hp = o.hp - 1
            if o.hp == 0 then
                o.invalid = true
                o.collision_box:destroy()
            end
        end
    end)

    return o
end

local function exp_smooth(curr, target, k, dt)
    local diff = target - curr
    if math.abs(diff) < 1.0 then return target end
    return curr + diff * (1.0 - math.exp(-k * dt))
end

function Enemy:update(dt)


    local enemy_name = SKINS[self.skin_idx]
    local enemy_action = ACTIONS[self.skin_act]
    local enemy_key = enemy_name .. "_" .. enemy_action
    local enemy_frames = g_anim_counts[enemy_key] or 1

    local enemy_duration = self.attack_cycle
    local enemy_fps = enemy_frames / enemy_duration
    if(enemy_fps < 1) then enemy_fps =1 end

    self.attack_timer = self.attack_timer + dt
    if self.attack_timer > (1.0/enemy_fps) then
        self.attack_timer = 0
        self.attack_ticker = self.attack_ticker + 1
    end

    -- 物理移动
    local target_vx = 0
    local target_vy = 0

    if g_player then
        local dx = g_player.x - self.x
        local dy = g_player.y - self.y
        local distance = math.sqrt(dx * dx + dy * dy)

        if distance > 15 then
            local dir_x = dx / distance
            local dir_y = dy / distance
            
            target_vx = dir_x * self.speed
            target_vy = dir_y * self.speed
        end
    end

    self.vx = exp_smooth(self.vx, target_vx, self.smoothing, dt)
    self.vy = exp_smooth(self.vy, target_vy, self.smoothing, dt)

    self.x = self.x + self.vx * dt
    self.y = self.y + self.vy * dt

        -- 边界限制
    if self.x < self.map_boundary.left then
        self.x = self.map_boundary.left
        self.vx = 0

    elseif self.x > self.map_boundary.right - self.width then
        self.x = self.map_boundary.right - self.width
        self.vx = 0
    end

    if self.y < self.map_boundary.up then
        self.y = self.map_boundary.up
        self.vy = 0

    elseif self.y > self.map_boundary.down - self.height then
        self.y = self.map_boundary.down - self.height
        self.vy = 0
    end

    -- 碰撞箱更新
    self.collision_box:setPosition(self.x - 16, self.y - 16)
end


function Enemy:draw(tm)
    if self.invalid then return end

    local enemy_name = SKINS[self.skin_idx]
    local enemy_action = ACTIONS[self.skin_act]
    local enemy_key = enemy_name .. "_" .. enemy_action
    local enemy_max = g_anim_counts[enemy_key] or 1

    local enemy_frame = self.attack_ticker % enemy_max
  
    local enemy_tex = string.format("%s_%d", enemy_key, enemy_frame)

    tm:draw(enemy_tex, math.floor(self.x - 48), math.floor(self.y -56), self.item_flip)
end

return Enemy