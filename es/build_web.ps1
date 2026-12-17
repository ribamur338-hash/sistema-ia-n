# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
# Rebuilds the HTTP and network modules and splices them into the HTTPS image.
$ErrorActionPreference = 'Stop'
$d = $PSScriptRoot
$py = 'C:\Users\User\Documents\Codex\2026-10-07\po\work\instalacion limpia 64\.runtime\python\python.exe'
$env:LLVM_BIN = 'C:\Users\User\herramientas_systemai\clang\llvm-mingw-20261006-ucrt-x86_64\bin'
Set-Location $d
$o = & $py compile_http58.py 2>&1
$o | Where-Object { "$_" -match 'error:|undefined|NO CABE|Codigo real' } | ForEach-Object { "$_".Substring(0, [Math]::Min(170, "$_".Length)) }
$mod = [IO.File]::ReadAllBytes("$d\modules\HTTPS58.MOD")
if ($mod.Length -ne 16913) { throw "Modulo $($mod.Length)" }
& "$d\compile.ps1" -Name net5
$net = [IO.File]::ReadAllBytes("$d\net5.bin")
if ($net.Length -gt 29040) { throw "net $($net.Length)" }
$p = 'C:\Users\User\Desktop\imagen systemai'
$img = [IO.File]::ReadAllBytes("$p\SystemAI_HTTPS.img")
if ([Text.Encoding]::ASCII.GetString($img, 0x1FDC21, 8) -ne 'SYSAIH58') { throw 'Blob' }
[Array]::Copy($mod, 0, $img, 0x1FDC21, $mod.Length)
for ($i = 0; $i -lt 29040; $i++) { $img[0x1227E2 + $i] = if ($i -lt $net.Length) { $net[$i] } else { 0x90 } }
if (-not ('H16' -as [type])) { Add-Type -TypeDefinition 'public static class H16 { public static uint Fnv(byte[] b,int o,int n){uint h=2166136261;for(int i=o;i<o+n;i++){h^=b[i];h*=16777619;}return h;} }' }
$klen = [BitConverter]::ToUInt32($img, 0x101110)
[BitConverter]::GetBytes([uint32][H16]::Fnv($img, 0x103200, $klen)).CopyTo($img, 0x101114)
$out = "$p\SystemAI_WEB4.img"
[IO.File]::WriteAllBytes($out, $img)
& $py "$(Split-Path $d)\kb\patch_es.py" $out
if ($LASTEXITCODE) { throw 'patch_es' }
"SHA-256: $((Get-FileHash $out -Algorithm SHA256).Hash)"
