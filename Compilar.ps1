param([string]$Porta = "")
$ErrorActionPreference = "Stop"
Set-Location -LiteralPath $PSScriptRoot
$cli = "$PSScriptRoot\.tools\arduino-cli.exe"
if (Test-Path -LiteralPath $cli) {
    $env:ARDUINO_DIRECTORIES_DATA = "$PSScriptRoot\.tools\data"
    $env:ARDUINO_DIRECTORIES_DOWNLOADS = "$PSScriptRoot\.tools\downloads"
    $env:ARDUINO_DIRECTORIES_USER = "$PSScriptRoot\.tools\user"
    $env:ARDUINO_BUILD_CACHE_PATH = "$PSScriptRoot\.tools\cache"
    $env:TEMP = "$PSScriptRoot\.tools\temp"
    $env:TMP = $env:TEMP
} else {
    $cli = (Get-Command arduino-cli.exe).Source
}
$board = "esp32:esp32:esp32s3:FlashSize=16M,PartitionScheme=app3M_fat9M_16MB,PSRAM=opi,CDCOnBoot=default"
$build = "$PSScriptRoot\.tools\build"
& $cli compile --jobs 8 --fqbn $board --build-path $build TwisterS3
if ($LASTEXITCODE -ne 0) { throw "Falha na compilacao" }
if ($Porta) {
    & $cli upload -p $Porta --fqbn $board --input-dir $build TwisterS3
    if ($LASTEXITCODE -ne 0) { throw "Falha na gravacao" }
}
