# A loopback-only protocol 2 client. Plain invocation is read-only.
[CmdletBinding()]
param(
    [Parameter(Mandatory)][ValidatePattern('^[a-zA-Z0-9][a-zA-Z0-9._-]{0,95}$')][string]$Instance,
    [ValidateSet('home','away')][string]$AddPoint,
    [ValidateRange(1,65535)][int]$Port = 4670
)
$ErrorActionPreference = 'Stop'
if (-not $env:XDCR_PLUGIN_TOKEN) { throw 'Set XDCR_PLUGIN_TOKEN for this session.' }
$socket = [System.Net.WebSockets.ClientWebSocket]::new()
$timeout = [System.Threading.CancellationTokenSource]::new(7000)
function Invoke-XdcrMessage([hashtable]$Message) {
    $payload = [Text.Encoding]::UTF8.GetBytes((ConvertTo-Json $Message -Depth 6 -Compress))
    $send = [ArraySegment[byte]]::new($payload)
    $socket.SendAsync($send, 'Text', $true, $timeout.Token).GetAwaiter().GetResult() | Out-Null
    $buffer = [byte[]]::new(8192)
    $data = [IO.MemoryStream]::new()
    try {
        do {
            $part = $socket.ReceiveAsync([ArraySegment[byte]]::new($buffer), $timeout.Token).GetAwaiter().GetResult()
            if ($part.MessageType -ne 'Text' -or ($data.Length + $part.Count) -gt 1048576) {
                throw 'Expected a bounded text reply.'
            }
            $data.Write($buffer, 0, $part.Count)
        } until ($part.EndOfMessage)
        $result = ConvertFrom-Json ([Text.Encoding]::UTF8.GetString($data.ToArray()))
        if ($result.ok -ne $true) { throw "XDCR rejected the request ($($result.code))." }
        if ($Message.op -eq 'request' -and $result.id -ne $Message.id) { throw 'Mismatched reply.' }
        return $result.data
    } finally { $data.Dispose() }
}

try {
    $socket.ConnectAsync("ws://127.0.0.1:$Port/remote", $timeout.Token).GetAwaiter().GetResult() | Out-Null
    Invoke-XdcrMessage @{ op='hello'; protocol=2; token=$env:XDCR_PLUGIN_TOKEN; events=@() } | Out-Null
    $target = @{ plugin='org.example.scoreboard'; instance=$Instance }
    if ($AddPoint) {
        # Never retry automatically. Read the score after an uncertain outcome.
        $reply = Invoke-XdcrMessage @{ op='request'; id=1; request='plugins.command'
            data=($target + @{ command='addPoint'; args=@{ side=$AddPoint } }) }
        Write-Output "Call $($reply.pluginCallId)"
        $values = (ConvertFrom-Json $reply.pluginResult).values
        Write-Output "Score $($values.home) - $($values.away)"
    } else {
        $homeScore = Invoke-XdcrMessage @{ op='request'; id=2; request='plugins.value'; data=($target + @{ field='home' }) }
        $awayScore = Invoke-XdcrMessage @{ op='request'; id=3; request='plugins.value'; data=($target + @{ field='away' }) }
        Write-Output "Score $($homeScore.pluginValue) - $($awayScore.pluginValue)"
    }
} finally {
    $socket.Dispose()
    $timeout.Dispose()
}
