' Shared helpers for talking to the ESP32 (used inside Task threads only).

function vlsHttp(method as string, url as string, timeoutMs as integer) as object
    result = { ok: false, code: 0, body: "", data: invalid, error: "" }
    port = CreateObject("roMessagePort")
    xfer = CreateObject("roUrlTransfer")
    xfer.SetMessagePort(port)
    xfer.SetUrl(url)
    xfer.RetainBodyOnError(true)
    xfer.AddHeader("Accept", "application/json")
    xfer.AddHeader("Connection", "close")
    xfer.AddHeader("Accept-Encoding", "identity")
    if method = "POST"
        xfer.AddHeader("Content-Type", "text/plain")
        started = xfer.AsyncPostFromString("")
    else
        started = xfer.AsyncGetToString()
    end if
    if not started
        result.error = "Request could not start"
        return result
    end if
    msg = wait(timeoutMs, port)
    if type(msg) = "roUrlEvent"
        result.code = msg.GetResponseCode()
        result.body = msg.GetString()
        if result.body <> invalid and result.body <> "" then result.data = ParseJson(result.body)
        if result.code >= 200 and result.code < 300
            result.ok = true
        else if result.code < 0
            result.error = msg.GetFailureReason()
            if result.error = invalid or result.error = "" then result.error = "Network error"
        else
            result.error = "HTTP " + result.code.ToStr()
            if result.data <> invalid and type(result.data) = "roAssociativeArray"
                if vlsStr(result.data.error) <> "" then result.error = result.data.error
            end if
        end if
    else
        xfer.AsyncCancel()
        result.error = "Timed out"
    end if
    return result
end function

function vlsIsNumber(v as dynamic) as boolean
    t = type(v)
    return t = "roInt" or t = "roInteger" or t = "Integer" or t = "LongInteger" or t = "roLongInteger" or t = "roFloat" or t = "Float" or t = "Double" or t = "roDouble"
end function

function vlsInt(v as dynamic, fallback as integer) as integer
    if vlsIsNumber(v) then return Int(v)
    return fallback
end function

function vlsBool(v as dynamic) as boolean
    t = type(v)
    if t = "roBoolean" or t = "Boolean" then return v
    return false
end function

function vlsStr(v as dynamic) as string
    t = type(v)
    if t = "roString" or t = "String" then return v
    return ""
end function
