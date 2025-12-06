local Bullet = require("bullet")

local Player = {}
Player.__index = Player

-- 皮肤
local SKINS = {
    bodys = {
        { name = "dressbody" }, 
        { name = "pinkbody" }, 
        { name = "redbody" }, 
        { name = "lift_body" }, 
    },
    
    heads = {
        { name = "blackhead" },
        { name = "bluehead" },
        { name = "redhead" },
        { name = "lift_head" },
    },
    
    decorates = {
        { name = "christmashat" },
        { name = "halo" },
        { name = "parasite" },
    },

    bullets = {
        { name = "bone" },
        { name = "coin" },
        { name = "eraser" },
    }
}

local ACTIONS = {
    -- 身子动作列表
    body = { "idle", "down", "right" },
    -- 头部动作列表
    head = { "front", "rear", "left", "right", "idle" },
    -- 子弹列表
    bullet = { "tear" }
}

function Player:Init()
    local function load_skin_group(category, skin_list, action_list)
        for _, skin in ipairs(skin_list) do
            for _, action in ipairs(action_list) do
                local folder_name = skin.name .. "_" .. action
                
                local count = g_texture_manager:loadAssets(category, folder_name)
                
                if count > 0 then
                    g_anim_counts[folder_name] = count
                else
                    g_anim_counts[folder_name] = 1 
                end
            end
        end
    end

    load_skin_group("bodys", SKINS.bodys, ACTIONS.body)
    load_skin_group("heads", SKINS.heads, ACTIONS.head)
    load_skin_group("decorates", SKINS.decorates, ACTIONS.head)
    load_skin_group("bullets", SKINS.bullets, ACTIONS.bullet)
end

function Player:new()
    local o = {}
    setmetatable(o, self)
    
    -- 皮肤索引
    o.body_idx = 1
    o.head_idx = 1
    o.hat_idx = 1

    -- 位置与物理
    o.x = 500
    o.y = 150
    o.vx = 0
    o.vy = 0
    o.max_speed = 300
    o.smoothing = 10.0
    
    o.temporary_shoot_dir = { x = 0, y = 0}


    -- 锚点设置
    -- anchor_body_h: 脖子的高度 
    -- anchor_head_h: 头顶的高度 
    -- 值越大，越靠上
    o.anchor_body_h = 58 
    o.anchor_head_h = 25

    -- 状态机身子
    o.body_action = "idle" 
    o.body_flip = false 

    -- 状态机头部
    o.head_action = "idle"
    o.head_flip = false
    o.is_shooting = false

    -- 两套独立的计时器
    o.body_ticker = 0
    o.body_timer  = 0
    
    o.head_ticker = 0
    o.head_timer  = 0

    -- 攻击计时器
    o.attack_interval = 0.5
    o.attack_timer = 0
    o.can_attack = true
    
    o.anim_cycles = {
        body_idle = 1.0,  -- 身子默认
        body_walk = 0.6,  -- 身子移动

        
        head_idle = 1.0,  -- 头部默认
        head_atk  = 0.5   -- 头部攻击
    }

    -- 拾取物品的过度计时器
    o.lift_item = false
    o.lift_item_timer = 0
    o.lift_item_duration = 1.5
    o.temporary_body = 0
    o.temporary_head = 0
    o.temporary_hat = 0

    o.lift_item_id = "bodyitem_1"

    o.map_boundary = {
        up = 60,
        right = 640,
        down = 400,
        left = 90
    }

    o.height = 48
    o.width = 32

    o.bullet_index = 1

    -- 碰撞箱
    -- 测试用例
    o.collision_box = g_collision_manager:createBox(o.x - 16, o.y - 16, 48, 32, collision_layer.Player, function(other)
     
        local type = other:getLayer()

        if type == collision_layer.Item then
            print("撞到层级" .. type)
            print("获取物品")

            o.lift_item = true
            o.can_attack = false
            o.body_idx = 4
            o.head_idx = 4

            other:destroy()
        end
    end)

    return o
end

-- 指数平滑
local function exp_smooth(curr, target, k, dt)
    local diff = target - curr
    if math.abs(diff) < 1.0 then return target end
    return curr + diff * (1.0 - math.exp(-k * dt))
end

function Player:set_lift_item_id(id)
	self.lift_item_id = id
end


function Player:update(dt)

    local move = { x=0, y=0 }
    local shoot = { x=0, y=0 }

    if c_is_key_down("W") then move.y = -1 end
    if c_is_key_down("S") then move.y = 1 end
    if c_is_key_down("A") then move.x = -1 end
    if c_is_key_down("D") then move.x = 1 end

    if c_is_key_down("Up")    then
        shoot.y= -1
        if self.can_attack and self.lift_item == false then
            local new_bullet = Bullet:new(self.x, self.y, 0, -1, SKINS, false, self.bullet_index)
            table.insert(bullets_container,new_bullet) 

            self.temporary_shoot_dir.x = 0
            self.temporary_shoot_dir.y = shoot.y

            self.can_attack = false
        end
    end
    if c_is_key_down("Down")  then
        shoot.y = 1 
        if self.can_attack and self.lift_item == false then        
            local new_bullet = Bullet:new(self.x, self.y, 0, 1, SKINS, true, self.bullet_index)
            table.insert(bullets_container,new_bullet)

            self.temporary_shoot_dir.x = 0
            self.temporary_shoot_dir.y = shoot.y

            self.can_attack = false
        end
    end
    if c_is_key_down("Left")  then 
        shoot.x = -1 
        if self.can_attack and self.lift_item == false then   
            local new_bullet = Bullet:new(self.x, self.y, -1, 0, SKINS, true, self.bullet_index)
            table.insert(bullets_container,new_bullet)

            self.temporary_shoot_dir.x = shoot.x
            self.temporary_shoot_dir.y = 0

            self.can_attack = false
        end
    end
    if c_is_key_down("Right") then 
        shoot.x = 1 
        if self.can_attack and self.lift_item == false then   
            local new_bullet = Bullet:new(self.x, self.y, 1, 0, SKINS, false, self.bullet_index)
            table.insert(bullets_container,new_bullet)

            self.temporary_shoot_dir.x = shoot.x
            self.temporary_shoot_dir.y = 0

            self.can_attack = false
        end
    end

    -- 攻击冷却
    if self.can_attack == false then
        self.attack_timer = self.attack_timer + dt
        
        if self.attack_timer >= self.attack_interval then
            self.can_attack = true

            self.attack_timer = 0
        end


    end

    -- 物理移动
    local is_moving = (move.x ~= 0 or move.y ~= 0)
    if is_moving then
        local len = math.sqrt(move.x^2 + move.y^2)
        move.x, move.y = move.x/len, move.y/len
    end
    
    local target_vx = move.x * self.max_speed
    local target_vy = move.y * self.max_speed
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

    -- 身子状态机
    if is_moving then
        if math.abs(move.x) > 0.01 then
            self.body_action = "right"    
            self.body_flip = (move.x < 0) 
        else
            self.body_action = "down"     
            self.body_flip = false
        end
    else
        self.body_action = "idle"
    end

    -- 头部状态机
    local has_shoot = (shoot.x ~= 0 or shoot.y ~= 0)
    
    if has_shoot then
        self.is_shooting = true
        
        -- 有攻击输入：头部转向对应方向
        if shoot.x > 0.01 then
            self.head_action = "right"
            self.head_flip = false
        elseif shoot.x < -0.01 then
            self.head_action = "left"  
            self.head_flip = false     
        elseif shoot.y < -0.01 then
            self.head_action = "rear"  
            self.head_flip = false
        else
            self.head_action = "front"
            self.head_flip = false
        end
    else
        self.is_shooting = false
        
        -- 没有攻击输入时：
        -- 直接强制设为 "idle" 
        self.head_action = "idle"
        self.head_flip = false
    end

    -- 更新身子 
    local body_name = SKINS.bodys[self.body_idx].name
    local body_key  = body_name .. "_" .. self.body_action
    local body_frames = g_anim_counts[body_key] or 1 -- 查表得总帧数
    
    -- 决定身子周期
    local body_duration = self.anim_cycles.body_idle
    if is_moving then body_duration = self.anim_cycles.body_walk end
    
    -- 算出身子 FPS
    local body_fps = body_frames / body_duration
    if body_fps < 1 then body_fps = 1 end

    -- 更新身子计时器
    self.body_timer = self.body_timer + dt
    if self.body_timer > (1.0 / body_fps) then
        self.body_timer = 0
        self.body_ticker = self.body_ticker + 1 -- 只加身子的
    end

    -- 更新头部
    local head_name = SKINS.heads[self.head_idx].name
    local head_key  = head_name .. "_" .. self.head_action
    local head_frames = g_anim_counts[head_key] or 1 -- 查表得总帧数
    
    -- 决定头部周期
    local head_duration = self.anim_cycles.head_idle
    if self.is_shooting then head_duration = self.anim_cycles.head_atk end

    -- 算出头部 FPS
    local head_fps = head_frames / head_duration
    if head_fps < 1 then head_fps = 1 end

    -- 更新头部计时器
    self.head_timer = self.head_timer + dt
    if self.head_timer > (1.0 / head_fps) then
        self.head_timer = 0
        self.head_ticker = self.head_ticker + 1 -- 只加头的
    end

    --更新碰撞箱
    self.collision_box:setPosition(self.x - 16,self.y - 16)

    --拾取计时器
    if self.lift_item == true then
        self.lift_item_timer = self.lift_item_timer + dt
        if self.lift_item_timer > self.lift_item_duration then
            self.body_idx = self.temporary_body
            self.head_idx = self.temporary_body
            self.hat_idx = self.temporary_hat

            self.lift_item_timer = 0
            self.lift_item = false

        end
    end
end

function Player:drawBody(tm)
    local body_name = SKINS.bodys[self.body_idx].name
    
    -- 绘制身子-body_ticker
    local body_key = string.format("%s_%s", body_name, self.body_action)
    local body_max = g_anim_counts[body_key] or 1
    
    -- 只取模 body_ticker
    local body_frame = self.body_ticker % body_max
    
    -- 生成最终文件名
    local body_tex = string.format("%s_%d", body_key, body_frame)
    tm:draw(body_tex, math.floor(self.x - 24), math.floor(self.y), self.body_flip)
end

function Player:drawHead(tm)
    local head_name = SKINS.heads[self.head_idx].name
    local hat_name  = SKINS.decorates[self.hat_idx].name

    -- 2. 绘制头部-head_ticker
    local head_key = string.format("%s_%s", head_name, self.head_action)
    local head_max = g_anim_counts[head_key] or 1
    
    -- 只取模 head_ticker
    local head_frame = self.head_ticker % head_max
    
    local head_tex = string.format("%s_%d", head_key, head_frame)
    local head_y = self.y - self.anchor_body_h 

    tm:draw(head_tex, math.floor(self.x - 24), math.floor(head_y + 36), self.head_flip)

    -- 绘制头饰跟随头部
    local hat_key_prefix = string.format("%s_%s", hat_name, self.head_action)
    local hat_max = g_anim_counts[hat_key_prefix] or 1
    
    -- 取模 head_ticker
    local hat_frame = self.head_ticker % hat_max 

    local hat_tex = string.format("%s_%d", hat_key_prefix, hat_frame)
    local hat_y = head_y - self.anchor_head_h

    tm:draw(hat_tex, math.floor(self.x - 24), math.floor(hat_y + 36), self.head_flip)

    -- 绘制拾取的道具在头上
    if self.lift_item == true then
        tm:draw(self.lift_item_id, math.floor(self.x - 24), math.floor(hat_y + 24), self.head_flip)
    end
   
end

return Player