/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* A small ONNX engine for VOZ.MOD (2026-11-22, the Piper voice): it reads the model straight from its file and runs
 * the operators a Piper VITS voice uses (opset 15), on float32, int64 and bool tensors with numpy broadcasting.
 * Only malloc/free/memcpy/memset and libm: the same file builds on the Lenovo (to compare with onnxruntime) and in
 * the module. Tensors no longer needed are freed as the graph goes. */
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "onnx.h"

/* ---------------- protobuf ---------------- */
struct Pb { const uint8_t *p, *e; };
static uint64_t pb_var(struct Pb *b) { uint64_t v = 0; int s = 0; while (b->p < b->e) { uint8_t c = *b->p++; v |= (uint64_t)(c & 0x7f) << s; s += 7; if (c < 0x80) break; } return v; }
/* Next field: number, wire type, and for wire 2 its bytes, otherwise its value. */
static int pb_next(struct Pb *b, int *f, int *t, uint64_t *v, struct Pb *sub) {
	if (b->p >= b->e) return 0;
	uint64_t k = pb_var(b); *f = (int)(k >> 3); *t = (int)(k & 7);
	if (*t == 0) *v = pb_var(b);
	else if (*t == 1) { memcpy(v, b->p, 8); b->p += 8; }
	else if (*t == 5) { uint32_t x; memcpy(&x, b->p, 4); *v = x; b->p += 4; }
	else if (*t == 2) { uint64_t l = pb_var(b); sub->p = b->p; sub->e = b->p + l; b->p += l; }
	else return 0;
	return 1;
}
static char *pb_str(struct Pb s) { size_t n = (size_t)(s.e - s.p); char *c = malloc(n + 1); memcpy(c, s.p, n); c[n] = 0; return c; }

/* ---------------- tensors ---------------- */
static size_t dt_size(int dt) { return dt == ONNX_I64 ? 8 : dt == ONNX_BOOL ? 1 : 4; }
static int64_t numel(const int64_t *sh, int nd) { int64_t n = 1; for (int i = 0; i < nd; i++) n *= sh[i]; return n; }
static Tensor *t_new(int dt, int nd, const int64_t *sh) {
	Tensor *t = calloc(1, sizeof *t); t->dt = dt; t->nd = nd; for (int i = 0; i < nd; i++) t->sh[i] = sh[i];
	t->n = numel(sh, nd); size_t b = (size_t)t->n * dt_size(dt); t->d = malloc(b ? b : 1); if (b) memset(t->d, 0, b); return t;
}
void onnx_free_tensor(Tensor *t) { if (!t) return; if (!t->borrowed) free(t->d); free(t); }
static double t_get(const Tensor *t, int64_t i) { return t->dt == ONNX_F32 ? ((float *)t->d)[i] : t->dt == ONNX_I64 ? (double)((int64_t *)t->d)[i] : ((uint8_t *)t->d)[i]; }
static int64_t t_geti(const Tensor *t, int64_t i) { return t->dt == ONNX_I64 ? ((int64_t *)t->d)[i] : t->dt == ONNX_F32 ? (int64_t)((float *)t->d)[i] : ((uint8_t *)t->d)[i]; }

/* ---------------- the model ---------------- */
struct Attr { char *name; int type; int64_t i; float f; char *s; int64_t *ints; int nints; float *fl; int nfl; Tensor *t; };
struct Node { int op; char *opname; int nin, nout; int *in, *out; struct Attr *at; int nat; };
struct Onnx {
	struct Node *nodes; int nn;
	char **names; Tensor **val; uint8_t *init, *keep; int *last; int nv, cap;
	int *gin, ngin, *gout, ngout;
	char err[128];
	uint32_t rnd;
};
static int name_id(struct Onnx *m, const char *s) {
	if (!s[0]) return -1;
	for (int i = 0; i < m->nv; i++) if (!strcmp(m->names[i], s)) return i;
	if (m->nv == m->cap) { m->cap = m->cap ? m->cap * 2 : 1024; m->names = realloc(m->names, m->cap * sizeof *m->names); m->val = realloc(m->val, m->cap * sizeof *m->val); m->init = realloc(m->init, m->cap); m->keep = realloc(m->keep, m->cap); m->last = realloc(m->last, m->cap * sizeof(int)); }
	int i = m->nv++; m->names[i] = strdup(s); m->val[i] = 0; m->init[i] = 0; m->keep[i] = 0; m->last[i] = -1; return i;
}
static Tensor *tensor_proto(struct Pb b, char **name) {
	int64_t sh[8]; int nd = 0, dt = 1, f, t; uint64_t v; struct Pb s, raw = {0, 0}, fd = {0, 0}, id = {0, 0}; char *nm = 0;
	while (pb_next(&b, &f, &t, &v, &s)) {
		if (f == 1) { if (t == 0) sh[nd++] = (int64_t)v; else while (s.p < s.e) sh[nd++] = (int64_t)pb_var(&s); }
		else if (f == 2) dt = (int)v;
		else if (f == 8 && t == 2) nm = pb_str(s);
		else if (f == 9 && t == 2) raw = s;
		else if (f == 4 && t == 2) fd = s;
		else if (f == 7 && t == 2) id = s;
	}
	int odt = dt == 1 ? ONNX_F32 : dt == 9 ? ONNX_BOOL : ONNX_I64;
	Tensor *x = t_new(odt, nd, sh);
	if (raw.p) {
		size_t n = (size_t)(raw.e - raw.p);
		if (dt == 6) { for (int64_t i = 0; i < x->n && (size_t)(i * 4 + 4) <= n; i++) { int32_t q; memcpy(&q, raw.p + i * 4, 4); ((int64_t *)x->d)[i] = q; } }
		else memcpy(x->d, raw.p, n < (size_t)x->n * dt_size(odt) ? n : (size_t)x->n * dt_size(odt));
	} else if (fd.p) memcpy(x->d, fd.p, (size_t)(fd.e - fd.p) < (size_t)x->n * 4 ? (size_t)(fd.e - fd.p) : (size_t)x->n * 4);
	else if (id.p) { for (int64_t i = 0; i < x->n && id.p < id.e; i++) ((int64_t *)x->d)[i] = (int64_t)pb_var(&id); }
	if (name) *name = nm; else free(nm);
	return x;
}
static int op_code(const char *s);
struct Onnx *onnx_load(const uint8_t *buf, size_t len) {
	struct Onnx *m = calloc(1, sizeof *m); m->rnd = 0x12345678u;
	struct Pb b = { buf, buf + len }, g = { 0, 0 }, s; int f, t; uint64_t v;
	while (pb_next(&b, &f, &t, &v, &s)) if (f == 7 && t == 2) g = s;
	if (!g.p) { free(m); return 0; }
	int capn = 0;
	while (pb_next(&g, &f, &t, &v, &s)) {
		if (f == 1 && t == 2) {
			if (m->nn == capn) { capn = capn ? capn * 2 : 1024; m->nodes = realloc(m->nodes, capn * sizeof *m->nodes); }
			struct Node *n = &m->nodes[m->nn++]; memset(n, 0, sizeof *n);
			struct Pb q; int ff, tt; uint64_t vv;
			char *ins[32], *outs[16]; int ni = 0, no = 0;
			while (pb_next(&s, &ff, &tt, &vv, &q)) {
				if (ff == 1) ins[ni++] = pb_str(q);
				else if (ff == 2) outs[no++] = pb_str(q);
				else if (ff == 4) n->opname = pb_str(q);
				else if (ff == 5) {
					n->at = realloc(n->at, (n->nat + 1) * sizeof *n->at); struct Attr *a = &n->at[n->nat++]; memset(a, 0, sizeof *a);
					struct Pb r; int f3, t3; uint64_t v3;
					while (pb_next(&q, &f3, &t3, &v3, &r)) {
						if (f3 == 1) a->name = pb_str(r);
						else if (f3 == 2) { uint32_t u = (uint32_t)v3; memcpy(&a->f, &u, 4); }
						else if (f3 == 3) a->i = (int64_t)v3;
						else if (f3 == 4) a->s = pb_str(r);
						else if (f3 == 5) a->t = tensor_proto(r, 0);
						else if (f3 == 7) { if (t3 == 5) { a->fl = realloc(a->fl, (a->nfl + 1) * 4); uint32_t u = (uint32_t)v3; memcpy(&a->fl[a->nfl++], &u, 4); } else { int k = (int)((r.e - r.p) / 4); a->fl = realloc(a->fl, (a->nfl + k) * 4); memcpy(a->fl + a->nfl, r.p, k * 4); a->nfl += k; } }
						else if (f3 == 8) { if (t3 == 0) { a->ints = realloc(a->ints, (a->nints + 1) * 8); a->ints[a->nints++] = (int64_t)v3; } else while (r.p < r.e) { a->ints = realloc(a->ints, (a->nints + 1) * 8); a->ints[a->nints++] = (int64_t)pb_var(&r); } }
					}
				}
			}
			n->nin = ni; n->nout = no; n->in = malloc((ni + 1) * sizeof(int)); n->out = malloc((no + 1) * sizeof(int));
			for (int i = 0; i < ni; i++) { n->in[i] = name_id(m, ins[i]); free(ins[i]); }
			for (int i = 0; i < no; i++) { n->out[i] = name_id(m, outs[i]); free(outs[i]); }
			n->op = op_code(n->opname ? n->opname : "");
		} else if (f == 5 && t == 2) {
			char *nm = 0; Tensor *x = tensor_proto(s, &nm); int id = name_id(m, nm ? nm : "?"); free(nm);
			m->val[id] = x; m->init[id] = 1;
		} else if ((f == 11 || f == 12) && t == 2) {
			struct Pb q; int ff, tt; uint64_t vv; char *nm = 0;
			while (pb_next(&s, &ff, &tt, &vv, &q)) if (ff == 1) nm = pb_str(q);
			if (nm) { int id = name_id(m, nm); free(nm);
				if (f == 11) { if (!m->init[id]) { m->gin = realloc(m->gin, (m->ngin + 1) * sizeof(int)); m->gin[m->ngin++] = id; } }
				else { m->gout = realloc(m->gout, (m->ngout + 1) * sizeof(int)); m->gout[m->ngout++] = id; m->keep[id] = 1; } }
		}
	}
	for (int i = 0; i < m->nn; i++) for (int k = 0; k < m->nodes[i].nin; k++) if (m->nodes[i].in[k] >= 0) m->last[m->nodes[i].in[k]] = i;
	return m;
}
const char *onnx_error(struct Onnx *m) { return m->err; }
int onnx_set_input(struct Onnx *m, const char *name, Tensor *t) {
	for (int i = 0; i < m->ngin; i++) if (!strcmp(m->names[m->gin[i]], name)) { onnx_free_tensor(m->val[m->gin[i]]); m->val[m->gin[i]] = t; m->keep[m->gin[i]] = 0; return 1; }
	return 0;
}
Tensor *onnx_output(struct Onnx *m, const char *name) { for (int i = 0; i < m->ngout; i++) if (!strcmp(m->names[m->gout[i]], name)) return m->val[m->gout[i]]; return 0; }
Tensor *onnx_tensor(int dt, int nd, const int64_t *sh) { return t_new(dt, nd, sh); }

/* ---------------- helpers ---------------- */
static struct Attr *A(struct Node *n, const char *name) { for (int i = 0; i < n->nat; i++) if (n->at[i].name && !strcmp(n->at[i].name, name)) return &n->at[i]; return 0; }
static int64_t Ai(struct Node *n, const char *name, int64_t d) { struct Attr *a = A(n, name); return a ? a->i : d; }
static float Af(struct Node *n, const char *name, float d) { struct Attr *a = A(n, name); return a ? a->f : d; }
static int64_t ax(int64_t a, int nd) { return a < 0 ? a + nd : a; }
/* Broadcast of two shapes: the output shape and each input's strides over it (0 where it repeats). */
static int bcast(const Tensor *a, const Tensor *b, int64_t *sh, int64_t *sa, int64_t *sb) {
	int nd = a->nd > b->nd ? a->nd : b->nd;
	for (int i = 0; i < nd; i++) {
		int ia = i - (nd - a->nd), ib = i - (nd - b->nd);
		int64_t da = ia >= 0 ? a->sh[ia] : 1, db = ib >= 0 ? b->sh[ib] : 1;
		sh[i] = da == 1 ? db : da;
	}
	int64_t ka = 1, kb = 1;
	for (int i = nd - 1; i >= 0; i--) {
		int ia = i - (nd - a->nd), ib = i - (nd - b->nd);
		int64_t da = ia >= 0 ? a->sh[ia] : 1, db = ib >= 0 ? b->sh[ib] : 1;
		sa[i] = da == 1 ? 0 : ka; sb[i] = db == 1 ? 0 : kb; ka *= da; kb *= db;
	}
	return nd;
}
static void strides_of(const Tensor *t, int64_t *st) { int64_t k = 1; for (int i = t->nd - 1; i >= 0; i--) { st[i] = k; k *= t->sh[i]; } }

enum { O_ADD = 1, O_SUB, O_MUL, O_DIV, O_POW, O_EQ, O_LT, O_LE, O_GE, O_AND, O_WHERE, O_SQRT, O_ERF, O_TANH, O_SIG, O_RELU, O_LRELU, O_NEG, O_EXP,
	O_SOFTPLUS, O_CEIL, O_NOT, O_CAST, O_CLIP, O_SHAPE, O_UNSQ, O_SQ, O_RESHAPE, O_TRANSPOSE, O_CONCAT, O_SLICE, O_GATHER, O_EXPAND, O_COS,
	O_RANGE, O_SPLIT, O_PAD, O_CUMSUM, O_NONZERO, O_GATHERE, O_GATHERND, O_SCATTERND, O_RMEAN, O_RSUM, O_RMAX, O_SOFTMAX, O_MATMUL, O_CONV,
	O_CONVT, O_RANDN, O_IDENTITY, O_CONST };
static int op_code(const char *s) {
	static const char *nm[] = { "", "Add", "Sub", "Mul", "Div", "Pow", "Equal", "Less", "LessOrEqual", "GreaterOrEqual", "And", "Where", "Sqrt", "Erf",
		"Tanh", "Sigmoid", "Relu", "LeakyRelu", "Neg", "Exp", "Softplus", "Ceil", "Not", "Cast", "Clip", "Shape", "Unsqueeze", "Squeeze", "Reshape",
		"Transpose", "Concat", "Slice", "Gather", "Expand", "ConstantOfShape", "Range", "Split", "Pad", "CumSum", "NonZero", "GatherElements",
		"GatherND", "ScatterND", "ReduceMean", "ReduceSum", "ReduceMax", "Softmax", "MatMul", "Conv", "ConvTranspose", "RandomNormalLike",
		"Identity", "Constant" };
	for (int i = 1; i < (int)(sizeof nm / sizeof nm[0]); i++) if (!strcmp(nm[i], s)) return i;
	return 0;
}
/* ---------------- elementwise ---------------- */
static Tensor *binary(int op, const Tensor *a, const Tensor *b) {
	int64_t sh[8], sa[8], sb[8]; int nd = bcast(a, b, sh, sa, sb);
	int odt = (op >= O_EQ && op <= O_AND) ? ONNX_BOOL : a->dt;
	Tensor *o = t_new(odt, nd, sh);
	int64_t idx[8] = { 0 }, pa = 0, pb = 0;
	int fa = a->dt == ONNX_F32 && b->dt == ONNX_F32;
	/* Fast case: same shape, or b one value. */
	if (fa && odt == ONNX_F32 && (a->n == o->n) && (b->n == o->n || b->n == 1)) {
		const float *x = a->d, *y = b->d; float *z = o->d; int64_t n = o->n;
		if (b->n == 1) { float c = y[0]; switch (op) { case O_ADD: for (int64_t i = 0; i < n; i++) z[i] = x[i] + c; return o; case O_SUB: for (int64_t i = 0; i < n; i++) z[i] = x[i] - c; return o; case O_MUL: for (int64_t i = 0; i < n; i++) z[i] = x[i] * c; return o; case O_DIV: for (int64_t i = 0; i < n; i++) z[i] = x[i] / c; return o; } }
		else { switch (op) { case O_ADD: for (int64_t i = 0; i < n; i++) z[i] = x[i] + y[i]; return o; case O_SUB: for (int64_t i = 0; i < n; i++) z[i] = x[i] - y[i]; return o; case O_MUL: for (int64_t i = 0; i < n; i++) z[i] = x[i] * y[i]; return o; case O_DIV: for (int64_t i = 0; i < n; i++) z[i] = x[i] / y[i]; return o; } }
	}
	for (int64_t i = 0; i < o->n; i++) {
		if (odt == ONNX_F32) {
			float x = (float)t_get(a, pa), y = (float)t_get(b, pb), r = 0;
			switch (op) { case O_ADD: r = x + y; break; case O_SUB: r = x - y; break; case O_MUL: r = x * y; break; case O_DIV: r = x / y; break; case O_POW: r = y == 2.0f ? x * x : y == 0.5f ? sqrtf(x) : powf(x, y); break; }
			((float *)o->d)[i] = r;
		} else if (odt == ONNX_I64) {
			int64_t x = t_geti(a, pa), y = t_geti(b, pb), r = 0;
			switch (op) { case O_ADD: r = x + y; break; case O_SUB: r = x - y; break; case O_MUL: r = x * y; break; case O_DIV: r = y ? x / y : 0; break; case O_POW: { r = 1; for (int64_t k = 0; k < y; k++) r *= x; } break; }
			((int64_t *)o->d)[i] = r;
		} else {
			double x = t_get(a, pa), y = t_get(b, pb); int r = 0;
			switch (op) { case O_EQ: r = x == y; break; case O_LT: r = x < y; break; case O_LE: r = x <= y; break; case O_GE: r = x >= y; break; case O_AND: r = x != 0 && y != 0; break; }
			((uint8_t *)o->d)[i] = (uint8_t)r;
		}
		for (int k = nd - 1; k >= 0; k--) { idx[k]++; pa += sa[k]; pb += sb[k]; if (idx[k] < sh[k]) break; pa -= sa[k] * sh[k]; pb -= sb[k] * sh[k]; idx[k] = 0; }
	}
	return o;
}
static Tensor *where(const Tensor *c, const Tensor *x, const Tensor *y) {
	int64_t s1[8], a1[8], b1[8]; int nd1 = bcast(c, x, s1, a1, b1);
	Tensor tmp; memset(&tmp, 0, sizeof tmp); tmp.nd = nd1; for (int i = 0; i < nd1; i++) tmp.sh[i] = s1[i];
	int64_t sh[8], st[8], sy[8]; int nd = bcast(&tmp, y, sh, st, sy);
	Tensor *o = t_new(x->dt, nd, sh);
	/* strides of c and x over the final shape */
	int64_t sc[8], sx[8];
	for (int i = 0; i < nd; i++) {
		int ic = i - (nd - c->nd), ix = i - (nd - x->nd);
		sc[i] = sx[i] = 0;
		(void)ic; (void)ix;
	}
	{ int64_t k = 1; for (int i = c->nd - 1; i >= 0; i--) { int j = i + (nd - c->nd); sc[j] = c->sh[i] == 1 ? 0 : k; k *= c->sh[i]; } }
	{ int64_t k = 1; for (int i = x->nd - 1; i >= 0; i--) { int j = i + (nd - x->nd); sx[j] = x->sh[i] == 1 ? 0 : k; k *= x->sh[i]; } }
	int64_t idx[8] = { 0 }, pc = 0, px = 0, py = 0; size_t es = dt_size(x->dt);
	for (int64_t i = 0; i < o->n; i++) {
		int cv = ((uint8_t *)c->d)[pc] != 0;
		memcpy((uint8_t *)o->d + i * es, cv ? (uint8_t *)x->d + px * es : (uint8_t *)y->d + py * es, es);
		for (int k = nd - 1; k >= 0; k--) { idx[k]++; pc += sc[k]; px += sx[k]; py += sy[k]; if (idx[k] < sh[k]) break; pc -= sc[k] * sh[k]; px -= sx[k] * sh[k]; py -= sy[k] * sh[k]; idx[k] = 0; }
	}
	return o;
}
static Tensor *unary(int op, struct Node *n, const Tensor *a) {
	if (op == O_NOT) { Tensor *o = t_new(ONNX_BOOL, a->nd, a->sh); for (int64_t i = 0; i < a->n; i++) ((uint8_t *)o->d)[i] = !((uint8_t *)a->d)[i]; return o; }
	if (op == O_NEG && a->dt == ONNX_I64) { Tensor *o = t_new(ONNX_I64, a->nd, a->sh); for (int64_t i = 0; i < a->n; i++) ((int64_t *)o->d)[i] = -((int64_t *)a->d)[i]; return o; }
	Tensor *o = t_new(ONNX_F32, a->nd, a->sh); const float *x = a->d; float *z = o->d; float al = Af(n, "alpha", 0.01f);
	if (a->dt != ONNX_F32) { for (int64_t i = 0; i < a->n; i++) z[i] = (float)t_get(a, i); x = z; }
	for (int64_t i = 0; i < a->n; i++) {
		float v = x[i];
		switch (op) {
		case O_SQRT: z[i] = sqrtf(v); break; case O_ERF: z[i] = erff(v); break; case O_TANH: z[i] = tanhf(v); break;
		case O_SIG: z[i] = 1.0f / (1.0f + expf(-v)); break; case O_RELU: z[i] = v > 0 ? v : 0; break; case O_LRELU: z[i] = v > 0 ? v : v * al; break;
		case O_NEG: z[i] = -v; break; case O_EXP: z[i] = expf(v); break; case O_SOFTPLUS: z[i] = v > 20 ? v : log1pf(expf(v)); break;
		case O_CEIL: z[i] = ceilf(v); break; case O_COS: z[i] = cosf(v); break;
		}
	}
	return o;
}
static Tensor *cast(const Tensor *a, int to) {
	int dt = to == 1 ? ONNX_F32 : to == 9 ? ONNX_BOOL : ONNX_I64;
	Tensor *o = t_new(dt, a->nd, a->sh);
	for (int64_t i = 0; i < a->n; i++) {
		if (dt == ONNX_F32) ((float *)o->d)[i] = (float)t_get(a, i);
		else if (dt == ONNX_I64) ((int64_t *)o->d)[i] = a->dt == ONNX_F32 ? (int64_t)((float *)a->d)[i] : t_geti(a, i);
		else ((uint8_t *)o->d)[i] = t_get(a, i) != 0;
	}
	return o;
}
/* ---------------- shapes ---------------- */
static Tensor *reshape_to(const Tensor *a, int nd, const int64_t *sh) { Tensor *o = t_new(a->dt, nd, sh); memcpy(o->d, a->d, (size_t)a->n * dt_size(a->dt)); return o; }
static Tensor *transpose(const Tensor *a, const int64_t *perm) {
	int64_t sh[8], st[8], pst[8]; strides_of(a, st);
	for (int i = 0; i < a->nd; i++) { sh[i] = a->sh[perm[i]]; pst[i] = st[perm[i]]; }
	Tensor *o = t_new(a->dt, a->nd, sh); size_t es = dt_size(a->dt);
	int64_t idx[8] = { 0 }, p = 0; int nd = a->nd;
	if (es == 4) { const uint32_t *x = a->d; uint32_t *z = o->d; for (int64_t i = 0; i < o->n; i++) { z[i] = x[p]; for (int k = nd - 1; k >= 0; k--) { idx[k]++; p += pst[k]; if (idx[k] < sh[k]) break; p -= pst[k] * sh[k]; idx[k] = 0; } } }
	else for (int64_t i = 0; i < o->n; i++) { memcpy((uint8_t *)o->d + i * es, (uint8_t *)a->d + p * es, es); for (int k = nd - 1; k >= 0; k--) { idx[k]++; p += pst[k]; if (idx[k] < sh[k]) break; p -= pst[k] * sh[k]; idx[k] = 0; } }
	return o;
}
static Tensor *concat(Tensor **in, int k, int64_t axis) {
	int nd = in[0]->nd; axis = ax(axis, nd); int64_t sh[8]; for (int i = 0; i < nd; i++) sh[i] = in[0]->sh[i];
	sh[axis] = 0; for (int i = 0; i < k; i++) sh[axis] += in[i]->sh[axis];
	Tensor *o = t_new(in[0]->dt, nd, sh); size_t es = dt_size(o->dt);
	int64_t outer = 1, inner = 1; for (int i = 0; i < axis; i++) outer *= sh[i]; for (int i = axis + 1; i < nd; i++) inner *= sh[i];
	uint8_t *z = o->d;
	for (int64_t q = 0; q < outer; q++) for (int i = 0; i < k; i++) { size_t b = (size_t)(in[i]->sh[axis] * inner) * es; memcpy(z, (uint8_t *)in[i]->d + q * b, b); z += b; }
	return o;
}
static Tensor *slice(const Tensor *a, const Tensor *st, const Tensor *en, const Tensor *axs, const Tensor *sp) {
	int64_t s[8], e[8], k[8]; for (int i = 0; i < a->nd; i++) { s[i] = 0; e[i] = a->sh[i]; k[i] = 1; }
	for (int64_t j = 0; j < st->n; j++) {
		int64_t x = axs ? ax(t_geti(axs, j), a->nd) : j; int64_t d = a->sh[x];
		int64_t step = sp ? t_geti(sp, j) : 1, b = t_geti(st, j), c = t_geti(en, j);
		if (b < 0) b += d; if (c < 0) c += d;
		if (step > 0) { if (b < 0) b = 0; if (b > d) b = d; if (c < 0) c = 0; if (c > d) c = d; }
		else { if (b < 0) b = -1; if (b > d - 1) b = d - 1; if (c < -1) c = -1; if (c > d - 1) c = d - 1; }
		s[x] = b; e[x] = c; k[x] = step;
	}
	int64_t sh[8]; for (int i = 0; i < a->nd; i++) { int64_t len = k[i] > 0 ? (e[i] - s[i] + k[i] - 1) / k[i] : (s[i] - e[i] + (-k[i]) - 1) / (-k[i]); sh[i] = len > 0 ? len : 0; }
	Tensor *o = t_new(a->dt, a->nd, sh); size_t es = dt_size(a->dt); int64_t ast[8]; strides_of(a, ast);
	int64_t idx[8] = { 0 };
	for (int64_t i = 0; i < o->n; i++) {
		int64_t p = 0; for (int d = 0; d < a->nd; d++) p += (s[d] + idx[d] * k[d]) * ast[d];
		memcpy((uint8_t *)o->d + i * es, (uint8_t *)a->d + p * es, es);
		for (int d = a->nd - 1; d >= 0; d--) { if (++idx[d] < sh[d]) break; idx[d] = 0; }
	}
	return o;
}
static Tensor *gather(const Tensor *a, const Tensor *ind, int64_t axis) {
	axis = ax(axis, a->nd); int64_t sh[8]; int nd = 0;
	for (int i = 0; i < axis; i++) sh[nd++] = a->sh[i];
	for (int i = 0; i < ind->nd; i++) sh[nd++] = ind->sh[i];
	for (int i = axis + 1; i < a->nd; i++) sh[nd++] = a->sh[i];
	Tensor *o = t_new(a->dt, nd, sh); size_t es = dt_size(a->dt);
	int64_t outer = 1, inner = 1; for (int i = 0; i < axis; i++) outer *= a->sh[i]; for (int i = axis + 1; i < a->nd; i++) inner *= a->sh[i];
	uint8_t *z = o->d; int64_t d = a->sh[axis];
	for (int64_t q = 0; q < outer; q++) for (int64_t j = 0; j < ind->n; j++) { int64_t x = t_geti(ind, j); if (x < 0) x += d; if (x < 0 || x >= d) x = 0; memcpy(z, (uint8_t *)a->d + ((q * d + x) * inner) * es, (size_t)inner * es); z += inner * es; }
	return o;
}
static Tensor *expand(const Tensor *a, const Tensor *shape) {
	Tensor t; memset(&t, 0, sizeof t); t.nd = (int)shape->n; for (int i = 0; i < t.nd; i++) t.sh[i] = t_geti(shape, i);
	int64_t sh[8], sa[8], sb[8]; int nd = bcast(a, &t, sh, sa, sb);
	Tensor *o = t_new(a->dt, nd, sh); size_t es = dt_size(a->dt); int64_t idx[8] = { 0 }, p = 0;
	for (int64_t i = 0; i < o->n; i++) {
		memcpy((uint8_t *)o->d + i * es, (uint8_t *)a->d + p * es, es);
		for (int k = nd - 1; k >= 0; k--) { idx[k]++; p += sa[k]; if (idx[k] < sh[k]) break; p -= sa[k] * sh[k]; idx[k] = 0; }
	}
	return o;
}
static Tensor *pad(struct Node *n, const Tensor *a, const Tensor *pads, const Tensor *cv) {
	int nd = a->nd; int64_t lo[8], hi[8], sh[8];
	for (int i = 0; i < nd; i++) { lo[i] = t_geti(pads, i); hi[i] = t_geti(pads, i + nd); sh[i] = a->sh[i] + lo[i] + hi[i]; }
	struct Attr *ma = A(n, "mode"); int reflect = ma && ma->s && ma->s[0] == 'r', edge = ma && ma->s && ma->s[0] == 'e';
	Tensor *o = t_new(a->dt, nd, sh); size_t es = dt_size(a->dt);
	double c = cv && cv->n ? t_get(cv, 0) : 0;
	int64_t ast[8]; strides_of(a, ast); int64_t idx[8] = { 0 };
	for (int64_t i = 0; i < o->n; i++) {
		int64_t p = 0; int out = 0;
		for (int d = 0; d < nd; d++) {
			int64_t x = idx[d] - lo[d], L = a->sh[d];
			if (x < 0 || x >= L) { if (reflect) { while (x < 0 || x >= L) { if (x < 0) x = -x; if (x >= L) x = 2 * (L - 1) - x; } } else if (edge) x = x < 0 ? 0 : L - 1; else { out = 1; break; } }
			p += x * ast[d];
		}
		if (out) { if (a->dt == ONNX_F32) ((float *)o->d)[i] = (float)c; else if (a->dt == ONNX_I64) ((int64_t *)o->d)[i] = (int64_t)c; else ((uint8_t *)o->d)[i] = c != 0; }
		else memcpy((uint8_t *)o->d + i * es, (uint8_t *)a->d + p * es, es);
		for (int d = nd - 1; d >= 0; d--) { if (++idx[d] < sh[d]) break; idx[d] = 0; }
	}
	return o;
}
static Tensor *reduce(int op, const Tensor *a, const int64_t *axes, int nax, int keep) {
	int red[8] = { 0 }; if (!nax) for (int i = 0; i < a->nd; i++) red[i] = 1; else for (int i = 0; i < nax; i++) red[ax(axes[i], a->nd)] = 1;
	int64_t sh[8], osh[8]; int ond = 0;
	for (int i = 0; i < a->nd; i++) { sh[i] = red[i] ? 1 : a->sh[i]; if (keep || !red[i]) osh[ond++] = sh[i]; }
	Tensor *o = t_new(ONNX_F32, ond, osh); float *z = o->d;
	int64_t ost[8]; { int64_t k = 1; for (int i = a->nd - 1; i >= 0; i--) { ost[i] = red[i] ? 0 : k; k *= sh[i]; } }
	int64_t cnt = a->n / (o->n ? o->n : 1);
	if (op == O_RMAX) for (int64_t i = 0; i < o->n; i++) z[i] = -INFINITY;
	int64_t idx[8] = { 0 }, p = 0;
	for (int64_t i = 0; i < a->n; i++) {
		float v = (float)t_get(a, i);
		if (op == O_RMAX) { if (v > z[p]) z[p] = v; } else z[p] += v;
		for (int k = a->nd - 1; k >= 0; k--) { idx[k]++; p += ost[k]; if (idx[k] < a->sh[k]) break; p -= ost[k] * a->sh[k]; idx[k] = 0; }
	}
	if (op == O_RMEAN) for (int64_t i = 0; i < o->n; i++) z[i] /= (float)cnt;
	return o;
}
static Tensor *softmax(const Tensor *a, int64_t axis) {
	axis = ax(axis, a->nd); Tensor *o = t_new(ONNX_F32, a->nd, a->sh);
	int64_t outer = 1, inner = 1, d = a->sh[axis]; for (int i = 0; i < axis; i++) outer *= a->sh[i]; for (int i = axis + 1; i < a->nd; i++) inner *= a->sh[i];
	const float *x = a->d; float *z = o->d;
	for (int64_t q = 0; q < outer; q++) for (int64_t r = 0; r < inner; r++) {
		const float *xp = x + q * d * inner + r; float *zp = z + q * d * inner + r; float mx = -INFINITY, s = 0;
		for (int64_t j = 0; j < d; j++) if (xp[j * inner] > mx) mx = xp[j * inner];
		for (int64_t j = 0; j < d; j++) { float e = expf(xp[j * inner] - mx); zp[j * inner] = e; s += e; }
		for (int64_t j = 0; j < d; j++) zp[j * inner] /= s;
	}
	return o;
}
/* C[M,N] += A[M,K] * B[K,N] (rows contiguous) */
static void gemm(const float *a, const float *b, float *c, int64_t M, int64_t K, int64_t N, int64_t lda, int64_t ldb, int64_t ldc) {
	for (int64_t i = 0; i < M; i++) { float *cr = c + i * ldc; const float *ar = a + i * lda;
		for (int64_t k = 0; k < K; k++) { float av = ar[k]; if (av == 0) continue; const float *br = b + k * ldb; for (int64_t j = 0; j < N; j++) cr[j] += av * br[j]; } }
}
static Tensor *matmul(const Tensor *a, const Tensor *b) {
	Tensor A_ = *a, B_ = *b; int va = 0, vb = 0;
	if (A_.nd == 1) { A_.nd = 2; A_.sh[1] = A_.sh[0]; A_.sh[0] = 1; va = 1; }
	if (B_.nd == 1) { B_.nd = 2; B_.sh[1] = 1; vb = 1; }
	int64_t M = A_.sh[A_.nd - 2], K = A_.sh[A_.nd - 1], N = B_.sh[B_.nd - 1];
	Tensor ba = A_, bb = B_; ba.nd -= 2; bb.nd -= 2;
	int64_t bsh[8], sa[8], sb[8]; int bnd = bcast(&ba, &bb, bsh, sa, sb);
	int64_t sh[8]; for (int i = 0; i < bnd; i++) sh[i] = bsh[i]; sh[bnd] = M; sh[bnd + 1] = N;
	Tensor *o = t_new(ONNX_F32, bnd + 2, sh);
	int64_t nb = numel(bsh, bnd), idx[8] = { 0 }, pa = 0, pb = 0;
	for (int64_t q = 0; q < nb; q++) {
		gemm((const float *)a->d + pa * M * K, (const float *)b->d + pb * K * N, (float *)o->d + q * M * N, M, K, N, K, N, N);
		for (int k = bnd - 1; k >= 0; k--) { idx[k]++; pa += sa[k]; pb += sb[k]; if (idx[k] < bsh[k]) break; pa -= sa[k] * bsh[k]; pb -= sb[k] * bsh[k]; idx[k] = 0; }
	}
	if (va || vb) { int nd = o->nd; int64_t s2[8]; int j = 0; for (int i = 0; i < nd; i++) { if (va && i == nd - 2) continue; if (vb && i == nd - 1) continue; s2[j++] = o->sh[i]; } o->nd = j; for (int i = 0; i < j; i++) o->sh[i] = s2[i]; }
	return o;
}
/* 1-D convolution: x [N,C,L], w [M,C/g,K], b [M]. Through columns and a product per group. */
static Tensor *conv(struct Node *n, const Tensor *x, const Tensor *w, const Tensor *bias) {
	struct Attr *pa = A(n, "pads"), *sa = A(n, "strides"), *da = A(n, "dilations");
	int64_t g = Ai(n, "group", 1), p0 = pa ? pa->ints[0] : 0, p1 = pa && pa->nints > 1 ? pa->ints[1] : p0, s = sa ? sa->ints[0] : 1, d = da ? da->ints[0] : 1;
	int64_t N = x->sh[0], C = x->sh[1], L = x->sh[2], M = w->sh[0], Cg = w->sh[1], K = w->sh[2], Mg = M / g;
	int64_t Lo = (L + p0 + p1 - d * (K - 1) - 1) / s + 1;
	int64_t sh[3] = { N, M, Lo }; Tensor *o = t_new(ONNX_F32, 3, sh);
	float *col = malloc((size_t)(Cg * K * Lo) * 4);
	for (int64_t nb = 0; nb < N; nb++) for (int64_t gi = 0; gi < g; gi++) {
		const float *xp = (const float *)x->d + (nb * C + gi * Cg) * L;
		for (int64_t c = 0; c < Cg; c++) for (int64_t k = 0; k < K; k++) { float *cr = col + (c * K + k) * Lo; int64_t off = k * d - p0;
			for (int64_t t = 0; t < Lo; t++) { int64_t q = t * s + off; cr[t] = q >= 0 && q < L ? xp[c * L + q] : 0; } }
		float *op = (float *)o->d + (nb * M + gi * Mg) * Lo;
		if (bias) for (int64_t m = 0; m < Mg; m++) { float bv = ((const float *)bias->d)[gi * Mg + m]; for (int64_t t = 0; t < Lo; t++) op[m * Lo + t] = bv; }
		gemm((const float *)w->d + gi * Mg * Cg * K, col, op, Mg, Cg * K, Lo, Cg * K, Lo, Lo);
	}
	free(col); return o;
}
/* 1-D transposed convolution: x [N,C,L], w [C,M/g,K]. */
static Tensor *convt(struct Node *n, const Tensor *x, const Tensor *w, const Tensor *bias) {
	struct Attr *pa = A(n, "pads"), *sa = A(n, "strides"), *da = A(n, "dilations"), *opa = A(n, "output_padding");
	int64_t g = Ai(n, "group", 1), p0 = pa ? pa->ints[0] : 0, p1 = pa && pa->nints > 1 ? pa->ints[1] : p0, s = sa ? sa->ints[0] : 1, d = da ? da->ints[0] : 1, op_ = opa ? opa->ints[0] : 0;
	int64_t N = x->sh[0], C = x->sh[1], L = x->sh[2], Mg = w->sh[1], K = w->sh[2], Cg = C / g, M = Mg * g;
	int64_t Lo = (L - 1) * s - p0 - p1 + d * (K - 1) + 1 + op_;
	int64_t sh[3] = { N, M, Lo }; Tensor *o = t_new(ONNX_F32, 3, sh);
	float *tmp = malloc((size_t)(Mg * K * L) * 4), *wt = malloc((size_t)(Mg * K * Cg) * 4);
	for (int64_t nb = 0; nb < N; nb++) for (int64_t gi = 0; gi < g; gi++) {
		const float *wg = (const float *)w->d + gi * Cg * Mg * K;
		for (int64_t c = 0; c < Cg; c++) for (int64_t mk = 0; mk < Mg * K; mk++) wt[mk * Cg + c] = wg[c * Mg * K + mk];
		memset(tmp, 0, (size_t)(Mg * K * L) * 4);
		gemm(wt, (const float *)x->d + (nb * C + gi * Cg) * L, tmp, Mg * K, Cg, L, Cg, L, L);
		float *op = (float *)o->d + (nb * M + gi * Mg) * Lo;
		for (int64_t m = 0; m < Mg; m++) { float bv = bias ? ((const float *)bias->d)[gi * Mg + m] : 0; for (int64_t t = 0; t < Lo; t++) op[m * Lo + t] = bv;
			for (int64_t k = 0; k < K; k++) { const float *tr = tmp + (m * K + k) * L; for (int64_t t = 0; t < L; t++) { int64_t q = t * s + k * d - p0; if (q >= 0 && q < Lo) op[m * Lo + q] += tr[t]; } } }
	}
	free(tmp); free(wt); return o;
}
static float randn(struct Onnx *m) {
	float u1, u2; do { m->rnd = m->rnd * 1664525u + 1013904223u; u1 = (float)((m->rnd >> 8) + 1) / 16777217.0f; m->rnd = m->rnd * 1664525u + 1013904223u; u2 = (float)(m->rnd >> 8) / 16777216.0f; } while (u1 <= 0);
	return sqrtf(-2.0f * logf(u1)) * cosf(6.2831853f * u2);
}

/* ---------------- running ---------------- */
#define IN(k) (n->nin > (k) && n->in[k] >= 0 ? m->val[n->in[k]] : (Tensor *)0)
int onnx_run(struct Onnx *m) {
	m->err[0] = 0;
	for (int ni = 0; ni < m->nn; ni++) {
		struct Node *n = &m->nodes[ni]; Tensor *o = 0, *a = IN(0), *b = IN(1);
		for (int k = 0; k < n->nin; k++) if (n->in[k] >= 0 && !m->val[n->in[k]]) { snprintf(m->err, sizeof m->err, "falta %s en %s", m->names[n->in[k]], n->opname); return 0; }
		switch (n->op) {
		case O_ADD: case O_SUB: case O_MUL: case O_DIV: case O_POW: case O_EQ: case O_LT: case O_LE: case O_GE: case O_AND: o = binary(n->op, a, b); break;
		case O_WHERE: o = where(a, b, IN(2)); break;
		case O_SQRT: case O_ERF: case O_TANH: case O_SIG: case O_RELU: case O_LRELU: case O_NEG: case O_EXP: case O_SOFTPLUS: case O_CEIL: case O_NOT: o = unary(n->op, n, a); break;
		case O_CAST: o = cast(a, (int)Ai(n, "to", 1)); break;
		case O_CLIP: { o = t_new(a->dt, a->nd, a->sh); Tensor *lo = IN(1), *hi = IN(2); double l = lo ? t_get(lo, 0) : -INFINITY, h = hi ? t_get(hi, 0) : INFINITY;
			for (int64_t i = 0; i < a->n; i++) { double v = t_get(a, i); v = v < l ? l : v > h ? h : v; if (a->dt == ONNX_F32) ((float *)o->d)[i] = (float)v; else ((int64_t *)o->d)[i] = (int64_t)v; } } break;
		case O_SHAPE: { int64_t s1 = a->nd; o = t_new(ONNX_I64, 1, &s1); for (int i = 0; i < a->nd; i++) ((int64_t *)o->d)[i] = a->sh[i]; } break;
		case O_UNSQ: { int64_t sh[8]; int nd = a->nd + (int)b->n, used[8] = { 0 }; for (int64_t j = 0; j < b->n; j++) used[ax(t_geti(b, j), nd)] = 1;
			for (int i = 0, k = 0; i < nd; i++) sh[i] = used[i] ? 1 : a->sh[k++]; o = reshape_to(a, nd, sh); } break;
		case O_SQ: { int64_t sh[8]; int nd = 0, drop[8] = { 0 }; if (b) for (int64_t j = 0; j < b->n; j++) drop[ax(t_geti(b, j), a->nd)] = 1; else for (int i = 0; i < a->nd; i++) drop[i] = a->sh[i] == 1;
			for (int i = 0; i < a->nd; i++) if (!drop[i]) sh[nd++] = a->sh[i]; o = reshape_to(a, nd, sh); } break;
		case O_RESHAPE: { int64_t sh[8]; int nd = (int)b->n, inf = -1; int64_t known = 1;
			for (int i = 0; i < nd; i++) { sh[i] = t_geti(b, i); if (sh[i] == 0 && !Ai(n, "allowzero", 0)) sh[i] = a->sh[i]; if (sh[i] == -1) inf = i; else known *= sh[i]; }
			if (inf >= 0) sh[inf] = known ? a->n / known : 0; o = reshape_to(a, nd, sh); } break;
		case O_TRANSPOSE: { struct Attr *p = A(n, "perm"); int64_t perm[8]; for (int i = 0; i < a->nd; i++) perm[i] = p ? p->ints[i] : a->nd - 1 - i; o = transpose(a, perm); } break;
		case O_CONCAT: { Tensor *in[32]; int k = 0; for (int i = 0; i < n->nin; i++) if (n->in[i] >= 0) in[k++] = m->val[n->in[i]]; o = concat(in, k, Ai(n, "axis", 0)); } break;
		case O_SLICE: o = slice(a, b, IN(2), IN(3), IN(4)); break;
		case O_GATHER: o = gather(a, b, Ai(n, "axis", 0)); break;
		case O_EXPAND: o = expand(a, b); break;
		case O_COS: { /* ConstantOfShape */ struct Attr *v = A(n, "value"); int64_t sh[8]; int nd = (int)a->n; for (int i = 0; i < nd; i++) sh[i] = t_geti(a, i);
			o = t_new(v && v->t ? v->t->dt : ONNX_F32, nd, sh); if (v && v->t) { size_t es = dt_size(o->dt); for (int64_t i = 0; i < o->n; i++) memcpy((uint8_t *)o->d + i * es, v->t->d, es); } } break;
		case O_RANGE: { double s0 = t_get(a, 0), l = t_get(b, 0), dlt = t_get(IN(2), 0); int64_t cnt = (int64_t)ceil((l - s0) / dlt); if (cnt < 0) cnt = 0;
			o = t_new(a->dt, 1, &cnt); for (int64_t i = 0; i < cnt; i++) { if (a->dt == ONNX_F32) ((float *)o->d)[i] = (float)(s0 + i * dlt); else ((int64_t *)o->d)[i] = (int64_t)(s0 + i * dlt); } } break;
		case O_SPLIT: { int64_t axis = ax(Ai(n, "axis", 0), a->nd), parts[16], at = 0; Tensor *sp = IN(1);
			for (int i = 0; i < n->nout; i++) parts[i] = sp ? t_geti(sp, i) : a->sh[axis] / n->nout;
			for (int i = 0; i < n->nout; i++) { int64_t s1 = at, e1 = at + parts[i], ax1 = axis; Tensor ts = { ONNX_I64, 1, { 1 }, 1, &s1, 1 }, te = { ONNX_I64, 1, { 1 }, 1, &e1, 1 }, tx = { ONNX_I64, 1, { 1 }, 1, &ax1, 1 };
				Tensor *r = slice(a, &ts, &te, &tx, 0); at += parts[i]; if (n->out[i] >= 0) { onnx_free_tensor(m->val[n->out[i]]); m->val[n->out[i]] = r; } else onnx_free_tensor(r); } } break;
		case O_PAD: o = pad(n, a, b, IN(2)); break;
		case O_CUMSUM: { int64_t axis = ax(t_geti(b, 0), a->nd), inner = 1, outer = 1, d = a->sh[axis]; int excl = (int)Ai(n, "exclusive", 0), rev = (int)Ai(n, "reverse", 0);
			for (int i = 0; i < axis; i++) outer *= a->sh[i]; for (int i = axis + 1; i < a->nd; i++) inner *= a->sh[i]; o = t_new(a->dt, a->nd, a->sh);
			for (int64_t q = 0; q < outer; q++) for (int64_t r = 0; r < inner; r++) { double s1 = 0;
				for (int64_t jj = 0; jj < d; jj++) { int64_t j = rev ? d - 1 - jj : jj, p = (q * d + j) * inner + r; double v = t_get(a, p); if (excl) { if (a->dt == ONNX_F32) ((float *)o->d)[p] = (float)s1; else ((int64_t *)o->d)[p] = (int64_t)s1; s1 += v; } else { s1 += v; if (a->dt == ONNX_F32) ((float *)o->d)[p] = (float)s1; else ((int64_t *)o->d)[p] = (int64_t)s1; } } } } break;
		case O_NONZERO: { int64_t cnt = 0; for (int64_t i = 0; i < a->n; i++) if (t_get(a, i) != 0) cnt++;
			int64_t sh[2] = { a->nd, cnt }; o = t_new(ONNX_I64, 2, sh); int64_t st[8]; strides_of(a, st); int64_t j = 0;
			for (int64_t i = 0; i < a->n; i++) if (t_get(a, i) != 0) { int64_t r = i; for (int d = 0; d < a->nd; d++) { ((int64_t *)o->d)[d * cnt + j] = r / st[d]; r %= st[d]; } j++; } } break;
		case O_GATHERE: { int64_t axis = ax(Ai(n, "axis", 0), a->nd); o = t_new(a->dt, b->nd, b->sh); size_t es = dt_size(a->dt); int64_t ast[8], bst[8]; strides_of(a, ast); strides_of(b, bst);
			for (int64_t i = 0; i < b->n; i++) { int64_t r = i, p = 0; for (int d = 0; d < b->nd; d++) { int64_t c = r / bst[d]; r %= bst[d]; if (d == axis) { c = t_geti(b, i); if (c < 0) c += a->sh[d]; } p += c * ast[d]; } memcpy((uint8_t *)o->d + i * es, (uint8_t *)a->d + p * es, es); } } break;
		case O_GATHERND: { int64_t k = b->sh[b->nd - 1], nidx = b->n / k, inner = 1; for (int i = (int)k; i < a->nd; i++) inner *= a->sh[i];
			int64_t sh[8]; int nd = 0; for (int i = 0; i < b->nd - 1; i++) sh[nd++] = b->sh[i]; for (int i = (int)k; i < a->nd; i++) sh[nd++] = a->sh[i];
			o = t_new(a->dt, nd, sh); size_t es = dt_size(a->dt); int64_t ast[8]; strides_of(a, ast);
			for (int64_t q = 0; q < nidx; q++) { int64_t p = 0; for (int64_t j = 0; j < k; j++) { int64_t c = t_geti(b, q * k + j); if (c < 0) c += a->sh[j]; p += c * ast[j]; } memcpy((uint8_t *)o->d + q * inner * es, (uint8_t *)a->d + p * es, (size_t)inner * es); } } break;
		case O_SCATTERND: { Tensor *u = IN(2); o = reshape_to(a, a->nd, a->sh); int64_t k = b->sh[b->nd - 1], nidx = b->n / k, inner = 1; for (int i = (int)k; i < a->nd; i++) inner *= a->sh[i];
			size_t es = dt_size(a->dt); int64_t ast[8]; strides_of(a, ast);
			for (int64_t q = 0; q < nidx; q++) { int64_t p = 0; for (int64_t j = 0; j < k; j++) { int64_t c = t_geti(b, q * k + j); if (c < 0) c += a->sh[j]; p += c * ast[j]; } memcpy((uint8_t *)o->d + p * es, (uint8_t *)u->d + q * inner * es, (size_t)inner * es); } } break;
		case O_RMEAN: case O_RMAX: { struct Attr *xa = A(n, "axes"); o = reduce(n->op, a, xa ? xa->ints : 0, xa ? xa->nints : 0, (int)Ai(n, "keepdims", 1)); } break;
		case O_RSUM: { int64_t axs[8]; int nax = 0; if (b) for (int64_t j = 0; j < b->n; j++) axs[nax++] = t_geti(b, j); o = reduce(O_RSUM, a, axs, nax, (int)Ai(n, "keepdims", 1)); } break;
		case O_SOFTMAX: o = softmax(a, Ai(n, "axis", -1)); break;
		case O_MATMUL: o = matmul(a, b); break;
		case O_CONV: o = conv(n, a, b, IN(2)); break;
		case O_CONVT: o = convt(n, a, b, IN(2)); break;
		case O_RANDN: { o = t_new(ONNX_F32, a->nd, a->sh); for (int64_t i = 0; i < o->n; i++) ((float *)o->d)[i] = randn(m); } break;
		case O_IDENTITY: o = reshape_to(a, a->nd, a->sh); break;
		case O_CONST: { struct Attr *v = A(n, "value"); o = v && v->t ? reshape_to(v->t, v->t->nd, v->t->sh) : 0; } break;
		default: snprintf(m->err, sizeof m->err, "operacion no admitida: %s", n->opname ? n->opname : "?"); return 0;
		}
		if (n->op != O_SPLIT && n->nout && n->out[0] >= 0) { onnx_free_tensor(m->val[n->out[0]]); m->val[n->out[0]] = o; }
		for (int k = 0; k < n->nin; k++) { int id = n->in[k]; if (id >= 0 && m->last[id] == ni && !m->init[id] && !m->keep[id]) { onnx_free_tensor(m->val[id]); m->val[id] = 0; } }
	}
	return 1;
}
void onnx_seed(struct Onnx *m, uint32_t s) { m->rnd = s ? s : 1; }
