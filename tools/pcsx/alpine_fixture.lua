-- Replay one Alpine savestate with one held button.
-- Development tool. Reports stay under build/.
--
-- PCSX_STATE   savestate path
-- PCSX_PAD     button index, omitted for neutral
-- PCSX_FRAMES  VSyncs to run, default 90
-- PCSX_OUT     report path
-- PCSX_SAVE    optional path for a savestate written at the end
--
-- Button indexes match the existing Alpine driver and the labels
-- returned by getButton: 4 Up, 5 Right, 6 Down, 7 Left, 14 Cross.

local ffi = require("ffi")

local function env_string(name)
    if not os or not os.getenv then
        return nil
    end
    local value = os.getenv(name)
    if value == nil or value == "" then
        return nil
    end
    return value
end

local STATE = env_string("PCSX_STATE")
local PAD = env_string("PCSX_PAD")
local PAD_FROM = tonumber(env_string("PCSX_PAD_FROM") or "12")
local PAD_UNTIL = tonumber(env_string("PCSX_PAD_UNTIL") or "0")
local SHOT = env_string("PCSX_SHOT")
local FRAMES = tonumber(env_string("PCSX_FRAMES") or "90")
local OUT = env_string("PCSX_OUT") or "build/research/behavior/alpine-fixture.txt"
local SAVE = env_string("PCSX_SAVE")

local WORDS = {
    { "actor_x", 0x80139f6c },
    { "actor_z", 0x80139f70 },
    { "actor_third", 0x80139f74 },
    { "anchor_x", 0x8013a4dc },
    { "anchor_z", 0x8013a4e0 },
    { "base_x", 0x8013a4fc },
    { "base_z", 0x8013a500 },
    { "angle_0", 0x8013a4f0 },
    { "angle_2", 0x8013a4f8 },
    { "derived_x", 0x8013a524 },
    { "derived_z", 0x8013a528 },
    { "counter", 0x800b7528 },
    { "pad_word", 0x800dd74c },
}

local function read_word(address)
    return tonumber(PCSX.getMemoryAsFile():readU32At(address))
end

local function hex32(value)
    return string.format("%08x", tonumber(value) % 4294967296)
end

local before = {}
local loaded = false
local frame = 0

local function write_report()
    local parent = string.match(OUT, "^(.*)/[^/]+$")
    if parent and os.execute then
        os.execute("mkdir -p " .. string.format("%q", parent))
    end
    local file = assert(io.open(OUT, "w"))
    file:write("name\tbefore\tafter\n")
    for _, item in ipairs(WORDS) do
        local after = read_word(item[2])
        file:write(string.format("%s\t%s\t%s\n", item[1], hex32(before[item[1]]), hex32(after)))
    end
    file:close()
    print("am3d report " .. OUT)
end

local function save_shot()
    if not SHOT then
        return
    end
    local shot = PCSX.GPU.takeScreenShot()
    local parent = string.match(SHOT, "^(.*)/[^/]+$")
    if parent and os.execute then
        os.execute("mkdir -p " .. string.format("%q", parent))
    end
    local file = assert(io.open(SHOT, "wb"))
    file:write(string.format("AM3D %d %d %d\n", shot.width, shot.height, shot.data.size))
    file:write(ffi.string(shot.data.data, shot.data.size))
    file:close()
    print("am3d shot " .. SHOT)
end
local function save_state()
    if not SAVE then
        return
    end
    local state = PCSX.createSaveState()
    local parent = string.match(SAVE, "^(.*)/[^/]+$")
    if parent and os.execute then
        os.execute("mkdir -p " .. string.format("%q", parent))
    end
    local file = assert(io.open(SAVE, "wb"))
    file:write(ffi.string(state.data, state.size))
    file:close()
    print("am3d save " .. SAVE)
end

PCSX.Events.createEventListener("GPU::Vsync", function()
    local ok, err = pcall(function()
        frame = frame + 1
        if not loaded then
            loaded = true
            local file = Support.File.open(STATE)
            if not PCSX.loadSaveState(file) then
                error("savestate load failed")
            end
            print("am3d state load true")
        end
        if frame == 8 then
            for _, item in ipairs(WORDS) do
                before[item[1]] = read_word(item[2])
            end
        end
        if PAD and frame == PAD_FROM then
            PCSX.SIO0.slots[1].pads[1].setOverride(tonumber(PAD))
            print("am3d pad " .. PAD)
        end
        if PAD and PAD_UNTIL > 0 and frame == PAD_UNTIL then
            PCSX.SIO0.slots[1].pads[1].clearOverride(tonumber(PAD))
            print("am3d pad release " .. PAD)
        end
        if frame >= FRAMES then
            write_report()
            save_state()
            save_shot()
            PCSX.quit(0)
        end
    end)
    if not ok then
        print("am3d fixture error: " .. tostring(err))
        PCSX.quit(2)
    end
end)
