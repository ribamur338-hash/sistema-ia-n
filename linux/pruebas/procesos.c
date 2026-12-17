/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Prueba de procesos de LINUX.MOD (2026-12-12): posix_spawn con tuberías, vfork+execve, wait, kill, dup, fcntl,
 * statfs y execve del propio programa. Al final imprime PROCESOS BIEN. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <signal.h>
#include <spawn.h>
#include <time.h>
#include <sys/wait.h>
#include <sys/statfs.h>
extern char **environ;
static int fallos;
static void mal(const char *q) { printf("MAL: %s (errno %d)\n", q, errno); fallos++; }

int main(int argc, char **argv) {
	if (argc > 1 && !strcmp(argv[1], "hijo")) {          /* stdin a mayúsculas, a stdout; código 7 */
		char b[256]; ssize_t n;
		while ((n = read(0, b, sizeof b)) > 0) { for (ssize_t i = 0; i < n; i++) if (b[i] >= 'a' && b[i] <= 'z') b[i] -= 32; write(1, b, n); }
		return 7;
	}
	if (argc > 1 && !strcmp(argv[1], "dormir")) { struct timespec t = {10, 0}; nanosleep(&t, 0); return 0; }
	if (argc > 1 && !strcmp(argv[1], "final")) { printf("execve del programa: pid %d, args %d\n", getpid(), argc); printf(argc == 3 && !strcmp(argv[2], "x") ? "PROCESOS BIEN\n" : "MAL final\n"); return 0; }

	printf("pid %d\n", getpid());
	/* 1: posix_spawn con stdin y stdout en tuberías */
	int in[2], out[2];
	if (pipe2(in, O_CLOEXEC) || pipe2(out, O_CLOEXEC)) mal("pipe2");
	posix_spawn_file_actions_t fa; posix_spawn_file_actions_init(&fa);
	posix_spawn_file_actions_adddup2(&fa, in[0], 0); posix_spawn_file_actions_adddup2(&fa, out[1], 1);
	char *a1[] = {"procesos", "hijo", 0}; pid_t p;
	int r = posix_spawn(&p, "/procesos", &fa, 0, a1, environ);
	if (r) { errno = r; mal("posix_spawn"); }
	printf("hijo %d\n", p);
	close(in[0]); close(out[1]);
	write(in[1], "hola mundo\n", 11); close(in[1]);
	char got[64]; int k = 0, n;
	while ((n = read(out[0], got + k, sizeof got - 1 - k)) > 0) k += n;
	got[k] = 0; close(out[0]);
	if (strcmp(got, "HOLA MUNDO\n")) mal("salida del hijo"); else printf("tuberias bien: %s", got);
	int st = 0; if (waitpid(p, &st, 0) != p || !WIFEXITED(st) || WEXITSTATUS(st) != 7) mal("waitpid 7"); else printf("codigo del hijo 7\n");
	if (waitpid(-1, &st, WNOHANG) != -1 || errno != ECHILD) mal("ECHILD");
	/* 2: vfork + execve que falla + _exit(127) */
	pid_t v = vfork();
	if (v == 0) { char *a[] = {"no", 0}; execve("/no_existe", a, environ); _exit(errno == ENOENT ? 127 : 1); }
	if (v < 0 || waitpid(v, &st, 0) != v || WEXITSTATUS(st) != 127) mal("vfork 127"); else printf("vfork bien\n");
	/* 3: kill de un hijo dormido, y WNOHANG mientras vive */
	char *a2[] = {"procesos", "dormir", 0};
	if (posix_spawn(&p, "/procesos", 0, 0, a2, environ)) mal("spawn dormir");
	if (waitpid(p, &st, WNOHANG) != 0) mal("WNOHANG");
	if (kill(p, 0)) mal("kill 0");
	if (kill(p, SIGTERM)) mal("kill");
	if (waitpid(p, &st, 0) != p || !WIFSIGNALED(st) || WTERMSIG(st) != SIGTERM) mal("WTERMSIG"); else printf("kill bien\n");
	if (kill(p, 0) == 0 || errno != ESRCH) mal("ESRCH");
	/* 4: fork no se puede */
	if (fork() != -1) mal("fork");
	/* 5: dup, dup2, fcntl */
	int d = open("/procesos", O_RDONLY | O_CLOEXEC); if (d < 0) mal("open");
	if (fcntl(d, F_GETFD) != FD_CLOEXEC) mal("F_GETFD");
	int d2 = dup(d); if (d2 < 0 || fcntl(d2, F_GETFD) != 0) mal("dup");
	char m1[4], m2[4]; read(d, m1, 2); read(d2, m2, 2);   /* misma posición compartida */
	if (m1[0] != 0x7f || m2[0] != 'L') mal("posicion compartida");
	if (dup2(d, 20) != 20) mal("dup2"); close(d); close(d2);
	if (lseek(20, 0, SEEK_CUR) != 4) mal("lseek tras dup2"); close(20);
	int d3 = fcntl(1, F_DUPFD_CLOEXEC, 10); if (d3 < 10 || fcntl(d3, F_GETFD) != FD_CLOEXEC) mal("F_DUPFD_CLOEXEC"); else write(d3, "dup bien\n", 9); close(d3);
	/* 6: statfs */
	struct statfs sf; if (statfs("/", &sf) || sf.f_bsize != 4096 || !sf.f_blocks) mal("statfs"); else printf("statfs bien: %llu MB libres\n", (unsigned long long)sf.f_bavail * 4096 / 1048576);
	if (fallos) { printf("FALLOS %d\n", fallos); return 1; }
	fflush(stdout);
	/* 7: execve del programa mismo (pid 1) */
	char *a3[] = {"procesos", "final", "x", 0};
	execve("/procesos", a3, environ);
	mal("execve"); return 1;
}
