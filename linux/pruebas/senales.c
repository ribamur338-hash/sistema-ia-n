/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
#define _GNU_SOURCE
/* Prueba de señales y protección de memoria de LINUX.MOD (2026-12-12, para Java sin -Xint). Al final: SENALES BIEN. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <setjmp.h>
#include <spawn.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <ucontext.h>
extern char **environ;
static int fallos;
static void mal(const char *q) { printf("MAL: %s\n", q); fallos++; }
static sigjmp_buf jb;
static volatile int last_sig, last_code; static volatile void *last_addr; static volatile char *pagina;
static void h_salta(int s, siginfo_t *i, void *u) { (void)u; last_sig = s; last_code = i->si_code; last_addr = i->si_addr; siglongjmp(jb, 1); }
static void h_abre(int s, siginfo_t *i, void *u) { (void)u; last_sig = s; last_addr = i->si_addr; mprotect((void *)pagina, 4096, PROT_READ | PROT_WRITE); }
static void h_rip(int s, siginfo_t *i, void *u) { (void)i; last_sig = s; ucontext_t *c = u; c->uc_mcontext.gregs[REG_RIP] += 2; c->uc_mcontext.gregs[REG_RAX] = 77; }
static volatile int usr1; static char alt[65536]; static volatile int en_alt;
static void h_usr1(int s) { usr1 = s; char x; en_alt = &x >= alt && &x < alt + sizeof alt; }

int main(int argc, char **argv) {
	if (argc > 1 && !strcmp(argv[1], "nulo")) { volatile int *p = 0; return *p; }
	struct sigaction sa; memset(&sa, 0, sizeof sa); sa.sa_flags = SA_SIGINFO; sigemptyset(&sa.sa_mask);
	/* 1: página sin acceso; el manejador la abre y la instrucción se repite */
	pagina = mmap(0, 4096, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
	sa.sa_sigaction = h_abre; sigaction(SIGSEGV, &sa, 0);
	pagina[10] = 5;
	if (last_sig != SIGSEGV || last_addr != pagina + 10 || pagina[10] != 5) mal("PROT_NONE"); else printf("PROT_NONE bien\n");
	/* 2: página 0 (null) */
	sa.sa_sigaction = h_salta; sigaction(SIGSEGV, &sa, 0); last_sig = 0;
	if (!sigsetjmp(jb, 1)) { volatile int *p = (int *)16; (void)*p; mal("leer 16 no falla"); }
	if (last_sig != SIGSEGV || last_addr != (void *)16 || last_code != SEGV_MAPERR) mal("null"); else printf("null bien\n");
	/* 3: escribir en solo lectura */
	mprotect((void *)pagina, 4096, PROT_READ); last_sig = 0;
	if (!sigsetjmp(jb, 1)) { pagina[0] = 1; mal("escribir no falla"); }
	if (last_sig != SIGSEGV || last_code != SEGV_ACCERR) mal("solo lectura"); else printf("solo lectura bien\n");
	if (pagina[10] != 5) mal("lectura tras PROT_READ");
	/* 4: división por cero */
	sa.sa_sigaction = h_salta; sigaction(SIGFPE, &sa, 0); last_sig = 0;
	if (!sigsetjmp(jb, 1)) { volatile int a = 1, b = 0; a /= b; mal("dividir no falla"); }
	if (last_sig != SIGFPE || last_code != FPE_INTDIV) mal("division"); else printf("division bien\n");
	/* 5: el manejador cambia RIP y RAX (como hace Java) */
	sa.sa_sigaction = h_rip; sigaction(SIGILL, &sa, 0);
	long r; __asm__ volatile("xor %%eax,%%eax; ud2" : "=a"(r));
	if (last_sig != SIGILL || r != 77) mal("ud2 y contexto"); else printf("contexto bien\n");
	/* 6: raise con pila alternativa, y kill a uno mismo */
	stack_t ss = {alt, 0, sizeof alt}; sigaltstack(&ss, 0);
	struct sigaction s2; memset(&s2, 0, sizeof s2); s2.sa_handler = h_usr1; s2.sa_flags = SA_ONSTACK; sigaction(SIGUSR1, &s2, 0);
	raise(SIGUSR1);
	if (usr1 != SIGUSR1 || !en_alt) mal("raise/sigaltstack"); else printf("raise y pila alternativa bien\n");
	usr1 = 0; signal(SIGUSR2, h_usr1); kill(getpid(), SIGUSR2);
	if (usr1 != SIGUSR2) mal("kill propio"); else printf("kill propio bien\n");
	/* 7: bloqueada y luego desbloqueada */
	sigset_t m; sigemptyset(&m); sigaddset(&m, SIGUSR1); sigprocmask(SIG_BLOCK, &m, 0); usr1 = 0; raise(SIGUSR1);
	if (usr1) mal("bloqueo");
	sigprocmask(SIG_UNBLOCK, &m, 0);
	if (usr1 != SIGUSR1) mal("desbloqueo"); else printf("mascara bien\n");
	/* 8: hijo sin manejador que lee null: muere con SIGSEGV */
	char *a[] = {"senales", "nulo", 0}; pid_t p; int st;
	if (posix_spawn(&p, "/senales", 0, 0, a, environ) || waitpid(p, &st, 0) != p || !WIFSIGNALED(st) || WTERMSIG(st) != SIGSEGV) mal("hijo SIGSEGV"); else printf("hijo muerto por SIGSEGV bien\n");
	munmap((void *)pagina, 4096);
	printf(fallos ? "FALLOS\n" : "SENALES BIEN\n");
	return fallos;
}
