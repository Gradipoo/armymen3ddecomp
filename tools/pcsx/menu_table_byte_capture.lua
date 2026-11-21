-- Gated register samples at menu table-byte branches.
-- PCSX-Redux Lua. Docs: https://pcsx-redux.consoledev.net/Lua/breakpoints/
--
-- Environment overrides:
--   PCSX_MENU_OUT       JSONL path (append one object per hit)
--   PCSX_MENU_HITS      stop after this many hits total across both PCs
--   PCSX_MENU_PAD_LOG   optional pad edge log (frame TAB buttons)
--
-- Default output: build/coordination/retail-screen/menu-table-byte/latest/hits.jsonl

MENU_TABLE_BYTE = MENU_TABLE_BYTE or {
    out = "build/coordination/retail-screen/menu-table-byte/latest/hits.jsonl",
    hits = 600,
    pad_log = nil,
}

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

local function apply_env()
    local out = env_string("PCSX_MENU_OUT")
    if out then
        MENU_TABLE_BYTE.out = out
    end
    local hits = env_string("PCSX_MENU_HITS")
    if hits then
        MENU_TABLE_BYTE.hits = tonumber(hits)
    end
    local pad = env_string("PCSX_MENU_PAD_LOG")
    if pad then
        MENU_TABLE_BYTE.pad_log = pad
    end
end

apply_env()

local frame = 0
local hit_count = 0
local pad_snapshot_last = nil

local function ensure_parent(path)
    local parent = string.match(path, "^(.*)/[^/]+$")
    if parent and parent ~= "" and os.execute then
        os.execute("mkdir -p " .. string.format("%q", parent))
    end
end

local function hex32(value)
    return string.format("0x%08x", tonumber(value) % 4294967296)
end

local function json_escape(text)
    text = string.gsub(text, "\\", "\\\\")
    text = string.gsub(text, "\"", "\\\"")
    text = string.gsub(text, "\n", "\\n")
    return text
end

local function append_line(payload)
    ensure_parent(MENU_TABLE_BYTE.out)
    local file = io.open(MENU_TABLE_BYTE.out, "a")
    if not file then
        error("cannot open " .. MENU_TABLE_BYTE.out)
    end
    file:write(payload .. "\n")
    file:close()
    print(payload)
end

local function pad_button_names()
    local pad = PCSX.SIO0 and PCSX.SIO0.slots[1] and PCSX.SIO0.slots[1].pads[1]
    if not pad or not pad.getButton or not PCSX.CONSTS or not PCSX.CONSTS.PAD then
        return ""
    end
    local names = {}
    for label, button in pairs(PCSX.CONSTS.PAD.BUTTON) do
        if type(button) == "number" and pad.getButton(button) then
            names[#names + 1] = label
        end
    end
    table.sort(names)
    return table.concat(names, ",")
end

local function log_pad_edges()
    if not MENU_TABLE_BYTE.pad_log then
        return
    end
    local snap = pad_button_names()
    if snap == pad_snapshot_last then
        return
    end
    pad_snapshot_last = snap
    local file = io.open(MENU_TABLE_BYTE.pad_log, "a")
    if not file then
        return
    end
    file:write(string.format("%d\t%s\n", frame, snap))
    file:close()
end

PCSX.Events.createEventListener("GPU::Vsync", function()
    frame = frame + 1
    log_pad_edges()
end)

local function record_site(site, extra)
    hit_count = hit_count + 1
    local regs = PCSX.getRegisters()
    local gpr = regs.GPR.n
    local parts = {
        '"hit":' .. tostring(hit_count),
        '"frame":' .. tostring(frame),
        '"site":"' .. json_escape(site) .. '"',
        '"pc":"' .. hex32(regs.pc) .. '"',
        '"ra":"' .. hex32(gpr.ra) .. '"',
        '"v0":"' .. hex32(gpr.v0) .. '"',
        '"v1":"' .. hex32(gpr.v1) .. '"',
        '"a0":"' .. hex32(gpr.a0) .. '"',
        '"a1":"' .. hex32(gpr.a1) .. '"',
        '"a2":"' .. hex32(gpr.a2) .. '"',
        '"s1":"' .. hex32(gpr.s1) .. '"',
        '"s2":"' .. hex32(gpr.s2) .. '"',
    }
    for key, value in pairs(extra or {}) do
        parts[#parts + 1] =
            '"' .. json_escape(key) .. '":"' .. json_escape(tostring(value)) .. '"'
    end
    append_line("{" .. table.concat(parts, ",") .. "}")
    if MENU_TABLE_BYTE.hits and hit_count >= MENU_TABLE_BYTE.hits then
        PCSX.quit(0)
        return false
    end
    return true
end

local function on_64f1c()
    local regs = PCSX.getRegisters()
    local gpr = regs.GPR.n
    local byte = tonumber(gpr.v0) % 256
    local taken = byte ~= 0
    return record_site(
        "0x80064f1c",
        {
            first_byte = string.format("0x%02x", byte),
            branch = taken and "0x80065144" or "0x80064f24",
        }
    )
end

local function on_64f34()
    local regs = PCSX.getRegisters()
    local gpr = regs.GPR.n
    local masked = tonumber(gpr.a2) % 256
    local target = masked == 0x41 and "0x80064f48" or "0x80064f3c"
    return record_site(
        "0x80064f34",
        {
            second_byte = string.format("0x%02x", masked),
            branch = target,
        }
    )
end

PCSX.addBreakpoint(0x80064f1c, "Exec", 4, "am3d menu table first byte", function()
    local ok, err = pcall(on_64f1c)
    if not ok then
        print("menu table byte 64f1c error: " .. tostring(err))
        return true
    end
    return err
end)

PCSX.addBreakpoint(0x80064f34, "Exec", 4, "am3d menu table second byte", function()
    local ok, err = pcall(on_64f34)
    if not ok then
        print("menu table byte 64f34 error: " .. tostring(err))
        return true
    end
    return err
end)