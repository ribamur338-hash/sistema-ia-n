/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* One reserved, previously unused page above IST1: 0x9c000..0x9cfff.
 * UP, IF preserved. Nested gates keep the current stack instead of resetting it.
 * An allocated TLS arena (128 pages) adds its 64-KiB stack domain.
 * Calls there stay on that stack, preserving any suspended protocol caller.
 * No network handler is recursive; IRQ/NMI emergency stacks remain independent.
 */
#ifndef NET45_STACK_H
#define NET45_STACK_H
#define N45_GATE(target) \
 "pushfq\ncli\npushq %rbp\nmovq %rsp,%rbp\n" \
 "cmpq $0x9c000,%rsp\njb 1f\ncmpq $0x9d000,%rsp\njb 2f\n" \
 "cmpq $0x1f0000,%rsp\njb 1f\ncmpq $0x200000,%rsp\njae 1f\n" \
 "cmpq $128,0x88d68\njne 1f\njmp 2f\n" \
 "1: movq $0x9d000,%rsp\n" \
 "2: andq $-16,%rsp\ncall " target "\nmovq %rbp,%rsp\npopq %rbp\npopfq\nret\n"
#endif
