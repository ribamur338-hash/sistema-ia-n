/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* AGENDA: refranes, como en las agendas impresas. Los del mes salen en la vista del mes; los generales, uno cada
 * día (por el día del año). UTF-8. */
static const char *const REFRANES_MES[12][3] = {
{"Enero, mes de heladas, de sol y de cencelladas.", "Si en enero canta el grillo, en agosto poco trigo.", "Por San Antón, la gallina pon."},
{"Febrerillo el loco, un día peor que otro.", "Por la Candelaria, la nieve en la cañada.", "Agua de febrero, llena el granero."},
{"Marzo ventoso y abril lluvioso sacan a mayo florido y hermoso.", "Cuando marzo mayea, mayo marcea.", "Por San José, la golondrina ves."},
{"En abril, aguas mil.", "Abril, frío y mojado, llena el granero y harta el ganado.", "Hasta el cuarenta de mayo no te quites el sayo."},
{"Mayo hortelano, mucha paja y poco grano.", "Agua de mayo, pan para todo el año.", "Por San Isidro, el labrador al campo y la labradora al trigo."},
{"Junio brillante, año abundante.", "La noche de San Juan, la más corta del año.", "Junio, hoz en puño."},
{"En julio, beber y sudar, y el fresco en balde buscar.", "Por Santiago, pinta el uvo.", "Julio caluroso, verano abundoso."},
{"Agosto, frío en rostro.", "Agosto y septiembre no duran siempre.", "Por San Lorenzo, calor intenso."},
{"Septiembre, o seca las fuentes o se lleva los puentes.", "Por San Miguel, los higos son miel.", "En septiembre, el que no tenga ropa que tiemble."},
{"Octubre echa pan y cubre.", "Por el Pilar, se echa el pan a sembrar.", "Octubre, de hojas el suelo cubre."},
{"Por Todos los Santos, la nieve en los altos.", "A cada cerdo le llega su San Martín.", "Noviembre acabado, invierno empezado."},
{"Diciembre, mes de frío y de sueño.", "Por Santa Lucía, mengua la noche y crece el día.", "De la Navidad al Carnaval, tiempo de comer y holgar."}};

static const char *const REFRANES[] = {
"A quien madruga, Dios le ayuda.", "Más vale tarde que nunca.", "No por mucho madrugar amanece más temprano.",
"Más vale pájaro en mano que ciento volando.", "En casa de herrero, cuchillo de palo.", "Ojos que no ven, corazón que no siente.",
"A buen entendedor, pocas palabras bastan.", "Dime con quién andas y te diré quién eres.", "Quien mucho abarca poco aprieta.",
"El que la sigue la consigue.", "Camarón que se duerme se lo lleva la corriente.", "No hay mal que por bien no venga.",
"Más sabe el diablo por viejo que por diablo.", "Cría cuervos y te sacarán los ojos.", "A caballo regalado no le mires el diente.",
"Del dicho al hecho hay mucho trecho.", "Quien siembra vientos recoge tempestades.", "Agua que no has de beber, déjala correr.",
"Al mal tiempo, buena cara.", "Hoy por ti, mañana por mí.", "La práctica hace al maestro.", "Poco a poco se va lejos.",
"No dejes para mañana lo que puedas hacer hoy.", "En boca cerrada no entran moscas.", "Lo que no mata, engorda.",
"Quien busca, encuentra.", "Cada maestrillo tiene su librillo.", "Donde fueres, haz lo que vieres.", "El saber no ocupa lugar.",
"Más vale prevenir que curar.", "Las apariencias engañan.", "Perro ladrador, poco mordedor.", "A grandes males, grandes remedios.",
"Zapatero, a tus zapatos.", "Quien tiene un amigo tiene un tesoro.", "El tiempo es oro.", "Ande yo caliente y ríase la gente.",
"No hay mal que cien años dure.", "Cuando el río suena, agua lleva.", "De tal palo, tal astilla.", "A falta de pan, buenas son tortas.",
"Más vale maña que fuerza.", "Quien bien te quiere te hará llorar.", "Haz lo que digo y no lo que hago.", "Haz bien y no mires a quién.",
"La avaricia rompe el saco.", "Gato escaldado del agua fría huye.", "Una golondrina no hace verano.", "Al pan, pan, y al vino, vino.",
"Sobre gustos no hay nada escrito.", "Todos los caminos llevan a Roma.", "Obras son amores, que no buenas razones.",
"Más vale estar solo que mal acompañado.", "Quien calla, otorga.", "Piensa mal y acertarás.", "El hábito no hace al monje.",
"Arrieros somos y en el camino nos encontraremos.", "No es oro todo lo que reluce.", "Donde hay patrón no manda marinero.",
"A otro perro con ese hueso.", "Cada uno es dueño de su silencio y esclavo de sus palabras.", "Mal de muchos, consuelo de tontos.",
"Tanto va el cántaro a la fuente que al final se rompe.", "El que avisa no es traidor.", "Hablando se entiende la gente.",
"Quien parte y reparte se queda con la mejor parte.", "Con paciencia se gana el cielo.", "Nunca es tarde si la dicha es buena.",
"Quien no arriesga no gana.", "Echando a perder se aprende.", "Lo bueno, si breve, dos veces bueno.", "Querer es poder.",
"El que tiene boca se equivoca.", "Las cuentas claras y el chocolate espeso.", "En el término medio está la virtud.",
"No se ganó Zamora en una hora.", "A Dios rogando y con el mazo dando.", "Por la boca muere el pez.", "Muerto el perro, se acabó la rabia.",
"Genio y figura hasta la sepultura.", "Ver para creer.", "Año de nieves, año de bienes.", "Agua pasada no mueve molino.",
"Cada oveja con su pareja.", "Lo prometido es deuda.", "Más vale una vez colorado que ciento amarillo.", "No hay atajo sin trabajo.",
"Quien guarda, halla.", "Ni tanto ni tan calvo.", "Donde una puerta se cierra, otra se abre.", "Cuatro ojos ven más que dos.",
"El movimiento se demuestra andando.", "Antes se coge al mentiroso que al cojo.", "Bien está lo que bien acaba.", "Quien tiene boca va a Roma.",
"Más vale saber que haber.", "Del árbol caído todos hacen leña.", "Barriga llena, corazón contento.",
"El que no llora no mama.", "Mañana será otro día.", "Paso a paso se hace el camino."};
#define NREFRANES ((int)(sizeof REFRANES / sizeof REFRANES[0]))
