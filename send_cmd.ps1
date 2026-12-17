param(
  [Parameter(Mandatory = $true)]
  [string]$Command,
  [string]$Port = 'COM3',
  [int]$BaudRate = 115200,
  [int]$WaitMs = 500
)

$sp = New-Object System.IO.Ports.SerialPort $Port, $BaudRate, 'None', 8, 'One'
$sp.DtrEnable = $false
$sp.RtsEnable = $false
$sp.NewLine = "`n"
$sp.ReadTimeout = 1000
try {
  $sp.Open()
  Start-Sleep -Milliseconds 100
  $null = $sp.ReadExisting()
  $sp.WriteLine($Command)
  Start-Sleep -Milliseconds $WaitMs
  $resp = $sp.ReadExisting()
  if ($resp) { Write-Output $resp.TrimEnd() } else { Write-Output '(no response)' }
} finally {
  if ($sp.IsOpen) { $sp.Close() }
}
