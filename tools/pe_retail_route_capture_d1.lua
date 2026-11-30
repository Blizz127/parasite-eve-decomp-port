-- PE retail reference capture for PCSX-Redux (headless). Derived from
-- tools/pe_retail_replay.lua; see docs/evidence/retail-reference-20261130/REPORT.md.
--
-- Drives retail Disc 1 from New Game to the first Eve fight (A80002C8) using only
-- pad input and guest-RAM reads (never writes guest memory) and takes MANY frames
-- per run: +60 vsync after every token/story change, +30/+60 around battle edges,
-- and every PE_RETAIL_EVERY (300) vsync once Aya exists. A frame = a save state
-- (ORACLE_OUT/shot_NNNNNN.state, only read offline for GPU/VRAM, never loaded) that
-- build/oracle/run_oracle.sh converts to frame_NNNNNN.png. Logs: PE_RETAIL_OUT-log.txt
-- ([RETAIL] change/battle lines) and ORACLE_OUT/oracle.log (shot lines, done).
--
-- Usage (nice 19 / ionice idle):
--   ORACLE_LUA=$PWD/tools/pe_retail_route_capture.lua ORACLE_END=70000 \
--   PE_RETAIL_OUT=<dir>/replay build/oracle/run_oracle.sh - 1 <dir>
-- env: PE_RETAIL_SETTLE (60), PE_RETAIL_EVERY (300), PE_RETAIL_MAX_FRAMES (60000),
--      PE_RETAIL_MCD=1 keeps memory cards (default off, as in the oracle).
--
-- Emulator pitfalls (details in the REPORT): keep the vsync listener in a GLOBAL
-- (otherwise it is GC'd -> stall/segfault), no pcall around the callback (stack
-- overflow at frame 32737 when used), interpreter + OpenBIOS only (dynarec crashes), boot is
-- VSync-keyed blind input, the STR opening is NOT interrupted.
-- Limit: the walk is calibrated only up to the first Eve fight (phase settle).

local OUT = os.getenv("PE_RETAIL_OUT") or "/tmp/pe-retail"
local START_DELAY = tonumber(os.getenv("PE_RETAIL_START_DELAY") or "30")
local ffi = require("ffi")
local bit = require("bit")
local band, bor, rshift = bit.band, bit.bor, bit.rshift

-- log via io.open + flush (survives a crash)
local log = io.open(OUT .. "-log.txt", "w")
local function say(s)
  log:write(s .. "\n"); log:flush()
end

local mem = PCSX.getMemPtr()
local u32p = ffi.cast("uint32_t*", mem)
local u16p = ffi.cast("uint16_t*", mem)
local u8p = ffi.cast("uint8_t*", mem)
local function U32(a) return u32p[band(a, 0x1FFFFF) / 4] end
local function S32(a) local v = U32(a); if v >= 0x80000000 then v = v - 0x100000000 end; return v end
local function U16(a) return u16p[band(a, 0x1FFFFF) / 2] end
local function U8(a) return u8p[band(a, 0x1FFFFF)] end

if os.getenv("PE_RETAIL_MCD") ~= "1" then
  PCSX.settings.emulator.Mcd1Inserted = false
  PCSX.settings.emulator.Mcd2Inserted = false
end
local PAD = PCSX.CONSTS.PAD.BUTTON
local pad = PCSX.SIO0.slots[1].pads[1]
local held = {}
local function press(b) if not held[b] then pad.setOverride(b); held[b] = true end end
local function release(b) if held[b] then pad.clearOverride(b); held[b] = nil end end
local function release_all() for b, _ in pairs(held) do pad.clearOverride(b) end; held = {} end

-- ---------------------------------------------------------------- state
local function aya()
  local a = U32(0x8009D20C)
  local n = 0
  while a ~= 0 and a >= 0x80000000 and a < 0x80200000 and n < 64 do
    if U32(a + 0x190) == 0x80035C84 then
      return { addr = a, flags = U32(a + 0x98), x = S32(a + 0x28) / 65536.0,
               y = S32(a + 0x2C) / 65536.0, z = S32(a + 0x30) / 65536.0 }
    end
    a = U32(a + 4); n = n + 1
  end
  return nil
end
local function in_control()
  local a = aya()
  return a ~= nil and a.flags == 8 and band(U32(0x800B0CD8), 0x2000) == 0, a
end
local function battle() return band(U32(0x8009D1A0), 2) ~= 0 end
local function mode() return U32(0x8009D28C) end

-- ---------------------------------------------------------------- driver
local frame = 0
local phase = "boot"
local t = 0            -- frames spent in the current phase step
local step = 0
local tap_timer = 0
local movie_seen = nil
local waypoints = { {-1790, 3420}, {-1790, 3100}, {-2490, 3100}, {-2490, 2500},
                    {-1700, 1200}, {-1400, 50}, {-600, 100} }
local wp = 1
local gain = {}
local probe = nil
local detour, stuck_t, stuck_n, stuck_pos = nil, 0, 0, nil
local unstick_on = false   -- stuck detours only in d1 rooms that ask for them (they perturb the timeline)
local walk_key = nil
local walk_t = 0
local done = false
local d1_tok, d1_wp, d1_t0 = nil, 1, 0
local STOP_TOKEN = tonumber(os.getenv("PE_RETAIL_STOP_TOKEN") or "")
local STOP_STORY = tonumber(os.getenv("PE_RETAIL_STOP_STORY") or "")
local stop_t = nil
local STOP_AFTER = tonumber(os.getenv("PE_RETAIL_STOP_AFTER") or "600")
-- per-room waypoint programs (x,z in game units; exits from room_script_dump op77 polygons)
local ROOMS = {
  [0xA80002C8] = { {2400, 520} },            -- m0005i -> m0009i exit polygon centre
  [0xA80004C8] = { {-500, -3050} },          -- m0009i: op77 polygon at +0AE4 (x -1233..110, z -3581..-2540)
  [0xA8001148] = { visits = {                -- m0012i hub: visit order intro, post-fight, m0018i leg, m0319i leg
      { preset = true, story = 0x39, {0, -1500} },
      { preset = true, story = 0x48, {669, -5334} },        -- door to m0020i (native Aya position at transfer)
      { preset = true, unstick = true, story = 0x48, {515, -4780}, {475, -4780, tol = 12}, {475, -4557, tol = 15}, {475, -3557}, {711, -3563} },   -- door to m0018i (native path)
      { preset = true, story = 0x54, {20, -3525}, {0, -3905}, {0, -6505} } } },     -- door to m0319i (native path)
  [0xA8002048] = { probe = true, unstick = true, {537, -149}, {408, -157}, {213, -168}, {41, -230}, {-59, -230}, {-79, -50}, {-79, 50},
                   {51, 92}, {94, 172}, {237, 260, push = 900}, {39, 72, tol = 15}, {3, -99, tol = 15}, {119, -193}, {319, -193},
                   {464, -189}, {386, -40, push = 900}, {637, -149}, {662, -149}, {770, -149, tol = 25} },   -- native Aya path in m0020i (two NPC contacts)
  [0xA8001448] = { probe = true, unstick = true, {544, -697}, {244, -697}, {-6, -647}, {-6, -47}, {-160, 226, tol = 20, wait = 2200}, {-445, 84}, {-635, -126}, {-506, -351, tol = 20, wait = 1300}, {-376, -621}, {-90, -696}, {210, -696}, {510, -696}, {810, -696}, {1010, -696} },   -- native path (diary at the far end)
  [0xA80614C8] = { probe = true, {-67, 2126}, {-9, 1300, tol = 15} },
  [0xA80010C8] = { probe = true, story = 0x38, {380, 200}, {380, 1500}, {0, 2000} },              -- m0011i -> m0012i
}
local visits = {}
local d1_hold = 0
local d1_wp_seen, d1_wp_t0 = 0, 0
local function room_prog(tok)
  local r = ROOMS[tok]
  if r and r.visits then return r.visits[visits[tok]] or {} end
  return r
end

local function tap(b, every)
  -- press b for 6 frames every `every` frames
  tap_timer = tap_timer + 1
  if tap_timer % every < 6 then press(b) else release(b) end
end

local function set_phase(p)
  say(string.format('{"frame":%d,"phase":"%s"}', frame, p))
  release_all(); phase = p; t = 0; step = 0; tap_timer = 0; walk_key = nil; walk_t = 0; gain = {}; probe = nil
end

local DIRS = { PAD.UP, PAD.DOWN, PAD.LEFT, PAD.RIGHT }
local DIRNAME = { [PAD.UP] = "Up", [PAD.DOWN] = "Down", [PAD.LEFT] = "Left", [PAD.RIGHT] = "Right" }

-- position-feedback walk toward (tx,tz); returns true when within tol
local function walk_to(tx, tz, tol)
  local a = aya()
  if not a then return false end
  local dx, dz = tx - a.x, tz - a.z
  if math.abs(dx) <= tol and math.abs(dz) <= tol then release_all(); walk_key = nil; return true end
  if probe then
    -- probing: hold probe.key for 24 frames, then measure
    probe.t = probe.t + 1
    if probe.t <= 24 then press(probe.key)
    elseif probe.t == 25 then release(probe.key)
    elseif probe.t >= 45 then
      gain[probe.key] = { a.x - probe.x, a.z - probe.z }
      say(string.format('{"frame":%d,"gain":"%s","dx":%d,"dz":%d}', frame, DIRNAME[probe.key], a.x - probe.x, a.z - probe.z))
      local idx = probe.i + 1
      if idx <= #DIRS then probe = { key = DIRS[idx], i = idx, t = 0, x = a.x, z = a.z } else probe = nil end
    end
    return false
  end
  local best, bestk = nil, nil
  for _, k in ipairs(DIRS) do
    local g = gain[k]
    if g then
      local s = g[1] * dx + g[2] * dz
      if best == nil or s > best then best, bestk = s, k end
    end
  end
  if bestk == nil or best <= 0 then
    release_all(); walk_key = nil
    probe = { key = DIRS[1], i = 1, t = 0, x = a.x, z = a.z }
    return false
  end
  -- stuck detection: every 60 frames compare position; if it moved < 8 units, run a short detour
  -- (a single other direction for 50 frames, cycling) before resuming the straight walk.
  if detour then
    detour.t = detour.t + 1
    if detour.t < 50 then press(detour.key) else release(detour.key); detour = nil; stuck_n = stuck_n + 1 end
    return false
  end
  stuck_t = stuck_t + 1
  if unstick_on and stuck_t >= 60 then
    if stuck_pos and math.abs(a.x - stuck_pos[1]) + math.abs(a.z - stuck_pos[2]) < 8 then
      release_all(); walk_key = nil
      detour = { key = DIRS[(stuck_n % 4) + 1], t = 0 }
      say(string.format('{"frame":%d,"stuck":[%d,%d],"detour":"%s"}', frame, a.x, a.z, DIRNAME[detour.key]))
      stuck_t = 0; stuck_pos = { a.x, a.z }
      return false
    end
    stuck_t = 0; stuck_pos = { a.x, a.z }
  end
  if walk_key ~= bestk then release_all(); walk_key = bestk; walk_t = 0 end
  walk_t = walk_t + 1
  if walk_t % 30 < 24 then press(bestk) else release(bestk) end
  return false
end

local ORACLE_OUT = os.getenv("ORACLE_OUT")
local olog = ORACLE_OUT and io.open(ORACLE_OUT .. "/oracle.log", "w") or nil
local nshots = 0
local function story() return U8(0x800A7918) end
-- Screenshot = save state written for state2png.py (Redux's own
-- takeScreenShot mis-addresses 24-bit displays; see build/oracle/NOTES.md).
-- The state is only read offline for its GPU/VRAM; it is never loaded.
local function shot(name)
  if not ORACLE_OUT then return end
  local st = Support.File.open(string.format("%s/shot_%06d.state", ORACLE_OUT, frame), "TRUNCATE")
  st:writeMoveSlice(PCSX.createSaveState())
  st:close()
  nshots = nshots + 1
  local line = string.format("shot %d %s token=%08X story=%02X mode=%d d1a0=%08X", frame, name, U32(0x8009D280), story(), mode(), U32(0x8009D1A0))
  if olog then olog:write(line .. "\n"); olog:flush() end
  say('{"shot":"' .. line .. '"}')
end

local function dump_actors(tag)
  local out = {}
  local a = U32(0x8009D20C)
  local n = 0
  while a ~= 0 and a >= 0x80000000 and a < 0x80200000 and n < 64 do
    out[#out + 1] = string.format(
      '{"addr":"%08X","fn":"%08X","flags":"%08X","type":%d,"id":%d,"x":%d,"y":%d,"z":%d,"dest9C":"%04X","dest9E":%d,"dest9F":%d,"level9A":%d,"cnt8C":%d,"model":"%08X","anim_cmd":%d,"anim_len":%d,"anim_cur":%d,"anim_target":%d}',
      a, U32(a + 0x190), U32(a + 0x98), U8(a + 0xC), U8(a + 0xD),
      math.floor(S32(a + 0x28) / 65536), math.floor(S32(a + 0x2C) / 65536), math.floor(S32(a + 0x30) / 65536),
      U16(a + 0x250), U8(a + 0x252), U8(a + 0x253), U16(a + 0x24E), U8(a + 0x240), U32(a + 0x1B4),
      U8(a + 0xE), U8(a + 0xF), U16(a + 0x16), U16(a + 0x12))
    a = U32(a + 4); n = n + 1
  end
  say(string.format('{"frame":%d,"tag":"%s","D1A0":"%08X","mode":%d,"B0CD8":"%08X","BCF88":"%08X","actors":[%s]}',
    frame, tag, U32(0x8009D1A0), mode(), U32(0x800B0CD8), U32(0x800BCF88), table.concat(out, ",")))
end

local function finish()
  dump_actors("final")
  shot("final")
  if olog then olog:write(string.format("done frame=%d\n", frame)); olog:close() end
  log:close()
  done = true
  PCSX.quit(0)
end

-- event-driven shots: token/story change (+SETTLE vsyncs so the room has
-- faded in), battle edges, and a periodic shot every EVERY vsyncs in-game.
local SETTLE = tonumber(os.getenv("PE_RETAIL_SETTLE") or "60")
local EVERY = tonumber(os.getenv("PE_RETAIL_EVERY") or "300")
local last_tok, last_story, last_btl = nil, nil, false
local pending = {}
local function watch()
  local tok, st, b = U32(0x8009D280), story(), battle()
  if tok ~= last_tok or st ~= last_story then
    say(string.format("[RETAIL] change frame=%d token=%08X story=%02X", frame, tok, st))
    -- no shots during BIOS/boot (token 0): a state save at ~frame 60 stalls the run
    if tok ~= 0 and frame > 3000 then pending[#pending + 1] = { at = frame + SETTLE, name = string.format("chg_%08X_%02X", tok, st) } end
    last_tok, last_story = tok, st
  end
  if b ~= last_btl then
    say(string.format("[RETAIL] battle %s frame=%d token=%08X", b and "start" or "end", frame, tok))
    pending[#pending + 1] = { at = frame + (b and 30 or SETTLE), name = b and "battle_start" or "battle_end" }
    last_btl = b
  end
  for i = #pending, 1, -1 do
    if frame >= pending[i].at then shot(pending[i].name); table.remove(pending, i) end
  end
  if aya() ~= nil and EVERY > 0 and frame % EVERY == 0 then shot("per") end
end

local function on_vsync()
  if done then return end
  frame = frame + 1
  t = t + 1
  if frame > tonumber(os.getenv("PE_RETAIL_MAX_FRAMES") or "60000") then say("timeout"); finish(); return end
  watch()
  if frame % 60 == 0 then
    say(string.format('{"frame":%d,"phase":"%s","B0DBA":%d,"D280":"%08X","D154":"%08X","held":%d}',
      frame, phase, U8(0x800B0DBA), U32(0x8009D280), U32(0x8009D154), (function() local n = 0; for _ in pairs(held) do n = n + 1 end; return n end)()))
  end

  if phase == "boot" then
    -- Oracle-proven boot (build/oracle/newgame.pad, OpenBIOS + interpreter):
    -- Start@3100 skips FMV001, Start@3400 opens the title menu, Up@3550
    -- selects New Game, Cross@3600 confirms. The opening STR then plays
    -- UNINTERRUPTED (interrupting it with Start segfaults/hangs this build).
    local seq = { {3100, PAD.START}, {3400, PAD.START}, {3550, PAD.UP}, {3600, PAD.CROSS} }
    local held_now = false
    for _, e in ipairs(seq) do
      if frame >= e[1] and frame < e[1] + 10 then press(e[2]); held_now = true end
    end
    if not held_now then release_all() end
    if frame > 3700 and aya() ~= nil then set_phase("opening") end

  elseif phase == "opening" then
    if U32(0x8009D154) ~= 0 then set_phase("name") else tap(PAD.CROSS, 70) end

  elseif phase == "name" then
    if t < 30 then release_all()
    elseif t < 36 then press(PAD.START)
    elseif t < 60 then release(PAD.START)
    elseif t < 66 then press(PAD.CROSS)
    else release(PAD.CROSS) end
    if t > 70 and U32(0x8009D154) == 0 then set_phase("courtyard") end

  elseif phase == "courtyard" then
    local c, a = in_control()
    if c and a.z < -4000 then set_phase("lobby") else tap(PAD.CROSS, 70) end

  elseif phase == "lobby" then
    local a = aya()
    if a and a.z > -1000 and a.z < 4000 and a.y < 0 then set_phase("auditorium") else press(PAD.UP) end

  elseif phase == "auditorium" then
    if aya() == nil then set_phase("performance") else press(PAD.UP) end

  elseif phase == "performance" then
    local c = in_control()
    if c then set_phase("aisle") else tap(PAD.CROSS, 70) end

  elseif phase == "aisle" then
    -- A80002C8 = the Eve confrontation scene (dialogue): advance with Cross; elsewhere walk.
    -- (in_control() is false throughout this room's walk, so it cannot gate the walk.)
    if battle() then set_phase("battle")
    elseif wp > #waypoints then set_phase("battle")
    elseif walk_to(waypoints[wp][1], waypoints[wp][2], 60) then
      say(string.format('{"frame":%d,"waypoint":%d}', frame, wp)); wp = wp + 1
    end
    -- in A80002C8 keep walking AND tap Cross over the walk (the walk alone triggers the
    -- confrontation dialogue, which then waits for Cross; Cross alone never triggers it).
    if U32(0x8009D280) == 0xA80002C8 then
      if frame % 70 < 6 then press(PAD.CROSS) else release(PAD.CROSS) end
    end

  elseif phase == "battle" then
    if not battle() and mode() == 12 then dump_actors("battle_exit"); set_phase("post") else tap(PAD.CROSS, 48) end

  elseif phase == "post" then
    local c, a = in_control()
    if c and a and math.abs(a.x - 345) < 5 then set_phase("settle") else tap(PAD.CROSS, 70) end

  elseif phase == "settle" then
    release_all()
    if t == 90 then set_phase("d1") end

  elseif phase == "d1" then
    -- Later Day 1: per-room waypoint programs (ROOMS[token] = list of {x,z}), Cross
    -- tapped throughout for dialogue. Position read-only; pad only.
    local tok = U32(0x8009D280)
    if tok ~= d1_tok then visits[tok] = (visits[tok] or 0) + 1; d1_tok = tok; d1_wp = 1; d1_hold = 0; d1_t0 = frame; release_all(); walk_key = nil; probe = nil; local pr = room_prog(tok); unstick_on = (pr and pr.unstick) and true or false; detour = nil; if pr and pr.probe then gain = {} end; if pr and pr.preset then gain = { [PAD.UP] = {0,-60}, [PAD.DOWN] = {0,60}, [PAD.LEFT] = {60,0}, [PAD.RIGHT] = {-60,0} } end end
    if STOP_TOKEN and tok == STOP_TOKEN and frame - d1_t0 > STOP_AFTER then finish(); return end
    if STOP_STORY and story() >= STOP_STORY then stop_t = stop_t or frame; if frame - stop_t > STOP_AFTER then finish(); return end end
    if battle() then
      detour = nil; walk_key = nil; for _, k in ipairs(DIRS) do release(k) end   -- never carry a walk/detour key into a fight
      if frame % 48 < 6 then press(PAD.CROSS) else release(PAD.CROSS) end
    else
      local prog = room_prog(tok)
      local a = aya()
      if prog and a and prog[d1_wp] then
        if frame < d1_hold then
          release_all(); walk_key = nil
        elseif frame - d1_t0 > (prog.delay or 0) and story() >= (prog.story or 0) then
          local w = prog[d1_wp]
          if d1_wp ~= d1_wp_seen then d1_wp_seen = d1_wp; d1_wp_t0 = frame end
          local arrived = walk_to(w[1], w[2], w.tol or prog.tol or 60)
          if w.push and frame - d1_wp_t0 > w.push then arrived = true end   -- push into an NPC/obstacle for a fixed time
          if arrived then
            say(string.format('{"frame":%d,"d1wp":%d,"token":"%08X"}', frame, d1_wp, tok))
            if prog[d1_wp].wait then d1_hold = frame + prog[d1_wp].wait end
            d1_wp = d1_wp + 1
          end
        end
      end
      if frame % 70 < 6 then press(PAD.CROSS) else release(PAD.CROSS) end
      if a and frame % 600 == 0 then say(string.format('{"frame":%d,"aya":[%d,%d,%d],"tok":"%08X"}', frame, a.x, a.y, a.z, tok)) end
      if a and frame % 120 == 0 then say(string.format('{"frame":%d,"d1dbg":[%d,%d],"wp":%d,"flags":"%08X","B0CD8":"%08X","D1A0":"%08X","held":"%s"}', frame, a.x, a.z, d1_wp, a.flags, U32(0x800B0CD8), U32(0x8009D1A0), (function() local t = {} for b,_ in pairs(held) do t[#t+1] = tostring(b) end return table.concat(t, ",") end)())) end
    end
  end
end

-- The listener MUST be kept in a global: a discarded handle is garbage-collected,
-- which silently stops the callback (or crashes the emulator) after a few hundred frames.
-- No pcall wrapper: with one the run died with "stack overflow" at exactly frame 32737
-- (observed twice); without it the same walk ran past that frame.
PE_RETAIL_LISTENER = PCSX.Events.createEventListener("GPU::Vsync", on_vsync)

say("pe_retail_route_capture armed")
