/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Windows test of SYSTEM AI's engine (modulos/ia/motor.h) with Qwen3.5 against the official reference.
 * prueba35 MODELO.gguf BASE [texto]  -- BASE.ids are the prompt tokens, BASE.logits the reference scores for the
 * next token, BASE.resp the reference greedy answer. With "texto" it also tokenizes the given text with the engine. */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
static void *pal_alloc(unsigned long long bytes);
static void pal_parallel(void (*fn)(void *, unsigned, unsigned), void *arg);
#include "../nucleo2/modulos/ia/motor.h"
#include "../nucleo2/modulos/ia/ojo.h"
static void *pal_alloc(u64 bytes) { return calloc(1, bytes ? bytes : 1); }
#define NT 8
struct Job { void (*fn)(void *, u32, u32); void *arg; u32 i; };
static DWORD WINAPI run_job(LPVOID p) { struct Job *j = p; j->fn(j->arg, j->i, NT); return 0; }
static void pal_parallel(void (*fn)(void *, u32, u32), void *arg) {
	HANDLE h[NT]; struct Job j[NT];
	for (u32 i = 1; i < NT; i++) { j[i].fn = fn; j[i].arg = arg; j[i].i = i; h[i] = CreateThread(0, 0, run_job, &j[i], 0, 0); }
	fn(arg, 0, NT);
	for (u32 i = 1; i < NT; i++) { WaitForSingleObject(h[i], INFINITE); CloseHandle(h[i]); }
}
static u8 *slurp(const char *f, u64 *n) { FILE *h = fopen(f, "rb"); if (!h) return 0; _fseeki64(h, 0, SEEK_END); *n = _ftelli64(h); _fseeki64(h, 0, SEEK_SET); u8 *p = malloc(*n + 1); fread(p, 1, *n, h); fclose(h); p[*n] = 0; return p; }
static u32 ids(const char *f, u32 *o, u32 cap) { u64 n; char *s = (char *)slurp(f, &n); if (!s) return 0; u32 k = 0; char *e = s; while (k < cap) { long v = strtol(e, &e, 10); if (!*e && v == 0 && e == s + n) break; o[k++] = (u32)v; while (*e == ' ') e++; if (!*e) break; } return k; }
#define EO_LARGO 230u
static u32 eo_limpia(const char *t,u32 n,char *o){
 u32 i=0,k=0;while(i<n&&(t[i]=='\n'||t[i]==' '||t[i]=='-'||t[i]=='*'||t[i]=='"'||t[i]=='#'||(t[i]>='0'&&t[i]<='9')||t[i]=='.'))i++;
 if(i+1<n&&(u8)t[i]==0xc2&&(u8)t[i+1]==0xab)i+=2;
 for(;i<n&&t[i]!='\n';i++){u8 c=(u8)t[i];if(c=='*'||c=='"'||c=='`'||c=='<'||c=='>')continue;if(c<32)return 0;if(k>=EO_LARGO)return 0;o[k++]=(char)c;}
 while(k&&o[k-1]==' ')k--;o[k]=0;u32 sp=0;for(u32 j=0;j<k;j++)sp+=o[j]==' ';return k>=25&&sp>=4?k:0;
}
int main(int argc, char **argv) { setvbuf(stdout, 0, _IONBF, 0);
	u64 n; u8 *f = slurp(argv[1], &n); if (!f) { printf("no se puede leer %s\n", argv[1]); return 1; }
	static struct Model m; const char *err; LARGE_INTEGER t0, t1, fq; QueryPerformanceFrequency(&fq);
	if (!model_load(&m, f, n, 2048, NT, &err)) { printf("model_load: %s\n", err); return 1; }
	printf("cargado: q35=%u capas=%u embd=%u cabezas=%u/%u dim=%u nrot=%u sec=%u,%u,%u ssm k=%u kh=%u vh=%u inner=%u conv=%u\n", m.q35, m.layers, m.embd, m.heads, m.heads_kv, m.dim, m.nrot, m.sec[0], m.sec[1], m.sec[2], m.ssm_k, m.ssm_kh, m.ssm_vh, m.ssm_inner, m.conv_k);

	for (int a = 2; a < argc; a++) { u64 pn; char *p = (char *)slurp(argv[a], &pn); static u32 t[4096]; u32 nt = tokenize(&m.v, p, pn, t, 4096); model_set_pos(&m, 0);
		for (u32 i = 0; i < nt;) { u32 k = nt - i > NB ? NB : nt - i; if (!forward_batch(&m, t + i, k, i + k == nt)) return 1; i += k; }
		static char txt[1200]; u32 c = 0; for (u32 g = 0; g < 110; g++) { u32 x = pick_greedy(&m); if (x == m.v.eos) break; c += detoken(&m.v, x, txt + c, 200, 0); if (!forward(&m, x, 1)) break; } txt[c] = 0;
		static char r[300]; u32 k = eo_limpia(txt, c, r); printf("%u tokens. DICE: %s\n  REGLA: %s\n", nt, txt, k ? r : "(no vale)"); }
	return 0;
}
