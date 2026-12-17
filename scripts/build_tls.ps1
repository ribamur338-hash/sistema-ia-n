# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
# Embeds root certificates in free kernel space and redirects trust52_apply to them.
$ErrorActionPreference = 'Stop'
$d = $PSScriptRoot; $src = "$d\src"
$B = 'C:\Users\User\herramientas_systemai\clang\llvm-mingw-20261006-ucrt-x86_64\bin'
$s = Split-Path $d
$img = [IO.File]::ReadAllBytes("$s\tls_a.img"); $tls = [IO.File]::ReadAllBytes("$s\tlsbuild\native\tls\tls49.bin"); if ($tls.Length -ne 194140) { throw "Tamano TLS" }; [Array]::Copy($tls, 0, $img, 0x12D200, $tls.Length)
$kdisk = 0x103200; $kva = 0x200000
function Va($disk) { $kva + $disk - $kdisk }
$codeDisk = 0x12A030; $codeRoom = 512
$holes = @(@(($codeDisk + $codeRoom), 0x12BC8A), @(0x109ADA, (0x109ADA + 4081)), @(0x10C438, (0x10C438 + 3942)))
foreach ($h in $holes) { for ($i = $h[0]; $i -lt $h[1]; $i++) { if ($img[$i] -ne 0x90) { throw ('Hueco ocupado en 0x{0:X}' -f $i) } } }
for ($i = $codeDisk; $i -lt $codeDisk + $codeRoom; $i++) { if ($img[$i] -ne 0x90) { throw 'Zona de codigo ocupada' } }
$names = 'ISRG Root X1','DigiCert Global Root G2','DigiCert Global Root CA','DigiCert Global Root G3','GlobalSign Root CA','USERTrust RSA Certification Authority','USERTrust ECC Certification Authority','Go Daddy Root Certificate Authority - G2','Starfield Root Certificate Authority - G2','Starfield Services Root Certificate Authority - G2','Certum Trusted Network CA'
$store = Get-ChildItem Cert:\LocalMachine\Root, Cert:\CurrentUser\Root
$certs = foreach ($n in $names) { $c = $store | Where-Object { $_.Subject -match "CN=$([regex]::Escape($n))(,|$)" -and $_.NotAfter -gt (Get-Date) } | Sort-Object NotAfter -Descending | Select-Object -First 1; if (-not $c) { Write-Output "FALTA: $n" | Out-Host; continue }; [pscustomobject]@{ Name = $n; Raw = $c.RawData; Sha = $c.Thumbprint } }
$cursor = @($holes | ForEach-Object { $_[0] }); $table = @()
foreach ($c in ($certs | Sort-Object { $_.Raw.Length } -Descending)) {
  $placed = $false
  for ($h = 0; $h -lt $holes.Count; $h++) { if ($cursor[$h] + $c.Raw.Length -le $holes[$h][1]) { [Array]::Copy($c.Raw, 0, $img, $cursor[$h], $c.Raw.Length); $table += [pscustomobject]@{ Name = $c.Name; Va = (Va $cursor[$h]); Len = $c.Raw.Length }; $cursor[$h] += $c.Raw.Length; $placed = $true; break } }
  if (-not $placed) { "No cabe: $($c.Name)" | Out-Host }
}
$hdr = "#define ROOT_COUNT $($table.Count)u`nstatic inline uint64_t root_address(uint32_t i){switch(i){"
for ($i = 0; $i -lt $table.Count; $i++) { $hdr += "case ${i}:return 0x$('{0:x}' -f $table[$i].Va)ull;" }
$hdr += "}return 0;}`nstatic inline uint32_t root_length(uint32_t i){switch(i){"
for ($i = 0; $i -lt $table.Count; $i++) { $hdr += "case ${i}:return $($table[$i].Len)u;" }
$hdr += "}return 0;}`n"
[IO.File]::WriteAllText("$src\roots_table.h", $hdr)
$fl = '--target=x86_64-none-elf','-Oz','-ffreestanding','-fpie','-fno-stack-protector','-mno-red-zone','-mgeneral-regs-only','-fno-jump-tables','-fno-asynchronous-unwind-tables','-fno-unwind-tables','-Wall','-Wextra','-Werror'
& "$B\clang.exe" @fl -c "$src\roots_apply.c" -o "$d\roots.o"
if ($LASTEXITCODE) { throw 'clang' }
& "$B\ld.lld.exe" -pie --no-dynamic-linker -T "$src\entropy481.ld" -e roots_apply "$d\roots.o" -o "$d\roots.elf"
if ($LASTEXITCODE) { throw 'lld' }
& "$B\llvm-objcopy.exe" -O binary --only-section=.text "$d\roots.elf" "$d\roots.bin"
$code = [IO.File]::ReadAllBytes("$d\roots.bin")
"Codigo: $($code.Length) bytes; certificados: $($table.Count) de $($names.Count)"
if ($code.Length -gt $codeRoom) { throw 'Codigo demasiado grande' }
[Array]::Copy($code, 0, $img, $codeDisk, $code.Length)
# trust52_apply at VA 0x251adc: movabs rax,target ; jmp rax
$apply = $kdisk + (0x251a4d - $kva)
$expected = 0x55,0x48,0x89,0xe5
for ($i = 0; $i -lt 4; $i++) { if ($img[$apply + $i] -ne $expected[$i]) { throw ('trust52_apply inesperado en 0x{0:X}' -f $apply) } }
$jump = [byte[]](0x48,0xB8) + [BitConverter]::GetBytes([uint64](Va $codeDisk)) + [byte[]](0xFF,0xE0)
[Array]::Copy($jump, 0, $img, $apply, $jump.Length)
Add-Type -TypeDefinition 'public static class H14 { public static uint Fnv(byte[] b,int o,int n){uint h=2166136261;for(int i=o;i<o+n;i++){h^=b[i];h*=16777619;}return h;} }'
$klen = [BitConverter]::ToUInt32($img, 0x101110)
[BitConverter]::GetBytes([uint32][H14]::Fnv($img, $kdisk, $klen)).CopyTo($img, 0x101114)
[BitConverter]::GetBytes([uint32][H14]::Fnv($img, 0x101200, 8192)).CopyTo($img, 0x10038C)
$out = 'C:\Users\User\Desktop\imagen systemai\SystemAI_HTTPS.img'
[IO.File]::WriteAllBytes($out, $img)
"SHA-256: $((Get-FileHash $out -Algorithm SHA256).Hash)"
$table | ForEach-Object { '{0,-52} {1,5} B  VA 0x{2:X}' -f $_.Name, $_.Len, $_.Va }
