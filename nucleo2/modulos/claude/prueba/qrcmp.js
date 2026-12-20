/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
const fs=require('fs');const B='C:/Program Files/nodejs/node_modules/npm/node_modules/qrcode-terminal/vendor/QRCode/';
const Q=require(B+'index.js'),L=require(B+'QRErrorCorrectLevel.js');
const t=fs.readFileSync('modulos/claude/qr.h','utf8');
for(const m of t.matchAll(/\/\* (https\S+) \*\/\nstatic const u64 (\w+)\[\] = \{(\d+), ([^}]+)\}/g)){
 const n=+m[3], rows=m[4].split(', ').map(x=>BigInt(x)); let hit=-1;
 for(let k=0;k<8;k++){const q=new Q((n-17)/4,L.L);q.addData(m[1]);q.makeImpl(false,k);let ok=true;
  for(let r=0;r<n&&ok;r++)for(let c=0;c<n;c++)if(q.isDark(r,c)!==!!(rows[r]>>BigInt(n-1-c)&1n)){ok=false;break}
  if(ok)hit=k;}
 console.log(m[2],m[1],n,hit>=0?'IGUAL (mascara '+hit+')':'DISTINTO');}
