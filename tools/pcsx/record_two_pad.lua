-- Record both digital pads once per VSync in player-slot order.
-- Output stays under build/. Do not commit tapes or checkpoints.
--
-- PCSX_PADS        two-column tape (pad1 pad2 per line). Required.
-- PCSX_TAPE        optional pad 1 file, one word per line.
-- PCSX_TAPE2       optional pad 2 file, one word per line.
-- PCSX_WATCH       optional file of hex RAM addresses. Default 8009f860 800a0200.
-- PCSX_OUT         optional checkpoint TSV.
-- PCSX_STATE       optional savestate loaded on the first VSync.
-- PCSX_FRAMES      optional VSync count. Omit to record until quit.

local function read_words(variable, maximum, optional)
    local path = os.getenv(variable)
    if not path then
        if optional then return {} end
        error("missing " .. variable)
    end
    local source = assert(io.open(path, "r"))
    local words = {}
    for token in source:read("*a"):gmatch("%S+") do
        local word = tonumber(token, 16)
        assert(token:match("^%x+$") and word and word <= maximum, "invalid word in " .. variable)
        words[#words + 1] = word
    end
    source:close()
    return words
end

local function pad_word(slot)
    local word = 0xffff
    local sio = PCSX.SIO0
    if not sio or not sio.slots or not sio.slots[slot] then return word end
    local pad = sio.slots[slot].pads[1]
    if not pad or not pad.getButton then return word end
    for offset = 0, 15 do
        if pad.getButton(offset) then
            word = bit.band(word, bit.bnot(bit.lshift(1, offset)))
        end
    end
    return bit.band(word, 0xffff)
end

local pads_path = assert(os.getenv("PCSX_PADS"), "PCSX_PADS")
local pads = assert(io.open(pads_path, "wb"))
local tape1 = os.getenv("PCSX_TAPE") and assert(io.open(os.getenv("PCSX_TAPE"), "wb"))
local tape2 = os.getenv("PCSX_TAPE2") and assert(io.open(os.getenv("PCSX_TAPE2"), "wb"))
local addresses = read_words("PCSX_WATCH", 0xffffffff, true)
if #addresses == 0 then
    addresses = {0x8009f860, 0x800a0200}
end
for _, address in ipairs(addresses) do
    assert(address % 4 == 0 and bit.band(address, 0x1fffffff) < 0x200000, "watch word outside guest RAM")
end
local report
if os.getenv("PCSX_OUT") then
    report = assert(io.open(os.getenv("PCSX_OUT"), "wb"))
    report:write("frame\tconnected\tbuttons\tbuttons2\tpc")
    for _, address in ipairs(addresses) do report:write(string.format("\t%08x", address)) end
    report:write("\n")
end
local limit = tonumber(os.getenv("PCSX_FRAMES") or "")
local frame = 0
local loaded = false

local function close_all()
    pads:flush()
    assert(pads:close())
    if tape1 then tape1:flush(); assert(tape1:close()) end
    if tape2 then tape2:flush(); assert(tape2:close()) end
    if report then report:flush(); assert(report:close()) end
end

mul1_record_listener = PCSX.Events.createEventListener("GPU::Vsync", function()
    local ok, err = pcall(function()
        if not loaded and os.getenv("PCSX_STATE") then
            assert(PCSX.loadSaveState(Support.File.open(os.getenv("PCSX_STATE"))))
            loaded = true
            return
        end
        loaded = true
        frame = frame + 1
        local p1 = pad_word(1)
        local p2 = pad_word(2)
        pads:write(string.format("%04x %04x\n", p1, p2))
        pads:flush()
        if tape1 then
            tape1:write(string.format("%04x\n", p1))
            tape1:flush()
        end
        if tape2 then
            tape2:write(string.format("%04x\n", p2))
            tape2:flush()
        end
        if report then
            local pc = tonumber(PCSX.getRegisters().pc) % 4294967296
            report:write(string.format("%d\t1\t%04x\t%04x\t%08x", frame, p1, p2, pc))
            local memory = PCSX.getMemoryAsFile()
            for _, address in ipairs(addresses) do
                report:write(string.format("\t%08x", tonumber(memory:readU32At(address)) % 4294967296))
            end
            report:write("\n")
            report:flush()
        end
        if limit and frame >= limit then
            close_all()
            PCSX.quit(0)
        end
    end)
    if not ok then
        io.stderr:write(tostring(err) .. "\n")
        pcall(close_all)
        PCSX.quit(2)
    end
end)
