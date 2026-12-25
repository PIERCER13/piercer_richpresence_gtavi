--!strict
-- piercer_richpresence_gtavi — Companion VISE 0.9.10 Story & Vehicle Add-on Bridge
-- Copy into `<GTA VI>/scripts/vise_rpc_bridge.luau` to feed live VISE Story Mission
-- titles (`vise.story.is_mission_active()` + `vise.story.list_missions()`) and
-- VehicleForge add-on vehicle names (`vise.vehicle_addons.list()`) directly to
-- `piercer_richpresence_gtavi.asi` via `scripts/.data/vise_rpc_bridge.json`.
--
-- Zero HUD, zero hotkeys, < 0.05 ms/tick (polls at 0.5 Hz).

local POLL_INTERVAL_S = 2.0

local mission_by_node: { [number]: { title: string, chapter: number } } = {}
local addons_by_hash: { [string]: { name: string, maker: string } } = {}
local mission_index_ready = false
local addons_refresh_t = 0.0
local poll_t = 0.0

local last_mission_active = false
local last_mission_title = ""
local last_mission_chapter = 0
local last_vehicle_name = ""
local last_vehicle_maker = ""
local last_write_ts = 0

local function normalize_hash64(raw: string): string
    local s = string.upper(raw)
    if string.sub(s, 1, 2) ~= "0X" then
        s = "0X" .. s
    end
    return s
end

local function build_mission_index()
    if mission_index_ready then
        return
    end
    mission_index_ready = true
    if type(vise.story) ~= "table" or type(vise.story.list_missions) ~= "function" then
        return
    end
    local ok, list = pcall(vise.story.list_missions)
    if not ok or type(list) ~= "table" then
        return
    end
    for _, entry in ipairs(list) do
        if type(entry) == "table" and type(entry.node) == "number" then
            local title = if type(entry.title) == "string" and entry.title ~= ""
                then entry.title
                elseif type(entry.id) == "string" and entry.id ~= "" then entry.id
                else ""
            if title ~= "" then
                mission_by_node[entry.node] = {
                    title = title,
                    chapter = if type(entry.chapter) == "number" then entry.chapter else 0,
                }
            end
        end
    end
end

local function refresh_vehicle_addons()
    table.clear(addons_by_hash)
    if type(vise.vehicle_addons) ~= "table" or type(vise.vehicle_addons.list) ~= "function" then
        return
    end
    local ok, list = pcall(vise.vehicle_addons.list)
    if not ok or type(list) ~= "table" then
        return
    end
    for _, item in ipairs(list) do
        if type(item) == "table" and type(item.hash) == "string" and item.hash ~= "" then
            local key = normalize_hash64(item.hash)
            local display = if type(item.name) == "string" and item.name ~= "" then item.name else tostring(item.id or "")
            local maker = if type(item.maker) == "string" then item.maker else ""
            if display ~= "" then
                addons_by_hash[key] = { name = display, maker = maker }
            end
        end
    end
end

local function read_mission_state(): (boolean, string, number)
    if type(vise.story) ~= "table" then
        return false, "", 0
    end
    local active = false
    if type(vise.story.is_mission_active) == "function" then
        local ok, flag = pcall(vise.story.is_mission_active)
        if ok and flag == true then
            active = true
        end
    end

    local title = ""
    local chapter = 0
    if type(vise.story.flow_active_count) == "function" and type(vise.story.flow_active_node) == "function" then
        local ok_c, count = pcall(vise.story.flow_active_count)
        if ok_c and type(count) == "number" and count > 0 then
            local max_scan = math.min(count, 8)
            for i = 0, max_scan - 1 do
                local ok_n, node_hash = pcall(vise.story.flow_active_node, i)
                if ok_n and type(node_hash) == "number" and node_hash ~= 0 then
                    local info = mission_by_node[node_hash]
                    if info ~= nil then
                        title = info.title
                        chapter = info.chapter
                        active = true
                        break
                    end
                end
            end
        end
    end
    return active, title, chapter
end

local function read_addon_vehicle(): (string, string)
    if not vise.native.available() then
        return "", ""
    end
    local ok_p, ped = pcall(vise.native.call, "PLAYER::PLAYER_PED_ID", "->h")
    if not ok_p or not vise.native.handle_valid(ped) then
        return "", ""
    end
    local ok_v, veh = pcall(vise.native.call, "PED::GET_VEHICLE_PED_IS_USING", "h,b->h", ped, false)
    if not ok_v or not vise.native.handle_valid(veh) then
        return "", ""
    end
    local ok_ex, exists = pcall(vise.native.call, "ENTITY::DOES_ENTITY_EXIST", "h->b", veh)
    if not ok_ex or exists ~= true then
        return "", ""
    end
    local ok_m, model_hash = pcall(vise.native.call, "ENTITY::GET_ENTITY_MODEL", "h->u64", veh)
    if not ok_m or type(model_hash) ~= "string" then
        return "", ""
    end
    local addon = addons_by_hash[normalize_hash64(model_hash)]
    if addon ~= nil then
        return addon.name, addon.maker
    end
    return "", ""
end

local function flush_bridge(m_active: boolean, m_title: string, m_chapter: number, v_name: string, v_maker: string)
    local now = math.floor(vise.time.now())
    local changed = m_active ~= last_mission_active
        or m_title ~= last_mission_title
        or m_chapter ~= last_mission_chapter
        or v_name ~= last_vehicle_name
        or v_maker ~= last_vehicle_maker
    if not changed and (now - last_write_ts) < 8 then
        return
    end
    last_mission_active = m_active
    last_mission_title = m_title
    last_mission_chapter = m_chapter
    last_vehicle_name = v_name
    last_vehicle_maker = v_maker
    last_write_ts = now

    vise.storage.set("mission_active", m_active)
    vise.storage.set("mission_title", m_title)
    vise.storage.set("mission_chapter", m_chapter)
    vise.storage.set("vehicle_name", v_name)
    vise.storage.set("vehicle_maker", v_maker)
    vise.storage.set("updated_at", now)
end

build_mission_index()
refresh_vehicle_addons()
vise.log("vise_rpc_bridge: ready (feeding piercer_richpresence_gtavi.asi)")

vise.on_tick(function(dt: number)
    local safe_dt = math.clamp(dt, 0.0, 0.25)
    addons_refresh_t += safe_dt
    if addons_refresh_t >= 30.0 then
        addons_refresh_t = 0.0
        refresh_vehicle_addons()
    end

    poll_t += safe_dt
    if poll_t < POLL_INTERVAL_S then
        return
    end
    poll_t = 0.0

    local m_active, m_title, m_chapter = read_mission_state()
    local v_name, v_maker = read_addon_vehicle()
    flush_bridge(m_active, m_title, m_chapter, v_name, v_maker)
end)

vise.on_unload(function(_reason: string)
    vise.storage.set("mission_active", false)
    vise.storage.set("mission_title", "")
    vise.storage.set("vehicle_name", "")
    vise.storage.set("updated_at", 0)
end)
