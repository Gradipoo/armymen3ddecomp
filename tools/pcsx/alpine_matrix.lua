-- Capture one ApplyMatrixSV call after the Alpine savestate loads.
-- Development tool. Output stays under build/.
-- Rewrites PCSX_OUT on each note and VSync. Host check: python3 tools/pcsx/simulate_incremental_flush.py

local INC_DIR = (function()
    local s = debug.getinfo(1, "S").source
    if s:sub(1, 1) == "@" then
        s = s:sub(2)
    end
    return s:match("^(.*)/") or "."
end)()
local inc = dofile(INC_DIR .. "/incremental_out.lua")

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
local OUT = env_string("PCSX_OUT") or "build/research/behavior/alpine-matrix.txt"
local FRAMES = tonumber(env_string("PCSX_FRAMES") or "90")
local armed = false
local loaded = false
local frame = 0
local hits = 0
local lines = {}

local function hex32(value)
    return string.format("0x%08x", tonumber(value) % 4294967296)
end

local function read_word(address)
    return tonumber(PCSX.getMemoryAsFile():readU32At(address))
end

local function read_half(address)
    local word = read_word(address - (address % 4))
    if address % 4 == 0 then
        return word % 65536
    end
    return math.floor(word / 65536) % 65536
end

local function flush(complete)
    inc.flush_text(OUT, lines, complete, frame, FRAMES)
end

local function note(text)
    lines[#lines + 1] = text
    print("am3d " .. text)
    flush(false)
end

local function arm()
    if armed then
        return
    end
    armed = true
    PCSX.addBreakpoint(0x8008c290, "Exec", 4, "am3d matrix", function()
        hits = hits + 1
        if hits > 3 then
            return true
        end
        local gpr = PCSX.getRegisters().GPR.n
        local a0 = tonumber(gpr.a0)
        local a1 = tonumber(gpr.a1)
        local a2 = tonumber(gpr.a2)
        local parts = { "hit " .. tostring(hits) }
        for i = 0, 4 do
            parts[#parts + 1] = "m" .. i .. " " .. hex32(read_word(a0 + i * 4))
        end
        parts[#parts + 1] = "v0 " .. hex32(read_word(a1))
        parts[#parts + 1] = "v1 " .. hex32(read_word(a1 + 4))
        parts[#parts + 1] = "r0 " .. string.format("0x%04x", read_half(a2))
        parts[#parts + 1] = "r1 " .. string.format("0x%04x", read_half(a2 + 2))
        parts[#parts + 1] = "r2 " .. string.format("0x%04x", read_half(a2 + 4))
        note(table.concat(parts, " "))
        if hits >= 3 then
            flush(true)
            PCSX.quit(0)
        end
        return true
    end)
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
            note("state load true")
            arm()
        end
        if frame == 20 then
            PCSX.SIO0.slots[1].pads[1].setOverride(4)
            note("pad up")
        end
        flush(false)
        if frame >= FRAMES then
            note("frames " .. tostring(frame) .. " hits " .. tostring(hits))
            flush(false)
            PCSX.quit(0)
        end
    end)
    if not ok then
        print("am3d matrix error: " .. tostring(err))
        PCSX.quit(2)
    end
end)
