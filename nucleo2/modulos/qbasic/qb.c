/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* QBASIC for Sistema IA Ñ: the interpreter in one piece (see qb.h). */
#include "qb.h"
#include "qb_base.h"
#include "qb_lex.h"
#include "qb_val.h"
#include "qb_scr.h"
#include "qb_eval.h"
#include "qb_func.h"
#include "qb_print.h"
#include "qb_key.h"
#include "qb_stmt.h"
/* 2026-12-20: what does not need speed goes small, so the module stays in its place on the disk */
#pragma clang attribute push(__attribute__((minsize)), apply_to = function)
#include "qb_mas.h"
#pragma clang attribute pop
#include "qb_run.h"
#pragma clang attribute push(__attribute__((minsize)), apply_to = function)
#include "qb_file.h"
#pragma clang attribute pop
#include "qb_gfx.h"
#include "qb_snd.h"
#pragma clang attribute push(__attribute__((minsize)), apply_to = function)
#include "qb_ide.h"
#include "qb_ayuda.h"
#pragma clang attribute pop
