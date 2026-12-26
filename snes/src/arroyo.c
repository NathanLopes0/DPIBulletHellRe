/*
 * O professor Arroyo, INF 332 - Projeto e Analise de Algoritmos.
 *
 * Fase 1 (Attacks/Hanoi.h): as Torres de Hanoi no chao do campo. O perigo e o disco no ar, no caminho
 *   que aparece pontilhado antes; as pilhas nao machucam, mas tapam as Duvidas. As vezes ele se
 *   distrai: um lance fora do plano, ou um disco maior sobre um menor, que volta.
 * Fase 2: uma tecnica sorteada - o guloso (o troco), a divisao e conquista (o quicksort) ou a
 *   programacao dinamica (a tabela da subsequencia comum, em ondas).
 * Fase 3 (Attacks/Rainhas.h): o backtracking das N rainhas no campo inteiro.
 * Exame (Attacks/Caixeiro.h): o caixeiro viajante, do vizinho mais proximo ao 2-opt.
 */
#pragma static-locals(on)
#pragma code-name("ARROYOCODE")
#pragma rodata-name("ARROYORO")
#pragma bss-name("ARROYOBSS")

#include "game.h"
#include "prof.h"

static u8 espera, passo;

/* ================================================================== as torres */
#define NDISCOS 4
static const s16 pino_x[3] = { 44, 128, 212 };
static const u8 dt[5][3] = {
    { ART_DISCO1E, ART_DISCO1M, ART_DISCO1D }, { ART_DISCO2E, ART_DISCO2M, ART_DISCO2D },
    { ART_DISCO3E, ART_DISCO3M, ART_DISCO3D }, { ART_DISCO4E, ART_DISCO4M, ART_DISCO4D },
    { ART_DISCO5E, ART_DISCO5M, ART_DISCO5D }
};
static u8 d_pino[NDISCOS], d_alvo, d_mv, d_de, d_para, d_est, d_volta, d_cam, d_lances;
static s16 d_x, d_y, d_alto;

static s16 meia(u8 d) { return 12 + (s16)d * 5; }

static u8 altura(u8 p, u8 menos) {
    u8 d, n = 0;
    for (d = 0; d < NDISCOS; ++d) if (d != menos && d_pino[d] == p) ++n;
    return n;
}

static void disco(s16 x, s16 y, u8 d) {
    s16 m = meia(d);
    spr(x - 8, y - 8, TA(dt[d][1], ARA_DISCO1E), 1);
    spr(x - m, y - 8, TA(dt[d][0], ARA_DISCO1E), 1);
    spr(x + m - 16, y - 8, TA(dt[d][2], ARA_DISCO1E), 1);
}

/* o menor disco do pino, ou 255 */
static u8 topo(u8 p) {
    u8 d;
    for (d = 0; d < NDISCOS; ++d) if (d_pino[d] == p) return d;
    return 255;
}

/* o proximo lance, recalculado de qualquer posicao */
static void proximo_lance(void) {
    u8 d, t = d_alvo;
    d_mv = 255;
    for (d = NDISCOS; d-- > 0; ) {
        if (d_pino[d] == t) continue;
        d_mv = d;
        d_para = t;
        t = 3 - d_pino[d] - t;
    }
    d_volta = 0;
    if (d_mv == 255) return;
    if (d_lances > 3 && !(rnd() & 7)) {         /* distraido: um lance legal qualquer do menor disco */
        d_mv = 0;
        d_para = (d_pino[0] + 1 + (u8)(rnd() & 1)) % 3;
        if (rnd() & 1) {                       /* ou um disco maior sobre um menor: bate e volta */
            t = topo((d_pino[0] + 1) % 3);
            if (t != 255) { d_mv = t; d_para = d_pino[0]; d_volta = 1; }
        }
    }
    d_de = d_pino[d_mv];
}

static void hanoi(void) {
    u8 v = dificil ? 5 : 4, p;
    s16 cx, m;
    /* as pilhas tapam as Duvidas */
    p = (u8)(boss_t % 3);
    v = altura(p, d_est >= 2 ? d_mv : 255);
    if (v) come_tiros(pino_x[p] - 20, 212 - ((s16)v << 4), pino_x[p] + 20, 212);
    v = dificil ? 5 : 4;
    switch (d_est) {
    case 0:
        if (--espera) return;
        proximo_lance();
        if (d_mv == 255) {                     /* pronta: outra torre, noutro pino */
            ps_reset(); ps_num(d_lances); ps_add(" lances. De novo!");
            placar(3, 5);
            d_alvo = (d_alvo + 1 + (u8)(rnd() & 1)) % 3;
            d_lances = 0;
            espera = 30;
            pergunta(7, 11, 17, K_LOSANGO);
            return;
        }
        ++d_lances;
        ps_reset();
        ps_add("move("); ps_num(d_mv + 1); ps_add(", "); ps_ch('A' + d_de); ps_add(", "); ps_ch('A' + d_para); ps_ch(')');
        if (d_volta) ps_add(" ilegal!");
        placar(3, d_volta ? 4 : 1);
        d_cam = (u8)(rnd() >> 4) & 3;
        d_alto = d_cam == 0 ? 176 : d_cam == 1 ? 150 : d_cam == 2 ? 122 : 98;
        if (d_alto > 204 - ((s16)altura(3 - d_de - d_para, 255) << 4) - 14)      /* passa por cima do pino do meio */
            d_alto = 204 - ((s16)altura(3 - d_de - d_para, 255) << 4) - 18;
        d_x = pino_x[d_de];
        d_y = 204 - ((s16)altura(d_de, d_mv) << 4);
        d_est = 1;
        espera = 30;
        break;
    case 1:
        if (--espera) return;
        d_est = 2;
        play(SFX_DISPARO_A, 1);
        break;
    case 2:                                     /* sobe */
        d_y -= v;
        if (d_y <= d_alto) { d_y = d_alto; d_est = 3; }
        break;
    case 3:                                     /* atravessa */
        cx = pino_x[d_para];
        if (d_x < cx - v) d_x += v; else if (d_x > cx + v) d_x -= v; else { d_x = cx; d_est = 4; }
        break;
    default:                                    /* desce */
        d_y += v;
        m = 204 - ((s16)altura(d_para, d_mv) << 4);
        if (d_y < m) break;
        play(SFX_PECA, 1);
        if (d_volta) {                          /* bateu: volta pelo mesmo caminho */
            p = d_de; d_de = d_para; d_para = p;
            d_volta = 0;
            d_y = m;
            d_est = 2;
            ring(d_x, d_y - 8, 8, 0, 15, K_LOSANGO, 0);
            break;
        }
        d_pino[d_mv] = d_para;
        d_est = 0;
        espera = dificil ? 5 : 10;
        break;
    }
    if (d_est >= 2) {
        m = meia(d_mv);
        golpe(d_x - m, d_y - 7, d_x + m, d_y + 7);
    }
}

/* ================================================================== o guloso */
static u8 tec, tr_v, tr_ruim, tr_n;
static const u8 moeda_v[6] = { 50, 25, 10, 5, 4, 1 };
static const u8 moeda_t[6] = { ART_M50, ART_M25, ART_M10, ART_M5, ART_M4, ART_M1 };

static void guloso(void) {
    u8 i, k, p;
    if (--espera) return;
    if (!tr_v) {
        tr_ruim = passo & 1;                    /* no sistema {5, 4, 1}, o guloso erra o 8 */
        ++passo;
        tr_v = tr_ruim ? 8 : 41 + (u8)sorteia(58);
        tr_n = 0;
        ps_reset(); ps_add("troco de "); ps_num(tr_v); ps_add(tr_ruim ? " em {5, 4, 1}" : "");
        placar(3, 1);
        clear_row(4);
        espera = 36;
        return;
    }
    for (i = 0; i < 6; ++i) {
        if (tr_ruim ? (i == 0 || i == 1 || i == 2) : i == 4) continue;
        if (moeda_v[i] <= tr_v) break;
    }
    tr_v -= moeda_v[i];
    ++tr_n;
    p = pick_target();
    /* a moeda cai do alto em cima do aluno, com as irmas dela dos lados */
    for (k = 0; k < (dificil ? 7 : 5); ++k)
        solta(((ppx(p) + (s16)k * 44 + 20 * (tr_n & 1)) & 255), 70, 0, 16 + (i << 2), TA(moeda_t[i], ARA_M50), F_BIG);
    play(SFX_DISPARO_B, 1);
    espera = 26;
    if (!tr_v) {
        ps_reset();
        ps_num(tr_n); ps_add(tr_ruim ? " moedas... 4 + 4 eram 2!" : " moedas: ótimo");
        placar(4, tr_ruim ? 4 : 5);
        if (tr_ruim) ring(boss_px, boss_py + 8, 16, 0, 16, K_LOSANGO, 0);
        espera = 60;
    }
}

/* ================================================================== a divisao e conquista */
static u8 q_lo[8], q_hi[8], q_n, q_i, q_prox_n, q_plo[8], q_phi[8], q_nivel;

static void quicksort(void) {
    u8 i, k, m;
    if (--espera) return;
    if (!q_n) {
        q_lo[0] = 0; q_hi[0] = 15; q_n = 1; q_i = 0; q_prox_n = 0; q_nivel = 0;
    }
    /* o trecho [lo, hi]: o pivo cai no lugar dele, e so ali da para passar */
    m = q_lo[q_i] + 1 + (u8)sorteia(q_hi[q_i] - q_lo[q_i] > 2 ? q_hi[q_i] - q_lo[q_i] - 1 : 1);
    ps_reset();
    ps_add("quick("); ps_num(q_lo[q_i]); ps_add(", "); ps_num(q_hi[q_i]); ps_add(")  pivô "); ps_num(m);
    placar(3, 1);
    for (k = q_lo[q_i]; k <= q_hi[q_i]; ++k) {
        if (k == m || (k == m + 1 && !dificil)) continue;
        solta(8 + ((s16)k << 4), 76, 0, 20, k < m ? K_BOLA_AZUL : K_BOLA_LARANJA, 0);
    }
    fire1(8 + ((s16)m << 4), 76, 64, 34, K_LOSANGO, F_DESTR);
    play(SFX_DISPARO_A, 1);
    if (m > q_lo[q_i] + 1 && q_prox_n < 8) { q_plo[q_prox_n] = q_lo[q_i]; q_phi[q_prox_n++] = m - 1; }
    if (q_hi[q_i] > m + 1 && q_prox_n < 8) { q_plo[q_prox_n] = m + 1; q_phi[q_prox_n++] = q_hi[q_i]; }
    espera = 9;
    if (++q_i >= q_n) {                         /* acabou o nivel: uma linha por nivel da recursao */
        for (i = 0; i < q_prox_n; ++i) { q_lo[i] = q_plo[i]; q_hi[i] = q_phi[i]; }
        q_n = q_prox_n;
        q_i = q_prox_n = 0;
        if (++q_nivel == 4) q_n = 0;
        espera = q_n ? 34 : 56;
    }
}

/* ================================================================== a programacao dinamica */
static u8 pd_a[8], pd_b[6], pd_d;

static void tabela_pd(void) {
    u8 i, j;
    if (--espera) return;
    if (pd_d == 0) {
        for (i = 0; i < 8; ++i) { pd_a[i] = (u8)(rnd() >> 3) & 1; putch((i << 2) + 2, 11, 7, 'A' + pd_a[i]); }
        for (j = 0; j < 6; ++j) { pd_b[j] = (u8)(rnd() >> 5) & 1; }
        ps_reset(); ps_add("LCS: a[i] == b[j] é seguro");
        placar(3, 7);
        ps_reset(); ps_add("b = ");
        for (j = 0; j < 6; ++j) { ps_ch('A' + pd_b[j]); ps_ch(' '); }
        placar(4, 6);
    }
    /* a onda: a antidiagonal i + j = d; onde as letras batem, a casa vem da diagonal, e e segura */
    for (j = 0; j < 6; ++j) {
        i = pd_d - j;
        if (i > 7 || pd_d < j) continue;
        if (pd_a[i] == pd_b[j]) bg2_ret(i << 2, 13 + (j << 1), 4, 2, BG_PONTOS, PAL_VERDE);
        else faixa(i << 2, 13 + (j << 1), 4, 2, dificil ? 34 : 44, 16, 0, 0);
    }
    espera = 17;
    if (++pd_d == 13) { pd_d = 0; espera = 70; bg2_ret(0, 13, 32, 13, 0, 0); faixas_zera(); }
}

/* ================================================================== as rainhas */
#define NR 6
static u8 r_col[NR], r_lin, r_tenta;
/* as oito direcoes numa casa de 40 x 24 */
static const u8 r_dir[8] = { 0, 22, 64, 106, 128, 150, 192, 234 };

static s16 rx_(u8 c) { return 28 + (s16)c * 40; }
static s16 ry_(u8 l) { return 84 + (s16)l * 24; }

static u8 segura(u8 l, u8 c) {
    u8 k, q, d;
    for (k = 0; k < l; ++k) {
        q = r_col[k];
        d = l - k;
        if (q == c || (u8)(q + d) == c || (u8)(c + d) == q) return 0;
    }
    return 1;
}

static void tabuleiro(void) {
    u8 l, c;
    for (l = 0; l < NR; ++l)
        for (c = 0; c < NR; ++c)
            if ((l + c) & 1) bg2_ret(1 + c * 5, 9 + l * 3, 5, 3, BG_PONTOS, PAL_AZUL);
}

static void rainhas(void) {
    u8 k;
    s16 x, y;
    for (k = 0; k < r_lin; ++k) {               /* a dama no tabuleiro tambem machuca */
        x = rx_(r_col[k]); y = ry_(k);
        golpe(x - 7, y - 7, x + 7, y + 7);
    }
    if (--espera) return;
    espera = dificil ? 19 : 25;
    if (r_lin == NR) {
        ps_reset(); ps_add("solução! outra..."); placar(3, 5);
        for (k = 0; k < NR; ++k) ring(rx_(r_col[k]), ry_(k), 6, (u8)(k * 11), 14, K_BOLA_ROXA, 0);
        r_lin = 1;
        r_col[0] = (r_col[0] + 1 + (u8)(rnd() & 1)) % NR;
        r_tenta = 0;
        espera = 80;
        return;
    }
    while (r_tenta < NR && !segura(r_lin, r_tenta)) ++r_tenta;
    if (r_tenta == NR) {                        /* beco sem saida: tira a de cima e continua dela */
        if (r_lin <= 1) { r_col[0] = (r_col[0] + 1) % NR; r_lin = 1; r_tenta = 0; return; }
        --r_lin;
        ps_reset(); ps_add("volta: tira a "); ps_num(r_lin + 1);
        placar(3, 4);
        k = pick_target();
        fire1(rx_(r_col[r_lin]), ry_(r_lin), aim_at(rx_(r_col[r_lin]), ry_(r_lin), k), 22, K_BOLA_VERMELHA, TGT(k));
        r_tenta = r_col[r_lin] + 1;
        espera = 13;
        play(SFX_TOQUE, 1);
        return;
    }
    r_col[r_lin] = r_tenta;
    x = rx_(r_tenta); y = ry_(r_lin);
    ps_reset(); ps_add("rainha "); ps_num(r_lin + 1); ps_add(" na coluna "); ps_num(r_tenta + 1);
    placar(3, 1);
    for (k = 0; k < 8; ++k) fire1(x, y, r_dir[k], 20, K_BOLA_ROXA, 0);
    play(SFX_DISPARO_A, 1);
    ++r_lin;
    r_tenta = 0;
}

/* ================================================================== o caixeiro */
#define NCID 7
static s16 ci_x[NCID], ci_y[NCID];
static u8 rota[NCID], ro_n, ca_i[2], ca_f[2], opt_i;

static u16 dist(u8 a, u8 b) {
    s16 x = ci_x[a] - ci_x[b], y = ci_y[a] - ci_y[b];
    if (x < 0) x = -x;
    if (y < 0) y = -y;
    return x > y ? x + (y >> 1) : y + (x >> 1);
}

static void cidades(void) {
    u8 i;
    static const u8 bx_[NCID] = { 30, 90, 150, 216, 200, 120, 46 };
    static const u8 by_[NCID] = { 100, 84, 96, 104, 170, 184, 166 };
    for (i = 0; i < NCID; ++i) {
        ci_x[i] = bx_[i] + (s16)(rnd() & 31) - 16;
        ci_y[i] = by_[i] + (s16)(rnd() & 31) - 16;
        rota[i] = i;
    }
    rota[0] = (u8)sorteia(NCID);
    rota[rota[0]] = 0;
    ro_n = 1;
}

static void responde(u8 c, u16 kind) {
    u8 p = pick_target();
    fan(ci_x[c], ci_y[c], aim_at(ci_x[c], ci_y[c], p), 3, 11, 16, kind, TGT(p));
}

static void caixeiro(void) {
    u8 i, j, k, a;
    u16 d, m;
    s16 x, y;
    /* os caixeiros correm a rota da vez */
    if (ro_n == NCID) {
        for (k = 0; k < 2; ++k) {
            a = rota[ca_i[k]];
            j = rota[(ca_i[k] + 1) % NCID];
            ca_f[k] += dificil ? 3 : 2;
            if (ca_f[k] >= 128) { ca_f[k] = 0; ca_i[k] = (ca_i[k] + 1) % NCID; continue; }
            x = ci_x[a] + (((ci_x[j] - ci_x[a]) * (s16)ca_f[k]) >> 7);
            y = ci_y[a] + (((ci_y[j] - ci_y[a]) * (s16)ca_f[k]) >> 7);
            golpe(x - 7, y - 7, x + 7, y + 7);
        }
    }
    if (--espera) return;
    if (ro_n < NCID) {                          /* o vizinho mais proximo monta a rota */
        for (i = k = ro_n, m = 0xFFFF; i < NCID; ++i) {
            d = dist(rota[ro_n - 1], rota[i]);
            if (d < m) { m = d; k = i; }
        }
        a = rota[ro_n]; rota[ro_n] = rota[k]; rota[k] = a;
        responde(rota[ro_n], K_BOLA_AMARELA);
        ++ro_n;
        ps_reset(); ps_add("vizinho mais próximo: "); ps_num(ro_n); ps_ch('/'); ps_num(NCID);
        placar(3, 1);
        espera = 22;
        if (ro_n == NCID) { ca_i[0] = 0; ca_i[1] = 3; ca_f[0] = ca_f[1] = 0; espera = 50; }
        return;
    }
    /* o 2-opt: a primeira troca que encurta, um lado da rota por quadro */
    espera = 1;
    i = opt_i;
    if (i < NCID - 1) {
        ++opt_i;
        d = dist(rota[i], rota[i + 1]);
        for (j = i + 2; j < NCID; ++j) {
            a = rota[(j + 1) % NCID];
            if (a == rota[i]) continue;
            m = d + dist(rota[j], a);
            if (dist(rota[i], rota[j]) + dist(rota[i + 1], a) + 2 >= m) continue;
            responde(rota[i], K_LOSANGO);
            responde(rota[j], K_LOSANGO);
            for (++i; i < j; ++i, --j) { a = rota[i]; rota[i] = rota[j]; rota[j] = a; }
            ps_reset(); ps_add("2-opt: descruza"); placar(3, 2);
            boss_sound();
            opt_i = 0;
            espera = dificil ? 40 : 54;
            return;
        }
        return;
    }
    opt_i = 0;
    /* o otimo local: um cliente se muda */
    k = (u8)sorteia(NCID);
    ring(ci_x[k], ci_y[k], 10, 0, 15, K_BOLA_VERDE, 0);
    ci_x[k] = 24 + (rnd() & 127) + (rnd() & 63);
    ci_y[k] = 84 + (rnd() & 63) + (rnd() & 31);
    ps_reset(); ps_add("ótimo local: mudou um cliente"); placar(3, 4);
    play(SFX_PECA, 1);
    espera = 60;
}

/* ================================================================== as entradas */
void arroyo_begin(void) {
    tec = (u8)sorteia(3);
}

void arroyo_phase(void) {
    u8 i;
    quadro_limpo();
    clear_row(11);
    espera = 60;
    passo = 0;
    switch (phase) {
    case 0:
        for (i = 0; i < NDISCOS; ++i) d_pino[i] = 0;
        d_alvo = 2;
        d_est = d_lances = 0;
        for (i = 0; i < 3; ++i) bg2n((u8)(pino_x[i] >> 3), 17, 10, 1, BG_V, PAL_CINZA);
        break;
    case 1:
        tr_v = q_n = pd_d = 0;
        ps_reset(); ps_add(tec == 0 ? "guloso" : tec == 1 ? "divisão e conquista" : "programação dinâmica");
        placar(4, 5);
        break;
    case 2:
        tabuleiro();
        r_col[0] = (u8)sorteia(NR);
        r_lin = 0;
        r_tenta = r_col[0];
        break;
    default:
        cidades();
        opt_i = 0;
        break;
    }
}

void arroyo_update(void) {
    faixas();
    passeia(phase == 0 ? 150 : 120, 56);
    if (phase_t < 40) return;
    switch (phase) {
    case 0:
        hanoi();
        if (!(phase_t % 130)) pergunta(dificil ? 5 : 3, 14, 15, K_LOSANGO);
        break;
    case 1:
        if (tec == 0) guloso(); else if (tec == 1) quicksort(); else tabela_pd();
        if (!(phase_t % 100)) pergunta(3, 12, 16, K_LOSANGO);
        break;
    case 2: rainhas(); break;
    default: caixeiro(); break;
    }
}

void arroyo_draw(void) {
    u8 i, h, d;
    s16 x, y;
    switch (phase) {
    case 0:
        if (d_est == 1) {
            x = pino_x[d_para];
            pontilha(d_x, d_y, d_x, d_alto, 4, K_PONTO);
            pontilha(d_x, d_alto, x, d_alto, 7, K_PONTO);
            pontilha(x, d_alto, x, 204, 4, K_PONTO);
        }
        for (i = 0; i < 3; ++i) {
            h = 0;
            for (d = NDISCOS; d-- > 0; ) {
                if (d_pino[d] != i || (d_est >= 2 && d == d_mv)) continue;
                disco(pino_x[i], 204 - ((s16)h << 4), d);
                ++h;
            }
        }
        if (d_est >= 2) disco(d_x, d_y, d_mv);
        break;
    case 2:
        for (i = 0; i < r_lin; ++i) spr(rx_(r_col[i]) - 8, ry_(i) - 8, TA(ART_RAINHA, ARA_RAINHA), 1);
        break;
    case 3:
        for (i = 0; i < NCID; ++i) spr(ci_x[i] - 8, ci_y[i] - 8, TA(i == rota[0] ? ART_CIDADE1 : ART_CIDADE0, ARA_CIDADE0), 1);
        for (i = 0; i + 1 < ro_n; ++i) pontilha(ci_x[rota[i]], ci_y[rota[i]], ci_x[rota[i + 1]], ci_y[rota[i + 1]], 3, K_PONTO);
        if (ro_n < NCID) break;
        for (i = 0; i < 2; ++i) {
            h = rota[ca_i[i]];
            d = rota[(ca_i[i] + 1) % NCID];
            x = ci_x[h] + (((ci_x[d] - ci_x[h]) * (s16)ca_f[i]) >> 7);
            y = ci_y[h] + (((ci_y[d] - ci_y[h]) * (s16)ca_f[i]) >> 7);
            spr(x - 8, y - 8, TA(ART_MALA, ARA_MALA), 1);
        }
        break;
    }
}

void arroyo_event(void) {
}

void arroyo_end(void) {
    quadro_limpo();
    clear_row(11);
}
