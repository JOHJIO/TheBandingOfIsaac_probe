local Item = {}
Item.__index = Item

local SKINS = {
    "bodyitem",
    "decorateitem", 
    "headitem",
}

local INDEX = {
    "1",
    "2",
    "3"
}

function Item:Init()
    
    local function load_items_category(category_folder, skin_prefix, index_list)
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


    load_items_category("bodyitem", SKINS[1], INDEX)
    load_items_category("decorateitem", SKINS[2], INDEX)
    load_items_category("headitem", SKINS[3], INDEX)
end

function Item:new(skin_idx, index_idx, x, y)
    local o = {}
    setmetatable(o, self)
    o.x, o.y = x, y
    
    o.skin_idx = skin_idx or 1
    o.index_idx = index_idx or 1
    
    o.invalid = false
    o.item_flip = false

    o.collision_box = g_collision_manager:createBox(o.x - 16, o.y - 16, 32, 32, collision_layer.Item, function(other)
        if o.invalid then return end
        if other:getLayer() == collision_layer.Player then
            print("物品拾取后消失了")
            o.invalid = true

            local lift_name = SKINS[o.skin_idx]
            local lift_idx_str = INDEX[o.index_idx]
            local lift_item_name = string.format("%s_%s", lift_name, lift_idx_str)

            if lift_item_name == "bodyitem_1" then
                g_player.temporary_body = g_player.temporary_body % 3 + 1
                g_player.temporary_head = g_player.temporary_head % 3 + 1
                g_player.temporary_hat  = g_player.temporary_hat  % 3 + 1

                g_player.bullet_index = g_player.bullet_index % 3 + 1

            elseif lift_item_name == "decorateitem_2" then
                g_player.temporary_body = 2
                g_player.temporary_head = 3
                g_player.temporary_hat  = 3

                g_player.max_speed = g_player.max_speed * 1.1
                g_player.bullet_index = g_player.bullet_index % 3 + 1

            elseif lift_item_name == "headitem_3" then
                g_player.temporary_body = 3
                g_player.temporary_head = 2
                g_player.temporary_hat  = 2

                g_player.attack_interval = g_player.attack_interval * 0.9

                g_player.anim_cycles.body_idle = g_player.anim_cycles.body_idle * 0.9
                g_player.anim_cycles.body_walk = g_player.anim_cycles.body_walk * 0.9
                g_player.anim_cycles.head_idle = g_player.anim_cycles.head_idle * 0.9
                g_player.anim_cycles.head_atk  = g_player.anim_cycles.head_atk  * 0.9


                g_player.bullet_index = g_player.bullet_index % 3 + 1
            end

            g_player:set_lift_item_id(lift_item_name)

        end
    end)
    return o
end

function Item:update(dt)

end

function Item:draw(tm)
    if self.invalid then return end

    local skin_name = SKINS[self.skin_idx]
    local idx_str = INDEX[self.index_idx]

    local item_name = string.format("%s_%s", skin_name, idx_str)
    tm:draw(item_name, math.floor(self.x - 24), math.floor(self.y - 24), self.item_flip)
end

return Item