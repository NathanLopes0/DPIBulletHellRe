/*
 * O professor Michel, INF 429 - Visao Computacional.
 *
 * Fase 1 (Attacks/CameraEscura.h): a camera escura. O objeto cai na cena, em cima, e nao machuca; o
 *   perigo e a imagem dele, do outro lado do furo, de cabeca para baixo.
 * Fase 2 (Attacks/Convolucao.h): o gradiente leva os tiros pelas setas; depois as Duvidas do aluno sao
 *   a imagem, o filtro 3x3 a varre, e onde ele responde a celula dispara.
 * Fase 3 (Attacks/RedeNeural.h): a rede cobre o campo. Derrubar um neuronio, com um tiro ou encostando
 *   nele, e o dropout: os pulsos das ligacoes dele se perdem.
 * Exame (Attacks/Laboratorio.h): o MaVILab - a segmentacao, a previsao e o detector entre os colegas.
 */
#pragma static-locals(on)
#pragma code-name("MICHELCODE")
#pragma rodata-name("MICHELRO")
#pragma bss-name("MICHELBSS")

#include "game.h"
#include "prof.h"

#define CENTESIMO(v) ps_add("0."); if ((v) < 10) ps_ch('0'); ps_num(v)
static u8 espera, passo;

/* ================================================================== a camera escura */
#define NOB 4
#define YFURO 132
static const u8 ob_tile[4] = { MIT_CASA, MIT_ARVORE, MIT_PESSOA, MIT_CARRO };
static const u8 im_tile[4] = { MIT_ICASA, MIT_IMACA, MIT_IPESSOA, MIT_ICARRO };
static u8 ob_on[NOB], ob_k[NOB], ob_s[NOB], ob_c, furo, aumento, img_t;
static s16 ob_x[NOB], ob_y[NOB], ob_vx[NOB], ob_vy[NOB], im_x[NOB], im_y[NOB], hx, img_x;

/* o furo na parede: tres tiles, que andam com ele */
static void abre_furo(void) {
    u8 c = (u8)(hx >> 3) - 1;
    if (c == furo) return;
    if (furo) bg2n(furo, 16, 3, 0, BG_CHEIO, PAL_CINZA);
    furo = c;
    bg2n(furo, 16, 3, 0, 0, 0);
}

static void camera(void) {
    u8 i, s, p;
    if (phase_t > 420) hx = 128 + cosm((u8)(((phase_t - 420) >> 1) + 64), 52);
    if (phase_t > 420 && !(phase_t & 3)) aumento = 16 + (costab[(u8)(phase_t + 64)] >> 5);
    abre_furo();
    /* a imagem do professor: de cabeca para baixo, do outro lado, e e dela que os tiros saem */
    img_x = (hx << 1) - boss_px;
    if (img_x < 24) img_x = 24;
    if (img_x > 232) img_x = 232;
    if (img_t && !--img_t) {
        p = pick_target();
        s = img_x - ppx(p) < 40 && ppx(p) - img_x < 40 ? 192 : aim_at(img_x, 184, p);
        fan(img_x, 184, s, dificil ? 7 : 5, 15, 16, K_BOLA_VERMELHA, TGT(p));
        boss_sound();
    }
    if (!(phase_t % (dificil ? 80 : 100))) img_t = 26;
    /* a cena: um objeto novo */
    if (!--espera) {
        espera = dificil ? 34 : 44;
        for (i = 0; i < NOB; ++i) if (!ob_on[i]) break;
        if (i < NOB) {
            ob_k[i] = passo++ & 3;
            ob_x[i] = boss_px << 4;
            ob_y[i] = 66 << 4;
            ob_vx[i] = (s16)(rnd() & 31) - 16;
            if (boss_px < 90 && ob_vx[i] < 0) ob_vx[i] = -ob_vx[i];
            if (boss_px > 166 && ob_vx[i] > 0) ob_vx[i] = -ob_vx[i];
            ob_vy[i] = 9 + (rnd() & 3);
            ob_on[i] = 1;
            s = solta(img_x, 200, 0, 0, K_BOLA_VERMELHA, F_HARMLESS);
            if (s == 255) ob_on[i] = 0;
            ob_s[i] = s;
        }
    }
    for (i = 0; i < NOB; ++i) {
        if (!ob_on[i]) continue;
        s = ob_s[i];
        if (!(bf[s] & F_ALIVE)) { ob_on[i] = 0; continue; }     /* a imagem ja acertou alguem */
        ob_x[i] += ob_vx[i];
        ob_y[i] += ob_vy[i];
        im_x[i] = hx - ((((ob_x[i] >> 4) - hx) * (s16)aumento) >> 4);
        im_y[i] = YFURO + (((YFURO - (ob_y[i] >> 4)) * (s16)aumento) >> 4);
        bx[s] = im_x[i] << 4;
        by[s] = im_y[i] << 4;
        if (ob_on[i] < 30) {                    /* a imagem se forma: um ponto, que nao machuca */
            if (++ob_on[i] == 30) {
                bk[s] = TA(im_tile[ob_k[i]], MIA_ICASA);
                bf[s] = F_ALIVE | F_BIG;
                bvx[s] = -ob_vx[i];
                bvy[s] = -ob_vy[i];
            }
        }
        if (ob_y[i] >= (126 << 4)) {            /* chegou ao furo: o circulo de confusao */
            bf[s] = 0;
            ob_on[i] = 0;
            ring(hx, YFURO + 6, phase_t > 780 ? 11 : 7, (u8)rnd(), 13, K_BOLA_VERMELHA, 0);
            play(SFX_DISPARO_B, 1);
        }
    }
}

/* ================================================================== os descritores */
#define NCEL 48
#define NFL 20
static u8 cel[NCEL], cel_i, fl_s[NFL], fl_t[NFL], fl_i, fi, fi_t, acesas;
static const u8 linha_de[19] = { 0, 0, 0, 1, 1, 1, 2, 2, 2, 3, 3, 3, 4, 4, 4, 5, 5, 5, 5 };

static void seta(u8 i, u8 d) {
    bg2n(((i & 7) << 2) + 1, 10 + (i >> 3) * 3, 1, 0, d & 1 ? BG_SETAV : BG_SETAH,
         d == 0 ? PAL_AZUL : d == 1 ? PAL_AZUL : d == 2 ? PAL_AZUL | 0x10 : PAL_AZUL | 0x20);
}

/* o histograma de gradientes: duas celulas por quadro apontam para o aluno; depois a imagem gira, e o
 * descritor feito a mao nao gira junto */
static void gradiente(void) {
    u8 k, d, i, s, a;
    s8 e;
    s16 x, y, ax, ay;
    for (k = 0; k < 2; ++k) {
        i = cel_i;
        if (++cel_i == NCEL) cel_i = 0;
        d = nplayers == 2 ? (i & 1) : 0;
        x = ppx(d) - (((s16)(i & 7) << 5) + 16);
        y = ppy(d) - (84 + (s16)(i >> 3) * 24);
        ax = x < 0 ? -x : x;
        ay = y < 0 ? -y : y;
        d = ax > ay ? (x < 0 ? 2 : 0) : (y < 0 ? 3 : 1);
        if (phase_t > 260) d = (d + 1) & 3;
        if (cel[i] != d) { cel[i] = d; seta(i, d); }
    }
    if (phase_t == 260) { ps_reset(); ps_add("a imagem girou!"); placar(3, 4); }
    /* os tiros andam pela seta da celula em que estao: cinco por quadro */
    for (k = 0; k < 5; ++k) {
        i = fl_i;
        if (++fl_i == NFL) fl_i = 0;
        if (!fl_t[i]) continue;
        --fl_t[i];
        s = fl_s[i];
        if (!(bf[s] & F_ALIVE) || bk[s] != K_BOLA_CIANO) { fl_t[i] = 0; continue; }
        y = (by[s] >> 7) - 9;
        if (y < 0 || y > 18 || (u16)bx[s] > 4095) continue;
        d = cel[(linha_de[(u8)y] << 3) + ((u8)(bx[s] >> 8) >> 1)] << 6;
        a = (u8)bt[s];
        e = (s8)(d - a);
        if (e > 14) a += 14; else if (e < -14) a -= 14; else a = d;
        bt[s] = a;
        dirige(s, a, 17);
    }
    if (--espera) return;
    espera = dificil ? 14 : 18;
    for (i = 0; i < NFL; ++i) if (!fl_t[i]) break;
    if (i == NFL) return;
    a = 20 + (rnd() & 63) + (rnd() & 31);
    fire1(boss_px, boss_py + 10, a, 17, K_BOLA_CIANO, 0);
    if (sp_ret == 0xFFFF) return;
    fl_s[i] = (u8)sp_ret;
    bt[sp_ret] = a;
    fl_t[i] = 30;
    if (!(++passo & 3)) { pergunta(3, 14, 18, K_BOLA_AMARELA); return; }
    play(SFX_DISPARO_A, 1);
}

static void celula(u8 i, u8 tile, u8 pal) {
    bg2_ret((i & 7) << 2, 9 + (i >> 3) * 3, 4, 3, tile, pal);
}

/* a convolucao: as Duvidas acendem as celulas, e o filtro 3x3 passa por elas linha por linha */
static void convolucao(void) {
    u8 i, k, n, c, l, p;
    s16 x, y;
    for (i = boss_t & 1; i < MAXS; i += 2) {
        if (!sa[i]) continue;
        y = (sy[i] >> 7) - 9;
        if (y < 0 || y > 17) continue;
        k = (linha_de[(u8)y] << 3) + ((u8)(sx[i] >> 8) >> 1);
        if (k >= NCEL) continue;
        if (!cel[k]) celula(k, BG_PONTOS, PAL_AZUL);
        cel[k] = 4;
    }
    /* apagam devagar */
    i = cel_i;
    if (++cel_i == NCEL) cel_i = 0;
    if (cel[i] && !--cel[i]) celula(i, 0, 0);
    if (--fi_t) return;
    fi_t = dificil ? 3 : 4;
    if (++fi == NCEL) {                         /* o pooling: tudo o que respondeu vira um vetor */
        fi = 0;
        n = acesas < 5 ? 5 : acesas > 16 ? 16 : acesas;
        ps_reset(); ps_add("pooling: vetor de "); ps_num(acesas); placar(3, 1);
        ring(boss_px, boss_py + 10, n, (u8)rnd(), 16, K_BOLA_AMARELA, 0);
        boss_sound();
        acesas = 0;
        fi_t = 20;
        return;
    }
    if (!cel[fi]) return;
    c = fi & 7; l = fi >> 3;
    n = 0;
    if (l) { if (cel[fi - 8]) ++n; if (c && cel[fi - 9]) ++n; if (c < 7 && cel[fi - 7]) ++n; }
    if (l < 5) { if (cel[fi + 8]) ++n; if (c && cel[fi + 7]) ++n; if (c < 7 && cel[fi + 9]) ++n; }
    if (c && cel[fi - 1]) ++n;
    if (c < 7 && cel[fi + 1]) ++n;
    if (n < 2) return;                          /* a ReLU: abaixo do limiar, nada */
    ++acesas;
    celula(fi, BG_DENSO, PAL_AVISO);
    cel[fi] = 1;
    x = ((s16)c << 5) + 16; y = 84 + (s16)l * 24;
    p = pick_target();
    if (l == 5 && ppy(p) > 176) return;         /* a celula do proprio aluno so acende */
    ps_reset(); ps_add("resposta "); ps_num(n + 1); ps_add("/9"); placar(3, 2);
    fan(x, y, aim_at(x, y, p), dificil ? 3 : 2, 18, 15, K_BOLA_CIANO, TGT(p));
    play(SFX_DISPARO_A, 1);
}

/* ================================================================== a rede neural */
#define NNE 11
#define NPU 8
static const u8 ne_x[NNE] = { 32, 96, 160, 224, 64, 128, 192, 32, 96, 160, 224 };
static const u8 ne_y[NNE] = { 104, 104, 104, 104, 152, 152, 152, 200, 200, 200, 200 };
static u8 ne_off[NNE], ne_on[NNE], ne_i;
static u8 pu_de[NPU], pu_pa[NPU], pu_t[NPU], pu_n[NPU], pu_s0[NPU], pu_s1[NPU], pu_s2[NPU], aprende;

/* a ligacao no fundo: quatro tiles em diagonal, ou o atalho reto da rede residual */
static void ligacao(u8 de, u8 pa, u8 pal) {
    u8 k, x = ne_x[de] >> 3, y = (ne_y[de] >> 3) + 1;
    if (de < 4 && pa >= 7) { bg2n(x, y, 10, 1, pal == PAL_CINZA ? 0 : BG_V, pal == PAL_CINZA ? 0 : pal); return; }
    if (ne_x[pa] > ne_x[de]) for (k = 0; k < 4; ++k) bg2n(x + k, y + k, 1, 0, BG_DESCE, pal);
    else for (k = 0; k < 4; ++k) bg2n(x - 1 - k, y + k, 1, 0, BG_SOBE, pal);
}

static void pulso(u8 de, u8 pa) {
    u8 i;
    if (ne_off[de] || ne_off[pa]) return;
    for (i = 0; i < NPU; ++i) {
        if (pu_t[i]) continue;
        pu_t[i] = 1; pu_n[i] = 0;
        pu_de[i] = de; pu_pa[i] = pa;
        ligacao(de, pa, pa == aprende ? PAL_PERIGO : PAL_AVISO);
        return;
    }
}

/* o neuronio passa do limiar: segue pela rede, ou, na ultima camada, dispara no aluno */
static void ativa(u8 n) {
    u8 p, m;
    if (ne_off[n]) return;
    ne_on[n] = 18;
    if (n >= 7) {
        p = pick_target();
        m = n == aprende ? (dificil ? 5 : 3) : 1;
        if (encosta(ne_x[n], ne_y[n], 22)) return;
        fan(ne_x[n], ne_y[n], aim_at(ne_x[n], ne_y[n], p), m, 16, 16, m > 1 ? K_BOLA_VERMELHA : K_BOLA_AZUL, TGT(p));
        play(SFX_DISPARO_B, 1);
        return;
    }
    if (n < 4) {
        if (n) pulso(n, n + 3);
        if (n < 3) pulso(n, n + 4);
        if (phase_t > 800) pulso(n, n + 7);     /* o atalho pula a camada do meio */
        return;
    }
    if (aprende == n + 3 || aprende == n + 4) pulso(n, aprende);
    else pulso(n, n + 3 + (u8)(rnd() & 1));
}

static void apaga_pulso(u8 i) {
    if (pu_n[i] > 0 && bk[pu_s0[i]] == K_LOSANGO) bf[pu_s0[i]] = 0;
    if (pu_n[i] > 1 && bk[pu_s1[i]] == K_LOSANGO) bf[pu_s1[i]] = 0;
    if (pu_n[i] > 2 && bk[pu_s2[i]] == K_LOSANGO) bf[pu_s2[i]] = 0;
    pu_t[i] = 0;
    ligacao(pu_de[i], pu_pa[i], PAL_CINZA);
}

static void dropout(u8 n) {
    u8 i;
    ne_off[n] = dificil ? 90 : 130;             /* em visitas: um a cada quatro quadros, mais ou menos */
    ne_on[n] = 0;
    for (i = 0; i < NPU; ++i) if (pu_t[i] && (pu_de[i] == n || pu_pa[i] == n)) apaga_pulso(i);
    fx_add(FX_SPARK, ne_x[n], ne_y[n], TA(T_BRILHO, A_BRILHO), 14);
    add_nota(nplayers == 1 ? 36 : 18);
    play(SFX_PECA, 2);
    ps_reset(); ps_add(n == aprende ? "a época falhou!" : "dropout(0.5)"); placar(3, 5);
}

static void rede(void) {
    u8 i, k, n, t, voo;
    s16 x, y, d, m;
    for (k = 0; k < 3; ++k) {
        n = ne_i;
        if (++ne_i == NNE) ne_i = 0;
        if (ne_off[n]) { --ne_off[n]; continue; }
        x = ne_x[n]; y = ne_y[n];
        if (encosta(x, y, 14) || come_tiros(x - 9, y - 13, x + 9, y + 13)) dropout(n);
    }
    for (i = 0; i < NNE; ++i) if (ne_on[i]) --ne_on[i];
    /* a retropropagacao: a saida mais perto do aluno aprende */
    if (phase_t > 400 && !(phase_t % 100)) {
        k = pick_target();
        for (i = 7, m = 999; i < NNE; ++i) {
            d = ppx(k) - ne_x[i];
            if (d < 0) d = -d;
            if (!ne_off[i] && d < m) { m = d; aprende = i; }
        }
        ps_reset(); ps_add("retropropaga: saída "); ps_num(aprende - 6); placar(3, 4);
    }
    /* os pulsos: acende a ligacao, manda o trem de tres e, na chegada, ativa o proximo */
    for (i = 0; i < NPU; ++i) {
        if (!pu_t[i]) continue;
        t = ++pu_t[i];
        voo = pu_pa[i] >= pu_de[i] + 7 ? 55 : 33;
        if (dificil) voo -= voo >> 2;
        if (t == 24 || t == 30 || t == 36) {
            n = pu_de[i];
            aim_x0 = ne_x[n]; aim_y0 = ne_y[n];
            aim_x1 = ne_x[pu_pa[i]]; aim_y1 = ne_y[pu_pa[i]];
            aim_angle();
            fire1(ne_x[n], ne_y[n], (u8)aim_ret, 28, K_LOSANGO, 0);
            n = sp_ret == 0xFFFF ? 0 : (u8)sp_ret;
            if (t == 24) pu_s0[i] = n; else if (t == 30) pu_s1[i] = n; else pu_s2[i] = n;
            ++pu_n[i];
        }
        t -= voo;
        if (t == 24) { if (bk[pu_s0[i]] == K_LOSANGO) bf[pu_s0[i]] = 0; ativa(pu_pa[i]); }
        else if (t == 30) { if (bk[pu_s1[i]] == K_LOSANGO) bf[pu_s1[i]] = 0; }
        else if (t == 36) apaga_pulso(i);
    }
    if (--espera) return;
    espera = dificil ? 34 : 46;
    n = (u8)rnd() & 3;
    for (i = 0; i < 4 && ne_off[n]; ++i) n = (n + 1) & 3;
    if (ne_off[n]) { pergunta(3, 13, 17, K_BOLA_AZUL); return; }
    ativa(n);
    play(SFX_TOQUE, 1);
}

/* ================================================================== o MaVILab */
#define NCO 4
static u8 la_e, la_t, la_n, co_x[NCO], co_y[NCO], co_tx[NCO], co_ty[NCO], conf[NCO + 2], alvo, ant_x, ant_y, ant_w, ant_h;
static s16 pv_x, pv_y, an_x, an_y;
static const u8 co_t[4] = { MIT_COLEGA0, MIT_COLEGA1, MIT_COLEGA2, MIT_COLEGA3 };

static void colegas(void) {
    u8 i;
    if (boss_t & 1) return;
    for (i = 0; i < NCO; ++i) {
        if (co_x[i] == co_tx[i] && co_y[i] == co_ty[i]) {
            if (!(rnd() & 31)) { co_tx[i] = 28 + (rnd() & 127) + (rnd() & 63); co_ty[i] = 100 + (rnd() & 63) + (rnd() & 31); }
            continue;
        }
        if (co_x[i] < co_tx[i]) ++co_x[i]; else if (co_x[i] > co_tx[i]) --co_x[i];
        if (co_y[i] < co_ty[i]) ++co_y[i]; else if (co_y[i] > co_ty[i]) --co_y[i];
    }
}

static void laboratorio(void) {
    u8 i, p, x, y, w, h, m;
    s16 cx, cy;
    static const u8 lw[3] = { 16, 8, 4 }, lh[3] = { 9, 6, 3 }, av[3] = { 58, 42, 34 };
    colegas();
    if (la_t) --la_t;
    switch (la_e) {
    case 0:                                     /* a segmentacao: a mascara, da grade grossa a fina */
        if (la_t) return;
        if (la_n == 6) { la_e = 1; la_n = 0; la_t = 30; return; }
        p = pick_target();
        i = la_n < 3 ? la_n : la_n - 3;
        w = lw[i]; h = lh[i];
        x = (u8)(ppx(p) >> 3) & (u8)~(w - 1);
        y = (u8)(ppy(p) >> 3);
        y = y < 9 ? 0 : y - 9;
        m = 9;
        while (y >= h) { y -= h; m += h; }
        if (x + w > 32) x = 32 - w;
        faixa(x, m, w, h, av[i], 14, 0, 0);
        if (la_n >= 3 && i && ant_w)            /* o atalho traz tambem a celula de antes */
            faixa(ant_x, ant_y, ant_w, ant_h, av[i] + 10, 14, 0, 0);
        ant_x = x; ant_y = m; ant_w = i ? w : 0; ant_h = h;
        ps_reset(); ps_add("máscara "); ps_num(32 / w); ps_ch('x'); ps_num(32 / w); placar(3, 1);
        la_t = av[i] + (dificil ? 8 : 18);
        ++la_n;
        break;
    case 1:                                     /* a recorrente: ela preve onde o aluno vai estar */
        p = nplayers == 2 ? la_n & 1 : 0;
        if (!(boss_t & 7)) {
            pv_x = ppx(p) + (ppx(p) - an_x) * 4; pv_y = ppy(p) + (ppy(p) - an_y) * 4;
            if (pv_x < 8) pv_x = 8;
            if (pv_x > 248) pv_x = 248;
            if (pv_y < 72) pv_y = 72;
            if (pv_y > 212) pv_y = 212;
            an_x = ppx(p); an_y = ppy(p);
        }
        if (la_t) return;
        aim_x0 = boss_px; aim_y0 = boss_py + 10; aim_x1 = pv_x; aim_y1 = pv_y;
        aim_angle();
        for (i = 0; i < 3; ++i) fire1(boss_px, boss_py + 10, (u8)aim_ret, 34 - (i << 2), K_BOLA_ROXA, 0);
        fan(boss_px, boss_py + 10, (u8)aim_ret, dificil ? 6 : 4, 14, 17, K_BOLA_CIANO, 0);
        ps_reset(); ps_add("LSTM: previsto em "); ps_num(pv_x); placar(3, 7);
        boss_sound();
        la_t = 32;
        if (++la_n < 5) return;
        la_e = 2;
        la_n = 0;
        la_t = 200;
        for (i = 0; i < NCO + 2; ++i) conf[i] = 20 + (rnd() & 15);
        message("o detector: disfarce-se", 1);
        break;
    case 2:                                     /* o detector: a confianca sobe com o movimento e os tiros */
        if (!(boss_t & 3)) {
            for (i = 0; i < NCO; ++i) if (conf[i] < 78 && (rnd() & 3)) ++conf[i];
            for (p = 0; p < nplayers; ++p) {
                if (moving[p] && conf[NCO + p] < 98) conf[NCO + p] += 2;
                if ((pad[p] & K_B) && conf[NCO + p] < 98) ++conf[NCO + p];
                if (!moving[p] && !(pad[p] & K_B) && conf[NCO + p] > 2) conf[NCO + p] -= 2;
            }
        }
        if (!(la_t & 15)) {
            m = nplayers == 2 && conf[NCO + 1] > conf[NCO] ? NCO + 1 : NCO;
            ps_reset(); ps_add("você: "); CENTESIMO(conf[m]); placar(3, conf[m] > 60 ? 4 : 5);
        }
        if (la_t) return;
        for (i = 0, m = 0, alvo = 0; i < NCO + nplayers; ++i) if (conf[i] > m) { m = conf[i]; alvo = i; }
        ps_reset(); ps_add(alvo < NCO ? "pessoa: um colega " : "pessoa: o aluno! "); CENTESIMO(m);
        placar(3, alvo < NCO ? 5 : 4);
        la_e = 3;
        la_t = 110;
        break;
    default:                                    /* a caixa escolhida: cercada, e seguida se for aluno */
        if (alvo < NCO) { cx = co_x[alvo]; cy = co_y[alvo]; }
        else { cx = ppx(alvo - NCO); cy = ppy(alvo - NCO); }
        if (la_t && !(la_t % 28)) {
            for (i = 0; i < 4; ++i) {
                pv_x = cx + (i & 1 ? 44 : -44); pv_y = cy + (i & 2 ? 44 : -44);
                if (pv_x < 4 || pv_x > 252 || pv_y < 64 || pv_y > 220) continue;
                aim_x0 = pv_x; aim_y0 = pv_y; aim_x1 = cx; aim_y1 = cy;
                aim_angle();
                fire1(pv_x, pv_y, (u8)aim_ret, 15, K_BOLA_VERMELHA, 0);
                if (dificil) fire1(pv_x, pv_y, (u8)aim_ret + 18, 15, K_BOLA_VERMELHA, 0);
            }
            play(SFX_DISPARO_B, 1);
        }
        if (la_t) return;
        la_e = la_n = 0;
        la_t = 20;
        break;
    }
}

/* ================================================================== as entradas */
void michel_begin(void) {
}

void michel_phase(void) {
    u8 i;
    quadro_limpo();
    espera = 40;
    passo = 0;
    switch (phase) {
    case 0:
        hx = 128;
        aumento = 16;
        furo = 0;
        bg2n(0, 16, 32, 0, BG_CHEIO, PAL_CINZA);
        ps_reset(); ps_add("o que cai lá, sobe aqui"); placar(3, 1);
        break;
    case 1:
        memset(cel, 9, sizeof cel);
        ps_reset(); ps_add("gradiente: siga as setas"); placar(3, 2);
        break;
    case 2:
        for (i = 0; i < 4; ++i) {
            if (i) { ligacao(i, i + 3, PAL_CINZA); }
            if (i < 3) { ligacao(i, i + 4, PAL_CINZA); ligacao(i + 4, i + 7, PAL_CINZA); ligacao(i + 4, i + 8, PAL_CINZA); }
        }
        ps_reset(); ps_add("encoste ou atire: dropout"); placar(3, 2);
        break;
    default:
        for (i = 0; i < NCO; ++i) {
            co_x[i] = co_tx[i] = 40 + i * 56;
            co_y[i] = co_ty[i] = 104 + ((i & 1) << 5);
        }
        la_e = la_n = 0;
        la_t = 40;
        an_x = ppx(0); an_y = ppy(0);
        break;
    }
}

void michel_update(void) {
    faixas();
    if (phase == 0) balanca(64, 56); else passeia(140, 56);
    if (phase_t < 30) return;
    switch (phase) {
    case 0: camera(); break;
    case 1:
        if (phase_t < 480) gradiente();
        else if (phase_t == 480) {
            bg2_limpa();
            memset(cel, 0, sizeof cel);
            cel_i = fi = acesas = 0;
            fi_t = 30;
            ps_reset(); ps_add("convolução: atire = imagem"); placar(3, 2);
        } else convolucao();
        break;
    case 2: rede(); break;
    default: laboratorio(); break;
    }
}

/* os quatro cantos de uma caixa */
static void cantos(s16 x, s16 y, s16 r, u16 ta) {
    spr(x - r - 4, y - r - 4, ta, 0);
    spr(x + r - 4, y - r - 4, ta, 0);
    spr(x - r - 4, y + r - 4, ta, 0);
    spr(x + r - 4, y + r - 4, ta, 0);
}

void michel_draw(void) {
    u8 i, a;
    s16 x, y;
    switch (phase) {
    case 0:
        for (i = 0; i < NOB; ++i) {
            if (!ob_on[i]) continue;
            x = ob_x[i] >> 4; y = ob_y[i] >> 4;
            spr(x - 8, y - 8, TA(ob_tile[ob_k[i]], MIA_CASA), 1);
            if ((i ^ (u8)boss_t) & 1) pontilha(x, y, im_x[i], im_y[i], 6, K_PONTO);     /* o raio de luz */
        }
        if (phase_t < 30 || (boss_t & 1)) break;
        /* a imagem do professor: os mesmos sprites, virados na vertical */
        a = 0xB0 | (boss_pal << 1);
        x = img_x - 16;
        spr(x, 208, TA(T_BOSS, a), 1); spr(x + 16, 208, TA(T_BOSS + 2, a), 1);
        spr(x, 192, TA(T_BOSS + 32, a), 1); spr(x + 16, 192, TA(T_BOSS + 34, a), 1);
        spr(x, 176, TA(T_BOSS + 64, a), 1); spr(x + 16, 176, TA(T_BOSS + 66, a), 1);
        if (img_t && (img_t & 4)) spr(img_x - 4, 168, K_BOLA_AMARELA, 0);
        break;
    case 1:
        if (phase_t <= 480) break;
        x = ((s16)(fi & 7) << 5) + 16;
        y = 84 + (s16)(fi >> 3) * 24;
        cantos(x, y, 40, K_BOLA_AMARELA);
        cantos(x, y, 14, K_PONTO);
        break;
    case 2:
        for (i = 0; i < NNE; ++i) {
            if (ne_off[i]) {
                if (ne_off[i] > 20 || (boss_t & 4)) spr((s16)ne_x[i] - 4, (s16)ne_y[i] - 4, K_XIS, 0);
                continue;
            }
            spr((s16)ne_x[i] - 8, (s16)ne_y[i] - 8, TA(ne_on[i] ? MIT_NEURONIO1 : MIT_NEURONIO, MIA_NEURONIO), 1);
        }
        break;
    default:
        for (i = 0; i < NCO; ++i) {
            spr32((s16)co_x[i] - 16, (s16)co_y[i] - 16, TA(co_t[i], MIA_COLEGA0));
            if (la_e == 2) cantos(co_x[i], co_y[i], 18, K_PONTO);
        }
        if (la_e == 1 && (boss_t & 2)) spr(pv_x - 4, pv_y - 4, K_BOLA_BRANCA, 0);
        if (la_e == 2) for (i = 0; i < nplayers; ++i) cantos(ppx(i), ppy(i), 18, conf[NCO + i] > 60 ? K_BOLA_VERMELHA : K_PONTO);
        if (la_e == 3) {
            if (alvo < NCO) cantos(co_x[alvo], co_y[alvo], 20, K_BOLA_VERMELHA);
            else cantos(ppx(alvo - NCO), ppy(alvo - NCO), 20, K_BOLA_VERMELHA);
        }
        break;
    }
}

void michel_event(void) {
}

void michel_end(void) {
    quadro_limpo();
}
