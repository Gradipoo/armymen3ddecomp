-- Probe one Alpine savestate. Development tool. Not part of the game.
--
-- Loads PCSX_STATE on the first VSync, then for PCSX_FRAMES VSyncs:
--   samples PC, the word at 0x800b7528, and the pad buttons
--   writes a PPM at frames 1, 30, 90, and 180
--   watches writes to 0x800b7528 and its uncached alias 0xa00b7528
--
-- 0x800b7528 is the counter a negative VSync reads. See
-- docs/research/re/post-am3dpal-cd.md. A change there is a known guest
-- write, used to test the watch. It is not a movement store.
--
-- PCSX_OUT is the text report. PCSX_PROBE_DIR receives the PPMs.
-- Both stay under build/. Rewrites PCSX_OUT on each note and VSync.
-- Host check: python3 tools/pcsx/simulate_incremental_flush.py

local ffi = require("ffi")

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
local FRAMES = tonumber(env_string("PCSX_FRAMES") or "180")
local OUT = env_string("PCSX_OUT") or "build/research/behavior/alpine-probe.txt"
local DIR = env_string("PCSX_PROBE_DIR") or "build/research/behavior/alpine-probe"
local COUNTER = 0x800b7528
local WATCH_TEST = env_string("PCSX_WATCH_TEST") == "1"

local function ensure_dir(path)
    if os.execute then
        os.execute("mkdir -p " .. string.format("%q", path))
    end
end

local function hex32(value)
    return string.format("0x%08x", tonumber(value) % 4294967296)
end

local function read_word(address)
    local mem = PCSX.getMemoryAsFile()
    return tonumber(mem:readU32At(address))
end

local function write_frame(path, ss)
    local file = assert(io.open(path, "wb"))
    file:write(string.format("AM3D %d %d %d\n", ss.width, ss.height, ss.data.size))
    file:write(ffi.string(ss.data.data, ss.data.size))
    file:close()
end

local function pad_names()
    local pad = PCSX.SIO0 and PCSX.SIO0.slots[1] and PCSX.SIO0.slots[1].pads[1]
    if not pad or not pad.getButton or not PCSX.CONSTS or not PCSX.CONSTS.PAD then
        return "unavailable"
    end
    local names = {}
    for label, button in pairs(PCSX.CONSTS.PAD.BUTTON) do
        if type(button) == "number" and pad.getButton(button) then
            names[#names + 1] = label
        end
    end
    table.sort(names)
    if #names == 0 then
        return "none"
    end
    return table.concat(names, ",")
end

local pcs = {}
local counter_writes = 0
local uncached_writes = 0
local armed = false
local loaded = false
local frame = 0
local counter_first = nil
local counter_last = nil
local pad_first = nil
local pad_held = nil
local lines = {}

local summary_pending = false

local function flush(complete)
    inc.flush_text(OUT, lines, complete, frame, FRAMES)
end

local function note(text)
    lines[#lines + 1] = text
    print("am3d " .. text)
    if not summary_pending then
        flush(false)
    end
end

local function dump_ram(name)
    local mem = PCSX.getMemoryAsFile()
    local slice = mem:readAtToSlice(0x200000, 0)
    local file = assert(io.open(string.format("%s/%s", DIR, name), "wb"))
    file:write(ffi.string(slice.data, slice.size))
    file:close()
    note("ram " .. name .. " " .. tostring(slice.size))
end

local function arm()
    if armed then
        return
    end
    armed = true
    if WATCH_TEST then
        PCSX.addBreakpoint(COUNTER, "Write", 4, "am3d counter", function()
            counter_writes = counter_writes + 1
            return true
        end)
        note("counter watch armed")
    end
    note("sample armed")
end

local function append_summary()
    local ranked = {}
    for pc, count in pairs(pcs) do
        ranked[#ranked + 1] = { pc = pc, count = count }
    end
    table.sort(ranked, function(a, b)
        if a.count == b.count then
            return a.pc < b.pc
        end
        return a.count > b.count
    end)
    local top = {}
    for i = 1, math.min(8, #ranked) do
        top[#top + 1] = string.format("%s %d", hex32(ranked[i].pc), ranked[i].count)
    end
    summary_pending = true
    note("frames " .. tostring(frame))
    note("unique-pc " .. tostring(#ranked))
    note("top " .. table.concat(top, " | "))
    note("counter-first " .. hex32(counter_first or 0))
    note("counter-last " .. hex32(counter_last or 0))
    note("counter-writes " .. tostring(counter_writes))
    note("uncached-writes " .. tostring(uncached_writes))
    note("pad-neutral " .. tostring(pad_first))
    note("pad-held " .. tostring(pad_held))
    summary_pending = false
end

local function finish()
    append_summary()
    local shot_ok, shot_err = pcall(function()
        local shot = PCSX.GPU.takeScreenShot()
        write_frame(string.format("%s/frame-end.bin", DIR), shot)
        note(string.format("frame-end %d %dx%d", frame, shot.width, shot.height))
    end)
    if not shot_ok then
        note("frame-end failed " .. tostring(shot_err))
    end
    flush(true)
    PCSX.quit(0)
end

ensure_dir(DIR)

PCSX.Events.createEventListener("GPU::Vsync", function()
    local ok, err = pcall(function()
        frame = frame + 1
        if not loaded then
            loaded = true
            if not STATE then
                error("PCSX_STATE is missing")
            end
            local file = Support.File.open(STATE)
            local loaded_ok = PCSX.loadSaveState(file)
            if not loaded_ok then
                error("savestate load failed")
            end
            note("state load true")
            arm()
        end
        if frame % 10 == 0 then
            local pc = tonumber(PCSX.getRegisters().pc)
            pcs[pc] = (pcs[pc] or 0) + 1
        end
        if frame % 30 == 0 then
            local counter = read_word(COUNTER)
            if counter_first == nil then
                counter_first = counter
                pad_first = pad_names()
            end
            counter_last = counter
            note("sample " .. tostring(frame) .. " counter " .. hex32(counter) .. " pad " .. pad_names())
        end
        if frame == 180 then
            dump_ram(string.format("ram-%06d.bin", frame))
        end
        if frame == 60 then
            local pad = PCSX.SIO0.slots[1].pads[1]
            pad.setOverride(4)
            pad_held = pad_names()
            note("pad-override-4 " .. pad_held)
        end
        flush(false)
        if frame >= FRAMES then
            finish()
        end
    end)
    if not ok then
        print("am3d probe error: " .. tostring(err))
        flush(false)
        PCSX.quit(2)
    end
end)
