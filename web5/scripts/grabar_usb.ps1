# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
param([string]$Img, [int]$Numero, [string]$Log, [string]$Marca = 'SanDisk')
# Writes a raw image to one USB disk and reads it back. Refuses anything that is not the expected USB SanDisk.
$ErrorActionPreference = 'Stop'
function L($t) { Add-Content -Path $Log -Value $t; Write-Host $t }
Set-Content -Path $Log -Value "Inicio $(Get-Date)"
try {
  $d = Get-Disk -Number $Numero
  if ($d.BusType -ne 'USB' -or $d.FriendlyName -notmatch $Marca -or $d.IsBoot -or $d.IsSystem -or $d.Size -lt 8GB -or $d.Size -gt 128GB) { throw "El disco $Numero no es el USB $Marca esperado: $($d.FriendlyName) $($d.BusType)" }
  $bytes = [IO.File]::ReadAllBytes($Img)
  if ($bytes.Length % 512) { throw 'La imagen no es multiplo de 512' }
  L "Disco $Numero : $($d.FriendlyName), $([math]::Round($d.Size/1GB,1)) GB. Imagen $($bytes.Length) bytes."
  # (User, 2026-11-24) A second partition, FAT32, for files between the HP (PEN.MOD) and Windows: from 64 MiB, past
  # anything an update writes, at most 30 GiB (Windows formats FAT32 up to 32 GB). It is formatted only once.
  $start = 131072; $count = [Math]::Min([int64]($d.Size / 512) - $start, 62914560)
  if ($bytes.Length -le $start * 512 -and $bytes[0x1fe] -eq 0x55 -and $bytes[0x1ff] -eq 0xaa -and -not ($bytes[0x1ce..0x1dd] | Where-Object { $_ })) {
    $e = [byte[]](0x00, 0xFE, 0xFF, 0xFF, 0x0C, 0xFE, 0xFF, 0xFF) + [BitConverter]::GetBytes([uint32]$start) + [BitConverter]::GetBytes([uint32]$count)
    [Array]::Copy($e, 0, $bytes, 0x1ce, 16); L "Particion de datos FAT32: sector $start, $([math]::Round($count*512/1GB,1)) GB."
  }
  # Removable media cannot go offline: lock and dismount each of its volumes and keep them locked.
  Add-Type -TypeDefinition @'
using System;using System.Runtime.InteropServices;using Microsoft.Win32.SafeHandles;
public static class Vol {
 [DllImport("kernel32.dll",SetLastError=true,CharSet=CharSet.Unicode)] public static extern SafeFileHandle CreateFile(string n,uint a,uint s,IntPtr sa,uint c,uint f,IntPtr t);
 [DllImport("kernel32.dll",SetLastError=true)] public static extern bool DeviceIoControl(SafeFileHandle h,uint code,IntPtr i,uint il,IntPtr o,uint ol,out uint r,IntPtr ov);
 public static SafeFileHandle Lock(string path){var h=CreateFile(path,0xC0000000,3,IntPtr.Zero,3,0,IntPtr.Zero);if(h.IsInvalid)throw new Exception("no abre "+path+" "+Marshal.GetLastWin32Error());uint r;
  if(!DeviceIoControl(h,0x90018,IntPtr.Zero,0,IntPtr.Zero,0,out r,IntPtr.Zero))throw new Exception("no bloquea "+path+" "+Marshal.GetLastWin32Error());
  if(!DeviceIoControl(h,0x90020,IntPtr.Zero,0,IntPtr.Zero,0,out r,IntPtr.Zero))throw new Exception("no desmonta "+path+" "+Marshal.GetLastWin32Error());return h;}
}
'@
  # A USB with no partition table (an image without one) has nothing to dismount.
  $locks = @(); foreach ($p in @(Get-Partition -DiskNumber $Numero -ErrorAction SilentlyContinue)) { if ($p.DriveLetter -and $p.Offset -lt $bytes.Length) { $locks += [Vol]::Lock("\\.\$($p.DriveLetter):"); L "Unidad $($p.DriveLetter): bloqueada y desmontada." } }
  $f = New-Object IO.FileStream("\\.\PhysicalDrive$Numero", [IO.FileMode]::Open, [IO.FileAccess]::ReadWrite, [IO.FileShare]::ReadWrite, 4096, [IO.FileOptions]::WriteThrough)
  for ($o = 0; $o -lt $bytes.Length; $o += 1MB) { $n = [Math]::Min(1MB, $bytes.Length - $o); $f.Write($bytes, $o, $n) }
  $f.Flush(); $f.Close(); L 'Escrito.'
  $f = New-Object IO.FileStream("\\.\PhysicalDrive$Numero", [IO.FileMode]::Open, [IO.FileAccess]::Read, [IO.FileShare]::ReadWrite, 4096, [IO.FileOptions]::None)
  $back = New-Object byte[] $bytes.Length; $r = 0; while ($r -lt $back.Length) { $k = $f.Read($back, $r, [Math]::Min(1MB, $back.Length - $r)); if ($k -le 0) { break }; $r += $k }; $f.Close()
  $sha = [Security.Cryptography.SHA256]::Create(); $h1 = [BitConverter]::ToString($sha.ComputeHash($bytes)) -replace '-'; $h2 = [BitConverter]::ToString($sha.ComputeHash($back)) -replace '-'
  L "SHA-256 imagen: $h1"; L "SHA-256 USB   : $h2"
  if ($h1 -eq $h2) { L 'VERIFICADO: el USB es identico a la imagen.' } else { L 'FALLO: lo leido no coincide.' }
} catch { L "ERROR: $_" }
finally { foreach ($h in $locks) { try { $h.Close() } catch {} }; try { Update-Disk -Number $Numero } catch {}
  try {
    $p = Get-Partition -DiskNumber $Numero -ErrorAction Stop | Where-Object { $_.Offset -eq 131072 * 512 }
    if ($p) {
      $v = $p | Get-Volume -ErrorAction SilentlyContinue
      if (-not $v -or $v.FileSystem -ne 'FAT32') { $p | Format-Volume -FileSystem FAT32 -NewFileSystemLabel 'SYSTEMAI' -Confirm:$false -Force | Out-Null; L 'Particion de datos formateada en FAT32 (SYSTEMAI).' }
      else { L "Particion de datos FAT32 intacta ($($v.DriveLetter):)." }
    }
  } catch { L "Particion de datos: $_" }
  L "Fin $(Get-Date)" }
