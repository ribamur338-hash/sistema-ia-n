/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* VIDEO.MOD: video for the whole system (2026-11-21). Started once ("video"), it stays in memory and publishes "video"
 * (include/video.h). FFmpeg reads the file from the data disk a piece at a time (its own AVIO), decodes, scales the
 * picture into its part of the screen (swscale to 32-bit xRGB) and sends the sound to AUDIO.MOD (swresample to
 * 48 kHz, 16 bits, stereo); each picture waits for the sound's clock (or the wall clock without sound).
 * Console: video [tocar NOMBRE | parar | pausa]; "video lama" is Multimedia > Video (lista.c). */
#include "../../include/kapi.h"
#include "../../include/disco.h"
#include "../../include/audio.h"
#include "../../include/video.h"
#include <libavformat/avformat.h>
#include <libavcodec/avcodec.h>
#include <libswscale/swscale.h>
#include <libswresample/swresample.h>
#include <libavutil/imgutils.h>
#include <libavutil/opt.h>

const char mod_ayuda[] = "video [tocar NOMBRE | parar | pausa]  El v\241deo del sistema (FFmpeg)";
const struct Kapi *K;
static struct Video V;
static void put_err(const char *s) { u32 i = 0; while (s[i] && i < 95) { V.error[i] = s[i]; i++; } V.error[i] = 0; }

/* ---- The file, read from the disk through a cache of 256 KiB ---- */
static struct Disco *D;
struct Src { u64 lba, size, pos; u8 *cache; u64 cache_at, cache_n; };
static struct Src src;
#define CACHE (256u * 1024u)
static int src_read(void *op, uint8_t *buf, int n) {
	struct Src *s = op; if (s->pos >= s->size) return AVERROR_EOF;
	if ((u64)n > s->size - s->pos) n = (int)(s->size - s->pos);
	int done = 0;
	while (done < n) {
		if (s->pos < s->cache_at || s->pos >= s->cache_at + s->cache_n) {
			u64 at = s->pos & ~(u64)(CACHE - 1), left = s->size - at, want = left < CACHE ? left : CACHE;
			u32 sec = (u32)((want + 511) / 512);
			for (u32 k = 0; k < sec; k += 128) { u32 c = sec - k > 128 ? 128 : sec - k; if (!D->leer(s->lba + at / 512 + k, s->cache + (u64)k * 512, c)) return done ? done : AVERROR(EIO); }
			s->cache_at = at; s->cache_n = want;
		}
		u64 off = s->pos - s->cache_at, k = s->cache_n - off; if (k > (u64)(n - done)) k = (u64)(n - done);
		for (u64 i = 0; i < k; i++) buf[done + i] = s->cache[off + i];
		done += (int)k; s->pos += k;
	}
	return done;
}
static int64_t src_seek(void *op, int64_t off, int whence) {
	struct Src *s = op;
	if (whence & AVSEEK_SIZE) return (int64_t)s->size;
	whence &= ~AVSEEK_FORCE;
	int64_t p = whence == SEEK_SET ? off : whence == SEEK_CUR ? (int64_t)s->pos + off : whence == SEEK_END ? (int64_t)s->size + off : -1;
	if (p < 0) return -1;
	s->pos = (u64)p; return p;
}

/* ---- Playing, in its own task ---- */
static volatile u32 stop, playing, pause_req, seek_req; static volatile int seek_by;
static char want_name[96]; static u32 ax, ay, aw, ah;
static struct Audio *AU;
static void play_task(void *arg) {
	(void)arg;
	AVFormatContext *fmt = 0; AVIOContext *pb = 0; AVCodecContext *vc = 0, *ac = 0; struct SwsContext *sws = 0; SwrContext *swr = 0;
	AVPacket *pkt = 0; AVFrame *fr = 0; u8 *rgb = 0; short *pcm = 0; int vs = -1, as = -1; u32 opened = 0;
	const struct BootInfo *bi = K->boot_info(); volatile u32 *fb = (volatile u32 *)bi->framebuffer; u32 stride = bi->pitch / 4;
	D = (struct Disco *)K->find("disco"); if (!D) { K->run("disco", ""); D = (struct Disco *)K->find("disco"); }
	if (!D || D->magic != DISCO_MAGIC || !D->abrir()) { put_err("No se abre el disco de datos"); goto out; }
	opened = 1;
	int e = -1; for (u32 i = 0; i < MAX_FILES; i++) { if (!D->dir[i].used) continue; const char *a = D->dir[i].name, *b = want_name; while (*a && *a == *b) { a++; b++; } if (*a == *b) { e = (int)i; break; } }
	if (e < 0) { put_err("No existe ese v\241deo"); goto out; }
	src.lba = D->dir[e].lba; src.size = D->dir[e].bytes; src.pos = 0; src.cache_n = 0; src.cache_at = 0;
	if (!src.cache) src.cache = av_malloc(CACHE);
	u8 *iobuf = av_malloc(65536);
	if (!src.cache || !iobuf) { put_err("Sin memoria para el v\241deo"); goto out; }
	pb = avio_alloc_context(iobuf, 65536, 0, &src, src_read, 0, src_seek);
	fmt = avformat_alloc_context();
	if (!pb || !fmt) { put_err("Sin memoria para el v\241deo"); goto out; }
	fmt->pb = pb;
	if (avformat_open_input(&fmt, 0, 0, 0) < 0) { put_err("Formato de v\241deo no reconocido"); fmt = 0; goto out; }
	avformat_find_stream_info(fmt, 0);
	vs = av_find_best_stream(fmt, AVMEDIA_TYPE_VIDEO, -1, -1, 0, 0);
	as = av_find_best_stream(fmt, AVMEDIA_TYPE_AUDIO, -1, -1, 0, 0);
	if (vs < 0 && as < 0) { put_err("El archivo no tiene imagen ni sonido que se puedan usar"); goto out; }
	if (vs >= 0) {
		const AVCodec *c = avcodec_find_decoder(fmt->streams[vs]->codecpar->codec_id);
		vc = c ? avcodec_alloc_context3(c) : 0;
		if (!vc || avcodec_parameters_to_context(vc, fmt->streams[vs]->codecpar) < 0 || avcodec_open2(vc, c, 0) < 0) { put_err("No hay decodificador para la imagen"); avcodec_free_context(&vc); vs = -1; }
	}
	if (as >= 0 && AU) {
		const AVCodec *c = avcodec_find_decoder(fmt->streams[as]->codecpar->codec_id);
		ac = c ? avcodec_alloc_context3(c) : 0;
		if (!ac || avcodec_parameters_to_context(ac, fmt->streams[as]->codecpar) < 0 || avcodec_open2(ac, c, 0) < 0) { avcodec_free_context(&ac); as = -1; }
		else {
			AVChannelLayout st = AV_CHANNEL_LAYOUT_STEREO;
			if (swr_alloc_set_opts2(&swr, &st, AV_SAMPLE_FMT_S16, 48000, &ac->ch_layout, ac->sample_fmt, ac->sample_rate, 0, 0) < 0 || swr_init(swr) < 0) { swr_free(&swr); avcodec_free_context(&ac); as = -1; }
		}
	} else as = -1;
	if (vs < 0 && as < 0) goto out;
	/* Where the picture goes: fitted into the area, keeping its shape. */
	u32 dw = 0, dh = 0, dx = 0, dy = 0;
	if (vs >= 0) {
		V.ancho = (u32)vc->width; V.alto = (u32)vc->height;
		u64 sw = (u64)aw * 4096 / vc->width, sh = (u64)ah * 4096 / vc->height, s = sw < sh ? sw : sh;
		dw = (u32)((u64)vc->width * s / 4096) & ~1u; dh = (u32)((u64)vc->height * s / 4096) & ~1u; if (!dw) dw = 2; if (!dh) dh = 2;
		dx = ax + (aw - dw) / 2; dy = ay + (ah - dh) / 2;
		sws = sws_getContext(vc->width, vc->height, vc->pix_fmt, (int)dw, (int)dh, AV_PIX_FMT_BGRA, SWS_BILINEAR, 0, 0, 0);
		rgb = av_malloc((size_t)dw * dh * 4);
		if (!sws || !rgb) { put_err("No se puede escalar la imagen"); goto out; }
		for (u32 y = ay; y < ay + ah; y++) for (u32 x = ax; x < ax + aw; x++) fb[(u64)y * stride + x] = 0;
	}
	{ u32 k = 0; const char *n = vs >= 0 ? avcodec_get_name(vc->codec_id) : "sin imagen"; while (*n && k < 30) V.formato[k++] = *n++;
	  if (vs >= 0) { char b[24]; int m = 0; u32 v = V.ancho; char t[12]; int q = 0; do t[q++] = (char)('0' + v % 10); while (v /= 10); b[m++] = ' '; while (q) b[m++] = t[--q]; b[m++] = 'x'; v = V.alto; do t[q++] = (char)('0' + v % 10); while (v /= 10); while (q) b[m++] = t[--q]; for (int i = 0; i < m && k < 50; i++) V.formato[k++] = b[i]; }
	  if (as >= 0) { const char *a2 = ", "; while (*a2 && k < 60) V.formato[k++] = *a2++; a2 = avcodec_get_name(ac->codec_id); while (*a2 && k < 63) V.formato[k++] = *a2++; }
	  V.formato[k] = 0; }
	V.total_ms = fmt->duration > 0 ? (u32)(fmt->duration / 1000) : 0;
	pkt = av_packet_alloc(); fr = av_frame_alloc(); pcm = av_malloc(48000 * 4);
	if (!pkt || !fr || !pcm) { put_err("Sin memoria para el v\241deo"); goto out; }
	/* The clock: where playing started (after a jump), plus the sound sent minus what still waits; or wall time. */
	u64 base_ms = 0, sent = 0, t0 = K->ticks(), paused_at = 0, paused_total = 0;
	#define CLOCK_MS() (as >= 0 ? base_ms + sent * 1000 / 48000 - (u64)AU->en_cola() : base_ms + (K->ticks() - t0 - paused_total))
	while (!stop) {
		if (pause_req) { pause_req = 0; V.pausado ^= 1; if (V.pausado) paused_at = K->ticks(); else paused_total += K->ticks() - paused_at; }
		if (V.pausado) { K->dormir(20); continue; }
		if (seek_req) {
			seek_req = 0; int64_t target = (int64_t)V.pos_ms + seek_by * 1000; if (target < 0) target = 0;
			if (av_seek_frame(fmt, -1, target * 1000, AVSEEK_FLAG_BACKWARD) >= 0) {
				if (vc) avcodec_flush_buffers(vc); if (ac) avcodec_flush_buffers(ac); if (as >= 0) AU->vaciar();
				base_ms = (u64)target; sent = 0; t0 = K->ticks(); paused_total = 0;
			}
		}
		if (av_read_frame(fmt, pkt) < 0) break;
		if (pkt->stream_index == vs) {
			if (avcodec_send_packet(vc, pkt) >= 0) while (!stop && avcodec_receive_frame(vc, fr) >= 0) {
				int64_t ts = fr->best_effort_timestamp; AVRational tb = fmt->streams[vs]->time_base;
				u64 pts = ts == AV_NOPTS_VALUE ? CLOCK_MS() : (u64)(ts * 1000 * tb.num / tb.den);
				if (pts + 3000 < base_ms) continue;                      /* before the jump's target */
				u64 now = CLOCK_MS();
				while (!stop && !seek_req && pts > now + 5) { u64 w = pts - now; K->dormir(w > 20 ? 20 : w); now = CLOCK_MS(); if (as >= 0 && !AU->en_cola() && sent) break; }
				if (now > pts + 120) continue;                           /* late: this picture is dropped */
				u8 *dst[4] = { rgb, 0, 0, 0 }; int ls[4] = { (int)dw * 4, 0, 0, 0 };
				sws_scale(sws, (const uint8_t * const *)fr->data, fr->linesize, 0, fr->height, dst, ls);
				for (u32 y = 0; y < dh; y++) { volatile u32 *row = fb + (u64)(dy + y) * stride + dx; const u32 *s = (const u32 *)(rgb + (u64)y * dw * 4); for (u32 x = 0; x < dw; x++) row[x] = s[x]; }
				V.pos_ms = (u32)pts;
			}
		} else if (pkt->stream_index == as) {
			if (avcodec_send_packet(ac, pkt) >= 0) while (!stop && avcodec_receive_frame(ac, fr) >= 0) {
				int n = swr_convert(swr, (uint8_t **)&pcm, 48000, (const uint8_t **)fr->extended_data, fr->nb_samples);
				int off = 0;
				while (n > 0 && off < n && !stop && !seek_req) { u32 k = AU->escribir(pcm + off * 2, (u32)(n - off), 48000, 2); off += (int)k; sent += k; if (off < n) K->dormir(10); }
				if (vs < 0) V.pos_ms = (u32)CLOCK_MS();
			}
		}
		av_packet_unref(pkt);
	}
	while (!stop && as >= 0 && AU->en_cola()) K->dormir(20);
	if (stop && as >= 0) AU->vaciar();
out:
	if (pkt) av_packet_free(&pkt); if (fr) av_frame_free(&fr);
	if (rgb) av_free(rgb); if (pcm) av_free(pcm);
	if (sws) sws_freeContext(sws); if (swr) swr_free(&swr);
	if (vc) avcodec_free_context(&vc); if (ac) avcodec_free_context(&ac);
	if (fmt) avformat_close_input(&fmt);
	if (pb) { av_freep(&pb->buffer); avio_context_free(&pb); }
	if (opened) D->cerrar();
	V.pausado = 0; playing = 0;
}
static int v_tocar(const char *nombre, u32 x, u32 y, u32 w, u32 h) {
	if (playing) { stop = 1; while (playing) K->dormir(5); }
	const struct BootInfo *bi = K->boot_info();
	if (!w || !h || x + w > bi->width || y + h > bi->height) { x = 0; y = 0; w = bi->width; h = bi->height; }
	ax = x; ay = y; aw = w; ah = h;
	u32 i = 0; while (nombre[i] && i < 95) { want_name[i] = nombre[i]; i++; } want_name[i] = 0;
	AU = (struct Audio *)K->find("audio"); if (!AU) { K->run("audio", ""); AU = (struct Audio *)K->find("audio"); }
	if (AU && (AU->magic != AUDIO_MAGIC || !AU->listo)) AU = 0;
	V.error[0] = 0; V.pos_ms = V.total_ms = V.ancho = V.alto = V.pausado = 0; V.formato[0] = 0;
	stop = pause_req = seek_req = 0; playing = 1;
	if (K->tarea(play_task, 0, 256) < 0) { playing = 0; put_err("No hay sitio para otra tarea"); return 0; }
	return 1;
}
static void v_parar(void) { if (playing) { stop = 1; while (playing) K->dormir(5); } }
static void v_pausa(void) { if (playing) pause_req = 1; }
static void v_saltar(int s) { if (playing) { seek_by = s; seek_req = 1; } }
static u32 v_sonando(void) { return playing; }

static int log_quiet;
static void quiet_log(void *a, int l, const char *f, va_list v) { (void)a; (void)l; (void)f; (void)v; log_quiet++; }
static void start(void) {
	if (V.magic == VIDEO_MAGIC) return;
	V.magic = VIDEO_MAGIC; V.version = 1;
	V.tocar = v_tocar; V.parar = v_parar; V.pausa = v_pausa; V.saltar = v_saltar; V.sonando = v_sonando;
	av_log_set_callback(quiet_log); av_log_set_level(AV_LOG_QUIET);
	K->publish("video", (u64)&V);
	K->keep();
}
u64 lista(const struct Kapi *k);
static int word(const char **p, const char *w) { const char *s = *p; while (*w) if (*s++ != *w++) return 0; if (*s && *s != ' ') return 0; while (*s == ' ') s++; *p = s; return 1; }
u64 mod_main(const struct Kapi *k, const char *args) {
	struct Video *v = (struct Video *)k->find("video");
	if (!v) { K = k; if (!KAPI_HAS(k, tarea_fin)) { k->print("VIDEO necesita el nucleo con tareas.\n"); return 1; } start(); v = &V; }
	const char *s = args ? args : ""; while (*s == ' ') s++;
	if (word(&s, "lama")) { const struct Kapi *keep = K; K = k; u64 r = lista(k); K = keep; return r; }
	if (word(&s, "tocar")) {
		if (!*s) { k->print("Uso: video tocar NOMBRE\n"); return 0; }
		if (!v->tocar(s, 0, 0, 0, 0)) { k->print("Video: "); k->print(v->error); k->print("\n"); return 0; }
		while (v->sonando()) { long c = k->trykey(); if (c == 27) { v->parar(); break; } if (c == ' ') v->pausa(); k->dormir(20); }
		k->cls(); k->print(v->error[0] ? "Video: " : "Video terminado: "); k->print(v->error[0] ? v->error : v->formato); k->print("\n");
		return 0;
	}
	if (word(&s, "parar")) { v->parar(); return 0; }
	if (word(&s, "pausa")) { v->pausa(); return 0; }
	k->print(v->sonando() ? "Video: sonando " : "Video: listo (FFmpeg 7.1)\n"); if (v->sonando()) { k->print(v->formato); k->print("\n"); }
	return 0;
}
