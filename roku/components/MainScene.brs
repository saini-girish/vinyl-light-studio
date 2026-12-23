' Vinyl Light Studio — Now Playing scene
'
' Remote:
'   LEFT   Kitchen lights integration on/off   (POST /api/hue/toggle)
'   RIGHT  Bedroom lights integration on/off   (POST /api/bedroom/toggle)
'   OK     Standby; if already in standby, restore the last chosen vinyl scene
'   DOWN   Toggle "hide tracklist when an album's runtimes aren't all available"
'   REW/FF Move the highlighted track (display only, like clicking on the website)
'   *      Change the ESP32 address
'   BACK   Exit
'   PLAY/PAUSE Toggle the artwork-colour theme
'   REPLAY Theatre Mode: 12 full-height colour columns, press again to exit

' ---------- layout constants (1920x1080) ----------
function layoutConst() as object
    return {
        paneTop: 117, paneH: 903
        leftCenter: 538, leftTitleW: 940
        fullCenter: 960, fullTitleW: 1500
        cover: 460
        panelW: 807, panelH: 903, bodyTop: 92
        idle: "#dcccb7"
    }
end function

sub init()
    m.top.backgroundColor = "0x120F18FF"
    m.top.backgroundURI = ""
    m.reg = CreateObject("roRegistrySection", "VinylLightStudio")
    m.host = m.reg.Read("host")
    m.hideIncomplete = (m.reg.Read("hideIncomplete") = "1")
    m.themeActive = (m.reg.Read("lightTheme") = "1")
    m.lastVinyl = -1
    saved = m.reg.Read("lastVinyl")
    if saved <> "" then m.lastVinyl = saved.ToInt()

    m.status = invalid
    m.albums = {}
    m.coverVersion = "0"
    m.tracks = {}
    m.spotify = invalid
    m.queue = invalid
    m.connection = { ok: false, error: "", host: m.host }
    m.picks = {}
    m.busy = {}
    m.fonts = {}
    m.lastSig = ""
    m.currentFlatCount = 0
    m.currentIndex = -1
    m.attemptCount = 0
    m.wideTracklist = false
    m.theatreMode = false
    m.lastConnected = false
    m.disconnectedAt = 0
    m.connectionClock = CreateObject("roTimespan")

    for each id in ["bg", "themeBg", "themeShade", "topRule", "connLabel", "topLabel", "pills", "left", "coverShadow", "coverMask", "cover", "sourceLabel", "titleLabel", "artistLabel", "albumLabel", "measureLabel", "panel", "panelFill", "panelBorder", "panelRule", "panelTitle", "panelMeta", "trackClip", "trackContent", "colourBar", "toast", "toastFill", "toastBorder", "toastLabel", "toastTimer"]
        m[id] = m.top.findNode(id)
    end for

    m.topLabel.font = font(22, true)
    m.connLabel.font = font(20, false)
    m.sourceLabel.font = font(18, true)
    m.artistLabel.font = font(30, false)
    m.albumLabel.font = font(22, false)
    m.panelTitle.font = font(32, true)
    m.panelMeta.font = font(21, false)
    m.toastLabel.font = font(24, false)
    m.toastTimer.observeField("fire", "hideToast")

    buildColourBar()
    buildPills()

    m.poll = CreateObject("roSGNode", "PollTask")
    m.poll.observeField("status", "onStatus")
    m.poll.observeField("albums", "onAlbums")
    m.poll.observeField("tracklist", "onTracklist")
    m.poll.observeField("spotify", "onSpotify")
    m.poll.observeField("queue", "onQueue")
    m.poll.observeField("connection", "onConnection")
    m.poll.host = m.host
    m.poll.control = "run"

    m.top.setFocus(true)
    render()
    if m.host = ""
        showHostDialog()
    else
        showToast("Replay: Theatre Mode   ·   Left/Right: Hue   ·   Rewind/Forward: Power   ·   OK: Standby", 6)
    end if
end sub

' ---------- data from the poll task ----------
sub onStatus()
    m.status = m.poll.status
    if not m.status.hueTogglePending then m.busy.kitchenPower = false
    if not m.status.bedroomTogglePending then m.busy.bedroomPower = false
    sel = m.status.selectedIndex
    if sel >= 0 and sel <> m.lastVinyl
        m.lastVinyl = sel
        m.reg.Write("lastVinyl", sel.ToStr())
        m.reg.Flush()
    end if
    render()
end sub

sub onAlbums()
    a = m.poll.albums
    m.albums = a.map
    m.coverVersion = a.coverVersion
    render()
end sub

sub onTracklist()
    t = m.poll.tracklist
    m.tracks[t.index.ToStr()] = t.sides
    render()
end sub

sub onSpotify()
    m.spotify = m.poll.spotify
    render()
end sub

sub onQueue()
    m.queue = m.poll.queue
    render()
end sub

sub onConnection()
    prev = m.connection
    m.connection = m.poll.connection
    if m.connection.ok
        m.lastConnected = true
        m.disconnectedAt = 0
        m.attemptCount = 0
    else
        if m.disconnectedAt = 0 then m.disconnectedAt = m.connectionClock.TotalMilliseconds()
        m.attemptCount = m.attemptCount + 1
    end if
    render()
end sub

' ---------- remote ----------
function onKeyEvent(key as string, press as boolean) as boolean
    if not press then return false
    if key = "left"
        toggleRoom("kitchen")
        return true
    else if key = "right"
        toggleRoom("bedroom")
        return true
    else if key = "OK"
        standbyOrRestore()
        return true
    else if key = "down"
        m.hideIncomplete = not m.hideIncomplete
        if m.hideIncomplete then m.reg.Write("hideIncomplete", "1") else m.reg.Write("hideIncomplete", "0")
        m.reg.Flush()
        if m.hideIncomplete
            showToast("Hiding tracklists when runtimes are missing", 2.8)
        else
            showToast("Always showing tracklists", 2.8)
        end if
        render()
        return true
    else if key = "rewind"
        togglePhysicalPower("kitchen")
        return true
    else if key = "fastforward"
        togglePhysicalPower("bedroom")
        return true
    else if key = "replay"
        m.theatreMode = not m.theatreMode
        render()
        return true
    else if key = "options"
        showHostDialog()
        return true
    else if key = "up"
        m.wideTracklist = not m.wideTracklist
        if m.wideTracklist then showToast("Tracklist expanded", 2.5) else showToast("Tracklist beside cover", 2.5)
        render()
        return true
    else if key = "play" or key = "pause"
        m.themeActive = not m.themeActive
        if m.themeActive then m.reg.Write("lightTheme", "1") else m.reg.Write("lightTheme", "0")
        m.reg.Flush()
        render()
        if m.themeActive then showToast("Lighting-colour theme on", 2.5) else showToast("Purple theme restored", 2.5)
        return true
    end if
    return false
end function

sub toggleRoom(room as string)
    if not readyForCommand() then return
    if m.busy[room] = true or m.busy[room + "Power"] = true then return
    if room = "kitchen"
        nextOn = not m.status.hueEnabled
        path = "/api/hue/toggle?enabled="
        label = "Kitchen lights"
    else
        nextOn = not m.status.bedroomEnabled
        path = "/api/bedroom/toggle?enabled="
        label = "Bedroom lights"
    end if
    if nextOn
        path = path + "1"
        showToast(label + ": turning on…", 10)
    else
        path = path + "0"
        showToast(label + ": turning off…", 10)
    end if
    m.busy[room] = true
    sendCommand(room, path)
end sub

sub togglePhysicalPower(room as string)
    if not readyForCommand() then return
    kind = room + "Power"
    if m.busy[kind] = true or m.busy[room] = true then return
    if room = "kitchen"
        if not m.status.hueConfigured then
            showToast("Kitchen Hue lights are not configured", 3)
            return
        end if
        turnOff = not m.status.huePowerOff
        path = "/api/hue/power?off="
        label = "Kitchen"
    else
        if not m.status.bedroomConfigured then
            showToast("Bedroom Hue lights are not configured", 3)
            return
        end if
        turnOff = not m.status.bedroomPowerOff
        path = "/api/bedroom/power?off="
        label = "Bedroom"
    end if
    if turnOff then path = path + "1" else path = path + "0"
    m.busy[kind] = true
    if turnOff then showToast(label + " lights: powering off…", 10) else showToast(label + " lights: restoring scene…", 10)
    sendCommand(kind, path)
end sub

sub standbyOrRestore()
    if not readyForCommand() then return
    if m.busy.scene = true then return
    if m.status.selectedIndex >= 0
        m.busy.scene = true
        showToast("Standby", 10)
        sendCommand("standby", "/api/clear")
        return
    end if
    idx = restoreTarget()
    if idx < 0
        showToast("No vinyl scene to restore yet — choose one on the website or with NFC", 4)
        return
    end if
    m.busy.scene = true
    name = "last vinyl scene"
    a = m.albums[idx.ToStr()]
    if a <> invalid then name = a.title
    showToast("Restoring " + name + "…", 10)
    sendCommand("restore", "/api/select?index=" + idx.ToStr())
end sub

function restoreTarget() as integer
    candidates = [m.status.lastChosenAlbumIndex, m.lastVinyl]
    for each idx in candidates
        if idx >= 0
            if m.albums.Count() = 0 or m.albums.DoesExist(idx.ToStr()) then return idx
        end if
    end for
    return -1
end function

function readyForCommand() as boolean
    if m.host = ""
        showHostDialog()
        return false
    end if
    if m.status = invalid or not connectionUsable()
        showToast("Can't reach Vinyl Light Studio at " + m.host, 3)
        return false
    end if
    return true
end function

function connectionUsable() as boolean
    return m.connection.ok or (m.lastConnected and m.disconnectedAt > 0 and m.connectionClock.TotalMilliseconds() - m.disconnectedAt < 30000)
end function

sub sendCommand(kind as string, path as string)
    t = CreateObject("roSGNode", "CommandTask")
    t.kind = kind
    t.url = "http://" + m.host + path
    t.observeField("result", "onCommandResult")
    if m.commandTasks = invalid then m.commandTasks = {}
    m.commandTasks[kind] = t
    t.control = "run"
end sub

sub onCommandResult(event as object)
    r = event.getData()
    kind = r.kind
    if kind = "kitchen" or kind = "bedroom" or kind = "kitchenPower" or kind = "bedroomPower"
        m.busy[kind] = false
    else
        m.busy.scene = false
    end if
    if m.commandTasks <> invalid then m.commandTasks.Delete(kind)

    if not r.ok
        msg = r.error
        if msg = invalid then msg = "No response"
        if Instr(1, msg, "HTTP -1") > 0 or Instr(1, msg, "HTTP-1") > 0
            msg = "Hue bridge unreachable (HTTP -1). Check the configured Hue bridge."
        else if Len(msg) > 80
            msg = Left(msg, 77) + "..."
        end if
        showToast(msg, 5)
        m.poll.poke = true
        return
    end if

    if (kind = "kitchen" or kind = "bedroom" or kind = "kitchenPower" or kind = "bedroomPower") and vlsBoolOf(r.data.pending)
        if kind = "kitchenPower" or kind = "bedroomPower" then m.busy[kind] = true
        if kind = "kitchen" then showToast("Kitchen Hue command queued; applying shortly…", 3)
        if kind = "bedroom" then showToast("Bedroom Hue command queued; applying shortly…", 3)
        if kind = "kitchenPower" then showToast("Kitchen physical power queued…", 3)
        if kind = "bedroomPower" then showToast("Bedroom physical power queued…", 3)
        m.poll.poke = true
        return
    end if

    ' Apply the ESP32's answer straight away; the next poll confirms it.
    st = m.status
    if kind = "kitchen"
        if vlsBoolOf(r.data.hueEnabled) then st.hueEnabled = true else st.hueEnabled = false
        if st.hueEnabled then showToast("Kitchen lights on", 2.5) else showToast("Kitchen lights off", 2.5)
    else if kind = "bedroom"
        if vlsBoolOf(r.data.bedroomEnabled) then st.bedroomEnabled = true else st.bedroomEnabled = false
        if st.bedroomEnabled then showToast("Bedroom lights on", 2.5) else showToast("Bedroom lights off", 2.5)
    else if kind = "kitchenPower"
        st.huePowerOff = vlsBoolOf(r.data.huePowerOff)
    else if kind = "bedroomPower"
        st.bedroomPowerOff = vlsBoolOf(r.data.bedroomPowerOff)
    else if kind = "standby"
        st.selectedIndex = -1
        st.spotifyStandby = true
        showToast("Standby", 2.5)
    else if kind = "restore"
        idx = r.data.selectedIndex
        if idx <> invalid then st.selectedIndex = idx
        st.spotifyStandby = false
        showToast("Vinyl scene restored", 2.5)
    end if
    m.status = st
    render()
    m.poll.poke = true
end sub

function vlsBoolOf(v as dynamic) as boolean
    t = type(v)
    if t = "roBoolean" or t = "Boolean" then return v
    return false
end function

sub moveHighlight(forward as boolean)
    if m.currentIndex < 0 or m.currentFlatCount = 0 then return
    key = m.currentIndex.ToStr()
    trackPos = -1
    if m.picks.DoesExist(key) then trackPos = m.picks[key]
    if forward
        if trackPos < 0 then trackPos = 0 else trackPos = trackPos + 1
    else
        if trackPos <= 0 then trackPos = 0 else trackPos = trackPos - 1
    end if
    if trackPos > m.currentFlatCount - 1 then trackPos = m.currentFlatCount - 1
    m.picks[key] = trackPos
    render()
end sub

' ---------- ESP32 address ----------
sub showHostDialog()
    dlg = CreateObject("roSGNode", "StandardKeyboardDialog")
    m.legacyDialog = false
    if dlg = invalid
        dlg = CreateObject("roSGNode", "KeyboardDialog")
        m.legacyDialog = true
    end if
    dlg.title = "Vinyl Light Studio address"
    msg = "Enter the ESP32's IP address on your network (it's printed in the Serial Monitor as http://…). Example: 192.168.0.50"
    if m.legacyDialog then dlg.message = msg else dlg.message = [msg]
    if m.host <> "" then dlg.text = m.host else dlg.text = "192.168.0."
    dlg.buttons = ["Save", "Cancel"]
    dlg.observeField("buttonSelected", "onHostDialogButton")
    m.hostDialog = dlg
    m.top.dialog = dlg
end sub

sub onHostDialogButton()
    dlg = m.hostDialog
    if dlg.buttonSelected = 0
        host = cleanHost(dlg.text)
        if host <> ""
            m.host = host
            m.reg.Write("host", host)
            m.reg.Flush()
            m.status = invalid
            m.albums = {}
            m.tracks = {}
            m.spotify = invalid
            m.queue = invalid
            m.connection = { ok: false, error: "", host: host }
            m.poll.host = host
            m.attemptCount = 0
            m.lastConnected = false
            m.disconnectedAt = 0
            showToast("Saved. Trying http://" + host + "/api/status …", 5)
        end if
    end if
    dlg.close = true
    m.top.setFocus(true)
    render()
end sub

function cleanHost(text as string) as string
    h = text.Trim()
    h = h.Replace("http://", "").Replace("https://", "")
    while Len(h) > 0 and Right(h, 1) = "/"
        h = Left(h, Len(h) - 1)
    end while
    return h
end function

' ---------- model ----------
function buildModel() as object
    md = {
        kind: "connecting", source: "", title: "", artist: "", albumLine: "", coverUri: "", showCover: false
        showPanel: false, panelTitle: "", panelMeta: "", sections: [], emptyText: "", highlight: -1, hasSub: false
        colors: idleColours(), connText: "", connOk: false, kitchen: false, bedroom: false, roomsKnown: false
    }
    if m.host = ""
        md.title = "Set up Vinyl Light Studio"
        md.artist = "Press * on the remote to enter the ESP32's address"
        return md
    end if
    usable = connectionUsable()
    if usable
        md.connOk = true
        md.connText = "VINYL LIGHT STUDIO  ·  " + m.host
    else
        md.connText = "NOT CONNECTED  ·  " + m.host
    end if
    if m.status = invalid or not usable
        md.title = "Connecting to Vinyl Light Studio"
        if m.connection.error <> "" and m.connection.error <> invalid
            md.artist = m.connection.error
            if m.attemptCount > 0 then md.artist = md.artist + "  (attempt " + m.attemptCount.ToStr() + ")"
            md.artist = md.artist + "  ·  Open http://" + m.host + " on your phone to verify the ESP32 is reachable"
        else
            cnt = ""
            if m.attemptCount > 0 then cnt = "  (attempt " + m.attemptCount.ToStr() + ")"
            md.artist = "http://" + m.host + cnt + "  —  press * to change the address"
        end if
        return md
    end if
    st = m.status
    md.roomsKnown = true
    md.kitchen = st.hueEnabled and not st.huePowerOff
    md.bedroom = st.bedroomEnabled and not st.bedroomPowerOff
    m.currentIndex = -1
    m.currentFlatCount = 0

    sel = st.selectedIndex
    if sel >= 0
        buildVinyl(md, sel)
    else if not vlsBoolOf(st.spotifyStandby) and m.spotify <> invalid and m.spotify.title <> ""
        buildSpotify(md)
    else
        buildStandby(md)
    end if
    return md
end function

sub buildVinyl(md as object, sel as integer)
    md.kind = "vinyl"
    md.source = "VINYL RECORD"
    key = sel.ToStr()
    album = m.albums[key]
    if album = invalid
        md.title = "Loading album…"
        return
    end if
    md.title = album.title
    md.artist = album.artist
    md.showCover = true
    md.coverUri = "http://" + m.host + "/covers/" + key + ".jpg?v=" + m.coverVersion
    md.colors = albumColours(album)
    md.panelTitle = "Record tracklist"

    sides = m.tracks[key]
    if sides = invalid
        ' Not loaded yet: keep the panel hidden when hiding is on to avoid a flash.
        md.showPanel = not m.hideIncomplete
        md.emptyText = "Loading tracklist…"
        return
    end if
    total = 0
    complete = true
    for each s in sides
        for each t in s.songs
            total = total + 1
            if t.durationSec < 1 then complete = false
        end for
    end for
    if total = 0 then complete = false
    md.showPanel = not (m.hideIncomplete and not complete)

    if sides.Count() = 1 then md.panelMeta = "1 side" else md.panelMeta = sides.Count().ToStr() + " sides"
    if total = 0
        md.emptyText = "No tracklist saved for this album yet. Add sides and songs in Configure → Album editor → Vinyl sides & tracklist."
        return
    end if
    m.currentIndex = sel
    m.currentFlatCount = total
    pick = -1
    if m.picks.DoesExist(key) then pick = m.picks[key]
    if pick >= total then pick = total - 1
    md.highlight = pick
    for each s in sides
        rows = []
        n = 1
        for each t in s.songs
            title = t.title
            if title = "" then title = "Untitled"
            dur = ""
            if t.durationSec > 0 then dur = timeText(t.durationSec)
            rows.Push({ num: n.ToStr(), title: title, sub: "", dur: dur })
            n = n + 1
        end for
        md.sections.Push({ name: s.name, rows: rows })
    end for
end sub

sub buildSpotify(md as object)
    sp = m.spotify
    md.kind = "spotify"
    md.source = "SPOTIFY"
    ' Big title is the SONG name; artist underneath; album as a small third line
    ' (matches the website's Now Playing layout).
    md.title = sp.title
    md.artist = sp.artist
    md.albumLine = sp.album
    if Left(sp.artworkUrl, 8) = "https://"
        md.coverUri = sp.artworkUrl
        md.showCover = true
    end if
    ' The ESP32 extracts its own palette from the cover on-device, independent
    ' of any screen being open (SpotifyColors.h). Prefer that; fall back to a
    ' matching library album only for a track it hasn't been computed for yet.
    if sp.colors.Count() = 7 and sp.hueColors.Count() = 2 and sp.bedroomColors.Count() = 3
        live = []
        live.Append(sp.colors)
        live.Append(sp.hueColors)
        live.Append(sp.bedroomColors)
        md.colors = live
    else
        match = findSpotifyAlbum(sp)
        if match <> invalid then md.colors = albumColours(match)
    end if
    md.panelTitle = "Up next"
    md.hasSub = true
    items = []
    message = "Waiting for Spotify's queue…"
    if m.queue <> invalid
        items = m.queue.queue
        message = m.queue.message
        if message = "" then message = "No upcoming tracks returned by Spotify."
    end if
    complete = items.Count() > 0
    for each t in items
        if t.durationMs <= 0 then complete = false
    end for
    md.showPanel = not (m.hideIncomplete and not complete)
    if items.Count() > 0 then md.panelMeta = items.Count().ToStr() + " queued"
    if items.Count() = 0
        md.emptyText = message
        return
    end if
    rows = []
    n = 1
    for each t in items
        dur = ""
        if t.durationMs > 0 then dur = timeText(Int(t.durationMs / 1000))
        rows.Push({ num: n.ToStr(), title: t.title, sub: t.artist, dur: dur })
        n = n + 1
    end for
    md.sections.Push({ name: "", rows: rows })
end sub

sub buildStandby(md as object)
    md.kind = "standby"
    md.source = "STANDBY"
    md.title = "Standby"
    idx = restoreTarget()
    if idx >= 0 and m.albums[idx.ToStr()] <> invalid
        md.artist = "Press OK to bring back " + m.albums[idx.ToStr()].title
    else
        md.artist = "Place a record or choose a vinyl on the website"
    end if
end sub

function findSpotifyAlbum(sp as object) as dynamic
    if sp.album = "" then return invalid
    wantAlbum = norm(sp.album)
    wantArtist = norm(sp.artist)
    for each k in m.albums
        a = m.albums[k]
        if norm(a.title) = wantAlbum and Instr(1, wantArtist, norm(a.artist)) > 0 then return a
    end for
    return invalid
end function

function norm(s as string) as string
    if m.normRe = invalid then m.normRe = CreateObject("roRegex", "[^a-z0-9]", "")
    return m.normRe.ReplaceAll(LCase(s), "")
end function

function timeText(sec as integer) as string
    mins = Int(sec / 60)
    s = sec - mins * 60
    secs = s.ToStr()
    if s < 10 then secs = "0" + secs
    return mins.ToStr() + ":" + secs
end function

function idleColours() as object
    out = []
    for i = 0 to 11
        out.Push(layoutConst().idle)
    end for
    return out
end function

function albumColours(a as object) as object
    nano = a.colors
    if nano.Count() <> 7
        nano = []
        for i = 0 to 6
            nano.Push(layoutConst().idle)
        end for
    end if
    kitchen = a.hueColors
    if kitchen.Count() <> 2 then kitchen = [nano[3], nano[1]]
    bedroom = a.bedroomColors
    if bedroom.Count() <> 3 then bedroom = [nano[2], nano[4], nano[1]]
    out = []
    out.Append(nano)
    out.Append(kitchen)
    out.Append(bedroom)
    return out
end function

' ---------- rendering ----------
sub render()
    md = buildModel()
    sig = FormatJson(md)
    if m.hideIncomplete then sig = sig + "H"
    if m.wideTracklist and md.showPanel then sig = sig + "W"
    if m.themeActive then sig = sig + "T"
    if m.theatreMode then sig = sig + "R"
    if sig = m.lastSig then return
    m.lastSig = sig
    applyModel(md)
end sub

sub applyModel(md as object)
    lay = layoutConst()
    applyTheme(md)
    m.connLabel.text = md.connText
    if md.connOk
        if m.themeActive then m.connLabel.color = "0xE7ECECFF" else m.connLabel.color = "0x8E7FA0FF"
    else
        m.connLabel.color = "0xE8A86AFF"
    end if
    updatePills(md)

    m.sourceLabel.text = md.source
    m.artistLabel.text = md.artist
    if md.showCover
        if m.cover.uri <> md.coverUri then m.cover.uri = md.coverUri
    end if

    wide = m.wideTracklist and md.showPanel
    m.panel.visible = md.showPanel
    if md.showPanel
        if wide
            m.panel.translation = [48, 271]
            m.panelFill.width = 1824 : m.panelBorder.width = 1824
            m.panelFill.height = 749 : m.panelBorder.height = 749
            m.panelRule.width = 1822
            m.panelTitle.width = 1400
            m.panelMeta.translation = [1580, 0]
            layoutTop(md)
        else
            m.panel.translation = [1068, 117]
            m.panelFill.width = 807 : m.panelBorder.width = 807
            m.panelFill.height = 903 : m.panelBorder.height = 903
            m.panelRule.width = 805
            m.panelTitle.width = 560
            m.panelMeta.translation = [573, 0]
            layoutLeft(md, lay.leftCenter, lay.leftTitleW)
        end if
        m.panelTitle.text = md.panelTitle
        m.panelMeta.text = md.panelMeta
        renderTracks(md)
    else
        layoutLeft(md, lay.fullCenter, lay.fullTitleW)
    end if

    for i = 0 to 11
        m.bars[i].color = hexColour(md.colors[i])
    end for
    applyTheatreMode()
end sub

' One press turns the existing 12 swatches into full-screen columns. The
' second press restores all content and the 36-pixel bottom strip.
sub applyTheatreMode()
    m.connLabel.visible = not m.theatreMode
    m.topLabel.visible = not m.theatreMode
    m.topRule.visible = not m.theatreMode
    m.pills.visible = not m.theatreMode
    m.left.visible = not m.theatreMode
    if m.theatreMode then m.panel.visible = false
    if m.theatreMode then m.toast.visible = false
    if m.theatreMode
        m.colourBar.translation = [0, 0]
    else
        m.colourBar.translation = [0, 1044]
    end if
    gap = 6
    w = (1920 - gap * 11) / 12
    for i = 0 to 11
        if m.theatreMode
            m.bars[i].translation = [i * 160, 0]
            m.bars[i].width = 160
            m.bars[i].height = 1080
        else
            x0 = Int(i * (w + gap) + 0.5)
            x1 = Int(i * (w + gap) + w + 0.5)
            if i = 11 then x1 = 1920
            m.bars[i].translation = [x0, 0]
            m.bars[i].width = x1 - x0
            m.bars[i].height = 36
        end if
    end for
end sub

' A fully opaque artwork colour sits behind a dark neutral wash. The wash
' keeps white text legible while removing the purple background and panels.
sub applyTheme(md as object)
    m.bg.visible = not m.themeActive
    m.themeBg.visible = m.themeActive
    m.themeShade.visible = m.themeActive
    if m.themeActive
        m.themeBg.color = hexColour(md.colors[3])
        m.panelFill.blendColor = "0x11191DEB"
        m.panelBorder.blendColor = hexColour(md.colors[1])
        m.panelRule.color = "0xBAC2C7A0"
        m.topRule.color = "0xBAC2C760"
        m.topLabel.color = "0xF4F6F6FF"
        m.sourceLabel.color = hexColour(md.colors[2])
        m.titleLabel.color = "0xFFFFFFFF"
        m.artistLabel.color = "0xE6EAEAFF"
        m.albumLabel.color = "0xC5CCCCFF"
        m.panelTitle.color = "0xFFFFFFFF"
        m.panelMeta.color = "0xC5CCCCFF"
        m.coverShadow.blendColor = "0x151B20FF"
        m.toastFill.blendColor = "0x162026F2"
        m.toastBorder.blendColor = hexColour(md.colors[1])
        m.toastLabel.color = "0xFFFFFFFF"
    else
        m.panelFill.blendColor = "0x211B2BC0"
        m.panelBorder.blendColor = "0x594A6CFF"
        m.panelRule.color = "0xFFFFFF18"
        m.topRule.color = "0xFFFFFF16"
        m.topLabel.color = "0xD8C4F3FF"
        m.sourceLabel.color = "0xBEA4D6FF"
        m.titleLabel.color = "0xFAF4FFFF"
        m.artistLabel.color = "0xC9BCD6FF"
        m.albumLabel.color = "0x9E8FB0FF"
        m.panelTitle.color = "0xFAF4FFFF"
        m.panelMeta.color = "0xA898B8FF"
        m.coverShadow.blendColor = "0xFFFFFFFF"
        m.toastFill.blendColor = "0x2B2236F2"
        m.toastBorder.blendColor = "0x805CA2FF"
        m.toastLabel.color = "0xFAF4FFFF"
    end if
end sub

sub layoutTop(md as object)
    m.coverMask.visible = false : m.coverShadow.visible = false
    m.sourceLabel.width = 1700 : m.sourceLabel.translation = [110, 95]
    m.titleLabel.font = font(55, true)
    m.titleLabel.width = 1750 : m.titleLabel.height = 72
    m.titleLabel.text = md.title : m.titleLabel.translation = [85, 128]
    m.artistLabel.width = 1700 : m.artistLabel.translation = [110, 205]
    m.albumLabel.visible = md.albumLine <> ""
    if m.albumLabel.visible
        m.albumLabel.text = md.albumLine
        m.albumLabel.width = 1700 : m.albumLabel.translation = [110, 237]
    end if
end sub

sub layoutLeft(md as object, centerX as integer, titleW as integer)
    lay = layoutConst()
    ' Pick the largest title size that fits on two lines.
    sizes = [64, 56, 48, 42]
    chosen = 42
    lines = 2
    for each s in sizes
        m.measureLabel.font = font(s, true)
        m.measureLabel.text = md.title
        w = m.measureLabel.boundingRect().width
        need = Int(w * 1.06 / titleW) + 1
        if need <= 2
            chosen = s
            lines = need
            exit for
        end if
    end for
    lineH = Int(chosen * 1.16)
    titleH = lines * lineH

    hasAlbum = md.albumLine <> ""
    albumH = 0
    if hasAlbum then albumH = 32
    coverS = lay.cover
    total = 24 + 14 + titleH + 12 + 40 + albumH
    if md.showCover then total = total + coverS + 24
    y = lay.paneTop + Int((lay.paneH - total) / 2)

    m.coverMask.visible = md.showCover
    m.coverShadow.visible = md.showCover
    if md.showCover
        x = centerX - Int(coverS / 2)
        m.coverMask.translation = [x, y]
        m.coverShadow.translation = [x - 80, y - 58]
        y = y + coverS + 24
    end if
    m.sourceLabel.width = titleW
    m.sourceLabel.translation = [centerX - Int(titleW / 2), y]
    y = y + 24 + 14
    m.titleLabel.font = font(chosen, true)
    m.titleLabel.width = titleW
    m.titleLabel.height = titleH
    m.titleLabel.text = md.title
    m.titleLabel.translation = [centerX - Int(titleW / 2), y]
    y = y + titleH + 12
    m.artistLabel.width = titleW
    m.artistLabel.translation = [centerX - Int(titleW / 2), y]
    m.albumLabel.visible = hasAlbum
    if hasAlbum
        y = y + 40
        m.albumLabel.text = md.albumLine
        m.albumLabel.width = titleW
        m.albumLabel.translation = [centerX - Int(titleW / 2), y]
    end if
end sub

function rowHeightFor(rowH as integer, hasSub as boolean) as integer
    if hasSub then return Int(rowH * 1.32)
    return rowH
end function

function sectionHeight(sec as object, rowH as integer, hasSub as boolean) as integer
    h = sec.rows.Count() * rowHeightFor(rowH, hasSub)
    if sec.name <> "" then h = h + Int(rowH * 0.9)
    return h
end function

function totalHeight(secs as object, cols as integer, rowH as integer, hasSub as boolean) as integer
    gap = Int(rowH * 0.35)
    t = 0
    if cols = 1
        for i = 0 to secs.Count() - 1
            t = t + sectionHeight(secs[i], rowH, hasSub)
            if i > 0 then t = t + gap
        end for
    else
        i = 0
        while i < secs.Count()
            h = sectionHeight(secs[i], rowH, hasSub)
            if i + 1 < secs.Count()
                h2 = sectionHeight(secs[i + 1], rowH, hasSub)
                if h2 > h then h = h2
            end if
            if i > 0 then t = t + gap
            t = t + h
            i = i + 2
        end while
    end if
    return t
end function

sub renderTracks(md as object)
    lay = layoutConst()
    if m.wideTracklist then lay.panelW = 1824 : lay.panelH = 749
    c = m.trackContent
    c.removeChildrenIndex(c.getChildCount(), 0)
    c.translation = [0, 0]
    bodyH = lay.panelH - lay.bodyTop - 18
    bodyW = lay.panelW - 48
    m.trackClip.clippingRect = [0, 0, lay.panelW, bodyH]

    secs = md.sections
    if secs.Count() = 0
        emptyColor = "0xAC9DBDFF"
        if m.themeActive then emptyColor = "0xC8D2D2FF"
        lbl = makeLabel(c, md.emptyText, 24, false, emptyColor, 34, 18, bodyW - 20, 0, "left")
        lbl.wrap = true
        lbl.lineSpacing = 6
        return
    end if

    ' Four or more sides use the website's two-column A|B / C|D layout.
    startCols = 1
    if secs.Count() >= 4 then startCols = 2
    chosenCols = startCols
    chosenRow = 38
    found = false
    for cols = startCols to 2
        if cols = 2 and secs.Count() < 2 then exit for
        for rowH = 58 to 38 step -2
            if totalHeight(secs, cols, rowH, md.hasSub) <= bodyH
                chosenCols = cols
                chosenRow = rowH
                found = true
                exit for
            end if
        end for
        if found then exit for
    end for
    if not found and secs.Count() >= 2
        if totalHeight(secs, 2, 38, md.hasSub) < totalHeight(secs, startCols, 38, md.hasSub) then chosenCols = 2
    end if

    cols = chosenCols
    rowH = chosenRow
    rh = rowHeightFor(rowH, md.hasSub)
    headerH = Int(rowH * 0.9)
    gap = Int(rowH * 0.35)
    colGap = 22
    colW = Int((bodyW - colGap * (cols - 1)) / cols)
    fontS = Int(rowH * 0.42)
    if cols = 2 then fontS = fontS - 1
    if fontS < 17 then fontS = 17
    smallS = fontS - 3
    if smallS < 15 then smallS = 15
    headS = Int(rowH * 0.3)
    if headS < 15 then headS = 15
    numW = 40
    if cols = 2 then numW = 30
    durW = 84
    headerColor = "0xB399CCFF"
    numberColor = "0x9C8FADFF"
    titleColor = "0xF0E8F7FF"
    subColor = "0xAC9DBDFF"
    durationColor = "0xB7A9C6FF"
    if m.themeActive
        headerColor = "0xD7E0E0FF"
        numberColor = "0xB5C0C0FF"
        titleColor = "0xFFFFFFFF"
        subColor = "0xC8D2D2FF"
        durationColor = "0xCDD6D6FF"
    end if

    flat = 0
    highlightY = -1
    y = 0
    rowTop = 0
    for i = 0 to secs.Count() - 1
        sec = secs[i]
        if cols = 1
            x = 24
            if i > 0 then y = y + gap
            sy = y
        else
            x = 24 + (i mod 2) * (colW + colGap)
            if (i mod 2) = 0
                if i > 0
                    prevH = sectionHeight(secs[i - 2], rowH, md.hasSub)
                    prevH2 = sectionHeight(secs[i - 1], rowH, md.hasSub)
                    if prevH2 > prevH then prevH = prevH2
                    rowTop = rowTop + prevH + gap
                end if
            end if
            sy = rowTop
        end if
        if sec.name <> ""
            makeLabel(c, UCase(sec.name), headS, true, headerColor, x + 10, sy + Int(headerH * 0.2), colW - 20, Int(headerH * 0.7), "left")
            sy = sy + headerH
        end if
        for each row in sec.rows
            if md.highlight >= 0 and flat = md.highlight
                hf = c.createChild("Poster")
                hf.uri = "pkg:/images/round_fill_sm.9.png"
                if m.themeActive then hf.blendColor = "0x29383BFF" else hf.blendColor = "0x49345BFF"
                hf.translation = [x, sy + 2]
                hf.width = colW
                hf.height = rh - 4
                hb = c.createChild("Poster")
                hb.uri = "pkg:/images/round_border_sm.9.png"
                if m.themeActive then hb.blendColor = hexColour(md.colors[2]) else hb.blendColor = "0x805CA2FF"
                hb.translation = [x, sy + 2]
                hb.width = colW
                hb.height = rh - 4
                highlightY = sy
            end if
            makeLabel(c, row.num, smallS, false, numberColor, x + 10, sy, numW, rh, "center")
            titleX = x + 14 + numW
            titleW = colW - (titleX - x) - durW - 12
            if row.sub <> ""
                makeLabel(c, row.title, fontS, true, titleColor, titleX, sy + Int(rh * 0.1), titleW, Int(rh * 0.48), "left")
                makeLabel(c, row.sub, smallS, false, subColor, titleX, sy + Int(rh * 0.52), titleW, Int(rh * 0.38), "left")
            else
                makeLabel(c, row.title, fontS, true, titleColor, titleX, sy, titleW, rh, "left")
            end if
            makeLabel(c, row.dur, smallS, false, durationColor, x + colW - durW - 14, sy, durW, rh, "right")
            sy = sy + rh
            flat = flat + 1
        end for
        if cols = 1 then y = sy
    end for

    ' If everything can't fit even at the smallest size, scroll to keep the
    ' highlighted track in view.
    total = totalHeight(secs, cols, rowH, md.hasSub)
    if total > bodyH and highlightY >= 0
        offset = highlightY + Int(rh / 2) - Int(bodyH / 2)
        if offset < 0 then offset = 0
        if offset > total - bodyH then offset = total - bodyH
        c.translation = [0, -offset]
    end if
end sub

' ---------- pieces ----------
sub buildColourBar()
    m.bars = []
    gap = 6
    w = (1920 - gap * 11) / 12
    for i = 0 to 11
        r = m.colourBar.createChild("Rectangle")
        x0 = Int(i * (w + gap) + 0.5)
        x1 = Int(i * (w + gap) + w + 0.5)
        if i = 11 then x1 = 1920
        r.translation = [x0, 0]
        r.width = x1 - x0
        r.height = 36
        r.color = hexColour(layoutConst().idle)
        m.bars.Push(r)
    end for
end sub

sub buildPills()
    m.pillNodes = {}
    names = ["kitchen", "bedroom"]
    labels = ["Kitchen", "Bedroom"]
    x = 1920 - 48 - 2 * 168 - 14
    for i = 0 to 1
        g = m.pills.createChild("Group")
        g.translation = [x + i * (168 + 14), 15]
        fill = g.createChild("Poster")
        fill.uri = "pkg:/images/round_fill_sm.9.png"
        fill.width = 168
        fill.height = 42
        border = g.createChild("Poster")
        border.uri = "pkg:/images/round_border_sm.9.png"
        border.width = 168
        border.height = 42
        dot = g.createChild("Poster")
        dot.uri = "pkg:/images/dot.png"
        dot.width = 14
        dot.height = 14
        dot.translation = [20, 14]
        lbl = makeLabel(g, labels[i], 20, true, "0xFAF4FFFF", 44, 0, 112, 42, "left")
        m.pillNodes[names[i]] = { group: g, fill: fill, border: border, dot: dot, label: lbl }
    end for
end sub

sub updatePills(md as object)
    m.pills.visible = md.roomsKnown
    states = { kitchen: md.kitchen, bedroom: md.bedroom }
    for each k in states
        p = m.pillNodes[k]
        if states[k]
            if m.themeActive then p.fill.blendColor = "0x28363BFF" else p.fill.blendColor = "0x49345BFF"
            if m.themeActive then p.border.blendColor = hexColour(md.colors[3]) else p.border.blendColor = "0x805CA2FF"
            p.dot.blendColor = "0xF2C46BFF"
            p.label.color = "0xFAF4FFFF"
        else
            if m.themeActive
                p.fill.blendColor = "0x141D21CC"
                p.border.blendColor = "0x536067FF"
                p.dot.blendColor = "0x677479FF"
                p.label.color = "0xB2BDBFFF"
            else
                p.fill.blendColor = "0x1C1726CC"
                p.border.blendColor = "0x3A3046FF"
                p.dot.blendColor = "0x564A63FF"
                p.label.color = "0x8E7FA0FF"
            end if
        end if
    end for
end sub

sub showToast(text as string, seconds as float)
    if m.theatreMode then return
    m.measureLabel.font = font(24, false)
    m.measureLabel.text = text
    w = Int(m.measureLabel.boundingRect().width) + 64
    if w > 1700 then w = 1700
    h = 58
    x = Int((1920 - w) / 2)
    y = 1044 - h - 28
    m.toast.translation = [x, y]
    m.toastFill.width = w
    m.toastFill.height = h
    m.toastBorder.width = w
    m.toastBorder.height = h
    m.toastLabel.width = w
    m.toastLabel.height = h
    m.toastLabel.text = text
    m.toast.visible = true
    m.toastTimer.control = "stop"
    m.toastTimer.duration = seconds
    m.toastTimer.control = "start"
end sub

sub hideToast()
    m.toast.visible = false
end sub

function makeLabel(parent as object, text as string, size as integer, bold as boolean, color as string, x as integer, y as integer, w as integer, h as integer, align as string) as object
    lbl = parent.createChild("Label")
    lbl.font = font(size, bold)
    lbl.color = color
    lbl.text = text
    lbl.translation = [x, y]
    if w > 0 then lbl.width = w
    if h > 0
        lbl.height = h
        lbl.vertAlign = "center"
    end if
    lbl.horizAlign = align
    return lbl
end function

function font(size as integer, bold as boolean) as object
    key = size.ToStr()
    if bold then key = key + "b"
    f = m.fonts[key]
    if f = invalid
        f = CreateObject("roSGNode", "Font")
        if bold then f.uri = "font:BoldSystemFontFile" else f.uri = "font:SystemFontFile"
        f.size = size
        m.fonts[key] = f
    end if
    return f
end function

function hexColour(c as dynamic) as string
    t = type(c)
    if (t = "roString" or t = "String") and Len(c) = 7 and Left(c, 1) = "#"
        return "0x" + UCase(Mid(c, 2)) + "FF"
    end if
    return "0xDCCCB7FF"
end function
