/*
 * O professor Lucas Ferreira, INF 216 - Projeto e Implementacao de Jogos Digitais, a optativa secreta.
 *
 * Ele nao ensina materia: mexe nos sistemas do proprio jogo (Attacks/JogosDigitais.h). Sete provas e
 * os creditos, e cada uma abre com um glitch:
 *   1. a barra da nota varre o campo, cheia ate a nota do aluno: so o vazio passa;
 *   2. o manche move a camera, e no meio ele liga o "inverter eixos";
 *   3. plataforma, e ele escolhe para que lado a gravidade puxa;
 *   4. o campo da a volta: o tiro que erra volta por baixo, e a cobrinha atravessa as bordas;
 *   5. o tiro vermelho foi feito sem deltaTime e corre com o FPS; o foco derruba o jogo para 30;
 *   6. o quick save foge ou persegue, e quem encosta nele faz o quick load;
 *   7. tres poderes descem: o aluno pega um, e o professor fica com os outros;
 *   e os creditos, sem perigo: cada letra acesa vale um pouco.
 *
 * As faixas (fa_*) aqui nao sao desenhadas por prof.h: a prova escreve nelas onde esta o perigo que
 * nao e projetil, para o bot dos testes o ver.
 */
#pragma static-locals(on)
#pragma code-name("FERREIRACODE")
#pragma rodata-name("FERREIRARO")
#pragma bss-name("FERREIRABSS")

#include "game.h"
#include "prof.h"
#include "semestre.h"

static u8 espera, passo, modo;
static u16 nota_ant;                            /* a nota no quadro de antes (o ganho dele e menor) */

/* o perigo numero i, em pixels, para o bot */
static void perigo(u8 i, s16 x0, s16 y0, s16 x1, s16 y1) {
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    fa_x[i] = (u8)(x0 >> 3); fa_y[i] = (u8)(y0 >> 3);
    fa_w[i] = (u8)((x1 - x0) >> 3); fa_h[i] = (u8)((y1 - y0) >> 3);
    fa_av[i] = 0;
    fa_on[i] = 1;
}

/* as Duvidas somem antes de chegar nele: o escudo */
static u8 blindado(void) {
    return come_tiros(boss_px - 13, boss_py - 20, boss_px + 13, boss_py + 32);
}

static void diz(const char* s, u8 pal) {
    ps_reset();
    ps_add(s);
    placar(3, pal);
}

/* ================================================================== 1: a barra */
static s16 ba_p, ba_n;
static u8 ba_est, ba_lado, ba_cheia;

/* desenha a barra com a nota de agora: deitada nas linhas 0 e 1 do BG2, ou de pe nas colunas 0 e 1 */
static void barra_nova(void) {
    u8 n = (u8)(nota / 334);                    /* 0 a 29 dos 32 tiles */
    if (n > 27) n = 27;
    if (n < 6) n = 6;
    bg2_limpa();
    ba_cheia = n;
    ba_lado = passo & 3;
    if (ba_lado < 2) {                          /* deitada: cheia da esquerda ou da direita */
        bg2n(0, 0, 32, 0, BG_T, PAL_CINZA);
        bg2n(0, 1, 32, 0, BG_B, PAL_CINZA);
        bg2_ret(ba_lado ? 32 - n : 0, 0, n, 2, BG_CHEIO, PAL_PERIGO);
    } else {                                    /* de pe: cheia de baixo para cima */
        n = 5 + (u8)((n * 11) >> 4);            /* o campo comeca na linha 5 */
        if (n > 23) n = 23;
        ba_cheia = n;
        bg2n(0, 3, 25, 1, BG_L, PAL_CINZA);
        bg2n(1, 3, 25, 1, BG_R, PAL_CINZA);
        bg2_ret(0, 28 - n, 2, n, BG_CHEIO, PAL_PERIGO);
    }
    ps_reset();
    ps_add("cheia até ");
    fmt_nota(nota);
    ps_add(nbuf);
    placar(3, 1);
}

static void barra(void) {
    s16 a, b;
    u8 v = dificil ? 2 : 1;
    switch (ba_est) {
    case 0:                                     /* a abertura: o numero da HUD e reescrito */
        if (phase_t < 40) return;
        if (phase_t < 130) {
            nbuf[0] = '0' + (u8)(rnd() % 10); nbuf[1] = '0' + (u8)(rnd() & 7); nbuf[2] = '.';
            nbuf[3] = '0' + (u8)(boss_t % 10); nbuf[4] = 0;
            txt(6, 1, 4, nbuf);
            return;
        }
        txt(6, 1, 1, "100.0");
        diz("nota = 100.0f;  // pronto", 1);
        if (phase_t < 190) return;
        hud_dirty = 1;
        ba_est = 1;
        espera = 1;
        return;
    case 1:
        if (--espera) return;
        barra_nova();
        ba_est = 2;
        ba_p = ba_lado < 2 ? 72 : (ba_lado == 2 ? -16 : 256);
        ba_n = 0;
        play(SFX_DISPARO_B, 1);
        return;
    default:
        break;
    }
    if (wave_r) {                               /* o Ponto Extra quebra a barra */
        for (v = 0; v < 8; ++v) solta(16 + ((s16)v << 5), 60, (s16)(v & 3) - 2, 4, FEK_PIXEL, F_GRAV | F_HARMLESS);
        diz("a barra quebrou!", 5);
        play(SFX_PECA, 1);
        ba_est = 3;
    }
    if (ba_est == 3) {
        ba_est = 1;
        espera = 60;
        ++passo;
        bg2_limpa();
        faixas_zera();
        bg2_vofs = bg2_hofs = 0xFFFF;
        return;
    }
    if (ba_lado == 3) ba_p -= v; else ba_p += v;
    if (!dificil && !(boss_t & 1) && ba_lado >= 2) { if (ba_lado == 3) --ba_p; else ++ba_p; }
    a = (s16)ba_cheia << 3;
    if (ba_lado < 2) {
        bg2_vofs = 0xFFFF - ba_p;
        if (ba_lado) { b = 256 - a; a = 256; } else b = 0;
        golpe(b, ba_p, a, ba_p + 16);
        perigo(0, b, ba_p, a, 224);
        if (ba_p > 212) ba_est = 3;
    } else {
        bg2_hofs = 0 - ba_p;
        golpe(ba_p, 224 - a, ba_p + 16, 224);
        if (ba_lado == 2) perigo(0, ba_p, 224 - a, ba_p + 48, 224);
        else perigo(0, ba_p - 32, 224 - a, ba_p + 16, 224);
        if (ba_p > 250 || ba_p < -15) ba_est = 3;
    }
    if (!(phase_t % 95)) pergunta(3, 16, 17, FEK_GLITCH);
}

/* ================================================================== 2: a camera */
static s16 cam_x, cam_y, mundo_x;
static u8 inverte, chave, ca_t;
#define CAM_PX (128 << 4)
#define CAM_PY (150 << 4)

/* o aluno andou (dx, dy) em 12.4: quem anda e o mundo, para o outro lado */
static void move_mundo(s16 dx, s16 dy) {
    u8 i;
    s16 v;
    v = cam_x + dx;
    if (v < -(88 << 4) || v > (88 << 4)) dx = 0;
    v = cam_y + dy;
    if (v < -(56 << 4) || v > (40 << 4)) dy = 0;
    if (!dx && !dy) return;
    cam_x += dx;
    cam_y += dy;
    /* um eixo por vez: andando reto, metade da conta */
    if (dx) for (i = 0; i < MAXB; ++i) if (bf[i]) bx[i] -= dx;
    if (dy) for (i = 0; i < MAXB; ++i) if (bf[i]) by[i] -= dy;
    for (i = 0; i < MAXS; ++i) if (sa[i]) { sx[i] -= dx; sy[i] -= dy; }
    bg1_hofs = (u16)(cam_x >> 4);
}

static void opcao(void) {
    ps_reset();
    ps_add("Inverter eixos: ");
    ps_add(inverte ? "SIM" : "NÃO");
    placar(3, inverte ? 4 : 5);
}

static void camera(void) {
    u8 p, i;
    s16 dx = px[0] - CAM_PX, dy = py[0] - CAM_PY;
    if (inverte) { dx = -dx; dy = -dy; }
    if (nplayers == 1) {
        px[0] = CAM_PX;
        py[0] = CAM_PY;
    } else {                                    /* em dupla a camera e do primeiro */
        px[0] = CAM_PX;
        py[0] = CAM_PY;
        px[1] -= dx;
        py[1] -= dy;
        if (px[1] < (8 << 4)) px[1] = 8 << 4;
        if (px[1] > (248 << 4)) px[1] = 248 << 4;
        if (py[1] < (72 << 4)) py[1] = 72 << 4;
        if (py[1] > (212 << 4)) py[1] = 212 << 4;
    }
    move_mundo(dx, dy);
    mundo_x = 128 + cosm((u8)(boss_t >> 1), 70);
    boss_px = mundo_x - (cam_x >> 4);
    boss_py = 62 - (cam_y >> 4);
    if (boss_py < 50) boss_py = 50;             /* nao entra debaixo da HUD */
    /* a chave do "inverter eixos" fica logo abaixo dele: tres respostas a desligam */
    if (inverte) {
        t2_on = 1;
        t2x = boss_px << 4;
        t2y = (boss_py + 34) << 4;
        t2hw = 16 << 4;
        t2hh = 6 << 4;
    }
    if (phase_t == 330 || phase_t == 780) {     /* ele pausa o jogo e mexe nas opcoes */
        inverte = 1;
        chave = 3;
        kill_bullets();
        for (p = 0; p < nplayers; ++p) p_freeze[p] = 40;
        opcao();
        message("PAUSA: opções da câmera", 1);
        play(SFX_TOQUE, 1);
        espera = 60;
        return;
    }
    if (phase_t < 60) return;
    if (--espera) return;
    espera = dificil ? 44 : 56;
    p = pick_target();
    if (passo++ & 1) {
        ring(boss_px, boss_py + 8, dificil ? 12 : 11, (u8)(passo * 7), 14, FEK_GLITCH, 0);
    } else {                                    /* caixas paradas no mundo: so a camera as move */
        for (i = 0; i < 2; ++i) solta(24 + (rnd() & 127) + (rnd() & 63), 76 + (s16)(rnd() & 31), 0, 6, FEK_CAIXA, F_BIG);
        pergunta(3, 12, 20, FEK_GLITCH);
    }
}

/* ================================================================== 3: a fisica */
static u8 grav, g_t;                            /* 0 baixo, 1 esquerda, 2 cima, 3 direita */
static s16 pulo_h[2], pulo_v[2];
static const char* const grav_txt[4] = { "para baixo", "para a esquerda", "para cima", "para a direita" };
static const u16 grav_pula[4] = { K_UP, K_RIGHT, K_DOWN, K_LEFT };

static void chao(void) {
    bg2_limpa();
    if (grav == 0) bg2n(0, 26, 32, 0, BG_CHEIO, PAL_AZUL);
    else if (grav == 1) bg2n(0, 11, 16, 1, BG_CHEIO, PAL_AZUL);
    else if (grav == 2) bg2n(0, 11, 32, 0, BG_CHEIO, PAL_AZUL);
    else bg2n(31, 11, 16, 1, BG_CHEIO, PAL_AZUL);
    ps_reset();
    ps_add("gravidade ");
    ps_add(grav_txt[grav]);
    placar(3, 1);
}

static void fisica(void) {
    u8 p, i;
    s16 h, k;
    for (p = 0; p < nplayers; ++p) {
        if (!pulo_h[p] && (pad[p] & grav_pula[grav])) { pulo_v[p] = 42; play(SFX_TIRO, 2); }
        pulo_h[p] += pulo_v[p];
        /* soltar o botao no meio corta o pulo */
        pulo_v[p] -= (pulo_v[p] > 0 && !(pad[p] & grav_pula[grav])) ? 5 : 2;
        if (pulo_h[p] <= 0) pulo_h[p] = pulo_v[p] = 0;
        h = pulo_h[p];
        if (grav == 0) py[p] = (200 << 4) - h;
        else if (grav == 2) py[p] = (104 << 4) + h;
        else {
            px[p] = grav == 1 ? (16 << 4) + h : (240 << 4) - h;
            if (py[p] < (96 << 4)) py[p] = 96 << 4;
        }
    }
    if (++g_t >= 200) {                         /* ele vira a gravidade: seis segundos de cada */
        if (g_t == 200) {
            ++passo;
            message("ele vira o mundo...", 7);
        }
        if (g_t < 240) return;
        g_t = 0;
        if (passo & 1) grav = (rnd() & 1) ? 1 : 3; else grav = grav == 0 ? 2 : 0;
        kill_bullets();
        for (p = 0; p < nplayers; ++p) { pulo_h[p] = 0; pulo_v[p] = 0; }
        /* o aluno cai do lado novo: nao o pega no ar */
        for (p = 0; p < nplayers; ++p) if (inv[p] < 30) inv[p] = 30;
        chao();
        espera = 40;
        return;
    }
    if (phase_t < 60 || --espera) return;
    espera = dificil ? 34 : 44;
    i = (u8)(rnd() >> 5) & 1;                   /* de que ponta a caixa vem */
    k = dificil ? 24 : 21;
    switch (grav) {
    case 0: solta(i ? 252 : 4, 200, i ? -k : k, 0, FEK_CAIXA, F_BIG); break;
    case 2: solta(i ? 252 : 4, 104, i ? -k : k, 0, FEK_CAIXA, F_BIG); break;
    case 1: solta(16, i ? 220 : 90, 0, i ? -k : k, FEK_CAIXA, F_BIG); break;
    default: solta(240, i ? 220 : 90, 0, i ? -k : k, FEK_CAIXA, F_BIG); break;
    }
    play(SFX_TOQUE, 1);
    /* e o que cai: tres moedas do lado de la, no aluno */
    p = pick_target();
    h = ppx(p); k = ppy(p);
    for (i = 0; i < 3; ++i) {
        s16 q = ((s16)i - 1) * 56;
        if (grav == 0) solta(h + q, 84, 0, 17, FEK_MOEDA, TGT(p));
        else if (grav == 2) solta(h + q, 220, 0, -17, FEK_MOEDA, TGT(p));
        else if (k + q > 90) solta(grav == 1 ? 252 : 4, k + q, grav == 1 ? -22 : 22, 0, FEK_MOEDA, TGT(p));
    }
}

/* ================================================================== 4: o fogo amigo */
#define NCOB 2
#define MAXCOB 9
static u8 co_x[NCOB * 16], co_y[NCOB * 16], co_i[NCOB], co_d[NCOB], co_n;
static const s8 dir_x[4] = { 1, 0, -1, 0 };
static const s8 dir_y[4] = { 0, 1, 0, -1 };

static void cobra_anda(u8 c) {
    u8 b = c << 4, x, y, i, d = co_d[c], p = c < nplayers ? c : 0;
    s16 ex, ey;
    i = co_i[c];
    x = co_x[b + i];
    y = co_y[b + i];
    /* vira para o eixo em que o aluno esta mais longe, e nunca da meia-volta */
    ex = (ppx(p) >> 3) - x;
    ey = (ppy(p) >> 3) - y;
    if (rnd() & 7) {
        if (d & 1) { if (ex > 1) d = 0; else if (ex < -1) d = 2; else if (ey && ((ey > 0) != (d == 1))) d = 0; }
        else { if (ey > 1) d = 1; else if (ey < -1) d = 3; else if (ex && ((ex > 0) != (d == 0))) d = 1; }
    }
    co_d[c] = d;
    x = (x + dir_x[d]) & 31;                    /* atravessa a borda */
    y += dir_y[d];
    if (y > 27) y = 9; else if (y < 9) y = 27;
    i = (i + 1) & 15;
    co_i[c] = i;
    co_x[b + i] = x;
    co_y[b + i] = y;
}

static void fogo_amigo(void) {
    u8 i, c, k, p, tx, ty;
    s16 x, y;
    /* a Duvida que passou do alto volta por baixo, e agora machuca */
    for (i = 0; i < MAXS; ++i) {
        if (!sa[i] || sy[i] > (28 << 4)) continue;
        sa[i] = 0;
        solta(sx[i] >> 4, 226, 0, -(dificil ? 26 : 20), K_BOLA_AZUL, 0);
    }
    if (phase_t < 90) return;
    if (!(phase_t & 7)) cobra_anda((u8)(phase_t >> 3) & 1 ? 0 : 1);
    if (!(phase_t & 7) && dificil && !(phase_t & 31)) cobra_anda((u8)(phase_t >> 5) & 1);
    if (!(phase_t % 240) && co_n < MAXCOB) { ++co_n; play(SFX_PECA, 1); }
    /* o gomo machuca quem esta no mesmo quadradinho de 8 px que ele */
    for (p = 0; p < nplayers; ++p) {
        if (!pcol[p] || pshield[p]) continue;
        tx = (u8)(px[p] >> 7);
        ty = (u8)(py[p] >> 7);
        for (c = 0; c < NCOB; ++c)
            for (i = 0; i < co_n; ++i) {
                k = (c << 4) + ((co_i[c] - i) & 15);
                if (co_x[k] == tx && co_y[k] == ty && pcol[p]) take_hit(p);
            }
    }
    if (!(phase_t & 3)) {                       /* a cabeca e o meio de cada uma, para o bot */
        c = (u8)(phase_t >> 2) & 3;
        k = c & 1;
        k = (k << 4) + ((co_i[k] - (c & 2 ? co_n >> 1 : 0)) & 15);
        x = (s16)co_x[k] << 3; y = (s16)co_y[k] << 3;
        perigo(c, x - 8, y - 8, x + 16, y + 16);
    }
    if (!(phase_t % 130)) pergunta(5, 13, 16, FEK_PLASMA);
}

/* ================================================================== 5: o FPS */
static u8 fps, fps_v, fps_t, muda, giro;

static void ajusta_fps(u8 novo) {
    if (fps_t) { --fps_t; return; }
    if (novo == fps) return;
    fps = novo;
    fps_t = 10;
    fps_v = fps == 30 ? 9 : fps == 60 ? 16 : fps == 120 ? 27 : 36;
    muda = 4;                                   /* os vermelhos mudam de passo, um quarto por quadro */
    ps_reset();
    ps_ch(' ');
    if (fps < 100) ps_ch(' ');
    ps_num(fps);
    ps_add(" FPS");
    placar(3, fps == 30 ? 5 : fps == 60 ? 1 : 4);
}

static void sem_delta(void) {
    u8 i, s;
    s16 x;
    if (focus[0] || (nplayers == 2 && focus[1])) ajusta_fps(30);
    else ajusta_fps(phase_t < 300 ? 60 : (phase_t % 480) < 240 ? 165 : 60);
    if (muda) {
        --muda;
        for (i = muda; i < MAXB; i += 4)
            if (bf[i] && bk[i] == FEK_PIXEL) dirige(i, (u8)bt[i], fps_v);
    }
    if (phase_t < 50) return;
    if (!(phase_t % (dificil ? 9 : 12))) {      /* a espiral feita sem deltaTime */
        giro += 13;
        for (i = 0; i < 2; ++i) {
            s = giro + (i << 7);
            fire1(boss_px, boss_py + 8, s, fps_v, FEK_PIXEL, 0);
            if (sp_ret != 0xFFFF) bt[sp_ret] = s;
        }
        if (!(phase_t & 1)) play(SFX_TOQUE, 1);
    }
    if (!(phase_t % 150)) {                     /* a parede azul tem deltaTime: sempre no mesmo passo */
        s = (u8)sorteia(8);
        for (i = 0, x = 16; i < 10; ++i, x += 25)
            if (i != s && i != s + 1) solta(x, 84, 0, 13, FEK_RELOGIO, 0);
        play(SFX_DISPARO_A, 1);
    }
}

/* ================================================================== 6: o save */
static s16 di_x, di_y;                          /* o disquete, em 12.4 */
static u16 salva;
static u8 di_on, di_foge;

static void salva_ja(void) {
    salva = nota;
    di_on = 1;
    di_x = boss_px << 4;
    di_y = (boss_py + 24) << 4;
    ps_reset();
    ps_add("QUICK SAVE: ");
    fmt_nota(salva);
    ps_add(nbuf);
    placar(3, 2);
    play(SFX_EXPLICOU, 3);
}

static void quick_save(void) {
    u8 p, v;
    s16 x, y, dx, dy;
    if (phase_t == 70 || (!di_on && phase_t > 70 && !--espera)) { salva_ja(); espera = 0; }
    if (di_on) {
        di_foge = salva > nota;                 /* vale mais que a de agora: foge */
        x = di_x >> 4;
        y = di_y >> 4;
        p = nearest_player(x, y);
        dx = ppx(p) - x;
        dy = ppy(p) - y;
        v = dificil ? 17 : 14;
        if (di_foge) {                          /* foge devagar, e escorrega pelas bordas */
            v = 15;
            if (dx < 72 && dx > -72 && dy < 72 && dy > -72) {
                di_x += dx > 0 ? -(s16)v : v;
                di_y += dy > 0 ? -(s16)v : v;
            }
        } else if (phase_t & 3) {
            if (dx > 2) di_x += v; else if (dx < -2) di_x -= v;
            if (dy > 2) di_y += v; else if (dy < -2) di_y -= v;
        }
        if (di_x < (16 << 4)) di_x = 16 << 4;
        if (di_x > (240 << 4)) di_x = 240 << 4;
        if (di_y < (88 << 4)) di_y = 88 << 4;
        if (di_y > (206 << 4)) di_y = 206 << 4;
        if (!di_foge) perigo(0, x - 16, y - 16, x + 16, y + 16); else faixas_zera();
        if (encosta(x, y, 11)) {                /* o quick load: a nota volta a ser a do disquete */
            nota = salva;
            nota_ant = nota;
            hud_dirty = 1;
            di_on = 0;
            faixas_zera();
            espera = 150;
            flash_r = flash_g = 9;
            ps_reset();
            ps_add("QUICK LOAD: ");
            fmt_nota(nota);
            ps_add(nbuf);
            placar(3, di_foge ? 5 : 4);
            play(di_foge ? SFX_PONTO_EXTRA : SFX_DANO, 2);
        } else if (!(phase_t % 420)) {          /* salvou por cima */
            salva_ja();
        }
    }
    if (phase_t < 50) return;
    if (!(phase_t % (dificil ? 70 : 90))) {
        ring(boss_px, boss_py + 8, dificil ? 14 : 11, (u8)rnd(), 15, FEK_PLASMA, 0);
        boss_sound();
    }
    if (!(phase_t % 110)) pergunta(3, 11, 21, FEK_GLITCH);
}

/* ================================================================== 7: os poderes */
#define NPOD 5
static const char* const pod_nome[NPOD] = { "ESCUDO", "CAFÉ", "EXTRA", "NOTA", "CORRE" };
static u8 po_q[3], po_prof[2];
static u16 po_t, prof_esc, prof_duplo;
static s16 po_y;

static s16 po_x(u8 i) { return 56 + (s16)i * 72; }

static void poder_do_aluno(u8 k, u8 p) {
    switch (k) {
    case 0: pshield[p] = 300; break;
    case 1: p_elixir[p] = 260; break;
    case 2:
        if (extra[p] < 5) ++extra[p];
        putch(p ? 31 - extra[p] : extra[p], 26, p ? 3 : 2, CH_STAR);
        break;
    case 3: add_nota(400); nota_ant = nota; break;
    default: kill_bullets(); break;
    }
}

static void poder_do_prof(u8 k) {
    u8 p;
    switch (k) {
    case 0: prof_esc = 240; break;
    case 1: prof_duplo = 260; break;
    case 2: ring(boss_px, boss_py + 8, dificil ? 26 : 20, 5, 13, FEK_PLASMA, 0); break;
    case 3: for (p = 0; p < 5; ++p) solta(28 + (s16)p * 50, 84, 0, 16, FEK_PODERX, F_BIG); break;
    default: for (p = 0; p < nplayers; ++p) p_slow[p] = 200; break;
    }
}

static void poderes(void) {
    u8 i, p;
    if (prof_esc) { --prof_esc; blindado(); }
    if (prof_duplo) --prof_duplo;
    if (phase_t < 40) return;
    if (modo == 0) {                            /* sorteia tres diferentes */
        po_q[0] = (u8)sorteia(NPOD);
        po_q[1] = (po_q[0] + 1 + (u8)(rnd() & 1)) % NPOD;
        po_q[2] = (po_q[1] + 1 + (u8)(rnd() & 1)) % NPOD;
        if (po_q[2] == po_q[0]) po_q[2] = (po_q[2] + 1) % NPOD;
        ps_reset();
        for (i = 0; i < 3; ++i) { ps_ch('1' + i); ps_ch(' '); ps_add(pod_nome[po_q[i]]); ps_add("  "); }
        placar(3, 1);
        modo = 1;
        po_y = 84;
    } else if (modo == 1) {                     /* descem devagar; o primeiro toque escolhe */
        if (!(phase_t & 3)) ++po_y;
        for (i = 0; i < 3; ++i) {
            p = encosta(po_x(i), po_y, 14);
            if (p) break;
        }
        if (i < 3 || po_y > 216) {
            ps_reset();
            if (i < 3) { ps_add("você: "); ps_add(pod_nome[po_q[i]]); poder_do_aluno(po_q[i], p - 1); play(SFX_PONTO_EXTRA, 3); }
            else ps_add("você: nada");
            ps_add("  ele: ");
            for (p = 0, po_t = 0; p < 3; ++p)
                if (p != i && po_t < 2) { ps_add(pod_nome[po_q[p]]); ps_ch(' '); po_prof[(u8)po_t++] = po_q[p]; }
            placar(3, i < 3 ? 5 : 4);
            modo = 2;
            po_t = 0;
        }
    } else {
        ++po_t;
        if (po_t == 50) poder_do_prof(po_prof[0]);
        if (po_t == 130) poder_do_prof(po_prof[1]);
        if (po_t == 300) modo = 0;
    }
    if (!(phase_t % (dificil ? 60 : 78))) pergunta(prof_duplo ? 6 : 3, prof_duplo ? 8 : 14, 18, FEK_GLITCH);
    if (prof_duplo && !(phase_t % 45)) ring(boss_px, boss_py + 8, 9, (u8)rnd(), 15, FEK_PLASMA, 0);
}

/* ================================================================== os creditos */
static const char* const creditos[] = {
    "UMA PARÓDIA DA VIDA ACADÊMICA", "", "PROGRAMAÇÃO", "NATHAN LOPES", "", "ARTE FEITA NO ASEPRITE", "",
    "CARTUCHO EM C E ASSEMBLY", "", "COMEÇOU NA INF 216", "", "ELENCO", "OS PROFESSORES DO DPI", "",
    "BUGS CONHECIDOS: NENHUM", "", "", "OBRIGADO POR JOGAR"
};
#define NCRED 18
#define CR_ALTO 9
#define CR_BAIXO 25
static u8 cr_n, acesas;

static void sobe_creditos(void) {
    u8 y;
    /* sobe uma linha; a de baixo e a proxima frase */
    /* o memcpy do cc65 copia de baixo para cima: serve, com o destino antes da origem */
    memcpy(&bg3_map[CR_ALTO << 5], &bg3_map[(CR_ALTO + 1) << 5], (CR_BAIXO - CR_ALTO) << 6);
    clear_row(CR_BAIXO);
    for (y = CR_ALTO; y < CR_BAIXO; ++y) bg3_dirty[y] = 1;
    if (cr_n < NCRED) txtc(CR_BAIXO, cr_n == NCRED - 1 ? 1 : 6, creditos[cr_n]);
    ++cr_n;
}

static void letras(void) {
    u8 i, n = 0;
    u16 k, v;
    boss_px = 236;                              /* ele fica de lado e assiste */
    if (blindado()) play(SFX_TOQUE, 2);
    if (phase_t > 60 && cr_n < NCRED + 6 && !(phase_t % 26)) sobe_creditos();
    for (i = 0; i < MAXS; ++i) {
        if (!sa[i]) continue;
        k = ((u16)(sy[i] >> 7) << 5) + (u16)(sx[i] >> 7);
        if (k >= ((CR_BAIXO + 1) << 5) || k < (CR_ALTO << 5)) continue;
        v = bg3_map[k];
        if (!(v & 0xFF) || (v & 0x1C00) != (6 << 10)) continue;
        bg3_map[k] = (v & 0xE3FF) | (1 << 10);  /* acendeu: dourada */
        bg3_dirty[(u8)(k >> 5)] = 1;
        sa[i] = 0;
        ++n;
    }
    if (!n) return;
    acesas += n;
    add_nota(6 * n);
    nota_ant = nota;
    play(SFX_TOQUE, 2);
    ps_reset(); ps_add("letras acesas: "); ps_num(acesas);
    placar(3, 1);
}

/* ================================================================== as entradas */
void ferreira_begin(void) {
    fases_n = 8;
    if (sem_final) {                            /* depois das sete, a prova continua em fasefinal.c */
        fases_n = 12;
        fase_quadros = 900;
    }
    tem_exame = 0;
    nota_ant = nota;
}

void ferreira_phase(void) {
    u8 i, k;
    quadro_limpo();
    for (i = CR_ALTO; i <= CR_BAIXO; ++i) clear_row(i);
    bg2_vofs = bg2_hofs = 0xFFFF;
    bg1_hofs = 0;
    t2_on = 0;
    espera = 60;
    passo = modo = 0;
    prof_esc = prof_duplo = 0;
    play(SFX_DISPARO_B, 1);
    switch (phase) {
    case 0: ba_est = 0; break;
    case 1: cam_x = cam_y = 0; inverte = 0; opcao(); break;
    case 2:
        grav = g_t = 0;
        pulo_h[0] = pulo_h[1] = 80 << 4;
        pulo_v[0] = pulo_v[1] = 0;
        chao();
        break;
    case 3:
        co_n = 5;
        for (k = 0; k < NCOB; ++k) {
            co_i[k] = 0;
            co_d[k] = k ? 2 : 0;
            for (i = 0; i < 16; ++i) { co_x[(k << 4) + i] = k ? 30 : 1; co_y[(k << 4) + i] = k ? 24 : 12; }
        }
        diz("fogoAmigo = true", 1);
        break;
    case 4: fps = fps_t = muda = 0; ajusta_fps(60); break;
    case 5: di_on = 0; break;
    case 7: cr_n = acesas = 0; break;
    }
}

void ferreira_update(void) {
    u16 d;
    /* sete provas em vez de tres: cada acerto paga 9/16 do de sempre (kFatorDoGanho) */
    if (nota > nota_ant) {
        d = nota - nota_ant;
        if (d < 400) nota -= (d * 7) >> 4;
        hud_dirty = 1;
    }
    /* o glitch que abre cada prova */
    if (phase_t < 24) bg1_hofs = (rnd() & 15) - 8;
    else if (phase_t == 24) bg1_hofs = 0;
    if (phase == 7) balanca(1, 56);
    else if (phase != 1) passeia(phase == 2 ? 180 : 130, 56);
    switch (phase) {
    case 0: barra(); break;
    case 1: camera(); break;
    case 2: fisica(); break;
    case 3: fogo_amigo(); break;
    case 4: sem_delta(); break;
    case 5: quick_save(); break;
    case 6: poderes(); break;
    default: letras(); break;
    }
    /* a prova limpa paga 3/7 do de sempre: as sete somam o das tres fases de um professor */
    if (phase_t == fase_quadros - 1 && !phase_hit) {
        phase_hit = 1;
        if (phase < 7) { add_nota(514); message("prova sem um arranhão!", 1); }
    }
    nota_ant = nota;
}

void ferreira_draw(void) {
    u8 i, c, k;
    switch (phase) {
    case 1:
        if (inverte) {
            for (i = 0; i < 4; ++i) spr(boss_px - 16 + ((s16)i << 3), boss_py + 30, i < chave ? K_BLOCO : K_XIS, 0);
        }
        break;
    case 3:
        if (phase_t < 90) break;
        for (c = 0; c < NCOB; ++c)
            for (i = 0; i < co_n; ++i) {
                k = (c << 4) + ((co_i[c] - i) & 15);
                spr((s16)co_x[k] << 3, (s16)co_y[k] << 3, i ? K_BOLA_VERDE : K_BOLA_AMARELA, 0);
            }
        break;
    case 5:
        if (di_on) spr((di_x >> 4) - 8, (di_y >> 4) - 8, di_foge ? FEK_DISCOF : salva == nota ? FEK_DISCO : FEK_DISCOP, 1);
        break;
    case 6:
        if (modo == 1)
            for (i = 0; i < 3; ++i) {
                spr(po_x(i) - 8, po_y - 8, FEK_PODER, 1);
                spr(po_x(i) - 4, po_y - 18, NUM(i + 1), 0);
            }
        if (prof_esc)
            for (i = 0; i < 6; ++i)
                spr(boss_px - 4 + cosm((u8)(boss_t * 3 + i * 43), 26), boss_py - 4 + sinm((u8)(boss_t * 3 + i * 43), 26), TA(T_ESCUDO, A_ESCUDO), 0);
        break;
    }
}

void ferreira_event(void) {
    if (evc_t == EV_T2HIT && inverte) {
        play(SFX_TOQUE, 2);
        if (--chave) return;
        inverte = 0;
        t2_on = 0;
        opcao();
        play(SFX_EXPLICOU, 3);
    }
}

void ferreira_end(void) {
    quadro_limpo();
    bg2_vofs = bg2_hofs = 0xFFFF;
    bg1_hofs = 0;
}
