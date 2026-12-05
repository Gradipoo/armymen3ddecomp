-- Capture one Alpine GPU dump after PCSX_STATE for rasterizer compare.
-- Uses PCSX.GPU.startDump when present. Writes under PCSX_OUT.
-- Set PCSX_CAPTURE_VSYNC (1 through 10) to also capture live VRAM at that
-- dump marker. Pass the same index to gpd_to_gp0.py --through-vsync.
-- Do not commit the dumps.

local STATE = os.getenv("PCSX_STATE")
local OUT = os.getenv("PCSX_OUT") or "tests/reference_local"
local NAME = os.getenv("PCSX_DUMP") or "alpine-gpd"
local CHECKPOINT = os.getenv("PCSX_CAPTURE_VSYNC")
local ffi = require("ffi")

local loaded = false
local frame = 0
local done = false
local dump_path = OUT .. "/" .. NAME .. ".gpd"
local checkpoint_written = false

local function ensure_dir(path)
    os.execute("mkdir -p " .. string.format("%q", path))
end

local function write_keys(path, object)
    local file = io.open(path, "w")
    if not file then
        error("cannot open " .. path)
    end
    local names = {}
    if type(object) == "table" then
        for key in pairs(object) do
            names[#names + 1] = tostring(key)
        end
    end
    table.sort(names)
    for i = 1, #names do
        file:write(names[i] .. "\n")
    end
    file:close()
end

local function write_vram(path, slice)
    local file = io.open(path, "wb")
    if not file then
        error("cannot open " .. path)
    end
    file:write(ffi.string(slice.data, 1024 * 512 * 2))
    file:close()
end

vsyncListener = PCSX.Events.createEventListener("GPU::Vsync", function()
    local ok, err = pcall(function()
        if done then
            return
        end
        if not loaded then
            if not STATE then
                error("PCSX_STATE is missing")
            end
            if CHECKPOINT then
                local index = tonumber(CHECKPOINT)
                if not index or index % 1 ~= 0 or index < 1 or index > 10 then
                    error("PCSX_CAPTURE_VSYNC must be an integer from 1 to 10")
                end
                if type(PCSX.GPU.getDumpFrames) ~= "function" then
                    error("PCSX.GPU.getDumpFrames is missing")
                end
                CHECKPOINT = index
            end
            loaded = true
            ensure_dir(OUT)
            write_keys(OUT .. "/" .. NAME .. "-gpu-keys.txt", PCSX.GPU)
            local file = Support.File.open(STATE)
            if not PCSX.loadSaveState(file) then
                error("savestate load failed")
            end
            return
        end
        frame = frame + 1
        if frame == 1 then
            write_vram(OUT .. "/" .. NAME .. "-start.bin", PCSX.GPU.getVRAM())
            if type(PCSX.GPU.startDump) ~= "function" then
                error("PCSX.GPU.startDump is missing")
            end
            PCSX.GPU.startDump(dump_path)
            return
        end
        if CHECKPOINT and not checkpoint_written and PCSX.GPU.getDumpFrames() == CHECKPOINT then
            local path = string.format("%s/%s-vsync-%d.bin", OUT, NAME, CHECKPOINT)
            write_vram(path, PCSX.GPU.getVRAM())
            checkpoint_written = true
        end
        if frame == 12 then
            if CHECKPOINT and not checkpoint_written then
                error("requested live VRAM checkpoint was not reached")
            end
            if type(PCSX.GPU.stopDump) == "function" then
                PCSX.GPU.stopDump()
            end
            write_vram(OUT .. "/" .. NAME .. "-end.bin", PCSX.GPU.getVRAM())
            local dumped = PCSX.GPU.getDumpFrames and PCSX.GPU.getDumpFrames() or -1
            local note = io.open(OUT .. "/" .. NAME .. "-note.txt", "w")
            note:write("gpd " .. dump_path .. "\n")
            note:write("frames " .. tostring(dumped) .. "\n")
            note:close()
            if PCSX.GPU.DumpPlayer then
                local player = PCSX.GPU.DumpPlayer
                player.load(dump_path)
                while player.step() do end
                write_vram(OUT .. "/" .. NAME .. "-replay.bin", player.getVRAM())
                player.unload()
            end
            done = true
            PCSX.quit(0)
        end
    end)
    if not ok then
        io.stderr:write(tostring(err) .. "\n")
        PCSX.quit(2)
    end
end)
