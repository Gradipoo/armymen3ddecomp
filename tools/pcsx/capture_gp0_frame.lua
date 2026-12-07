-- Record one Alpine GPU frame after PCSX_STATE for rasterizer compare.
-- Writes start/end VRAM, GP0 words, and GP1 lines under PCSX_OUT.
-- Do not commit the dumps.

local STATE = os.getenv("PCSX_STATE")
local OUT = os.getenv("PCSX_OUT") or "tests/reference_local"
local NAME = os.getenv("PCSX_DUMP") or "frame"
local ffi = require("ffi")

local loaded = false
local armed = false
local done = false
local frame = 0

local function ensure_dir(path)
    os.execute("mkdir -p " .. string.format("%q", path))
end

local function write_vram(path)
    local slice = PCSX.GPU.getVRAM()
    local file = io.open(path, "wb")
    if not file then
        error("cannot open " .. path)
    end
    file:write(ffi.string(slice.data, 1024 * 512 * 2))
    file:close()
end

local function reconstruct()
    if not PCSX.HWEvents then
        error("PCSX.HWEvents is missing")
    end
    local events, count = PCSX.HWEvents.read()
    local note = io.open(OUT .. "/" .. NAME .. "-events.txt", "w")
    local gp0 = io.open(OUT .. "/" .. NAME .. ".gp0", "wb")
    local gp1 = io.open(OUT .. "/" .. NAME .. ".gp1", "w")
    if not note or not gp0 or not gp1 then
        error("cannot open reconstruct files")
    end
    note:write("count " .. tostring(count) .. "\n")
    local types = PCSX.HWEvents.Types or {}
    local cmd_type = types.GPUCommand or 0x0401
    local ctrl_type = types.GPUControl or 0x0402
    local mem = PCSX.getMemoryAsFile and PCSX.getMemoryAsFile() or nil
    local offset = 0
    local shown = 0
    for i = 0, count - 1 do
        local e = events[i]
        local typ = tonumber(e.type)
        local p0 = tonumber(e.payload[0])
        local p1 = tonumber(e.payload[1])
        local p2 = tonumber(e.payload[2])
        local p3 = tonumber(e.payload[3])
        if shown < 24 then
            note:write(string.format("e %d type=%04x p %08x %08x %08x %08x\n",
                i, typ, p0, p1, p2, p3))
            shown = shown + 1
        end
        if typ == ctrl_type then
            gp1:write(string.format("%d 0x%08x\n", offset, p0))
        elseif typ == cmd_type then
            local first = p0
            local mode = p1
            local addr = p2
            local words = p3
            if words < 1 then
                words = 1
            end
            local function put(word)
                gp0:write(string.char(
                    word % 256,
                    math.floor(word / 256) % 256,
                    math.floor(word / 65536) % 256,
                    math.floor(word / 16777216) % 256
                ))
                offset = offset + 1
            end
            put(first)
            if mode ~= 0 and mem and words > 1 then
                -- Linked-list and block DMA keep the remaining words in RAM.
                -- Try payload start at addr, then addr+4 if the first RAM word
                -- repeats the command.
                local base = addr
                local ok, w0 = pcall(function()
                    return tonumber(mem:readU32At(base))
                end)
                if ok and w0 and (tonumber(w0) % 4294967296) == (first % 4294967296) then
                    base = addr + 4
                end
                for n = 1, words - 1 do
                    local word = tonumber(mem:readU32At(base + (n - 1) * 4)) % 4294967296
                    put(word)
                end
            end
        end
    end
    note:write("gp0_words " .. tostring(offset) .. "\n")
    note:close()
    gp0:close()
    gp1:close()
    print(string.format("gp0 frame events=%s words=%d", tostring(count), offset))
end

PCSX.Events.createEventListener("GPU::Vsync", function()
    local ok, err = pcall(function()
        if done then
            return
        end
        if not loaded then
            if not STATE then
                error("PCSX_STATE is missing")
            end
            loaded = true
            local file = Support.File.open(STATE)
            if not PCSX.loadSaveState(file) then
                error("savestate load failed")
            end
            return
        end
        frame = frame + 1
        if frame == 1 then
            ensure_dir(OUT)
            write_vram(OUT .. "/" .. NAME .. "-start.bin")
            if not PCSX.HWEvents then
                error("PCSX.HWEvents is missing")
            end
            PCSX.HWEvents.clear()
            PCSX.HWEvents.arm("GPU")
            armed = true
            return
        end
        if frame >= 2 and armed then
            PCSX.HWEvents.disarm()
            write_vram(OUT .. "/" .. NAME .. "-end.bin")
            reconstruct()
            done = true
            PCSX.quit(0)
        end
    end)
    if not ok then
        io.stderr:write(tostring(err) .. "\n")
        PCSX.quit(2)
    end
end)
