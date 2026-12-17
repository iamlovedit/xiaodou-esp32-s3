# Optional regeneration on Windows with an installed Mandarin SAPI voice.
$ErrorActionPreference = 'Stop'
$voiceDir = Join-Path $PSScriptRoot '..\firmware\main\voice'
[System.IO.Directory]::CreateDirectory($voiceDir) | Out-Null
$tts = New-Object -ComObject SAPI.SpVoice
$mandarin = $tts.GetVoices('Language=804')
if ($mandarin.Count -eq 0) { throw 'Install a Mandarin (zh-CN) SAPI voice first.' }
$tts.Voice = $mandarin.Item(0)
$tts.Rate = 1
$phrases = @{
    hello = '你好，我是小豆。'
    rest  = '时间到了，休息一下吧。'
    quiet = '我没听清，再试一次吧。'
}
foreach ($name in $phrases.Keys) {
    $temporary = Join-Path ([System.IO.Path]::GetTempPath()) ("dou-" + [guid]::NewGuid().ToString('N') + ".wav")
    try {
        $stream = New-Object -ComObject SAPI.SpFileStream
        $stream.Format.Type = 18  # SAFT16kHz16BitMono
        $stream.Open($temporary, 3, $false)
        try {
            $tts.AudioOutputStream = $stream
            [void]$tts.Speak($phrases[$name])
        } finally { $stream.Close() }
        python (Join-Path $PSScriptRoot 'trim_voice.py') $temporary (Join-Path $voiceDir ($name + '.pcm'))
        if ($LASTEXITCODE -ne 0) { throw "Voice conversion failed for $name" }
    } finally {
        if (Test-Path -LiteralPath $temporary) { Remove-Item -LiteralPath $temporary }
    }
}
