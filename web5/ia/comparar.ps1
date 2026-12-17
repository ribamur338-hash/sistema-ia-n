# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
param([string]$Modelo = 'C:\Users\User\Documents\Codex\2026-10-07\po\work\ia_mantenimiento\modelos\qwen3-1.7b.gguf', [string]$Nombre = '', [int]$N = 40, [int]$Hilos = 4)
# Compares the engine with Ollama, the reference, on the same prompt: tokens, greedy output and speed. Local only.
$h = $PSScriptRoot; Set-Location $h
$rt = 'C:\Users\User\Documents\Codex\2026-10-07\po\work\instalacion limpia 64\.runtime'
$B = 'C:\Users\User\herramientas_systemai\clang\llvm-mingw-20261006-ucrt-x86_64\bin'; $env:PATH = "$B;$env:PATH"
& "$B\clang.exe" -O2 -mavx2 -mfma -mf16c -Wall -Wno-unused-function host.c -o motor.exe; if ($LASTEXITCODE) { throw 'clang' }
$utf = New-Object Text.UTF8Encoding($false)
$p = "<|im_start|>user`nExplica en dos frases, en espa$([char]0xF1)ol, qu$([char]0xE9) es una tarjeta de red y por qu$([char]0xE9) la c$([char]0xE9)lula necesita energ$([char]0xED)a. /no_think<|im_end|>`n<|im_start|>assistant`n<think>`n`n</think>`n`n"
[IO.File]::WriteAllText("$h\prompt.txt", $p, $utf)
'=== MOTOR PROPIO ==='; & .\motor.exe $Modelo '@prompt.txt' $N $Hilos 1024 | Out-String
'=== OLLAMA (referencia) ==='
$env:OLLAMA_MODELS = "$rt\modelos_ia"; $env:OLLAMA_HOST = '127.0.0.1:11499'
$q = Start-Process "$rt\ollama\ollama.exe" -ArgumentList 'serve' -PassThru -WindowStyle Hidden
try {
  $t0 = Get-Date; do { Start-Sleep -Seconds 1; try { $tags = Invoke-RestMethod 'http://127.0.0.1:11499/api/tags' -TimeoutSec 3 } catch { $tags = $null } } until ($tags -or ((Get-Date)-$t0).TotalSeconds -gt 30)
  'Modelos: ' + (($tags.models | ForEach-Object { $_.name }) -join ', ')
  if (-not $Nombre) { $Nombre = ($tags.models | Where-Object { $_.name -match '1\.7b' } | Select-Object -First 1).name }
  $body = @{ model = $Nombre; prompt = $p; raw = $true; stream = $false; options = @{ temperature = 0; top_k = 1; repeat_penalty = 1; repeat_last_n = 0; top_p = 1; min_p = 0; num_predict = $N; num_ctx = 1024; num_thread = $Hilos; seed = 1 } } | ConvertTo-Json -Depth 4
  $r = Invoke-RestMethod 'http://127.0.0.1:11499/api/generate' -Method Post -ContentType 'application/json; charset=utf-8' -Body $utf.GetBytes($body) -TimeoutSec 500
  "tokens prompt: $($r.prompt_eval_count), generados: $($r.eval_count)"
  "velocidad prompt: {0:N2} t/s, generacion: {1:N2} t/s" -f ($r.prompt_eval_count/($r.prompt_eval_duration/1e9)),($r.eval_count/($r.eval_duration/1e9))
  '--- TEXTO ---'; $bytes=[Text.Encoding]::UTF8.GetBytes($r.response); [Console]::OutputEncoding=[Text.Encoding]::UTF8; $r.response
} finally { Stop-Process -Id $q.Id -Force -ErrorAction SilentlyContinue; Get-Process 'ollama*','llama*' -ErrorAction SilentlyContinue | Stop-Process -Force -ErrorAction SilentlyContinue }
