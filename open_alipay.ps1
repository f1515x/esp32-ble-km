param(
  [string]$AppName = 'alipay',
  [string]$Port = 'COM3',
  [int]$BaudRate = 115200,
  [bool]$DoubleEnter = $true
)

function Send-SerialStep {
  param(
    [System.IO.Ports.SerialPort]$SerialPort,
    [string]$Command,
    [int]$WaitMs = 300
  )
  $SerialPort.WriteLine($Command)
  Start-Sleep -Milliseconds $WaitMs
  $resp = $SerialPort.ReadExisting().Trim()
  Write-Output "[$Command] -> $(if ($resp) { $resp } else { '(no response)' })"
  return $resp
}

$sp = New-Object System.IO.Ports.SerialPort $Port, $BaudRate, 'None', 8, 'One'
$sp.DtrEnable = $false
$sp.RtsEnable = $false
$sp.NewLine = "`n"
$sp.ReadTimeout = 1000

try {
  $sp.Open()
  Start-Sleep -Milliseconds 150
  $null = $sp.ReadExisting()

  $status = Send-SerialStep -SerialPort $sp -Command 'status' -WaitMs 250
  if ($status -notmatch 'CONNECTED') {
    throw "ESP32 尚未连接 iPhone（当前状态：$status）。请先在 iPhone 蓝牙中连接 ESP32-KM 并解锁屏幕。"
  }

  $null = Send-SerialStep -SerialPort $sp -Command 'home' -WaitMs 500
  $null = Send-SerialStep -SerialPort $sp -Command 'spotlight' -WaitMs 600
  $null = Send-SerialStep -SerialPort $sp -Command 'cmd a' -WaitMs 150
  $null = Send-SerialStep -SerialPort $sp -Command 'bs' -WaitMs 150
  $null = Send-SerialStep -SerialPort $sp -Command "type $AppName" -WaitMs 900
  $null = Send-SerialStep -SerialPort $sp -Command 'enter' -WaitMs 500
  if ($DoubleEnter) {
    # When iOS Chinese Pinyin IME is active, the first Enter commits raw ASCII text and the second launches the top match.
    $null = Send-SerialStep -SerialPort $sp -Command 'enter' -WaitMs 300
  }
} finally {
  if ($sp.IsOpen) { $sp.Close() }
}
