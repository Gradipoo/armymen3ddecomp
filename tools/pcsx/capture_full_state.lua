-- One coherent entry image for a PC. Output stays under build/. Do not commit it.
--
--   PCSX_STATE  savestate
--   PCSX_PC     execution address (default 0x800216e0)
--   PCSX_FRAMES VSync cap (default 240)
--   PCSX_OUT    directory for ram.bin and regs.json

local TARGET_PC = tonumber(os.getenv("PCSX_PC") or "0x800216e0")
local STATE = os.getenv("PCSX_STATE")
local FRAMES = tonumber(os.getenv("PCSX_FRAMES") or "240")
local OUT = os.getenv("PCSX_OUT") or "build/research/behavior/submit-full"

local function hex32(value)
    return string.format("0x%08x", tonumber(value) % 4294967296)
end

local function ensure_dir(path)
    os.execute("mkdir -p " .. string.format("%q", path))
end

local frame = 0
local loaded = false
local armed = false
local captured = false

local function write_regs(regs)
    local g = regs.GPR.n
    local names = {
        "r0", "at", "v0", "v1", "a0", "a1", "a2", "a3",
        "t0", "t1", "t2", "t3", "t4", "t5", "t6", "t7",
        "s0", "s1", "s2", "s3", "s4", "s5", "s6", "s7",
        "t8", "t9", "k0", "k1", "gp", "sp", "fp", "ra",
    }
    local function optional(object, name)
        local ok, value = pcall(function()
            return object[name]
        end)
        if not ok or value == nil then
            return nil
        end
        return hex32(value)
    end
    local parts = {
        '"pc":"' .. hex32(regs.pc) .. '"',
    }
    local hi = optional(regs, "hi")
    local lo = optional(regs, "lo")
    if hi then
        parts[#parts + 1] = '"hi":"' .. hi .. '"'
    end
    if lo then
        parts[#parts + 1] = '"lo":"' .. lo .. '"'
    end
    for _, name in ipairs(names) do
        local value = optional(g, name)
        -- PCSX FFI names register 30 s8. GDB names register 1 r1.
        if not value and name == "fp" then
            value = optional(g, "s8")
        end
        if not value and name == "at" then
            value = optional(g, "r1")
        end
        if value then
            parts[#parts + 1] = '"' .. name .. '":"' .. value .. '"'
        end
    end
    local function dump_bank(object, bank, prefix)
        local ok, rows = pcall(function()
            return object[bank].r
        end)
        if not ok or rows == nil then
            return
        end
        for i = 0, 31 do
            local value = optional(rows, i)
            if value then
                parts[#parts + 1] = '"' .. prefix .. i .. '":"' .. value .. '"'
            end
        end
    end
    dump_bank(regs, "CP2D", "cp2d")
    dump_bank(regs, "CP2C", "cp2c")
    -- lo and hi live on GPR.n. The register struct has neither field.
    -- Leave them out of regs.json. Do not write 0.
    local hi_n = optional(g, "hi")
    local lo_n = optional(g, "lo")
    local hilo = io.open(OUT .. "/hilo.txt", "w")
    if hilo then
        if hi_n or lo_n then
            hilo:write("ok GPR.n hi=" .. tostring(hi_n) .. " lo=" .. tostring(lo_n) .. "\n")
        else
            hilo:write("fail GPR.n.hi GPR.n.lo\n")
        end
        hilo:close()
    end
    local file = io.open(OUT .. "/regs.json", "w")
    file:write("{" .. table.concat(parts, ",") .. "}\n")
    file:close()
end

local function write_ram(mem)
    local path = OUT .. "/ram.bin"
    local file = io.open(path, "wb")
    if not file then
        error("cannot open " .. path)
    end
    local ok, blob = pcall(function()
        return mem:read(0x200000)
    end)
    if ok and type(blob) == "string" and #blob == 0x200000 then
        file:write(blob)
        file:close()
        return "read"
    end
    local chunk = {}
    for addr = 0x80000000, 0x801ffffc, 4 do
        local word = tonumber(mem:readU32At(addr)) % 4294967296
        chunk[#chunk + 1] = string.char(
            word % 256,
            math.floor(word / 256) % 256,
            math.floor(word / 65536) % 256,
            math.floor(word / 16777216) % 256
        )
        if #chunk == 4096 then
            file:write(table.concat(chunk))
            chunk = {}
        end
    end
    if #chunk > 0 then
        file:write(table.concat(chunk))
    end
    file:close()
    return "words"
end

local function write_scratch()
    local how_path = OUT .. "/scratch-how.txt"
    local ok, err = pcall(function()
        local ffi = require("ffi")
        local ptr = PCSX.getScratchPtr()
        if ptr == nil then
            error("PCSX.getScratchPtr returned nil")
        end
        local blob = ffi.string(ptr, 1024)
        if type(blob) ~= "string" or #blob ~= 1024 then
            error("PCSX.getScratchPtr ffi.string length " .. tostring(type(blob) == "string" and #blob or -1))
        end
        local file = io.open(OUT .. "/scratch.bin", "wb")
        if not file then
            error("cannot open scratch.bin")
        end
        file:write(blob)
        file:close()
    end)
    local note = io.open(how_path, "w")
    if not note then
        error("cannot open " .. how_path)
    end
    if ok then
        note:write("ok PCSX.getScratchPtr ffi.string 1024\n")
    else
        note:write("fail PCSX.getScratchPtr " .. tostring(err) .. "\n")
    end
    note:close()
end

local function on_hit()
    if captured then
        return true
    end
    captured = true
    ensure_dir(OUT)
    write_scratch()
    local regs = PCSX.getRegisters()
    local mem = PCSX.getMemoryAsFile()
    write_regs(regs)
    local how = write_ram(mem)
    local note = io.open(OUT .. "/how.txt", "w")
    note:write(how .. "\n")
    note:close()
    PCSX.quit(0)
    return false
end

PCSX.Events.createEventListener("GPU::Vsync", function()
    local ok, err = pcall(function()
        frame = frame + 1
        if not loaded then
            if not STATE then
                error("PCSX_STATE is missing")
            end
            loaded = true
            local file = Support.File.open(STATE)
            if not PCSX.loadSaveState(file) then
                error("savestate load failed")
            end
            PCSX.addBreakpoint(TARGET_PC, "Exec", 4, "am3d full state", function()
                local hit_ok, hit_err = pcall(on_hit)
                if not hit_ok then
                    io.stderr:write(tostring(hit_err) .. "\n")
                    PCSX.quit(2)
                    return false
                end
                return hit_err
            end)
        end
        if captured then
            return
        end
        if frame >= FRAMES then
            PCSX.quit(1)
        end
    end)
    if not ok then
        io.stderr:write(tostring(err) .. "\n")
        PCSX.quit(2)
    end
end)
