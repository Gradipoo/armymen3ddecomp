-- Ask RotMatrix_gte for fixed headings and log the matrix.
-- Output stays under build/. Do not commit it.
-- writeU16At on this PCSX build takes the value first, then the address.
-- Rewrites PCSX_OUT on each note and VSync.
-- Host check: python3 tools/pcsx/simulate_incremental_flush.py

local INC_DIR = (function()
    local s = debug.getinfo(1, "S").source
    if s:sub(1, 1) == "@" then
        s = s:sub(2)
    end
    return s:match("^(.*)/") or "."
end)()
local inc = dofile(INC_DIR .. "/incremental_out.lua")

local function env_string(name)
    local value = os.getenv(name)
    if value == nil or value == "" then
        return nil
    end
    return value
end

local STATE = env_string("PCSX_STATE")
local OUT = env_string("PCSX_OUT") or "build/research/behavior/alpine-control/rotmatrix.txt"
local FRAMES = tonumber(env_string("PCSX_FRAMES") or "80")

local angles = {
    { 0x000, 0x000, 0x000 },
    { 0x400, 0x000, 0x000 },
    { 0x000, 0x400, 0x000 },
    { 0x000, 0x000, 0x400 },
    { 0x200, 0x100, 0x080 },
    { 0x000, 0x000, 0xffff },
    { 0x000, 0xfc00, 0x000 },
}
local index = 1
local matrix_addr = nil
local frame = 0
local loaded = false
local lines = {}

local function flush(complete)
    inc.flush_text(OUT, lines, complete, frame, FRAMES)
end

local function note(text)
    lines[#lines + 1] = text
    print(text)
    flush(false)
end

local function hex32(value)
    return string.format("%04x", tonumber(value) % 65536)
end

local function write16(address, value)
    PCSX.getMemoryAsFile():writeU16At(value, address)
end

local function read_matrix(address)
    local mem = PCSX.getMemoryAsFile()
    local parts = {}
    for word_index = 0, 4 do
        local word = tonumber(mem:readU32At(address + word_index * 4))
        parts[#parts + 1] = string.format("%08x", word)
    end
    return table.concat(parts, " ")
end

local armed = false
local function arm()
    if armed then
        return
    end
    armed = true
    PCSX.addBreakpoint(0x8008d44c, "Exec", 4, "am3d rot in", function()
        if index > #angles then
            return true
        end
        local gpr = PCSX.getRegisters().GPR.n
        local angle_ptr = tonumber(gpr.a0)
        matrix_addr = tonumber(gpr.a1)
        for byte = 0, 18, 2 do
            write16(matrix_addr + byte, 0x7fff)
        end
        local angle = angles[index]
        write16(angle_ptr, angle[1])
        write16(angle_ptr + 2, angle[2])
        write16(angle_ptr + 4, angle[3])
        note(string.format(
            "in %d angle %03x %03x %03x ptr %08x",
            index, angle[1], angle[2], angle[3], matrix_addr))
        return true
    end)
    PCSX.addBreakpoint(0x8004a1e4, "Exec", 4, "am3d rot out", function()
        if matrix_addr == nil or index > #angles then
            return true
        end
        note(string.format("out %d %s", index, read_matrix(matrix_addr)))
        index = index + 1
        matrix_addr = nil
        return true
    end)
end

PCSX.Events.createEventListener("GPU::Vsync", function()
    frame = frame + 1
    if not loaded and STATE then
        loaded = true
        local ok = PCSX.loadSaveState(Support.File.open(STATE))
        print("am3d state " .. tostring(ok))
        if ok == false then
            PCSX.quit(2)
            return
        end
        arm()
    end
    flush(false)
    if index > #angles or frame >= FRAMES then
        flush(index > #angles)
        PCSX.quit(0)
    end
end)
