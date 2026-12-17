/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* AGENDA: fechas y astronomía sin biblioteca (sirve igual en Windows que en SYSTEM AI).
 * Días: número de días desde el 1-1-1970 (H. Hinnant). Luna: fases de Meeus (cap. 49, con sus correcciones
 * principales: minutos de error). Sol: fórmulas de la NOAA. Equinoccios y solsticios: Meeus cap. 27 (valor medio,
 * unos minutos). Pascua: cómputo gregoriano. Horario de verano europeo: último domingo de marzo y de octubre. */

/* ---- Matemáticas con el x87 ---- */
static double m_sin(double x) { long double r; __asm__("fsin" : "=t"(r) : "0"((long double)x)); return (double)r; }
static double m_cos(double x) { long double r; __asm__("fcos" : "=t"(r) : "0"((long double)x)); return (double)r; }
static double m_sqrt(double x) { long double r; __asm__("fsqrt" : "=t"(r) : "0"((long double)x)); return (double)r; }
static double m_atan2(double y, double x) { long double r; __asm__("fpatan" : "=t"(r) : "0"((long double)x), "u"((long double)y) : "st(1)"); return (double)r; }
static double m_acos(double x) { if (x >= 1) return 0; if (x <= -1) return 3.14159265358979323846; return m_atan2(m_sqrt(1 - x * x), x); }
static double m_floor(double x) { long long i = (long long)x; double d = (double)i; return d > x ? d - 1 : d; }
static double m_tan(double x) { return m_sin(x) / m_cos(x); }
#define PI 3.14159265358979323846
#define RAD (PI / 180.0)
static double deg_sin(double d) { return m_sin(d * RAD); }
static double deg_cos(double d) { return m_cos(d * RAD); }

/* ---- Fechas ---- */
static int dias_desde_1970(int y, int m, int d) {
	y -= m <= 2;
	int era = (y >= 0 ? y : y - 399) / 400, yoe = y - era * 400;
	int doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1, doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
	return era * 146097 + doe - 719468;
}
static void fecha_de_dias(int z, int *y, int *m, int *d) {
	z += 719468;
	int era = (z >= 0 ? z : z - 146096) / 146097, doe = z - era * 146097;
	int yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365, doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
	int mp = (5 * doy + 2) / 153;
	*d = doy - (153 * mp + 2) / 5 + 1; *m = mp < 10 ? mp + 3 : mp - 9; *y = yoe + era * 400 + (*m <= 2);
}
static int dia_semana(int z) { int w = (z + 3) % 7; return w < 0 ? w + 7 : w; }   /* 0 = lunes ... 6 = domingo */
static int bisiesto(int y) { return (y % 4 == 0 && y % 100 != 0) || y % 400 == 0; }
static int dias_mes(int y, int m) { static const int n[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31}; return m == 2 && bisiesto(y) ? 29 : n[m - 1]; }
static int dia_del_ano(int y, int m, int d) { return dias_desde_1970(y, m, d) - dias_desde_1970(y, 1, 1) + 1; }
static int semana_iso(int z) {           /* número de semana ISO */
	int w = dia_semana(z), jueves = z - w + 3, y, m, d; fecha_de_dias(jueves, &y, &m, &d);
	return (jueves - dias_desde_1970(y, 1, 1)) / 7 + 1;
}
static int ultimo_domingo(int y, int m) { int z = dias_desde_1970(y, m, dias_mes(y, m)); return z - (dia_semana(z) + 1) % 7; }
static int pascua(int y) {               /* día (desde 1970) del Domingo de Resurrección */
	int a = y % 19, b = y / 100, c = y % 100, d = b / 4, e = b % 4, f = (b + 8) / 25, g = (b - f + 1) / 3;
	int h = (19 * a + b - d - g + 15) % 30, i = c / 4, k = c % 4, l = (32 + 2 * e + 2 * i - h - k) % 7, m = (a + 11 * h + 22 * l) / 451;
	int mes = (h + l - 7 * m + 114) / 31, dia = (h + l - 7 * m + 114) % 31 + 1;
	return dias_desde_1970(y, mes, dia);
}
/* Minutos que hay que sumar a la hora universal ese día (España peninsular: 60, o 120 en verano). */
static int zona_minutos(int z, int min_utc) {
	int y, m, d; fecha_de_dias(z, &y, &m, &d);
	int ini = ultimo_domingo(y, 3), fin = ultimo_domingo(y, 10);
	long long t = (long long)z * 1440 + min_utc;
	return t >= (long long)ini * 1440 + 60 && t < (long long)fin * 1440 + 60 ? 120 : 60;
}
/* Un instante juliano (TT ~ UT) a día y minuto locales. */
static void juliano_a_local(double jd, int *z, int *min) {
	double u = jd - 2440587.5;            /* días desde 1970 en UT */
	int dz = (int)m_floor(u); int mu = (int)((u - dz) * 1440 + 0.5);
	if (mu >= 1440) { dz++; mu -= 1440; }
	int t = mu + zona_minutos(dz, mu);
	while (t >= 1440) { dz++; t -= 1440; }
	*z = dz; *min = t;
}

/* ---- Luna ---- */
/* Fase q (0 nueva, 1 cuarto creciente, 2 llena, 3 cuarto menguante) número k: instante juliano. */
static double fase_luna(double k, int q) {
	k += q * 0.25;
	double T = k / 1236.85, T2 = T * T;
	double jde = 2451550.09766 + 29.530588861 * k + 0.00015437 * T2 - 0.000000150 * T2 * T + 0.00000000073 * T2 * T2;
	double E = 1 - 0.002516 * T - 0.0000074 * T2;
	double M = 2.5534 + 29.10535670 * k - 0.0000014 * T2, Mp = 201.5643 + 385.81693528 * k + 0.0107582 * T2;
	double F = 160.7108 + 390.67050284 * k - 0.0016118 * T2, O = 124.7746 - 1.56375588 * k + 0.0020672 * T2;
	double c;
	if (q == 0 || q == 2) {
		double a = q == 0 ? -0.40720 : -0.40614, b = q == 0 ? 0.17241 : 0.17302, s2 = q == 0 ? 0.01608 : 0.01614, f2 = q == 0 ? 0.01039 : 0.01043;
		double mm = q == 0 ? 0.00739 : 0.00734, mp = q == 0 ? -0.00514 : -0.00515, m2 = q == 0 ? 0.00208 : 0.00209;
		c = a * deg_sin(Mp) + b * E * deg_sin(M) + s2 * deg_sin(2 * Mp) + f2 * deg_sin(2 * F) + mm * E * deg_sin(Mp - M) + mp * E * deg_sin(Mp + M)
		  + m2 * E * E * deg_sin(2 * M) - 0.00111 * deg_sin(Mp - 2 * F) - 0.00057 * deg_sin(Mp + 2 * F) + 0.00056 * E * deg_sin(2 * Mp + M)
		  - 0.00042 * deg_sin(3 * Mp) + 0.00042 * E * deg_sin(M + 2 * F) + 0.00038 * E * deg_sin(M - 2 * F) - 0.00024 * E * deg_sin(2 * Mp - M)
		  - 0.00017 * deg_sin(O);
	} else {
		c = -0.62801 * deg_sin(Mp) + 0.17172 * E * deg_sin(M) - 0.01183 * E * deg_sin(Mp + M) + 0.00862 * deg_sin(2 * Mp) + 0.00804 * deg_sin(2 * F)
		  + 0.00454 * E * deg_sin(Mp - M) + 0.00204 * E * E * deg_sin(2 * M) - 0.00180 * deg_sin(Mp - 2 * F) - 0.00070 * deg_sin(Mp + 2 * F)
		  - 0.00040 * deg_sin(3 * Mp) - 0.00034 * E * deg_sin(2 * Mp - M) + 0.00032 * E * deg_sin(M + 2 * F) + 0.00032 * E * deg_sin(M - 2 * F)
		  - 0.00028 * E * E * deg_sin(Mp + 2 * M) + 0.00027 * E * deg_sin(2 * Mp + M) - 0.00017 * deg_sin(O);
		double W = 0.00306 - 0.00038 * E * deg_cos(M) + 0.00026 * deg_cos(Mp) - 0.00002 * deg_cos(Mp - M) + 0.00002 * deg_cos(Mp + M) + 0.00002 * deg_cos(2 * F);
		c += q == 1 ? W : -W;
	}
	return jde + c;
}
/* Fase principal que cae en el día local z: -1 ninguna, o 0..3 y su minuto local. */
static int fase_del_dia(int z, int *min) {
	double jd = z + 2440587.5;
	double k0 = m_floor((jd - 2451550.09766) / 29.530588861) - 1;
	for (int i = 0; i < 3; i++) for (int q = 0; q < 4; q++) {
		int dz, mm; juliano_a_local(fase_luna(k0 + i, q), &dz, &mm);
		if (dz == z) { *min = mm; return q; }
	}
	return -1;
}
/* Edad de la luna (días desde la luna nueva) a mediodía del día z, y parte iluminada (0..1). */
static double edad_luna(int z, double *iluminada) {
	double jd = z + 2440587.5 + 0.5 - 1.0 / 24;
	double k = m_floor((jd - 2451550.09766) / 29.530588861) + 1;
	double nueva = fase_luna(k, 0);
	while (nueva > jd) { k -= 1; nueva = fase_luna(k, 0); }
	double edad = jd - nueva;
	*iluminada = (1 - m_cos(2 * PI * edad / 29.530588861)) / 2;
	return edad;
}

/* ---- Sol: salida y puesta en minutos locales (-1 si no sale o no se pone) ---- */
static void sol(int z, double lat, double lon, int *sale, int *pone) {
	int y, m, d; fecha_de_dias(z, &y, &m, &d);
	double g = 2 * PI / (bisiesto(y) ? 366 : 365) * (dia_del_ano(y, m, d) - 1);
	double eq = 229.18 * (0.000075 + 0.001868 * m_cos(g) - 0.032077 * m_sin(g) - 0.014615 * m_cos(2 * g) - 0.040849 * m_sin(2 * g));
	double decl = 0.006918 - 0.399912 * m_cos(g) + 0.070257 * m_sin(g) - 0.006758 * m_cos(2 * g) + 0.000907 * m_sin(2 * g) - 0.002697 * m_cos(3 * g) + 0.00148 * m_sin(3 * g);
	double x = m_cos(90.833 * RAD) / (m_cos(lat * RAD) * m_cos(decl)) - m_tan(lat * RAD) * m_tan(decl);
	if (x > 1 || x < -1) { *sale = *pone = -1; return; }
	double ha = m_acos(x) / RAD;
	int s = (int)(720 - 4 * (lon + ha) - eq + 0.5), p = (int)(720 - 4 * (lon - ha) - eq + 0.5);
	*sale = s + zona_minutos(z, s); *pone = p + zona_minutos(z, p);
}

/* ---- Estaciones: 0 primavera, 1 verano, 2 otoño, 3 invierno; instante juliano ---- */
static double estacion(int y, int e) {
	double Y = (y - 2000) / 1000.0, Y2 = Y * Y, Y3 = Y2 * Y, Y4 = Y3 * Y;
	double j;
	if (e == 0) j = 2451623.80984 + 365242.37404 * Y + 0.05169 * Y2 - 0.00411 * Y3 - 0.00057 * Y4;
	else if (e == 1) j = 2451716.56767 + 365241.62603 * Y + 0.00325 * Y2 + 0.00888 * Y3 - 0.00030 * Y4;
	else if (e == 2) j = 2451810.21715 + 365242.01767 * Y - 0.11575 * Y2 + 0.00337 * Y3 + 0.00078 * Y4;
	else j = 2451900.05952 + 365242.74049 * Y - 0.06223 * Y2 - 0.00823 * Y3 + 0.00032 * Y4;
	return j;
}
