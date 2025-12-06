local Bullet = {}
Bullet.__index = Bullet

function Bullet:new(x, y, dirx, diry, skins_config, is_flip, bullet_index)
    local o = {} 
    setmetatable(o,self)

    o.skins = skins_config

    o.bullet_idx = bullet_index

    o.bullet_flip = is_flip

    o.x = x
    o.y = y
    o.dirx = dirx
    o.diry = diry
    o.v = 300

    o.vx = o.v * dirx
    o.vy = o.v * diry

    o.bullet_ticker = 0
    o.bullet_timer = 0
    o.bullet_cycle = 0.5

    o.invalid = false

    o.collision_box = g_collision_manager:createBox(o.x - 16, o.y - 16, 32, 32, collision_layer.Bullet, function(other)
        if o.invalid then return end
        if other:getLayer() == collision_layer.Enemy then
            print("×Óµ¯»÷ÖÐµÐÈË")

            o.invalid = true

        end
    end)

    return o
end

function Bullet:update(dt)
    self.x = self.x + self.v * self.dirx * dt
    self.y = self.y + self.v * self.diry * dt

    if self.x >= 650 or self.x <= 50 or self.y >= 420 or self.y <= 50 then
        self.invalid = true

        self.collision_box:destroy()

    end

    local bullet_name = self.skins.bullets[self.bullet_idx].name
    local bullet_key  = bullet_name .. "_" .. "tear"
    local bullet_frames = g_anim_counts[bullet_key] or 1

    local bullet_duration = self.bullet_cycle

    local bullet_fps = bullet_frames / bullet_duration
    if bullet_fps < 1 then bullet_fps = 1 end

    self.bullet_timer = self.bullet_timer + dt
    if self.bullet_timer > (1.0 / bullet_fps) then
        self.bullet_timer = 0
        self.bullet_ticker = self.bullet_ticker + 1
    end

    self.collision_box:setPosition(self.x - 16, self.y - 16)
end

function Bullet:draw(tm)
    local bullet_name = self.skins.bullets[self.bullet_idx].name

    local bullet_key = string.format("%s_tear",bullet_name)

    local bullet_max = g_anim_counts[bullet_key] or 1

    local bullet_frame = self.bullet_ticker % bullet_max

    local bullet_tex = string.format("%s_%d",bullet_key,bullet_frame)

    tm:draw(bullet_tex, math.floor(self.x - 24), math.floor(self.y - 24), self.bullet_flip)
end

return Bullet