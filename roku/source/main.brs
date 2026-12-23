' Vinyl Light Studio — Roku Now Playing display
' Entry point. The scene does all the work; this loop only keeps the
' screensaver from covering the Now Playing screen while the app is open.
sub Main(args as dynamic)
    screen = CreateObject("roSGScreen")
    port = CreateObject("roMessagePort")
    screen.SetMessagePort(port)
    scene = screen.CreateScene("MainScene")
    screen.Show()
    scene.SetFocus(true)

    appManager = CreateObject("roAppManager")
    while true
        msg = wait(50000, port)
        if msg = invalid
            ' Treat the open app as activity so the TV keeps showing it.
            appManager.UpdateLastKeyPressTime()
        else if type(msg) = "roSGScreenEvent"
            if msg.IsScreenClosed() then return
        end if
    end while
end sub
