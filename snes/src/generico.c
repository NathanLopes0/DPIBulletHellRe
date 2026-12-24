/*
 * O professor Silva, INF 191 - Introducao a Ciencia da Computacao: o tutorial do menu.
 *
 * Nao vale nada na grade e nao tem o Dificil. Quatro licoes curtas, cada uma com o botao dela no
 * placar (Attacks/generico/fases.json): desviar de uma chuva rala, perguntar e ver a nota subir,
 * passar pelos vaos com o foco, e limpar o campo com o Ponto Extra, que aqui volta sozinho.
 */
#pragma static-locals(on)
#pragma code-name("GENERICOCODE")
#pragma rodata-name("GENERICORO")
#pragma bss-name("GENERICOBSS")

#include "game.h"
#include "prof.h"

static u8 recado, licao, sem_extra;
static u16 visto;

/* a frase da licao, na linha 3; a cada tanto, o que aconteceu entra no lugar dela */
static void dica(void) {
    ps_reset();
    switch (phase) {
    case 0: ps_add("direcional: ande e desvie"); break;
    case 1: ps_add("segure B debaixo do professor"); break;
    case 2: ps_add("segure L ou R: passos curtos"); break;
    default: ps_add("A: a onda dourada limpa tudo"); break;
    }
    placar(3, 1);
}

/* uma fila de n bolas que cai, com o vao no lugar 'vao' */
static void chuva(u8 n, s16 passo, u8 v, u8 vao) {
    u8 i;
    s16 x = 128 - ((passo * (s16)(n - 1)) >> 1) + (s16)(rnd() & 15) - 8;
    for (i = 0; i < n; ++i, x += passo) {
        if (i == vao) continue;
        solta(x, 84, 0, v, GEK_BOLA, F_BIG);
    }
    play(SFX_DISPARO_A, 1);
}

void generico_begin(void) {
    fases_n = 4;
    tem_exame = 0;
    fase_quadros = 900;                         /* licoes de 15 s */
}

void generico_phase(void) {
    quadro_limpo();
    licao = recado = sem_extra = 0;
    visto = answered;
    dica();
}

void generico_update(void) {
    u8 p, i;
    passeia(150, 56);
    if (recado && !--recado) { clear_row(4); }
    /* a nota sobe e desce: o porque, na linha 4 */
    if (phase == 1 && answered >= visto + 10) {
        visto = answered;
        ps_reset(); ps_num(visto); ps_add(" respostas: a nota sobe");
        placar(4, 5);
        recado = 90;
    }
    if (phase_t < 50) return;
    switch (phase) {
    case 0:                                     /* a garoa: rala e lenta, da para ver chegando */
        if (!(phase_t % 80)) {
            chuva(5, 46, 13, 255);
            ++licao;
            if (licao == 5) { ps_reset(); ps_add("cada acerto tira 6 da nota"); placar(4, 7); recado = 200; }
        }
        break;
    case 1:                                     /* tres bolas miradas, enquanto o aluno atira de volta */
        if (!(phase_t % 95)) pergunta(3, 14, 15, GEK_BOLINHA);
        break;
    case 2:                                     /* aneis cheios e lentos, de vaos estreitos */
        if (!(phase_t % 120)) {
            ring(boss_px, boss_py + 10, 24, (u8)(rnd() & 15), 11, GEK_BOLINHA, 0);
            play(SFX_DISPARO_A, 1);
        }
        break;
    default:                                    /* a chuva cheia: so um vao, e a onda desfaz */
        if (!(phase_t % 100)) chuva(11, 22, 11, (u8)sorteia(11));
        for (p = 0; p < nplayers; ++p) {        /* o Ponto Extra gasto volta em 4 s */
            if (extra[p]) continue;
            if (++sem_extra < 240) break;
            sem_extra = 0;
            extra[p] = 1;
            for (i = 0; i < nplayers; ++i) if (extra[i]) putch(i ? 30 : 1, 26, i ? 3 : 2, CH_STAR);
            ps_reset(); ps_add("outro Ponto Extra: aperte A"); placar(4, 1);
            recado = 120;
            play(SFX_PONTO_EXTRA, 3);
            break;
        }
        break;
    }
    if (phase == 3 && phase_t == 820) {
        ps_reset(); ps_add("é isso. Boa sorte no curso!"); placar(3, 5);
    }
}

void generico_draw(void) {
    /* a seta mostra onde perguntar */
    if (phase == 1 && phase_t < 240 && (boss_t & 16)) spr(boss_px - 4, boss_py + 30 + (s16)(boss_t & 15), K_SETA, 0);
}

void generico_event(void) {
    if (evc_t == EV_PLAYERHIT) {
        ps_reset(); ps_add("a nota caiu 6 pontos"); placar(4, 4);
        recado = 100;
    }
}

void generico_end(void) {
    quadro_limpo();
}
