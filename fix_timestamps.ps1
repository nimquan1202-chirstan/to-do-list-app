# Fix files that accidentally have a "future" modified time.
# This prevents Ninja/CMake from looping with:
#   ninja: error: manifest 'build.ninja' still dirty after 100 tries, perhaps system time is not set
#
# Usage (PowerShell, in project root):
#   powershell -ExecutionPolicy Bypass -File .\fix_timestamps.ps1

$now = Get-Date
Get-ChildItem -Recurse -File | ForEach-Object {
    if ($_.LastWriteTime -gt $now) {
        $_.LastWriteTime = $now
    }
}
Write-Host "OK: timestamps normalized." -ForegroundColor Green
