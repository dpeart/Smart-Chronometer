<#
.SYNOPSIS
  Sends a server-style NTP reply to the simulator's UDP port (default 12300).

.DESCRIPTION
  Stands in for an NTP server. The simulator reads the transmit timestamp and
  sets its clock. Use -Time to set a specific time, or omit it to use now.

.EXAMPLE
  .\send_ntp.ps1                              # current UTC time
  .\send_ntp.ps1 -Time "2026-01-01 10:10:30"  # local time, converted to UTC
  .\send_ntp.ps1 -Time "2026-01-01T15:10:30Z" # explicit UTC
#>
param(
    [int]$Port = 12300,
    [string]$Time = ''
)

$utc = if ($Time) {
    [DateTimeOffset]::Parse($Time, [Globalization.CultureInfo]::InvariantCulture).UtcDateTime
} else {
    [DateTime]::UtcNow
}

# Seconds since 1900-01-01 UTC (NTP epoch).
$ntpEpoch = [DateTime]::new(1900, 1, 1, 0, 0, 0, [DateTimeKind]::Utc)
$seconds = [uint32][math]::Floor(($utc - $ntpEpoch).TotalSeconds)

$packet = New-Object byte[] 48
$packet[0] = 0x1C    # LI 0, version 3, mode 4 (server)
$packet[1] = 2       # stratum 2

# Transmit timestamp, seconds field, big-endian at bytes 40..43.
$bytes = [BitConverter]::GetBytes($seconds)
if ([BitConverter]::IsLittleEndian) { [Array]::Reverse($bytes) }
[Array]::Copy($bytes, 0, $packet, 40, 4)

$client = New-Object System.Net.Sockets.UdpClient
try {
    [void]$client.Send($packet, $packet.Length, '127.0.0.1', $Port)
    Write-Host "Sent NTP packet for $($utc.ToString('yyyy-MM-dd HH:mm:ss')) UTC to 127.0.0.1:$Port"
} finally {
    $client.Close()
}
