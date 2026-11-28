-- Rewrite a text trace file after each sample so an aborted PCSX run keeps partial output.
-- Host check: python3 tools/pcsx/simulate_incremental_flush.py

local function ensure_parent(path)
    local parent = string.match(path, "^(.*)/[^/]+$")
    if parent and parent ~= "" and os.execute then
        os.execute("mkdir -p " .. string.format("%q", parent))
    end
end

local function status_line(complete, frame, frames)
    if complete then
        return "complete"
    end
    if frames and frames > 0 then
        return string.format("incomplete: frame %d of %d", frame or 0, frames)
    end
    return string.format("incomplete: frame %d", frame or 0)
end

local function flush_text(path, lines, complete, frame, frames)
    ensure_parent(path)
    local file = io.open(path, "w")
    if not file then
        return false
    end
    if lines and #lines > 0 then
        file:write(table.concat(lines, "\n") .. "\n")
    end
    file:write(status_line(complete, frame, frames) .. "\n")
    file:close()
    return true
end

local function append_status_jsonl(path, complete, frame, frames)
    ensure_parent(path)
    local file = io.open(path, "a")
    if not file then
        return false
    end
    local status = complete and "complete" or "incomplete"
    file:write(string.format(
        '{"status":"%s","frame":%d,"frames":%s}\n',
        status,
        frame or 0,
        frames and tostring(frames) or "null"))
    file:close()
    return true
end

return {
    ensure_parent = ensure_parent,
    status_line = status_line,
    flush_text = flush_text,
    append_status_jsonl = append_status_jsonl,
}