/*
 * O professor Salles, INF 213 - Estruturas de Dados.
 *
 * Fase 1 (Attacks/Pilha.h): a pilha pendurada ao lado dele. O push poe um no no topo, o pop o
 *   arremessa no aluno, e a pilha cheia estoura (stack overflow). O tiro do aluno tira o topo.
 * Fase 2 (Attacks/Hash.h): a tabela de 8 baldes. A chave cai no balde k % 8, a colisao encadeia, a
 *   busca percorre a lista atirando e o fator de carga alto faz o rehash.
 * Fase 3 (Attacks/Arvore.h): a arvore binaria de busca. A chave desce comparando; o tiro derruba o no
 *   e a subarvore dele.
 * Exame (Attacks/Ordenacao.h): o bubble sort; o vetor ordenado cai em rampa.
 * Em qualquer fase pode atravessar uma capivara: embaixo dela nenhum tiro passa.
 */
#pragma static-locals(on)
#pragma code-name("SALLESCODE")
#pragma rodata-name("SALLESRO")
#pragma bss-name("SALLESBSS")

#include "game.h"
#include "prof.h"

static const u8 no_tile[10] = { SAT_NO0, SAT_NO1, SAT_NO2, SAT_NO3, SAT_NO4, SAT_NO5, SAT_NO6, SAT_NO7, SAT_NO8, SAT_NO9 };
static const u8 chave_tile[8] = { SAT_CHAVE0, SAT_CHAVE1, SAT_CHAVE2, SAT_CHAVE3, SAT_CHAVE4, SAT_CHAVE5, SAT_CHAVE6, SAT_CHAVE7 };
#define NO(v) TA(no_tile[v], SAA_NO0)
#define CHAVE(v) TA(chave_tile[v], SAA_CHAVE0)

static u8 espera, passo;

/* ================================================================== a capivara */
static s16 cap_x;
static u8 cap_on, cap_y;
static u16 cap_t;

static void capivara(void) {
    if (!cap_on) {
        if (cap_t && --cap_t) return;
        cap_on = 1;
        cap_x = -32;
        cap_y = 136 + (u8)(rnd() & 31);
        return;
    }
    if (boss_t & 1) ++cap_x;
    if (cap_x > 256) {
        cap_on = 0;
        cap_t = 420 + (rnd() & 255);
        return;
    }
    come_projeteis(cap_x + 2, cap_y, cap_x + 30, cap_y + 14);
    if (boss_t & 1) come_tiros(cap_x + 2, cap_y, cap_x + 30, cap_y + 14);
}

/* ================================================================== a pilha */
#define PMAX 7
static u8 pi_v[PMAX], pi_n, pi_x, pi_pisca;

static s16 topo_y(void) { return 52 + ((s16)pi_n << 4); }

static void pilha_alvo(void) {
    t2_on = pi_n ? 1 : 0;
    t2x = (s16)pi_x << 4;
    t2y = (topo_y() - 8) << 4;
    t2hw = 9 << 4;
    t2hh = 9 << 4;
}

static void pilha(void) {
    u8 i, p, v;
    if (pi_pisca) {                             /* cheia: pisca e desaba */
        if (!--pi_pisca) {
            for (i = 0; i < pi_n; ++i)
                solta(pi_x, 60 + ((s16)i << 4), pi_x > 128 ? -(s16)(6 + i * 4) : 6 + i * 4, -10, NO(pi_v[i]), F_BIG | F_GRAV);
            ring(pi_x, 100, dificil ? 14 : 10, 0, 14, K_BOLA_VERDE, 0);
            pi_n = 0;
            pi_x = pi_x > 128 ? 32 : 224;
            espera = 50;
            play(SFX_DANO, 1);
        }
        return;
    }
    if (--espera) return;
    espera = 34;
    v = (u8)sorteia(10);
    ps_reset();
    if (pi_n < 2 || (rnd() & 7) > 2) {
        if (pi_n == PMAX) {
            ps_add("push("); ps_num(v); ps_add("): stack overflow!");
            placar(3, 4);
            pi_pisca = 40;
            return;
        }
        pi_v[pi_n++] = v;
        ps_add("push("); ps_num(v); ps_add(")");
        placar(3, 5);
        play(SFX_PECA, 1);
    } else {
        --pi_n;
        v = pi_v[pi_n];
        ps_add("pop() = "); ps_num(v);
        placar(3, 1);
        p = pick_target();
        fire1(pi_x, topo_y() + 8, aim_at(pi_x, topo_y() + 8, p), 24, NO(v), F_BIG | F_DESTR | TGT(p));
        for (i = 0; i < 3; ++i)
            fire1(pi_x, topo_y() + 8, (u8)(aim_at(pi_x, topo_y() + 8, p) + (i - 1) * 18), 15, K_BOLA_VERDE, 0);
        boss_sound();
    }
}

/* ================================================================== a tabela hash */
static u8 ba_n[8], ba_k[8], ch_on, ch_k, ch_b, ba_total, ba_busca, ba_i, ba_t;
static s16 ch_x, ch_y;

static s16 balde_x(u8 b) { return 16 + ((s16)b << 5); }

static void hash(void) {
    u8 i, b, p;
    if (ba_busca) {                             /* a lista responde, um no por vez */
        if (--ba_t) return;
        ba_t = 9;
        b = ba_busca - 1;
        p = pick_target();
        fan(balde_x(b), 104, aim_at(balde_x(b), 104, p), 3, 12, 14 + ba_i * 2, CHAVE(b), F_BIG);
        if (++ba_i >= ba_n[b]) ba_busca = 0;
        return;
    }
    if (ch_on) {
        ch_x += (balde_x(ch_b) - ch_x) >> 3;
        if (ch_x < balde_x(ch_b)) ++ch_x;
        if (ch_x > balde_x(ch_b)) --ch_x;
        if (ch_y < 92) ch_y += 2;
        if (ch_y < 92 || ch_x != balde_x(ch_b)) return;
        ch_on = 0;
        ++ba_total;
        ba_k[ch_b] = ch_k;
        if (ba_n[ch_b] < 4) ++ba_n[ch_b];
        /* o balde derruba a lista: um a mais por colisao */
        for (i = 0; i < ba_n[ch_b]; ++i)
            solta(balde_x(ch_b), 100, ((s16)i - (ba_n[ch_b] >> 1)) * 4, 14 + i * 5, CHAVE(ch_b), F_BIG);
        play(SFX_DISPARO_A, 1);
        espera = 16;
        return;
    }
    if (--espera) return;
    ps_reset();
    if (ba_total >= 9) {
        ps_add("carga alta: rehash!");
        placar(3, 4);
        for (b = 0; b < 8; ++b)
            for (i = 0; i < ba_n[b]; ++i)
                solta(balde_x(b), 100, (s16)(rnd() & 15) - 8, 10 + (i << 3), CHAVE(b), F_BIG);
        memset(ba_n, 0, sizeof ba_n);
        ba_total = 0;
        espera = 70;
        play(SFX_DANO, 1);
        return;
    }
    if (ba_total > 3 && !(rnd() & 3)) {
        do b = (u8)(rnd() & 7); while (!ba_n[b]);
        ps_add("busca("); ps_num(ba_k[b]); ps_add("): lista de "); ps_num(ba_n[b]);
        placar(3, 7);
        ba_busca = b + 1;
        ba_i = 0;
        ba_t = 20;
        espera = 30;
        return;
    }
    ch_k = (u8)sorteia(90) + 8;
    if (ba_total > 2 && (rnd() & 1)) {         /* uma colisao, para a lista crescer */
        for (i = 0; i < 8; ++i) if (ba_n[i]) ch_k = (ch_k & 0xF8) + i;
    }
    ch_b = ch_k & 7;
    ps_add("h("); ps_num(ch_k); ps_add(") = "); ps_num(ch_k); ps_add(" % 8 = "); ps_num(ch_b);
    placar(3, 1);
    ch_on = 1;
    ch_x = boss_px;
    ch_y = boss_py;
}

/* ================================================================== a arvore */
static u8 ar_v[7], ar_on[7], nv_v, nv_i, nv_on, nv_t;
static s16 nv_x, nv_y;
static const u8 ar_x[7] = { 128, 64, 192, 32, 96, 160, 224 };
static const u8 ar_y[7] = { 92, 116, 116, 144, 144, 144, 144 };

static void cai(u8 i, u8 p) {
    if (i > 6 || !ar_on[i]) return;
    ar_on[i] = 0;
    solta(ar_x[i], ar_y[i], (s16)(rnd() & 15) - 8, 8, NO(ar_v[i]), F_BIG | F_GRAV | TGT(p));
    cai((u8)(i * 2 + 1), p);
    cai((u8)(i * 2 + 2), p);
}

static void arvore(void) {
    u8 i, p;
    /* os tiros do aluno: metade dos nos por quadro */
    for (i = boss_t & 1; i < 7; i += 2) {
        if (!ar_on[i]) continue;
        if (come_tiros(ar_x[i] - 9, ar_y[i] - 12, ar_x[i] + 9, ar_y[i] + 10)) {
            cai(i, 0);
            add_nota(48);
            play(SFX_PECA, 2);
        }
    }
    if (!nv_on) {
        if (--espera) return;
        nv_on = 1;
        nv_v = (u8)sorteia(10);
        nv_i = 0;
        nv_x = boss_px;
        nv_y = boss_py;
        return;
    }
    if (nv_i < 7) {
        if (nv_x < ar_x[nv_i]) nv_x += 2; else if (nv_x > ar_x[nv_i]) nv_x -= 2;
        if (nv_y < ar_y[nv_i] - 14) nv_y += 2;
        i = (u8)nv_x - ar_x[nv_i];
        if ((i < 2 || i > 254) && nv_y >= ar_y[nv_i] - 14) {
            if (!ar_on[nv_i]) {                /* achou o lugar: entra e atira */
                ar_on[nv_i] = 1;
                ar_v[nv_i] = nv_v;
                ps_reset(); ps_add("insere("); ps_num(nv_v); ps_ch(')');
                placar(3, 5);
                p = pick_target();
                fan(ar_x[nv_i], ar_y[nv_i], aim_at(ar_x[nv_i], ar_y[nv_i], p), dificil ? 7 : 5, 11, 17, K_BOLA_VERDE, TGT(p));
                boss_sound();
                nv_on = 0;
                espera = 18;
                return;
            }
            if (nv_t) { --nv_t; return; }
            nv_t = 14;
            ps_reset(); ps_num(nv_v);
            ps_add(nv_v < ar_v[nv_i] ? " < " : " >= "); ps_num(ar_v[nv_i]);
            ps_add(nv_v < ar_v[nv_i] ? ": esquerda" : ": direita");
            placar(3, 1);
            nv_i = nv_i * 2 + (nv_v < ar_v[nv_i] ? 1 : 2);
        }
        return;
    }
    /* nao cabe mais um nivel: a chave cai */
    p = pick_target();
    fire1(nv_x, nv_y, aim_at(nv_x, nv_y, p), 26, NO(nv_v), F_BIG | F_DESTR | TGT(p));
    nv_on = 0;
    espera = 24;
    /* cheia embaixo: poda uma folha, para a busca seguir variando */
    for (i = p = 0; i < 7; ++i) p += ar_on[i];
    if (p == 7) cai((u8)(1 + (rnd() & 1)), 0);
}

static void arvore_fundo(void) {
    bg2n(8, 12, 17, 0, BG_H, PAL_CINZA);
    bg2n(8, 13, 1, 1, BG_V, PAL_CINZA);
    bg2n(24, 13, 1, 1, BG_V, PAL_CINZA);
    bg2n(4, 15, 9, 0, BG_H, PAL_CINZA);
    bg2n(20, 15, 9, 0, BG_H, PAL_CINZA);
    for (passo = 0; passo < 4; ++passo) bg2n(4 + (passo << 3), 16, 2, 1, BG_V, PAL_CINZA);
    bg2n(16, 11, 1, 1, BG_V, PAL_CINZA);
}

/* ================================================================== o bubble sort */
static u8 vt[8], vj, vfim, vt_t, vt_troca, vt_ordem;

static s16 vt_x(u8 i) { return 30 + (s16)i * 28; }

static void baralha(void) {
    u8 i, j, a;
    for (i = 0; i < 8; ++i) vt[i] = i + 1;
    for (i = 7; i; --i) {
        j = (u8)sorteia(i + 1);
        a = vt[i]; vt[i] = vt[j]; vt[j] = a;
    }
    vj = 0;
    vfim = 7;
    vt_ordem = 0;
}

static void ordena(void) {
    u8 a, p;
    if (vt_troca) --vt_troca;
    if (--vt_t) return;
    if (vt_ordem) {                             /* a rampa: cada um cai na sua vez */
        a = vt_ordem - 1;
        for (p = 0; p < 3; ++p) solta(vt_x(a), 100, 0, 16 + p * 7, NO(vt[a]), F_BIG);
        play(SFX_DISPARO_A, 1);
        vt_t = 7;
        if (++vt_ordem > 8) { baralha(); vt_t = 50; }
        return;
    }
    vt_t = dificil ? 8 : 11;
    ps_reset();
    ps_add("v["); ps_num(vj); ps_add("] > v["); ps_num(vj + 1); ps_add("]? ");
    if (vt[vj] > vt[vj + 1]) {
        ps_add("troca");
        a = vt[vj]; vt[vj] = vt[vj + 1]; vt[vj + 1] = a;
        vt_troca = 8;
        p = pick_target();
        fire1(vt_x(vj), 100, aim_at(vt_x(vj), 100, p), 22, K_BOLA_VERDE, TGT(p));
        solta(vt_x(vj), 100, -5, 18, K_BOLA_AMARELA, 0);
        solta(vt_x(vj + 1), 100, 5, 18, K_BOLA_AMARELA, 0);
        play(SFX_TOQUE, 1);
        placar(3, 1);
    } else {
        ps_add("fica");
        placar(3, 6);
    }
    if (++vj >= vfim) {
        vj = 0;
        if (!--vfim) {
            vt_ordem = 1;
            vt_t = 40;
            ps_reset(); ps_add("ordenado: O(n^2)"); placar(3, 5);
        }
    }
}

/* ================================================================== as entradas */
void salles_begin(void) {
    cap_t = 240;
}

void salles_phase(void) {
    u8 b;
    quadro_limpo();
    t2_on = 0;
    espera = 70;
    pi_n = pi_pisca = 0;
    pi_x = 224;
    ch_on = nv_on = 0;
    clear_row(10);
    switch (phase) {
    case 1:
        memset(ba_n, 0, sizeof ba_n);
        ba_total = ba_busca = 0;
        for (b = 0; b < 8; ++b) {
            bg2_caixa(b << 2, 10, 4, 3, PAL_AVISO);
            putch((b << 2) + 1, 10, 1, '0' + b);
        }
        break;
    case 2:
        memset(ar_on, 0, sizeof ar_on);
        arvore_fundo();
        break;
    case 3:
        baralha();
        vt_t = 70;
        break;
    }
}

void salles_update(void) {
    capivara();
    if (phase == 0) balanca(70, 56);
    else balanca(phase == 2 ? 40 : 88, 56);
    if (phase_t < 60) return;
    if (!(phase_t % (phase == 0 ? 74 : 130))) pergunta(phase == 0 ? 5 : 3, 13, 16, K_BOLA_VERDE);
    switch (phase) {
    case 0: pilha(); pilha_alvo(); break;
    case 1: hash(); break;
    case 2: arvore(); break;
    default: ordena(); break;
    }
}

void salles_draw(void) {
    u8 i, k;
    s16 y;
    if (cap_on) {
        k = (cap_x & 8) ? SAT_CAPI1 : SAT_CAPI0;
        spr32x16(cap_x, cap_y, TA(k, SAA_CAPI0));
    }
    switch (phase) {
    case 0:
        if (pi_pisca & 4) break;
        for (i = 0; i < pi_n; ++i) spr(pi_x - 8, 52 + ((s16)i << 4), NO(pi_v[i]), 1);
        break;
    case 1:
        if (ch_on) spr(ch_x - 8, ch_y - 8, CHAVE(ch_b), 1);
        for (i = 0; i < 8; ++i)
            for (k = 0; k < ba_n[i]; ++k)
                spr(balde_x(i) - 12 + k * 6, 90, ba_busca == i + 1 && k == ba_i ? TA(T_BRILHO, A_BRILHO) : K_BLOCO, 0);
        break;
    case 2:
        if (nv_on) spr(nv_x - 8, nv_y - 8, TA(no_tile[nv_v], SAA_NO0), 1);
        for (i = 0; i < 7; ++i) if (ar_on[i]) spr(ar_x[i] - 8, ar_y[i] - 8, NO(ar_v[i]), 1);
        break;
    default:
        for (i = 0; i < 8; ++i) {
            y = 88;
            if (vt_troca && (i == vj || i + 1 == vj)) y -= vt_troca;
            if (vt_ordem && i < vt_ordem - 1) continue;
            spr(vt_x(i) - 8, y, NO(vt[i]), 1);
        }
        if (!vt_ordem) spr(vt_x(vj) + 10, 106, K_LINHA, 0);
        break;
    }
}

void salles_event(void) {
    if (evc_t == EV_T2HIT && phase == 0 && pi_n && !pi_pisca) {
        --pi_n;                                 /* o pop do aluno: o topo cai reto */
        add_nota(48);
        solta(pi_x, topo_y() + 8, 0, 6, NO(pi_v[pi_n]), F_BIG | F_GRAV);
        play(SFX_PECA, 2);
        pilha_alvo();
    }
}

void salles_end(void) {
    quadro_limpo();
    clear_row(10);
    cap_on = 0;
}
