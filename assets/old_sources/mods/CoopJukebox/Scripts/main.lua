-- CoopJukebox — Optional Custom Home Base Jukebox mod for Code Vein
-- Disabled by default. Drop any .mp3 / .wav / .wma files into Win64\Jukebox\ and interact
-- with the Home Base Jukebox to play your custom playlist with 3D spatial distance falloff.

local PLUGIN_DIR = "plugins\\"
local JB_DIR     = "Jukebox\\"
local JB_CMD     = PLUGIN_DIR .. "CoopNative.jbcmd"
local JB_STATE   = PLUGIN_DIR .. "CoopNative.jbstate"
local JB_INI     = JB_DIR .. "jukebox.ini"
local JB_LOG     = PLUGIN_DIR .. "CoopJukebox.log"

local cfg = {
    volume     = 40,    -- 0..100
    spatial_3d = true,  -- smooth distance falloff around the Home Base Jukebox
    shuffle    = false, -- random order vs alphabetical
    autoplay   = false, -- auto-start when entering Home Base
}

local tracks = {}
local curIdx = 0
local playing = false
local hooked = false
local jukeboxActor = nil
local lastSentVol = -1
local lastAutoplayActor = nil
local lastEndedCheck = 0
local tickCount = 0

local function log(msg)
    local f = io.open(JB_LOG, "a")
    if f then
        f:write(string.format("[%s] %s\n", os.date("%H:%M:%S"), tostring(msg)))
        f:close()
    end
end

local function trim(s)
    return (s:gsub("^%s+", ""):gsub("%s+$", ""))
end

local function ensureDefaults()
    os.execute('if not exist "Jukebox" mkdir "Jukebox"')
    local f = io.open(JB_INI, "r")
    if not f then
        f = io.open(JB_INI, "w")
        if f then
            f:write(
                "[Jukebox]\r\n" ..
                "; Volume for custom Home Base Jukebox music (0 to 100)\r\n" ..
                "volume = 40\r\n" ..
                "; 1 = 3D spatial falloff around the Jukebox, 0 = constant volume everywhere in Home Base\r\n" ..
                "spatial_3d = 1\r\n" ..
                "; 1 = shuffle playlist randomly, 0 = alphabetical order\r\n" ..
                "shuffle = 0\r\n" ..
                "; 1 = auto-start music when entering Home Base, 0 = only play when you interact with the Jukebox\r\n" ..
                "autoplay = 0\r\n"
            )
            f:close()
        end
    else
        f:close()
    end
end

local function loadConfig()
    ensureDefaults()
    local f = io.open(JB_INI, "r")
    if not f then return end
    for raw in f:lines() do
        local line = trim(raw)
        if line ~= "" and line:sub(1, 1) ~= ";" and line:sub(1, 1) ~= "#" and line:sub(1, 1) ~= "[" then
            local k, v = line:match("^([^=]+)=(.*)$")
            if k and v then
                k = trim(k):lower()
                v = trim(v):lower()
                if k == "volume" then
                    local n = tonumber(v)
                    if n then cfg.volume = math.max(0, math.min(100, math.floor(n))) end
                elseif k == "spatial_3d" then
                    cfg.spatial_3d = (v == "1" or v == "true" or v == "on" or v == "yes")
                elseif k == "shuffle" then
                    cfg.shuffle = (v == "1" or v == "true" or v == "on" or v == "yes")
                elseif k == "autoplay" then
                    cfg.autoplay = (v == "1" or v == "true" or v == "on" or v == "yes")
                end
            end
        end
    end
    f:close()
end

local function getAbsWin64Dir()
    local p = io.popen("cd")
    if not p then return "" end
    local dir = trim(p:read("*a") or "")
    p:close()
    if dir ~= "" and dir:sub(-1) ~= "\\" then dir = dir .. "\\" end
    return dir
end

local WIN64_DIR = getAbsWin64Dir()

local function scanTracks()
    loadConfig()
    local found = {}
    local p = io.popen('dir /b /a:-d "Jukebox" 2>nul')
    if p then
        for line in p:lines() do
            local fn = trim(line)
            local ext = fn:lower():match("(%.[^%.]+)$")
            if ext == ".mp3" or ext == ".wav" or ext == ".wma" then
                table.insert(found, fn)
            end
        end
        p:close()
    end
    table.sort(found, function(a, b) return a:lower() < b:lower() end)
    tracks = found
    return #tracks
end

local function sendCmd(cmd)
    local f = io.open(JB_CMD, "wb")
    if f then
        f:write(cmd .. "\n")
        f:close()
    end
end

local function isValidObj(o)
    if not o then return false end
    local ok, v = pcall(function() return o:IsValid() end)
    return ok and v == true
end

local function getActorLoc(actor)
    if not isValidObj(actor) then return nil end
    local ok, loc = pcall(function() return actor:K2_GetActorLocation() end)
    if ok and loc and loc.X ~= nil then
        return loc.X, loc.Y, loc.Z
    end
    return nil
end

local function getLocalPlayer()
    local ok, p = pcall(function() return FindFirstOf("BP_Player_C") end)
    if ok and isValidObj(p) then return p end
    return nil
end

local function computeVolumeMci()
    local base = math.floor(cfg.volume * 10) -- 0..1000
    if not cfg.spatial_3d or not isValidObj(jukeboxActor) then
        return base
    end
    local jx, jy, jz = getActorLoc(jukeboxActor)
    local pl = getLocalPlayer()
    local px, py, pz = getActorLoc(pl)
    if not jx or not px then return base end
    local dx, dy, dz = px - jx, py - jy, pz - jz
    local dist = math.sqrt(dx*dx + dy*dy + dz*dz)
    -- 0..300 cm: 100%; 300..2200 cm: smooth falloff down to 15%
    if dist <= 300.0 then return base end
    if dist >= 2200.0 then return math.floor(base * 0.15) end
    local t = (dist - 300.0) / (2200.0 - 300.0)
    local atten = 0.15 + 0.85 * ((1.0 - t) * (1.0 - t))
    return math.floor(base * atten)
end

local function silenceVanillaJukebox(actor)
    if not isValidObj(actor) then return end
    pcall(function()
        local ak = actor.Ak
        if isValidObj(ak) then
            pcall(function() ak:Stop() end)
            pcall(function()
                local evs = actor.StopEvents
                if evs then
                    local idx = (actor.PlayIndex or 0) + 1
                    local ev = evs[idx]
                    if isValidObj(ev) then
                        ak:PostAkEvent(ev, 0, nil, "")
                    end
                end
            end)
        end
    end)
end

local function stopCustom(reason)
    if playing then
        playing = false
        lastSentVol = -1
        sendCmd("stop")
        log("Stopped custom jukebox" .. (reason and (" (" .. reason .. ")") or ""))
    end
end

local function playNextCustom(actor)
    if isValidObj(actor) then jukeboxActor = actor end
    local n = scanTracks()
    if n == 0 then
        return false
    end
    if cfg.shuffle and n > 1 then
        local pick = math.random(1, n)
        if pick == curIdx then pick = (pick % n) + 1 end
        curIdx = pick
    else
        curIdx = (curIdx % n) + 1
    end
    local fn = tracks[curIdx]
    local fullPath = WIN64_DIR .. JB_DIR .. fn
    local vol = computeVolumeMci()
    lastSentVol = vol
    playing = true
    sendCmd(string.format("play %d|%s", vol, fullPath))
    log(string.format("Now playing (%d/%d): %s [vol=%d]", curIdx, n, fn, vol))
    return true
end

local function tryInstallHooks()
    if hooked then return true end
    local jb = nil
    pcall(function() jb = FindFirstOf("BP_FieldTrigger_Jukebox_C") end)
    if not isValidObj(jb) then return false end

    jukeboxActor = jb
    local okPlay = pcall(function()
        RegisterHook("/Game/Environment/Base01_Hideout/Blueprints/BP_FieldTrigger_JukeBox.BP_FieldTrigger_Jukebox_C:Play", function(self)
            local a = self and self:get() or nil
            if isValidObj(a) then jukeboxActor = a end
            local n = scanTracks()
            if n == 0 then return end
            -- Silence vanilla Wwise track right after Play runs, then start our custom track
            ExecuteWithDelay(40, function()
                silenceVanillaJukebox(jukeboxActor)
                playNextCustom(jukeboxActor)
            end)
        end)
    end)

    local okStop = pcall(function()
        RegisterHook("/Game/Environment/Base01_Hideout/Blueprints/BP_FieldTrigger_JukeBox.BP_FieldTrigger_Jukebox_C:Stop", function(self)
            stopCustom("jukebox Stop()")
        end)
    end)

    local okEnd = pcall(function()
        RegisterHook("/Game/Environment/Base01_Hideout/Blueprints/BP_FieldTrigger_JukeBox.BP_FieldTrigger_Jukebox_C:ReceiveEndPlay", function(self)
            jukeboxActor = nil
            stopCustom("left Home Base")
        end)
    end)

    if okPlay and okStop then
        hooked = true
        log("Hooked BP_FieldTrigger_Jukebox_C successfully (okEnd=" .. tostring(okEnd) .. ")")
        return true
    end
    return false
end

local function checkTrackEnded()
    local f = io.open(JB_STATE, "r")
    if not f then return false end
    local txt = f:read("*a") or ""
    f:close()
    return txt:find("ended=1", 1, true) ~= nil
end

-- Main lightweight loop (200 ms)
math.randomseed(os.time())
pcall(function() local f = io.open(JB_LOG, "w"); if f then f:close() end end)
ensureDefaults()
local initCount = scanTracks()
log(string.format("CoopJukebox started (%d custom track(s) found in %s%s)", initCount, WIN64_DIR, JB_DIR))

LoopAsync(200, function()
    tickCount = tickCount + 1

    if not hooked and (tickCount % 5 == 0) then
        tryInstallHooks()
    end

    -- Refresh current Home Base Jukebox actor when entering Home Base
    if not isValidObj(jukeboxActor) then
        if playing then
            stopCustom("jukebox actor unloaded")
        end
        if tickCount % 5 == 0 then
            local jb = nil
            pcall(function() jb = FindFirstOf("BP_FieldTrigger_Jukebox_C") end)
            if isValidObj(jb) then
                jukeboxActor = jb
                tryInstallHooks()
                if cfg.autoplay and lastAutoplayActor ~= jb then
                    lastAutoplayActor = jb
                    if scanTracks() > 0 then
                        ExecuteWithDelay(1200, function()
                            if isValidObj(jukeboxActor) and not playing then
                                silenceVanillaJukebox(jukeboxActor)
                                playNextCustom(jukeboxActor)
                            end
                        end)
                    end
                end
            end
        end
        return false
    end

    -- While playing: update 3D spatial volume, enforce bPlayed/cutscene stop, and auto-advance when track ends
    if playing then
        local stillPlayed = true
        pcall(function()
            if not cfg.autoplay and jukeboxActor.bPlayed == false then
                stillPlayed = false
            end
        end)
        if not stillPlayed then
            stopCustom("bPlayed=false")
            return false
        end

        local vol = computeVolumeMci()
        if math.abs(vol - lastSentVol) >= 12 then
            lastSentVol = vol
            sendCmd("vol " .. tostring(vol))
        end

        if tickCount - lastEndedCheck >= 4 then
            lastEndedCheck = tickCount
            if checkTrackEnded() then
                playNextCustom(jukeboxActor)
            end
        end
    end

    return false
end)

-- Optional Home Base quick-skip key: PageDown skips to next custom track while Jukebox is playing
pcall(function()
    RegisterKeyBind(Key.PAGE_DOWN, function()
        if isValidObj(jukeboxActor) and scanTracks() > 0 then
            ExecuteInGameThread(function()
                silenceVanillaJukebox(jukeboxActor)
                playNextCustom(jukeboxActor)
            end)
        end
    end)
end)
