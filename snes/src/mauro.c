/*
 * O professor Mauro, INF 281 - Pesquisa Operacional 2.
 *
 * So as balas de caramelo dao nota (Attacks/Caramelo.h): a cada tantas Duvidas que ele ouve, joga uma em
 * algum lugar do campo, e cada fase esconde outras onde a conta manda. Pegar uma limpa em volta.
 *
 * Fase 1 (Attacks/Simplex.h): a regiao viavel segura a chuva de restricoes, o Simplex anda pelos vertices,
 *   e a seta diz qual e o otimo: a bala esta la, para quem chegar antes dele.
 * Fase 2 (Attacks/FluxoEmRede.h): os pacotes vao da fonte ao destino ate alguem cortar os arcos finos.
 * Fase 3 (Attacks/BranchAndBound.h): o campo se divide, e o ramo de pior z e podado.
 * Exame (Attacks/Descida.h): tudo rola para o vale mais perto; so o mais fundo tem bala de verdade.
 */
#pragma static-locals(on)
#pragma code-name("MAUROCODE")
#pragma rodata-name("MAURORO")
#pragma bss-name("MAUROBSS")

#include "game.h"
#include "prof.h"

static u8 espera, passo;

/* ================================================================== as balas de caramelo */
#define NBALA 5
#define VOO 40
u8 ba_on[NBALA];                                /* 0 livre, 1 no ar, 2 no chao, 3 papel vazio */
static u16 ba_t[NBALA];
s16 ba_x[NBALA], ba_y[NBALA];                   /* globais: o bot dos testes vai atras delas */
static s16 ba_x0[NBALA], ba_y0[NBALA];
static u16 ouviu;

static u8 bala(s16 x, s16 y, u16 dura, u8 tipo) {
    u8 i;
    for (i = 0; i < NBALA; ++i) {
        if (ba_on[i]) continue;
        ba_on[i] = tipo;
        ba_x[i] = x; ba_y[i] = y;
        ba_x0[i] = boss_px; ba_y0[i] = boss_py;
        ba_t[i] = dura;
        return i;
    }
    return 255;
}

/* ele joga uma longe de quem perguntou */
static void joga_bala(void) {
    u8 k, p = nearest_player(boss_px, boss_py);
    s16 x, y, d;
    for (k = 0; k < 8; ++k) {
        x = 28 + (s16)sorteia(200);
        y = 100 + (s16)sorteia(100);
        d = x - ppx(p);
        if (d < 0) d = -d;
        if (d > 56) break;
    }
    if (bala(x, y, VOO, 1) != 255) boss_sound();
}

static void balas(void) {
    u8 i, q, tipo;
    /* a cada 12 Duvidas ouvidas (24 em dupla), uma bala */
    q = nplayers == 1 ? 12 : 24;
    if (answered - ouviu >= q) { ouviu += q; joga_bala(); }
    for (i = 0; i < NBALA; ++i) {
        tipo = ba_on[i];
        if (!tipo) continue;
        if (!--ba_t[i]) {
            if (tipo == 1) { ba_on[i] = 2; ba_t[i] = 300; } else ba_on[i] = 0;
            continue;
        }
        if (tipo == 1 || !encosta(ba_x[i], ba_y[i], 15)) continue;
        ba_on[i] = 0;
        if (tipo == 3) {                        /* so o papel */
            ring(ba_x[i], ba_y[i], dificil ? 12 : 9, (u8)boss_t, 15, MUK_LOSANGO, 0);
            message("só o papel!", 4);
            play(SFX_REPROVADO, 2);
            continue;
        }
        add_nota(560);
        come_projeteis(ba_x[i] - 32, ba_y[i] - 32, ba_x[i] + 32, ba_y[i] + 32);
        fx_add(FX_SPARK, ba_x[i], ba_y[i], TA(T_ESTRELA, A_ESTRELA), 20);
        play(SFX_PECA, 2);
    }
}

static void desenha_balas(void) {
    u8 i, t;
    s16 x, y;
    for (i = 0; i < NBALA; ++i) {
        if (!ba_on[i]) continue;
        x = ba_x[i]; y = ba_y[i];
        t = (u8)ba_t[i];
        if (ba_on[i] == 1) {                    /* o arco do arremesso */
            x += (ba_x0[i] - x) * (s16)t / VOO;
            y += (ba_y0[i] - y) * (s16)t / VOO;
            y -= (s16)t * (VOO - t) >> 4;
        } else {
            if (ba_t[i] < 80 && (t & 4)) continue;
            if (t & 16) --y;
        }
        spr(x - 8, y - 8, TA(MUT_BALA, MUA_BALA), 1);
    }
}

/* ================================================================== o Simplex */
#define NV 6
static const u8 raio_a[NV] = { 8, 50, 92, 136, 178, 222 };     /* o angulo de cada vertice */
static s16 vx_[NV], vy_[NV], pv_x, pv_y;
static u8 otimo, pv_de, pv_para, pv_f, pv_dir, aperto;
#define NGOTA 10
static u8 go_s[NGOTA], go_y[NGOTA], go_i;

static void regiao(void) {
    u8 i, r;
    for (i = 0; i < NV; ++i) {
        r = (aperto ? 46 : 58) + (u8)(rnd() & 15);
        vx_[i] = 128 + cosm(raio_a[i], r);
        vy_[i] = 146 + (sinm(raio_a[i], r) * 7 >> 3);
    }
}

/* um objetivo novo: o otimo e um vertice longe de onde o Simplex esta */
static void objetivo(void) {
    u8 i;
    otimo = (pv_de + 2 + (u8)(rnd() >> 4) % 3) % NV;
    i = (otimo + NV - pv_de) % NV;
    pv_dir = i <= 3 ? 1 : NV - 1;
    pv_para = (pv_de + pv_dir) % NV;
    pv_f = 0;
    for (i = 0; i < NBALA; ++i) if (ba_on[i] == 2 && ba_t[i] > 300) ba_on[i] = 0;
    /* a do otimo dura ate o Simplex chegar; o tempo dela, acima de 300, a separa das jogadas */
    bala(vx_[otimo], vy_[otimo], 900, 2);
    ps_reset(); ps_add(aperto ? "uma restrição aperta!" : "max c: a seta diz o ótimo"); placar(3, 1);
    espera = dificil ? 40 : 60;
}

/* a borda de cima da regiao na coluna x, ou 0 fora dela */
static u8 borda(s16 x) {
    u8 i, j;
    s16 a, b, y, m = 0;
    for (i = 0; i < NV; ++i) {
        j = i == NV - 1 ? 0 : i + 1;
        a = vx_[i]; b = vx_[j];
        if ((x < a) == (x < b)) continue;
        y = vy_[i] + (vy_[j] - vy_[i]) * ((x - a) >> 1) / ((b - a) >> 1 ? (b - a) >> 1 : 1);
        if (!m || y < m) m = y;
    }
    return (u8)m;
}

static void simplex(void) {
    u8 i;
    s16 x;
    /* a chuva: o que chega na regiao fica do lado de fora */
    if (!(phase_t % (dificil ? 11 : 15))) {
        x = 8 + (s16)sorteia(240);
        i = solta(x, 80, 0, 22, (rnd() & 8) ? MUK_MENOR : MUK_MAIOR, F_BIG);
        if (i != 255) {
            go_s[go_i] = i;
            go_y[go_i] = borda(x);
            if (go_y[go_i] && go_y[go_i] < 92) bf[i] = 0;
            if (++go_i == NGOTA) go_i = 0;
        }
    }
    for (i = (u8)(boss_t & 1); i < NGOTA; i += 2) {
        if (!go_y[i] || go_s[i] == 255) continue;
        if ((by[go_s[i]] >> 4) + 8 < (s16)go_y[i]) continue;
        if (bvx[go_s[i]] == 0) bf[go_s[i]] = 0;
        go_s[i] = 255;
    }
    if (phase_t == 660) {                       /* a analise de sensibilidade */
        aperto = 1;
        regiao();
        objetivo();
    }
    if (espera) { --espera; return; }
    pv_f += dificil ? 4 : 3;
    if (pv_f < 128) {
        pv_x = vx_[pv_de] + ((vx_[pv_para] - vx_[pv_de]) * (s16)pv_f >> 7);
        pv_y = vy_[pv_de] + ((vy_[pv_para] - vy_[pv_de]) * (s16)pv_f >> 7);
        golpe(pv_x - 7, pv_y - 7, pv_x + 7, pv_y + 7);
        return;
    }
    pv_de = pv_para;
    pv_f = 0;
    pv_x = vx_[pv_de]; pv_y = vy_[pv_de];
    ring(pv_x, pv_y, dificil ? 9 : 7, (u8)(rnd() & 31), 13, MUK_REDONDO, 0);
    play(SFX_DISPARO_A, 1);
    espera = 16;
    if (pv_de == otimo) objetivo();
    else pv_para = (pv_de + pv_dir) % NV;
}

/* ================================================================== o fluxo em redes */
static const u8 no_x[6] = { 128, 58, 198, 58, 198, 128 }, no_y[6] = { 88, 112, 112, 164, 164, 202 };
static const u8 ar_de[7] = { 0, 0, 1, 2, 2, 3, 4 }, ar_pa[7] = { 1, 2, 3, 4, 3, 5, 5 };
static const u8 me_x[7] = { 93, 163, 58, 198, 128, 93, 163 }, me_y[7] = { 100, 100, 138, 138, 138, 183, 183 };  /* o meio */
/* os arcos do corte minimo de cada rede, um bit por arco */
static const u8 corte[3] = { 0x03, 0x06, 0x60 };
static u8 rede, vida[7], cortados, chegou;
#define NPAC 6
static u8 pa_on[NPAC], pa_a[NPAC], pa_f[NPAC];
static u16 pa_x[NPAC], pa_y[NPAC];              /* em 1/256 de pixel: andar e so somar */
static s16 pa_vx[NPAC], pa_vy[NPAC];

/* o pacote i entra no arco a */
static void no_arco(u8 i, u8 a) {
    u8 d = ar_de[a], p = ar_pa[a], v = dificil ? 8 : 6;
    pa_a[i] = a;
    pa_f[i] = 0;
    pa_x[i] = (u16)no_x[d] << 8;
    pa_y[i] = (u16)no_y[d] << 8;
    pa_vx[i] = ((s16)no_x[p] - no_x[d]) * v;
    pa_vy[i] = ((s16)no_y[p] - no_y[d]) * v;
}

/* os arcos moram no BG2, que nao custa nada por quadro: os em pe em linha, os outros em pontos */
static void arco(u8 a, u8 pal) {
    u8 k, d = ar_de[a], p = ar_pa[a];
    u16 x = (u16)no_x[d] << 5, y = (u16)no_y[d] << 5;   /* em 1/256 de tile */
    s16 dx, dy;
    if (no_x[d] == no_x[p]) {
        bg2n(no_x[d] >> 3, 15, 5, 1, pal ? (pal == PAL_AVISO ? BG_VT : BG_V) : 0, pal);
        return;
    }
    dx = ((s16)no_x[p] - no_x[d]) << 2;
    dy = ((s16)no_y[p] - no_y[d]) << 2;
    for (k = 1; k < 8; ++k) {
        x += dx; y += dy;
        bg2n(x >> 8, y >> 8, 1, 0, pal ? BG_PONTO : 0, pal);
    }
}

static void rede_nova(void) {
    u8 i;
    rede = passo % 3;
    ++passo;
    cortados = 0;
    chegou = 0;
    for (i = 0; i < 7; ++i) vida[i] = corte[rede] >> i & 1 ? (dificil ? 8 : 6) * nplayers : 0;
    memset(pa_on, 0, sizeof pa_on);
    for (i = 0; i < 7; ++i) arco(i, vida[i] ? PAL_AVISO : PAL_AZUL);
    ps_reset(); ps_add("corte mínimo: os arcos finos"); placar(3, 1);
    espera = 40;
}

static void fluxo(void) {
    u8 i, a, n;
    s16 x, y;
    if (cortados == corte[rede]) {              /* nada mais passa: a rede se desfaz em balas */
        if (--espera) return;
        rede_nova();
        return;
    }
    /* as Duvidas rompem os arcos finos: um arco por quadro */
    i = (u8)(boss_t % 7);
    if (vida[i]) {
        x = me_x[i];
        y = me_y[i];
        n = come_tiros(x - 13, y - 14, x + 13, y + 14);
        if (n) {
            play(SFX_TOQUE, 2);
            if (n < vida[i]) vida[i] -= n;
            else {
                vida[i] = 0;
                cortados |= 1 << i;
                arco(i, 0);
                fx_add(FX_SPARK, x, y, TA(T_BRILHO, A_BRILHO), 16);
                play(SFX_PECA, 2);
                if (cortados == corte[rede]) {
                    ps_reset(); ps_add("fluxo máximo = corte mínimo"); placar(3, 5);
                    memset(pa_on, 0, sizeof pa_on);
                    for (i = 0; i < 7; ++i) arco(i, 0);
                    bala(92, 140, 260, 2);
                    bala(164, 140, 260, 2);
                    play(SFX_EXPLICOU, 3);
                    espera = 110;
                    return;
                }
            }
        }
    }
    for (i = 0; i < NPAC; ++i) {
        if (!pa_on[i]) continue;
        a = pa_a[i];
        pa_f[i] += dificil ? 4 : 3;
        if (pa_f[i] >= 128) {
            a = ar_pa[a];
            if (a == 5) {                       /* chegou: a cada quatro, o destino atira */
                pa_on[i] = 0;
                if (++chegou == 4) chegou = 20;
                continue;
            }
            /* o proximo arco: so o no 2 tem dois */
            a = a == 1 ? 2 : a == 2 ? ((rnd() & 16) ? 3 : 4) : a == 3 ? 5 : 6;
            if (cortados >> a & 1) pa_on[i] = 0; else no_arco(i, a);
            continue;
        }
        pa_x[i] += pa_vx[i]; pa_y[i] += pa_vy[i];
        x = pa_x[i] >> 8; y = pa_y[i] >> 8;
        golpe(x - 6, y - 6, x + 6, y + 6);
    }
    if (chegou >= 20 && ++chegou >= 62) {
        chegou = 0;
        fan(128, 202, 192, dificil ? 11 : 8, 14, 17, MUK_REDONDO, 0);
        play(SFX_DISPARO_B, 1);
    }
    if (--espera) return;
    espera = dificil ? 24 : 32;
    a = (u8)(rnd() >> 5) & 1;
    if (cortados >> a & 1) a ^= 1;
    if (cortados >> a & 1) return;
    for (i = 0; i < NPAC; ++i)
        if (!pa_on[i]) { pa_on[i] = 1; no_arco(i, a); break; }
}

/* ================================================================== o branch and bound */
static u8 rx0, ry0, rw0, rh0, nivel, maxi, z_[2], pior, estado;

static void limpa_textos(void) {
    u8 y;
    for (y = 9; y < 27; ++y) clear_row(y);
}

static void mostra_ramo(u8 lado) {
    u8 x = rx0, y = ry0, w = rw0, h = rh0;
    if (nivel & 1) { h >>= 1; if (lado) y += h; } else { w >>= 1; if (lado) x += w; }
    ps_reset();
    ps_ch(nivel & 1 ? 'y' : 'x'); ps_add(lado ? " >= " : " <= "); ps_num(2 + nivel + lado);
    txt(x + (w >> 1) - 3, y + (h >> 1) - 1, 2, ps);
    ps_reset();
    ps_add("z = "); ps_num(z_[lado]);
    txt(x + (w >> 1) - 3, y + (h >> 1), 0, ps);
}

static void divide(void) {
    u8 a;
    maxi = nivel ? maxi : (u8)(rnd() >> 6) & 1;
    a = 3 + (u8)sorteia(6);
    if (!nivel) z_[0] = 40 + (u8)sorteia(12);
    /* um ramo nunca melhora o pai: o melhor filho perde 1 ou 2; o pior, mais */
    a += 2;
    pior = (u8)(rnd() >> 4) & 1;
    if (nivel) z_[0] = z_[pior ? 0 : 1];
    if (maxi) { z_[1] = z_[0] - 1; z_[0] -= a; } else { z_[1] = z_[0] + 1; z_[0] += a; }
    if (pior) { a = z_[0]; z_[0] = z_[1]; z_[1] = a; }
    /* aqui, z_[pior] e o pior dos dois */
    ps_reset(); ps_add(maxi ? "max z: fique no MAIOR" : "min z: fique no MENOR"); placar(3, 1);
    if (nivel & 1) bg2n(rx0, ry0 + (rh0 >> 1), rw0, 0, BG_H, PAL_AZUL);
    else bg2n(rx0 + (rw0 >> 1), ry0, rh0, 1, BG_V, PAL_AZUL);
    mostra_ramo(0);
    mostra_ramo(1);
    play(SFX_TOQUE, 1);
}

static void ramos(void) {
    u8 x, y, w, h;
    if (phase_t % (dificil ? 26 : 38) == 0) {   /* os quebrados caem no que esta aberto */
        x = rw0 > 4 ? rw0 - 2 : 2;
        solta(((s16)rx0 << 3) + 8 + (s16)sorteia((u16)x << 3), 80, 0, 17, MUK_QUEBRADO, F_BIG);
    }
    if (--espera) return;
    switch (estado) {
    case 0:                                     /* divide, e da um tempo de ler */
        divide();
        estado = 1;
        espera = dificil ? 62 : 90;
        break;
    case 1:                                     /* poda o pior */
        x = rx0; y = ry0; w = rw0; h = rh0;
        if (nivel & 1) { h >>= 1; if (pior) y += h; else ry0 += h; rh0 -= h; }
        else { w >>= 1; if (pior) x += w; else rx0 += w; rw0 -= w; }
        limpa_textos();
        faixa(x, y, w, h, 30, 250, BG_XIS, PAL_PERIGO);
        ps_reset(); ps_add("podado!"); placar(3, 4);
        ++nivel;
        estado = nivel == 3 ? 2 : 0;
        espera = nivel == 3 ? 40 : 56;
        break;
    case 2:                                     /* a solucao inteira: a bala dela */
        bala(((s16)rx0 << 3) + ((s16)rw0 << 2), ((s16)ry0 << 3) + ((s16)rh0 << 2), 130, 2);
        ps_reset(); ps_add("solução inteira!"); placar(3, 5);
        play(SFX_EXPLICOU, 3);
        estado = 3;
        espera = 100;
        break;
    default:
        faixas_zera();
        bg2_ret(0, 9, 32, 19, 0, 0);
        rx0 = 0; ry0 = 9; rw0 = 32; rh0 = 18;
        nivel = 0;
        estado = 0;
        espera = 34;
        break;
    }
}

/* ================================================================== a descida do gradiente */
static s16 va_x[3], va_y[3];
static u8 global_, roda;
static u8 va_r[3];                              /* o raio da curva de nivel, em tiles do BG2; 0 = nao esta la */
#define NROLA 8
#define ROLAM (nplayers == 2 ? 5 : NROLA)       /* em dupla ha dois alunos atirando: menos bolinhas */
static u8 ro_s[NROLA];

/* a curva de nivel do vale i: oito pontos no BG2 */
static void curva(u8 i, u8 tile) {
    u8 x = (u8)va_x[i] >> 3, y = (u8)va_y[i] >> 3, r = va_r[i], q = r - 1, pal = r == 3 ? PAL_AVISO : PAL_AZUL;
    bg2n(x - r, y, 1, 0, tile, pal);
    bg2n(x + r, y, 1, 0, tile, pal);
    bg2n(x, y - r, 1, 0, tile, pal);
    bg2n(x, y + r, 1, 0, tile, pal);
    bg2n(x - q, y - q, 1, 0, tile, pal);
    bg2n(x + q, y - q, 1, 0, tile, pal);
    bg2n(x - q, y + q, 1, 0, tile, pal);
    bg2n(x + q, y + q, 1, 0, tile, pal);
}

static void relevo(void) {
    u8 i, k;
    static const u8 ax[3] = { 26, 104, 182 };
    limpa_textos();
    global_ = (u8)sorteia(3);
    for (i = 0; i < 3; ++i) {
        if (va_r[i]) curva(i, 0);
        va_x[i] = ((ax[i] + (s16)sorteia(48)) & 0xF8) + 4;
        va_y[i] = ((118 + (s16)sorteia(70)) & 0xF8) + 4;
        k = i == global_ ? 8 + (u8)(rnd() & 1) : 3 + (u8)((rnd() >> 4) & 3);
        va_r[i] = i == global_ ? 3 : 2;
        curva(i, BG_PONTO);
        ps_reset(); ps_add("f=-"); ps_num(k);
        txt((u8)(va_x[i] >> 3) - 2, (u8)(va_y[i] >> 3) + va_r[i] + 1, 2, ps);
        bala(va_x[i], va_y[i], 285, i == global_ ? 2 : 3);
    }
    ps_reset(); ps_add("o mínimo global é o mais fundo"); placar(3, 1);
}

static void descida(void) {
    u8 i, k, m;
    s16 x, y, d, md;
    if (phase_t % 300 == 60) { relevo(); play(SFX_EXPLICOU, 3); }
    if (phase_t % (dificil ? 24 : 32) == 0 && phase_t > 80) {   /* mais uma bolinha */
        k = ROLAM;
        for (i = 0; i < k && ro_s[i] != 255; ++i) ;
        if (i < k) ro_s[i] = solta(12 + (s16)sorteia(232), 82, 0, 12, MUK_BOLINHA, 0);
    }
    if (phase_t < 80) return;
    /* cada uma rola para o vale mais perto: uma por quadro refaz a conta */
    roda = (roda + 1) & (NROLA - 1);
    i = ro_s[roda];
    if (i == 255) return;
    if (!(bf[i] & F_ALIVE)) { ro_s[roda] = 255; return; }
    x = bx[i] >> 4; y = by[i] >> 4;
    md = 999; m = 0;
    for (k = 0; k < 3; ++k) {
        d = va_x[k] - x; if (d < 0) d = -d;
        d += va_y[k] > y ? va_y[k] - y : y - va_y[k];
        if (d < md) { md = d; m = k; }
    }
    if (md < 12) {                              /* o fundo do vale: transborda */
        bf[i] = 0;
        ro_s[roda] = 255;
        ring(va_x[m], va_y[m], dificil && nplayers == 1 ? 7 : 6, (u8)(rnd() & 63), 18, MUK_REDONDO, 0);
        play(SFX_DISPARO_A, 1);
        return;
    }
    aim_x0 = x; aim_y0 = y; aim_x1 = va_x[m]; aim_y1 = va_y[m];
    aim_angle();
    dirige(i, (u8)aim_ret, 18);
}

/* ================================================================== as entradas */
void mauro_begin(void) {
    gain_mult = 0;                              /* acertar nele nao sobe nada: so as balas */
    passo = (u8)sorteia(3);
}

void mauro_phase(void) {
    u8 i;
    quadro_limpo();
    limpa_textos();
    memset(ba_on, 0, sizeof ba_on);
    espera = 60;
    ouviu = answered;
    ps_reset(); ps_add("só o caramelo dá nota"); placar(4, 3);
    switch (phase) {
    case 0:
        aperto = 0;
        go_i = 0;
        for (i = 0; i < NGOTA; ++i) go_s[i] = 255;
        regiao();
        pv_de = 0;
        objetivo();
        pv_x = vx_[0]; pv_y = vy_[0];
        break;
    case 1: rede_nova(); break;
    case 2:
        rx0 = 0; ry0 = 9; rw0 = 32; rh0 = 18;
        nivel = estado = 0;
        break;
    default:
        for (i = 0; i < NROLA; ++i) ro_s[i] = 255;
        memset(va_r, 0, sizeof va_r);
        break;
    }
}

void mauro_update(void) {
    faixas();
    passeia(130, 56);
    if (phase_t == 200) clear_row(4);
    if (phase_t < 50) return;
    balas();
    switch (phase) {
    case 0: simplex(); break;
    case 1: fluxo(); break;
    case 2: ramos(); break;
    default: descida(); break;
    }
    if (!(phase_t % (dificil ? 90 : 120))) pergunta(dificil ? 5 : 4, 10, 19, MUK_LOSANGO);
}

void mauro_draw(void) {
    u8 i, j, a, n;
    s16 x, y;
    desenha_balas();
    switch (phase) {
    case 0:
        for (i = 0; i < NV; ++i) {
            spr(vx_[i] - 4, vy_[i] - 4, K_BOLA_CIANO, 0);
            if ((i ^ (u8)boss_t) & 1) continue;
            j = i == NV - 1 ? 0 : i + 1;
            pontilha(vx_[i], vy_[i], vx_[j], vy_[j], 6, K_PONTO);
        }
        /* a seta c, do meio para o otimo */
        x = (vx_[otimo] - 128) >> 1; y = (vy_[otimo] - 146) >> 1;
        pontilha(128, 146, 128 + x, 146 + y, 4, K_BOLA_AMARELA);
        spr(pv_x - 8, pv_y - 8, TA(MUT_PIVO, MUA_PIVO), 1);
        break;
    case 1:
        if (cortados != corte[rede]) {
            for (i = 0; i < 7; ++i)
                if (vida[i]) spr((s16)me_x[i] - 8, (s16)me_y[i] - 8, TA(MUT_ALVO, MUA_ALVO), 1);
            for (i = 0; i < NPAC; ++i) {
                if (!pa_on[i]) continue;
                spr((s16)(pa_x[i] >> 8) - 8, (s16)(pa_y[i] >> 8) - 8, TA(MUT_PACOTE, MUA_PACOTE), 1);
            }
        }
        for (i = 0; i < 6; ++i)
            spr(no_x[i] - 4, no_y[i] - 4, i == 5 && chegou >= 20 && (boss_t & 4) ? K_BOLA_VERMELHA : K_BOLA_CIANO, 0);
        break;
    }
}

void mauro_event(void) {
}

void mauro_end(void) {
    quadro_limpo();
    limpa_textos();
}
