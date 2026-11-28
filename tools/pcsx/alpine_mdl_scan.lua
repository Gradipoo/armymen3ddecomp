-- Scan RAM for 3MDL and MOLD after the Alpine savestate loads.
-- Output stays under build/. Rewrites PCSX_OUT on each note.
-- Host check: python3 tools/pcsx/simulate_incremental_flush.py

local INC_DIR = (function()
    local s = debug.getinfo(1, "S").source
    if s:sub(1, 1) == "@" then
        s = s:sub(2)
    end
    return s:match("^(.*)/") or "."
end)()
local inc = dofile(INC_DIR .. "/incremental_out.lua")

local STATE = os.getenv("PCSX_STATE")
local OUT = os.getenv("PCSX_OUT") or "build/research/behavior/alpine-control/mdl-scan.txt"
local FRAMES = tonumber(os.getenv("PCSX_FRAMES") or "120")
local frame, loaded, lines, scan_done = 0, false, {}, false

local function flush(complete)
    inc.flush_text(OUT, lines, complete, frame, FRAMES)
end

local function note(text)
    lines[#lines + 1] = text
    print(text)
    flush(false)
end

local function hex32(v)
    return string.format("%08x", tonumber(v) % 4294967296)
end

PCSX.Events.createEventListener("GPU::Vsync", function()
    frame = frame + 1
    if not STATE or scan_done or loaded then
        return
    end
    if frame == 2 then
        local ok = PCSX.loadSaveState(Support.File.open(STATE))
        note("state " .. tostring(ok))
        return
    end
    if frame < 12 then
        flush(false)
        if frame >= FRAMES then
            flush(false)
            PCSX.quit(2)
        end
        return
    end
    loaded = true
    local mem = PCSX.getMemoryAsFile()
    note("actor " .. hex32(mem:readU32At(0x80139f6c)))
    local found = 0
    local addr = 0x800f0000
    while addr < 0x80200000 do
        local word = tonumber(mem:readU32At(addr))
        if word == 0x80140f5c or word == 0x801cae34 or word == 0x801cae46 then
            note(string.format("ptr %08x -> %08x", addr, word))
            found = found + 1
            if found > 24 then
                break
            end
        end
        addr = addr + 4
    end
    note("ptrs " .. tostring(found))
    local marks = {
        0x8015f8e0, 0x8015faec, 0x8015fd00, 0x8015ff2c, 0x80160158, 0x8016034c,
        0x80160540, 0x8016068c, 0x8016098c, 0x80160b0c, 0x80160c84, 0x80160e68,
    }
    for _, at in ipairs(marks) do
        note(string.format(
            "chunk %08x before %08x h %08x %08x %08x %08x %08x",
            at, tonumber(mem:readU32At(at - 4)),
            tonumber(mem:readU32At(at)), tonumber(mem:readU32At(at + 4)),
            tonumber(mem:readU32At(at + 8)), tonumber(mem:readU32At(at + 12)),
            tonumber(mem:readU32At(at + 20))))
    end
    local anim = 0x80140f5c
    local words = {}
    for i = 0, 15 do
        words[#words + 1] = hex32(mem:readU32At(anim + i * 4))
    end
    note("anim " .. table.concat(words, " "))
    scan_done = true
    flush(true)
    PCSX.quit(0)
end)
