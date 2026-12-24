/*
 * A professora Sabrina, INF 491 - Bioinformatica.
 *
 * Fase 1 (Attacks/Helice.h): a dupla helice gira, e so a parte da frente machuca; o calor solta pares.
 * Fase 2 (Attacks/Pareamento.h): o aluno carrega uma base, e a que pareia com a dele (A com T, C com G;
 *   no RNA, A com U) encaixa nele em vez de machucar.
 * Fase 3 (Attacks/Dobramento.h): a proteina persegue o aluno, e a Duvida e a protease, que a corta;
 *   depois ela se dobra num globulo, e abre o sitio ativo.
 * Exame (Attacks/Sequenciamento.h): a PCR, o shotgun e o CRISPR.
 */
#pragma static-locals(on)
#pragma code-name("SABRINACODE")
#pragma rodata-name("SABRINARO")
#pragma bss-name("SABRINABSS")

#include "game.h"
#include "prof.h"

/* as bases: 0 A, 1 C, 2 G, 3 T, 4 U */
static const u8 gb_t[5] = { SBT_A, SBT_C, SBT_G, SBT_T, SBT_U };
static const u8 pb_t[5] = { SBT_PAA, SBT_PAC, SBT_PAG, SBT_PAT, SBT_PAU };
static const u8 letra[5] = { 'A', 'C', 'G', 'T', 'U' };
static const u8 cor_b[5] = { 5, 2, 1, 4, 4 };
static const u8 par[5] = { 3, 2, 1, 0, 0 };
static const u16 mol[4] = { SBK_MOL0, SBK_MOL1, SBK_MOL2, SBK_MOL3 };
#define BASE(b) TA(gb_t[b], SBA_A)
#define BASINHA(b) TA(pb_t[b], SBA_PAA)
#define FRENTE (F_ALIVE | F_SOLID)
#define ATRAS (F_ALIVE | F_SOLID | F_HARMLESS)

static u8 espera, passo;

static u8 uma_base(void) { return (u8)(rnd() >> 5) & 3; }

/* os projeteis que ela move a mao: os primeiros lugares da lista, reservados */
static u8 res_n;
static void reserva(u8 n) {
    u8 i;
    kill_bullets();
    for (i = 0; i < n; ++i) {
        bf[i] = ATRAS;
        bk[i] = K_PONTO;
        bx[i] = -100; by[i] = 0;
        bvx[i] = bvy[i] = 0;
    }
    res_n = n;
    spawn_base = spawn_prox = (u16)n << 1;         /* o spawn passa a usar so os de cima */
}
static void solta_reserva(void) {
    u8 i;
    for (i = 0; i < res_n; ++i) bf[i] = 0;
    res_n = 0;
    spawn_base = 0;
}

/* ================================================================== a dupla helice */
#define NDEG 12
static u8 seq[NDEG], he_rot, he_dir, aberto[NDEG];
static s16 he_c;                                /* o eixo, em 12.4 */

static void helice(void) {
    u8 i, a, k;
    s16 d, m;
    u8 deita = phase_t > 580;
    if (phase_t == 580) {
        he_c = 80 << 4;
        ps_reset(); ps_add("torção: ela deita e desce"); placar(3, 1);
    }
    if (!deita) {                               /* de pe, de um lado ao outro */
        if (he_dir) { he_c -= 8; he_rot -= 2; if (he_c < (52 << 4)) he_dir = 0; }
        else { he_c += 8; he_rot += 2; if (he_c > (204 << 4)) he_dir = 1; }
    } else {                                    /* deitada, descendo como uma rosca */
        he_c += dificil ? 11 : 8;
        he_rot += 2;
        if (he_c > (238 << 4)) he_c = 84 << 4;
    }
    /* metade dos degraus por quadro */
    for (i = boss_t & 1; i < NDEG; i += 2) {
        a = he_rot + i * 15;
        d = (s16)costab[a] << 2;                /* +-32 pixels */
        if (aberto[i]) { d += d >> 1; --aberto[i]; }
        k = i << 1;
        if (deita) {
            m = (14 + (s16)i * 21) << 4;
            bx[k] = bx[k + 1] = m;
            by[k] = he_c + d; by[k + 1] = he_c - d;
        } else {
            m = (78 + (s16)i * 12) << 4;
            by[k] = by[k + 1] = m;
            bx[k] = he_c + d; bx[k + 1] = he_c - d;
        }
        if (costab[(u8)(a - 64)] > 0) {         /* a primeira fita esta na frente */
            bf[k] = FRENTE; bk[k] = BASINHA(seq[i]);
            bf[k + 1] = ATRAS; bk[k + 1] = K_PONTO;
        } else {
            bf[k + 1] = FRENTE; bk[k + 1] = BASINHA(par[seq[i]]);
            bf[k] = ATRAS; bk[k] = K_PONTO;
        }
    }
    /* o calor solta um par: A com T, de duas pontes, abre antes de G com C, de tres */
    if (--espera) return;
    espera = dificil ? 38 : 54;
    for (k = 0; k < 4; ++k) {
        i = (u8)sorteia(NDEG);
        if (seq[i] == 0 || seq[i] == 3) break;
    }
    aberto[i] = 30;
    a = i << 1;
    k = pick_target();
    ps_reset(); ps_add("o par "); ps_ch(letra[seq[i]]); ps_ch('-'); ps_ch(letra[par[seq[i]]]); ps_add(" se soltou");
    placar(3, cor_b[seq[i]]);
    d = bx[a] >> 4; m = by[a] >> 4;
    fire1(d, m, aim_at(d, m, k), 18, BASE(seq[i]), F_BIG | TGT(k));
    ++a;
    d = bx[a] >> 4; m = by[a] >> 4;
    fire1(d, m, aim_at(d, m, k), 15, BASE(par[seq[i]]), F_BIG | TGT(k));
    play(SFX_DISPARO_A, 1);
    if (!(++passo & 1)) pergunta(dificil ? 5 : 3, 15, 16, SBK_MOL1);
}

/* ================================================================== o codigo */
static u8 base[2], rna, cap_b[3], cap_t, onda, onda_t, molde[8], ler_x, ler_n, cd[3], cd_n;
#define MAXPE 4
static u8 pe_s[MAXPE], pe_t[MAXPE];
static const char* const amino_n[4] = { "polar", "negativo", "positivo", "hidrofóbico" };

/* a base que pareia, com o U no lugar do T quando a fita e de RNA */
static u8 pareada(u8 b) {
    b = par[b];
    return b == 3 && rna ? 4 : b;
}

static void capsulas(void) {
    u8 i, p;
    s16 x, y;
    if (cap_t) { --cap_t; return; }
    i = (u8)(boss_t % 3);
    x = 128 + cosm((u8)((boss_t >> 1) + i * 85), 92);
    y = 180 + (sinm((u8)((boss_t >> 1) + i * 85), 92) >> 2);
    p = encosta(x, y, 12);
    if (!p) return;
    --p;
    base[p] = cap_b[i];
    do { cap_b[i] = uma_base(); } while (cap_b[i] == base[p]);
    cap_t = 30;
    play(SFX_PECA, 2);
    fx_add(FX_SPARK, x, y, TA(T_BRILHO, A_BRILHO), 14);
}

static void perseguem(void) {
    u8 i, s;
    i = boss_t & 3;
    if (!pe_t[i]) return;
    s = pe_s[i];
    if (!(bf[s] & F_ALIVE) || !--pe_t[i]) { pe_t[i] = 0; return; }
    persegue(s, 7, 17);
}

static void codigo(void) {
    u8 i, k, p;
    s16 x;
    capsulas();
    perseguem();
    if (phase_t < 400) {                        /* o pareamento: a onda e quase toda de uma base so */
        if (onda_t) {
            if (--onda_t) return;
            k = (u8)rnd() & 7;
            i = (u8)rnd() & 15;
            for (p = 0; p < 8; ++p)
                solta(8 + i + ((s16)p << 5), 72 + ((p & 1) << 3), 0, dificil ? 23 : 18,
                      BASE(p == k ? uma_base() : onda), F_BIG);
            boss_sound();
            espera = 34;
            return;
        }
        if (--espera) return;
        onda = uma_base();
        ps_reset(); ps_add("onda de "); ps_ch(letra[onda]); ps_add(": pareia com "); ps_ch(letra[par[onda]]);
        placar(3, cor_b[onda]);
        onda_t = 50;
        return;
    }
    if (phase_t < 800) {                        /* a transcricao: a polimerase le o molde e solta o RNA */
        if (phase_t == 400) { rna = 1; ler_x = 0; ler_n = 8; espera = 1; }
        if (ler_n == 8) {
            if (--espera) return;
            clear_row(9);
            for (i = 0; i < 8; ++i) { molde[i] = uma_base(); putch((i << 2) + 2, 9, cor_b[molde[i]], letra[molde[i]]); }
            ps_reset(); ps_add("RNA: ");
            ler_n = ler_x = 0;
            return;
        }
        if (++ler_x < (dificil ? 14 : 18)) return;
        ler_x = 0;
        k = pareada(molde[ler_n]);
        ps_ch(letra[k]);
        placar(3, 7);
        x = ((s16)ler_n << 5) + 20;
        putch((ler_n << 2) + 2, 9, 6, letra[molde[ler_n]]);
        p = pick_target();
        solta(x, 92, 0, 18, BASE(k), F_BIG);
        fire1(x, 92, aim_at(x, 92, p), 20, BASE(k), F_BIG | TGT(p));
        play(SFX_DISPARO_A, 1);
        if (++ler_n == 8) espera = 40;
        return;
    }
    if (phase_t == 800) { clear_row(9); espera = 20; cd_n = 0; }
    /* a traducao: o ribossomo le de tres em tres, e a segunda letra decide a familia do aminoacido */
    if (--espera) return;
    if (!cd_n) { ps_reset(); ps_add("códon "); }
    cd[cd_n] = uma_base();
    if (cd[cd_n] == 3) cd[cd_n] = 4;
    ps_ch(letra[cd[cd_n]]);
    placar(3, 1);
    espera = 9;
    if (++cd_n < 3) return;
    cd_n = 0;
    k = cd[1] == 0 ? 1 : cd[1] == 1 ? 0 : cd[1] == 2 ? 2 : 3;
    ps_add(": "); ps_add(amino_n[k]);
    placar(3, 7);
    p = pick_target();
    i = aim_at(boss_px, 96, p);
    switch (k) {
    case 3:                                     /* hidrofobico: reto e rapido */
        for (k = 0; k < 3; ++k) fire1(boss_px, 96, i, 32 - (k << 2), BASE(cd[k]), F_BIG | TGT(p));
        break;
    case 0:                                     /* polar: abre devagar */
        for (k = 0; k < 3; ++k) fan(boss_px, 96, i, 3 + k, 22, 12 + (k << 1), BASINHA(cd[k]), 0);
        break;
    case 2:                                     /* positivo: persegue */
        for (k = 0; k < 3; ++k) {
            fire1(boss_px, 96, (u8)(i + (k * 30) - 30), 17, BASE(cd[k]), F_BIG | TGT(p));
            if (sp_ret == 0xFFFF) continue;
            pe_s[k] = (u8)sp_ret;
            bt[sp_ret] = (u8)(i + (k * 30) - 30);
            pe_t[k] = 22;
        }
        break;
    default:                                    /* negativo: espalha em anel */
        for (k = 0; k < 3; ++k) ring(boss_px, 96, 5, (u8)(k * 17), 14 + k, BASINHA(cd[k]), 0);
        break;
    }
    boss_sound();
    espera = dificil ? 34 : 46;
}

/* ================================================================== a proteina */
#define NRES 10
#define PASSO_R 6
static s16 tr_x[64], tr_y[64], ch_x, ch_y;
static u8 tp, ch_a, ch_n, ch_s[NRES + 1], ch_t, afin, gl_t;
static const u8 lat_y[14] = { 0, 8, 8, 18, 18, 18, 28, 28, 28, 38, 38, 48, 48, 56 };
static const u8 lat_r[14] = { 4, 60, 60, 92, 92, 92, 110, 110, 110, 92, 92, 60, 60, 4 };
static const u8 lat_a[14] = { 0, 40, 168, 0, 85, 170, 42, 128, 213, 20, 148, 80, 208, 0 };

/* a cadeia parte no residuo k: dele para a ponta, tudo se desfaz. A cabeca nao se corta: ela so se
 * perde quando acerta alguem, e entao o ribossomo faz outra */
static void corta(u8 k) {
    u8 i, s;
    for (i = k; i < ch_n; ++i) {
        s = ch_s[i];
        if ((bf[s] & F_ALIVE) && (i ? bk[s] == mol[i & 3] : bk[s] == SBK_AMINO)) {
            if (!(i & 1)) fx_add(FX_SPARK, bx[s] >> 4, by[s] >> 4, TA(T_BRILHO, A_BRILHO), 10);
            bf[s] = 0;
        }
    }
    ch_n = k;
    if (!k) { ch_t = dificil ? 30 : 50; ps_reset(); ps_add("a cadeia se desfez"); placar(3, 5); }
}

static void cadeia(void) {
    u8 i, s, a, b, p;
    s8 d;
    if (!ch_n) {                                /* o ribossomo solta outra */
        if (ch_t) { --ch_t; return; }
        ch_x = boss_px << 4; ch_y = 98 << 4;
        ch_a = 64;
        s = solta(boss_px, 98, 0, 0, SBK_AMINO, F_BIG);
        if (s == 255) return;
        for (i = 0; i < 64; ++i) { tr_x[i] = ch_x; tr_y[i] = ch_y; }
        ch_s[0] = s;
        ch_n = 1;
        ch_t = 0;
        return;
    }
    for (i = 0; i < ch_n; ++i) if (!(bf[ch_s[i]] & F_ALIVE)) { corta(i); return; }
    if (!(boss_t & 1)) {                        /* a cabeca vira devagar para o aluno */
        p = nearest_player(ch_x >> 4, ch_y >> 4);
        b = aim_at(ch_x >> 4, ch_y >> 4, p);
        d = (s8)(b - ch_a);
        if (d > 4) ch_a += 4; else if (d < -4) ch_a -= 4; else ch_a = b;
    }
    a = dificil ? 5 : 4;                        /* +-20 ou +-16 em 12.4 */
    ch_x += (costab[ch_a] * (s16)a) >> 5;
    ch_y += (costab[(u8)(ch_a - 64)] * (s16)a) >> 5;
    tp = (tp + 1) & 63;
    tr_x[tp] = ch_x; tr_y[tp] = ch_y;
    for (i = 0, a = tp; i < ch_n; ++i) {
        s = ch_s[i];
        bx[s] = tr_x[a]; by[s] = tr_y[a];
        a = (a - PASSO_R) & 63;
    }
    if (++ch_t < (dificil ? 16 : 24)) return;
    ch_t = 0;
    if (ch_n > NRES) return;
    s = solta(tr_x[a] >> 4, tr_y[a] >> 4, 0, 0, mol[ch_n & 3], F_DESTR);
    if (s == 255) return;
    ch_s[ch_n++] = s;
    ps_reset(); ps_add("cadeia: "); ps_num(ch_n); ps_add(" aminoácidos");
    placar(3, ch_n > 7 ? 4 : 1);
}

/* o globulo: a cadeia dobrada rola pelo campo, e so a frente machuca */
static void globulo(void) {
    u8 i, a, p;
    s16 r, z;
    if (gl_t) --gl_t;
    if (!(boss_t & 63)) ch_a = aim_at(ch_x >> 4, ch_y >> 4, pick_target());
    ch_x += costab[ch_a] >> 4;
    ch_y += costab[(u8)(ch_a - 64)] >> 4;
    if (ch_x < (40 << 4)) ch_x = 40 << 4;
    if (ch_x > (216 << 4)) ch_x = 216 << 4;
    if (ch_y < (96 << 4)) ch_y = 96 << 4;
    if (ch_y > (190 << 4)) ch_y = 190 << 4;
    for (i = boss_t & 1; i < 14; i += 2) {
        a = lat_a[i] + (u8)(boss_t << 1);
        r = lat_r[i];
        z = sinm(a, r) >> 2;
        bx[i] = ch_x + (cosm(a, r) << 2);
        by[i] = ch_y + (((s16)lat_y[i] - 28) << 4) + z;
        if (z >= 0) { bf[i] = gl_t ? ATRAS : FRENTE; bk[i] = mol[i & 3]; }
        else { bf[i] = ATRAS; bk[i] = K_PONTO; }
    }
    if (boss_t % (dificil ? 34 : 46)) return;    /* os polares da frente borrifam agua */
    p = pick_target();
    fan(ch_x >> 4, ch_y >> 4, aim_at(ch_x >> 4, ch_y >> 4, p), dificil ? 7 : 5, 24, 15, SBK_MOL0, TGT(p));
    play(SFX_DISPARO_A, 1);
}

/* o encaixe: um anel com uma boca que gira. Dentro dele os inibidores nao entram, e a afinidade sobe */
static void encaixe(void) {
    u8 i, a, p;
    if (gl_t) --gl_t;
    for (i = boss_t & 1; i < 14; i += 2) {
        a = (u8)(boss_t >> 1) + i * 18;
        bx[i] = (128 << 4) + ((s16)costab[a] << 2);
        by[i] = (150 << 4) + ((s16)costab[(u8)(a - 64)] << 2);
        bf[i] = i < 3 ? ATRAS : gl_t ? ATRAS : FRENTE;
        bk[i] = i < 3 ? K_PONTO : mol[i & 3];
    }
    for (i = 14 + (u8)(boss_t & 3); i < MAXB; i += 4) {      /* a parede come o que entra nela */
        if (!bf[i]) continue;
        if (bx[i] < (102 << 4) || bx[i] > (154 << 4) || by[i] < (124 << 4) || by[i] > (176 << 4)) continue;
        bf[i] = 0;
    }
    if (!(boss_t & 15) && encosta(128, 150, 22)) {
        afin += 1;
        add_nota(nplayers == 1 ? 24 : 12);
        ps_reset(); ps_add("encaixou! afinidade "); ps_num(afin); placar(3, 5);
    }
    if (boss_t % (dificil ? 34 : 40)) return;
    p = pick_target();
    fan(boss_px, boss_py + 10, aim_at(boss_px, boss_py + 10, p), 5, 12, 17, K_BOLA_VERMELHA, TGT(p));
    ring(boss_px, boss_py + 10, dificil ? 8 : 7, (u8)rnd(), 13, SBK_MOL0, 0);
    boss_sound();
}

static void proteina(void) {
    if (phase_t < 500) {
        cadeia();
        if (!(phase_t % 90)) pergunta(3, 13, 17, SBK_MOL2);
        return;
    }
    if (phase_t == 500) {                       /* os hidrofobicos se escondem no nucleo: ela se dobra */
        reserva(14);
        if (!ch_n) { ch_x = 128 << 4; ch_y = 110 << 4; }
        ch_n = 0;
        gl_t = 40;
        ps_reset(); ps_add("dobrou: só a frente machuca"); placar(3, 1);
    }
    if (phase_t < 860) { globulo(); return; }
    if (phase_t == 860) {
        gl_t = 60;
        afin = 0;
        ps_reset(); ps_add("sítio ativo: entre pela boca"); placar(3, 2);
    }
    encaixe();
}

/* ================================================================== o sequenciamento */
#define NPAR 16
static u8 ci_t, ci_n, pr_s[4], pr_on, contig, ct_s[6], alvo_i, wl_on, wl[NPAR];
static s16 wl_y;

/* a PCR: o primer que ninguem derruba vira copia */
static void pcr(void) {
    u8 i, n;
    s16 x;
    ++ci_t;
    if (ci_t == 1) {
        ps_reset(); ps_add("95 graus: a fita se separa"); placar(3, 4);
        n = 4 + (ci_n << 1);
        for (i = 0; i < n; ++i)
            fire1(boss_px, boss_py + 10, 14 + i * (u8)(100 / n), 17, BASINHA(i & 3), 0);
        boss_sound();
    } else if (ci_t == 30) {
        ps_reset(); ps_add("55 graus: o primer anela"); placar(3, 1);
        pr_on = 0;
        for (i = 0; i < 4; ++i) {
            x = 40 + (s16)i * 58;
            pr_s[i] = solta(x, 66, 0, 24, SBK_PRIMER, F_BIG | F_DESTR);
            if (pr_s[i] != 255) pr_on |= 1 << i;
        }
        play(SFX_TOQUE, 1);
    } else if (ci_t == 52) {
        for (i = 0; i < 4; ++i) if ((pr_on & (1 << i)) && bk[pr_s[i]] == SBK_PRIMER) bvy[pr_s[i]] = 0;
    } else if (ci_t >= 84) {
        if (ci_t == 84) {
            for (i = n = 0; i < 4; ++i) if ((pr_on & (1 << i)) && bk[pr_s[i]] == SBK_PRIMER && (bf[pr_s[i]] & F_ALIVE)) ++n;
            ps_reset(); ps_add("72 graus: "); ps_num(n << ci_n); ps_add(" cópias"); placar(3, n ? 4 : 5);
        }
        if (!(ci_t & 7) && ci_t < 90 + (ci_n << 4))
            for (i = 0; i < 4; ++i) {           /* a polimerase estende cada fita que tem primer */
                if (!(pr_on & (1 << i))) continue;
                if (!(bf[pr_s[i]] & F_ALIVE) || bk[pr_s[i]] != SBK_PRIMER) continue;
                x = 40 + (s16)i * 58;
                fire1(x, 104, 64, 26, BASINHA((ci_t >> 3) + i & 3), 0);
                fire1(x, 104, 56, 22, BASINHA((ci_t >> 3) + i + 1 & 3), 0);
                fire1(x, 104, 72, 22, BASINHA((ci_t >> 3) + i + 1 & 3), 0);
            }
        if (ci_t == 128) {
            for (i = 0; i < 4; ++i) if ((pr_on & (1 << i)) && bk[pr_s[i]] == SBK_PRIMER) bf[pr_s[i]] = 0;
            pr_on = 0;
            ci_t = 0;
            if (ci_n < 2) ++ci_n;
        }
    }
}

/* o shotgun: os reads se montam no contig, que gira; so a ponta se deixa aparar */
static void shotgun(void) {
    u8 i, a, m = dificil ? 6 : 5;
    s16 r, x, y;
    a = (u8)(boss_t >> (dificil ? 0 : 1));
    for (i = 0; i < 6; ++i) {
        if (i >= contig) { bf[i] = ATRAS; bx[i] = -100; continue; }
        if ((i ^ (u8)boss_t) & 1) continue;
        r = 14 + (s16)i * 15;
        bx[i] = (128 << 4) + (cosm(a, r) << 4);
        by[i] = (122 << 4) + (sinm(a, r) << 4);
        bk[i] = BASE(seq[i]);
        bf[i] = (gl_t ? ATRAS : FRENTE) | F_BIG;
    }
    if (gl_t) --gl_t;
    if (contig > 1 && !(boss_t & 1)) {
        i = contig - 1;
        x = bx[i] >> 4; y = by[i] >> 4;
        if (come_tiros(x - 10, y - 10, x + 10, y + 10)) {
            if (++afin >= 3) {
                afin = 0;
                --contig;
                add_nota(nplayers == 1 ? 48 : 24);
                fx_add(FX_SPARK, x, y, TA(T_BRILHO, A_BRILHO), 12);
                play(SFX_PECA, 2);
                ps_reset(); ps_add("ponta aparada: "); ps_num(contig); ps_add(" kb"); placar(3, 5);
            }
        }
    }
    if (--espera) return;
    espera = dificil ? 44 : 58;
    pergunta(dificil ? 7 : 5, 17, 17, BASINHA(passo++ & 3));
    fire1(boss_px, boss_py + 10, 64, 20, SBK_FITA, F_BIG);
    if (contig < m) {
        seq[contig] = uma_base();
        ++contig;
        ps_reset(); ps_add("read montado: contig de "); ps_num(contig); placar(3, 1);
    }
}

/* o CRISPR: a fita desce como uma parede, e a Cas9 so corta onde o guia casa e logo vem o PAM */
static void parede(void) {
    u8 i, b, ant = 0;
    alvo_i = 1 + (u8)sorteia(NPAR - 7);
    for (i = 0; i < NPAR; ++i) {
        b = uma_base();
        if (i == alvo_i + 4 || i == alvo_i + 5) b = 2;
        else if (b == 2 && ant == 2) b = 0;
        if (i == alvo_i + 3 && b == 2) b = 3;
        if (i == alvo_i + 6 && b == 2) b = 1;
        wl[i] = ant = b;
        bk[i] = BASE(b);
        bx[i] = (8 + ((s16)i << 4)) << 4;
        by[i] = 74 << 4;
        bvx[i] = 0;
        bvy[i] = 11;
        bf[i] = FRENTE | F_BIG;
    }
    ps_reset(); ps_add("guia: ");
    for (i = 0; i < 3; ++i) ps_ch(letra[wl[alvo_i + i]]);
    ps_add("  PAM: NGG");
    placar(3, 7);
    wl_y = 74 << 4;
    wl_on = 1;
}

static void abre(u8 k, u8 n) {
    for (; n; --n, ++k) {
        if (n & 1) fx_add(FX_SPARK, bx[k] >> 4, by[k] >> 4, TA(T_BRILHO, A_BRILHO), 12);
        bf[k] = ATRAS;
        bx[k] = -100;
        bvy[k] = 0;
    }
}

static void crispr(void) {
    u8 k;
    s16 x, y;
    if (!wl_on) {
        if (espera && --espera) return;
        parede();
        return;
    }
    wl_y += 11;
    y = wl_y >> 4;
    if (y > 226) {
        abre(0, NPAR);
        wl_on = 0;
        espera = 14;
        return;
    }
    if (wl_on == 1) {
        x = (s16)alvo_i << 4;
        if (come_tiros(x, y - 9, x + 96, y + 9)) {
            abre(alvo_i, 6);
            wl_on = 2;
            add_nota(nplayers == 1 ? 150 : 75);
            play(SFX_PECA, 2);
            message("a Cas9 cortou no alvo", 5);
        } else if (y > 138) {                   /* a Cas9 dela, fora do alvo */
            do { k = 1 + (u8)sorteia(NPAR - 5); } while (k + 4 > alvo_i && k < alvo_i + 6);
            x = ((s16)k << 4) + 32;
            abre(k, 4);
            ring(x, y, dificil ? 9 : 6, 5, 15, K_LOSANGO, 0);
            wl_on = 2;
            ps_reset(); ps_add("fora do alvo: estilhaços"); placar(3, 4);
            play(SFX_DISPARO_B, 1);
        }
        come_tiros(0, y - 9, 256, y + 9);       /* o resto e blindado */
    }
    if (!(boss_t % (dificil ? 60 : 80))) pergunta(3, 14, 17, SBK_MOL1);
}

static void sequencia(void) {
    if (phase_t < 420) { pcr(); return; }
    if (phase_t == 420) {
        reserva(6);
        contig = 1; seq[0] = uma_base();
        gl_t = 50; afin = 0;
        espera = 30;
        ps_reset(); ps_add("shotgun: apare a ponta"); placar(3, 2);
    }
    if (phase_t < 780) { shotgun(); return; }
    if (phase_t == 780) { solta_reserva(); reserva(NPAR); wl_on = 0; espera = 20; }
    crispr();
}

/* ================================================================== as entradas */
void sabrina_begin(void) {
    base[0] = 0;
    base[1] = 1;
}

void sabrina_phase(void) {
    u8 i;
    quadro_limpo();
    clear_row(9);
    espera = 60;
    passo = 0;
    res_n = 0;
    rna = 0;
    switch (phase) {
    case 0:
        reserva(NDEG * 2);
        for (i = 0; i < NDEG; ++i) seq[i] = uma_base();
        he_c = 52 << 4;
        he_dir = he_rot = 0;
        break;
    case 1:
        for (i = 0; i < 3; ++i) cap_b[i] = (i + 1) & 3;
        onda_t = cap_t = cd_n = 0;
        memset(pe_t, 0, sizeof pe_t);
        espera = 30;
        break;
    case 2:
        ch_n = 0;
        ch_t = 30;
        break;
    default:
        ci_t = 0; ci_n = 0; pr_on = 0;
        break;
    }
}

void sabrina_update(void) {
    if (phase == 0) { helice(); passeia(130, 56); return; }
    if (phase == 1 && phase_t >= 400 && phase_t < 800) balanca(60, 52); else passeia(130, 56);
    if (phase_t < 30) return;
    if (phase == 1) codigo();
    else if (phase == 2) proteina();
    else sequencia();
}

void sabrina_draw(void) {
    u8 i, b;
    s16 x, y;
    switch (phase) {
    case 1:
        for (i = 0; i < nplayers; ++i) {
            b = base[i];
            spr(ppx(i) + 7, ppy(i) - 16, BASINHA(b == 3 && rna ? 4 : b), 0);
        }
        if (!cap_t || (boss_t & 4))
            for (i = 0; i < 3; ++i) {
                b = (u8)((boss_t >> 1) + i * 85);
                x = 128 + cosm(b, 92);
                y = 180 + (sinm(b, 92) >> 2);
                spr(x - 8, y - 4, K_CAPSULA, 0);
                b = cap_b[i];
                spr(x + 1, y - 4, BASINHA(b == 3 && rna ? 4 : b), 0);
            }
        if (phase_t >= 400 && phase_t < 800) {
            if (ler_n < 8) spr32((s16)(ler_n << 5) + 4, 72, SBK_POLI);
        } else if (phase_t >= 800) spr32(boss_px - 16, 82, SBK_RIBO);
        break;
    case 2:
        if (phase_t < 500) spr32(boss_px - 16, 82, SBK_RIBO);
        break;
    case 3:
        if (phase_t >= 780 && wl_on) spr32(boss_px + 16, boss_py - 16, SBK_CAS9);
        break;
    }
}

void sabrina_event(void) {
    u8 i, k, s, b;
    if (evc_t == EV_DESTR && phase == 2) {      /* a protease cortou a cadeia ali */
        s = (u8)evc_b;
        for (i = 0; i < ch_n; ++i) if (ch_s[i] == s) {
            corta(i);
            ps_reset(); ps_add("a protease cortou no "); ps_num(i + 1); placar(3, 5);
            break;
        }
        return;
    }
    if (evc_t != EV_PLAYERHIT || phase != 1) return;
    k = (u8)evc_b;
    for (b = 0; b < 5; ++b) if (k == gb_t[b] || k == pb_t[b]) break;
    if (b == 5) return;
    if (b == 4) b = 3;
    if (par[b] != base[evc_a]) return;
    evc_used = 1;                               /* pareou: encaixa, e vale nota */
    add_nota(nplayers == 1 ? 40 : 20);
    fx_add(FX_RISE, ppx(evc_a), ppy(evc_a) - 12, TA(T_BRILHO, A_BRILHO), 14);
    play(SFX_TOQUE, 2);
}

void sabrina_end(void) {
    quadro_limpo();
    clear_row(9);
}
