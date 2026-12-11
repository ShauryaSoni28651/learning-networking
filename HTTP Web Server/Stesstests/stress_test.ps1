param(
    [int]$Requests = 200,
    [int]$ThrottleLimit = 10,
    [string]$Url = 'http://127.0.0.1:28333',
    [string]$OutDir = "C:\Users\Shaurya Soni\Desktop\Project1\Networking\Stesstests"
)

$ProgressPreference = 'SilentlyContinue'   # stops the progress bar from slowing requests

$start = Get-Date
$logFile = Join-Path $OutDir "stress-test-$(Get-Date -Format 'yyyyMMdd-HHmmss').txt"

$results = 1..$Requests | ForEach-Object -Parallel {
    try {
        Invoke-WebRequest -Uri $using:Url -UseBasicParsing | Out-Null
        [pscustomobject]@{ Status = 'ok'; Error = '' }
    } catch {
        [pscustomobject]@{ Status = 'fail'; Error = $_.Exception.Message }
    }
} -ThrottleLimit $ThrottleLimit

$ok   = ($results | Where-Object { $_.Status -eq 'ok' }).Count
$fail = ($results | Where-Object { $_.Status -eq 'fail' }).Count
$elapsed = (Get-Date) - $start

@(
    "Stress test run: $(Get-Date)"
    "Url: $Url"
    "Throttle limit: $ThrottleLimit"
    "Requests: $($results.Count)"
    "ok: $ok  fail: $fail"
    "Elapsed: $elapsed"
    ""
    "Failures:"
    ($results | Where-Object { $_.Status -eq 'fail' } | ForEach-Object { $_.Error })
) | Out-File -FilePath $logFile -Encoding utf8

"Results written to $logFile"