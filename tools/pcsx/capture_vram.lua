-- Dump 1024x512 16-bit VRAM after loading PCSX_STATE.
-- Output stays in tests/reference_local/. Do not commit it.
--
--   PCSX_STATE  savestate
--   PCSX_OUT    directory (default tests/reference_local)
--   PCSX_DUMP   basename without suffix (default alpine-a)

local STATE = os.getenv("PCSX_STATE")
local OUT = os.getenv("PCSX_OUT") or "tests/reference_local"
local NAME = os.getenv("PCSX_DUMP") or "alpine-a"
local WAIT = tonumber(os.getenv("PCSX_WAIT") or "2")

local ffi = require("ffi")
local loaded = false
local waited = 0
local done = false

local function ensure_dir(path)
    os.execute("mkdir -p " .. string.format("%q", path))
end

local function dump()
    ensure_dir(OUT)
    -- Soft GPU VRAM is 1024x1024. PS1 VRAM is the first 1024x512 rows.
    local slice = PCSX.GPU.getVRAM()
    local n = 1024 * 512 * 2
    local file = io.open(OUT .. "/" .. NAME .. ".bin", "wb")
    if not file then
        error("cannot open vram bin")
    end
    file:write(ffi.string(slice.data, n))
    file:close()

    local ss = PCSX.GPU.takeScreenShot()
    local w = ss.width
    local h = ss.height
    local pixels = w * h
    local ppm = io.open(OUT .. "/" .. NAME .. "-display.ppm", "wb")
    if not ppm then
        error("cannot open ppm")
    end
    ppm:write(string.format("P6\n%d %d\n255\n", w, h))
    if ss.data.size == pixels * 2 then
        local src = ffi.cast("const uint16_t*", ss.data.data)
        for i = 0, pixels - 1 do
            local c = src[i]
            ppm:write(string.char(
                bit.band(c, 31) * 8,
                bit.band(bit.rshift(c, 5), 31) * 8,
                bit.band(bit.rshift(c, 10), 31) * 8
            ))
        end
    elseif ss.data.size == pixels * 3 then
        ppm:write(ffi.string(ss.data.data, ss.data.size))
    else
        error("unsupported screenshot size " .. tostring(ss.data.size))
    end
    ppm:close()

    local note = io.open(OUT .. "/" .. NAME .. "-display.txt", "w")
    note:write(string.format("0 240 %d %d\n", w, h))
    note:write("PCSX-Redux " .. tostring(PCSX.getVersion and PCSX.getVersion() or "7637751d") .. "\n")
    note:close()
    print(string.format("vram dump %s.bin %dx%d screenshot", NAME, w, h))
    PCSX.quit(0)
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
        waited = waited + 1
        if waited >= WAIT then
            done = true
            dump()
        end
    end)
    if not ok then
        io.stderr:write(tostring(err) .. "\n")
        PCSX.quit(2)
    end
end)
