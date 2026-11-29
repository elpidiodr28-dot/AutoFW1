param(
    [Parameter(Mandatory)][string]$BridgePort,
    [Parameter(Mandatory)][string]$ScannerPort,
    [ValidateRange(1, 20)][int]$Cycles = 5
)

$ErrorActionPreference = 'Stop'
if ($BridgePort -eq $ScannerPort) { throw 'Indicar dos puertos COM distintos.' }
$output = Join-Path (Split-Path -Parent $PSScriptRoot) 'build/watchdog-can'
New-Item -ItemType Directory -Force $output | Out-Null
$logPath = Join-Path $output ('r7-' + (Get-Date -Format 'yyyyMMdd-HHmmss-fff') + '.log')
$bridge = [System.IO.Ports.SerialPort]::new($BridgePort, 115200)
$scanner = [System.IO.Ports.SerialPort]::new($ScannerPort, 115200)
$scanner.WriteTimeout = 500

$clock = [System.Diagnostics.Stopwatch]::new()
$buffer = @{ UART = ''; CAN = '' }
$injectedAt = $null
$bootSeen = $false
$awaitingPrompt = $false
$sentAfterBoot = $false
$bridgeReady = $false
$scannerReady = $false
$bridgeChars = 0
$ready = $false
$nextRequest = 1500
$requestSentAt = 0
$completed = 0
$passed = 0

try {
    $bridge.Open()
    $scanner.Open()
    $log = [IO.StreamWriter]::new($logPath)
    $log.AutoFlush = $true
    $clock.Start()
    Write-Host "Log: $logPath"
    Write-Host 'Esperar LISTO. Inducir la falla desde GDB y esperar RESULTADO antes de repetir.'

    while ($completed -lt $Cycles -and $clock.ElapsedMilliseconds -lt 900000) {
        foreach ($channel in @('UART', 'CAN')) {
            $port = if ($channel -eq 'UART') { $bridge } else { $scanner }
            $chunk = $port.ReadExisting()
            if ($channel -eq 'UART') { $bridgeChars += $chunk.Length }
            $buffer[$channel] += $chunk
            $lines = $buffer[$channel].Split([char]10)
            $buffer[$channel] = $lines[-1]
            for ($i = 0; $i -lt $lines.Length - 1; ++$i) {
                $line = $lines[$i].TrimEnd([char]13)
                if (!$line) { continue }
                $now = $clock.ElapsedMilliseconds
                $log.WriteLine("$now $channel $line")

                if ($channel -eq 'UART') {
                    if (!$bridgeReady -and $line -match '\b(?:DATA N=\d+ MS=\d+|BOOT MS=\d+|HEALTH MS=\d+)') {
                        $bridgeReady = $true
                        Write-Host "UART: telemetria recibida en $BridgePort."
                    }
                    if ($line -match 'WATCHDOG MS=\d+ EVENT=INJECTED\b') {
                        if ($null -ne $injectedAt) { throw 'Otra inyeccion antes de terminar el ciclo.' }
                        $injectedAt = $now
                        $bootSeen = $false
                        $sentAfterBoot = $false
                        Write-Host "$now ms INJECTED"
                    }
                    if ($null -ne $injectedAt -and $line -match 'BOOT MS=\d+ .*\bRESET=IWDG\b') {
                        $bootSeen = $true
                        Write-Host "$now ms RESET=IWDG"
                    }
                    continue
                }

                if ($line -eq 'Esperando comando...') { $awaitingPrompt = $false }
                if ($line -notmatch '^Temperatura: (-?\d+) C$') { continue }
                if (!$scannerReady) {
                    $scannerReady = $true
                    Write-Host "CAN: primera respuesta TEMP ($($Matches[1]) C) en $ScannerPort."
                }
                if ($null -eq $injectedAt -or !$bootSeen -or !$sentAfterBoot) { continue }

                $elapsed = $now - $injectedAt
                $completed++
                $outcome = if ($elapsed -le 5000) { $passed++; 'PASS' } else { 'FAIL' }
                $result = "RESULTADO $completed/$Cycles $outcome $elapsed ms"
                Write-Host $result
                $log.WriteLine("$now RESULT $result")
                $injectedAt = $null
                $bootSeen = $false
                $sentAfterBoot = $false
            }
        }

        $now = $clock.ElapsedMilliseconds
        if (!$ready -and $bridgeReady -and $scannerReady) {
            $ready = $true
            Write-Host 'LISTO: UART y CAN comprobados. Ya se puede inducir la falla.'
        }
        if (!$bridgeReady -and $now -ge 10000) {
            throw "Sin telemetria UART valida en $BridgePort tras 10 segundos ($bridgeChars caracteres leidos). Comprobar que la Blue Pill corre y que el Monitor Serie del puente muestra DATA a 115200."
        }
        if (!$scannerReady -and $now -ge 10000) {
            throw "Sin respuesta TEMP en $ScannerPort tras 10 segundos. Comprobar el escaner y el bus CAN."
        }
        if ($null -ne $injectedAt -and $now - $injectedAt -gt 15000) {
            throw 'Pasaron 15 segundos sin confirmar reinicio y respuesta CAN. Revisar el log.'
        }
        if ($awaitingPrompt -and $now - $requestSentAt -gt 3000) {
            throw 'El escaner dejo de responder por serie. Revisar el puerto COM y el log.'
        }
        $canSendAllowed = $null -eq $injectedAt -or $bootSeen
        if ($canSendAllowed -and !$awaitingPrompt -and $now -ge $nextRequest) {
            $scanner.Write("TEMP`n")
            $log.WriteLine("$now HOST TEMP")
            $sentAfterBoot = $bootSeen
            $requestSentAt = $now
            $awaitingPrompt = $true
            $nextRequest = $now + 200
        }
        Start-Sleep -Milliseconds 10
    }

    Write-Host "$passed/$Cycles ciclos dentro de 5000 ms. Log: $logPath"
    if ($passed -ne $Cycles) { exit 1 }
} finally {
    if ($log) { $log.Dispose() }
    $scanner.Dispose()
    $bridge.Dispose()
}
