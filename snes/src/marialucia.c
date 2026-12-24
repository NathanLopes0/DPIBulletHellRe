/*
 * A professora Maria Lucia, INF 221 - Engenharia de Software.
 *
 * Fase 1 (Attacks/Cascata.h): o modelo cascata, cinco caixas em escada. Da caixa da vez cai o que ela
 *   produz; a mudanca de escopo desce caixa por caixa e custa 1, 2, 3, 5 e 8 tiros.
 * Fase 2 (Attacks/Scrum.h): o quadro. A cada daily as historias andam uma coluna; na FAZENDO atiram, e
 *   o que esta FEITO e entregue: cai no campo do aluno.
 * Fase 3: os padroes: o Observer (Attacks/Observer.h), os olhos que avisam quando o aluno muda de rumo,
 *   e o Decorator (Attacks/Decorator.h), a bala que ganha camadas e que o aluno desembrulha a tiros.
 * Exame (Attacks/BalaDePrata.h): o lobisomem persegue, e as balas de prata so o fazem crescer.
 */
#pragma static-locals(on)
#pragma code-name("MARIALUCIACODE")
#pragma rodata-name("MARIALUCIARO")
#pragma bss-name("MARIALUCIABSS")

#include "game.h"
#include "prof.h"

static u8 espera, passo;

/* os pontos: 1, 2, 3, 5 e 8 */
static const u8 pontos[5] = { 1, 2, 3, 5, 8 };
static const u16 cartao[5] = { MLK_P1, MLK_P2, MLK_P3, MLK_P5, MLK_P8 };

/* ================================================================== a cascata */
static const u8 cx_x[5] = { 1, 7, 13, 19, 25 };
static const char* const cx_nome[5] = { "REQ.", "PROJ", "IMPL", "TEST", "MANU" };
static const char* const et_nome[5] = { "requisitos", "projeto", "implementação", "testes", "manutenção" };
static const u16 cx_faz[5] = { MLK_NOTA, MLK_CLASSE, MLK_CODIGO, MLK_BUG, MLK_AVISO };
static const u8 cx_cada[5] = { 24, 20, 17, 15, 12 };
static const u8 cx_vel[5] = { 14, 18, 21, 25, 28 };
static u8 et, ped_s, ped_i, ped_t, lado;

static s16 cxm(u8 i) { return ((s16)cx_x[i] << 3) + 24; }
static s16 cxy(u8 i) { return 92 + ((s16)i << 3); }

static void caixa_da_etapa(u8 i) {
    bg2_caixa(cx_x[i], 10 + i, 6, 3, i == et ? PAL_AVISO : i < et ? PAL_CINZA : PAL_AZUL);
}

static void nome_da_caixa(u8 i) {
    txt(cx_x[i] + 1, 11 + i, i == et ? 1 : i < et ? 6 : 2, cx_nome[i]);
}

static void escopo(void) {
    u8 p;
    s16 x, y;
    if (ped_s == 255) {
        if (--ped_t) return;
        ped_i = 0;
        ped_s = solta(cxm(0), cxy(0), 0, 0, MLK_MANUAL, F_BIG | F_DESTR);
        ped_t = dificil ? 24 : 34;
        ps_reset(); ps_add("o cliente mudou de ideia"); placar(3, 4);
        play(SFX_SINAL, 3);
        return;
    }
    if (!(bf[ped_s] & F_ALIVE)) { ped_s = 255; ped_t = 90; return; }
    if (--ped_t) return;
    /* chegou a uma caixa: paga o custo dela */
    x = bx[ped_s] >> 4;
    y = by[ped_s] >> 4;
    p = pick_target();
    ps_reset(); ps_add("muda em "); ps_add(et_nome[ped_i]); ps_add(": custo "); ps_num(pontos[ped_i]);
    placar(3, ped_i > 2 ? 4 : 1);
    fan(x, y + 8, aim_at(x, y + 8, p), pontos[ped_i], 8, 19, K_BOLA_LARANJA, TGT(p));
    boss_sound();
    if (ped_i >= et) {                          /* na caixa da vez, estoura */
        bf[ped_s] = 0;
        ring(x, y, dificil ? 12 : 9, 6, 14, K_BOLA_VERMELHA, 0);
        ped_s = 255;
        ped_t = 110;
        return;
    }
    ++ped_i;
    bk[ped_s] = cartao[ped_i];
    bvx[ped_s] = 24;                            /* 48 pixels para o lado e 8 para baixo em 32 quadros */
    bvy[ped_s] = 4;
    ped_t = 32;
}

static void cascata(void) {
    u8 i;
    s16 x;
    i = (u8)(phase_t / 240);
    if (i > 4) i = 4;
    if (i != et) {
        lado = et;
        et = i;
        caixa_da_etapa(lado);
        nome_da_caixa(lado);
        caixa_da_etapa(et);
        nome_da_caixa(et);
        ps_reset(); ps_add(et_nome[et]); placar(4, 5);
        play(SFX_PECA, 1);
    }
    if (phase_t > 100 && !(phase_t & 15)) nome_da_caixa((u8)(phase_t >> 4) % 5);      /* o anuncio apaga */
    vai(cxm(et), 56);
    escopo();
    if (--espera) return;
    espera = cx_cada[et];
    if (dificil) espera -= 3;
    /* duas cortinas, uma de cada lado, e o vao no meio, embaixo da professora */
    x = 15 + (rnd() & 7);
    if (++passo & 1) x = -x;
    solta(cxm(et) + x, cxy(et) + 16, 0, cx_vel[et], cx_faz[et], F_BIG);
    if (!(passo & 7)) pergunta(3, 12, 18, K_BOLA_AZUL);
}

/* ================================================================== o Scrum */
#define NHIST 5
static u8 hi_s[NHIST], hi_p[NHIST], hi_n, sprint, daily;
static u16 sp_t;

static u8 falta(void) {
    u8 i, n = 0;
    for (i = 0; i < hi_n; ++i) if (hi_s[i] != 255) n += pontos[hi_p[i]];
    return n;
}

/* o burndown: uma barra por daily */
static void barra(u8 d) {
    u8 n = falta(), h;
    n = (u8)(n * (3 - d));
    h = (n + 8) / 9;
    if (h > 5) h = 5;
    if (h) bg2n(1 + d, 9 - h, h, 1, BG_CHEIO, PAL_VERDE);
    ps_reset(); ps_add("sprint "); ps_num(sprint); ps_add(d ? "  daily " : "  planning"); if (d) ps_num(d);
    ps_add("  faltam "); ps_num(n / 3);
    placar(3, 1);
}

static void quadro_scrum(void) {
    u8 i;
    for (i = 0; i < 3; ++i) bg2_caixa(1 + i * 10, 10, 10, 11, i == 1 ? PAL_AVISO : i ? PAL_VERDE : PAL_AZUL);
}

static void titulos(void) {
    txt(3, 11, 2, "A FAZER");
    txt(13, 11, 1, "FAZENDO");
    txt(24, 11, 5, "FEITO");
}

static void scrum(void) {
    u8 i, k, p;
    s16 x, y;
    if (phase_t == 100) titulos();
    ++sp_t;
    if (sp_t == 1) {
        if (sprint == 5) { ps_reset(); ps_add("retrospectiva"); placar(3, 5); sp_t = 0; if (!(phase_t & 31)) pergunta(5, 10, 18, K_BOLA_VERDE); return; }
        ++sprint;
        daily = 0;
        hi_n = 2 + ((sprint + 1) >> 1) + dificil;
        if (hi_n > NHIST) hi_n = NHIST;
        for (i = 0; i < NHIST; ++i) hi_s[i] = 255;
        bg2_ret(1, 4, 5, 5, 0, 0);
        return;
    }
    if (sp_t <= 1 + (u16)hi_n * 5) {            /* o planning: as historias caem na coluna */
        if ((sp_t - 2) % 5) return;
        i = (u8)((sp_t - 2) / 5);
        hi_p[i] = (u8)sorteia(5);
        hi_s[i] = solta(48, 104 + (s16)i * 13, 0, 0, cartao[hi_p[i]], F_BIG | F_DESTR);
        play(SFX_TOQUE, 1);
        return;
    }
    if (sp_t == 34) { barra(0); return; }
    if (sp_t == 44 || sp_t == 98 || sp_t == 152) {      /* a daily: uma coluna para a direita */
        ++daily;
        for (i = 0; i < hi_n; ++i) {
            k = hi_s[i];
            if (k == 255) continue;
            if (daily < 3) bvx[k] = 80;
            else { bvx[k] = -(s16)(rnd() & 31); bvy[k] = 20 + ((rnd() & 7) << 1); }
        }
        barra(daily);
        play(SFX_PECA, 1);
        return;
    }
    if (sp_t == 60 || sp_t == 114) {
        for (i = 0; i < hi_n; ++i) if (hi_s[i] != 255) bvx[hi_s[i]] = 0;
        return;
    }
    if (daily == 1 && sp_t > 62) {              /* na FAZENDO, a historia trabalha */
        i = (u8)(sp_t - 63);
        if (i & 7) return;
        i >>= 3;
        if (i >= hi_n || hi_s[i] == 255) return;
        x = 128;
        y = 104 + (s16)i * 13;
        p = pick_target();
        fan(x, y, aim_at(x, y, p), hi_p[i] + 1 + dificil, 11, 18, K_BOLA_AMARELA, TGT(p));
        boss_sound();
        return;
    }
    if (daily == 3) {                           /* a entrega estoura no chao */
        i = (u8)sp_t % NHIST;
        k = hi_s[i];
        if (i < hi_n && k != 255 && by[k] > 200 << 4) {
            x = bx[k] >> 4;
            fan(x, 204, 192, 3 + dificil, 30, 14, K_BOLA_VERDE, 0);
            bf[k] = 0;
            hi_s[i] = 255;
            play(SFX_TOQUE, 2);
        }
    }
    if (sp_t == 216) sp_t = 0;
}

/* a onda ou o aluno tiram historia do quadro */
static void confere_quadro(void) {
    u8 i = (u8)boss_t % NHIST;
    if (hi_s[i] != 255 && !(bf[hi_s[i]] & F_BIG)) hi_s[i] = 255;
}

/* ================================================================== o Observer */
static s16 antes_x[2];
static u8 rumo[2], avisa, avisa_t, consulta, pisca;

static void observer(void) {
    u8 p, d, i;
    s16 v, x;
    for (p = 0; p < nplayers; ++p) {
        v = px[p] - antes_x[p];
        antes_x[p] = px[p];
        if (!v) continue;
        d = v > 0 ? 1 : 2;
        if (d == rumo[p]) continue;
        rumo[p] = d;
        avisa = p + 1;
    }
    if (pisca) --pisca;
    if (avisa_t) --avisa_t;
    if (consulta < 250) ++consulta;
    if (avisa_t) return;
    if (avisa) {
        p = avisa - 1;
        ps_reset(); ps_add("notify(): "); ps_add(rumo[p] == 1 ? "foi à direita" : "foi à esquerda");
        placar(3, 1);
        d = dificil ? 4 : 3;
    } else if (consulta > 100) {
        p = pick_target();
        ps_reset(); ps_add("getState(): parado?"); placar(3, 7);
        d = 5;
    } else return;
    for (i = 0; i < 2; ++i) {
        x = i ? boss_px + 38 : boss_px - 38;
        fan(x, 72, aim_at(x, 72, p), d, 12, 19, i ? K_BOLA_CIANO : K_BOLA_AMARELA, TGT(p));
    }
    boss_sound();
    avisa = consulta = 0;
    avisa_t = dificil ? 30 : 40;
    pisca = 10;
}

/* ================================================================== o Decorator */
#define MAXDC 8
static u8 dc_s[MAXDC], dc_l[MAXDC], dc_t[MAXDC], dc_a[MAXDC];

static void composicao(u8 l) {
    clear_row(4);
    ps_reset();
    if (!l) { ps_add("new Bala()"); placar(3, 0); return; }
    if (l == 1) { ps_add("new Rápida(bala)"); placar(3, 1); return; }
    ps_add(l == 3 ? "new Teleguiada(new Dividida(" : "new Dividida(");
    placar(3, l == 3 ? 4 : 2);
    ps_reset();
    ps_add(l == 3 ? "new Rápida(bala)))" : "new Rápida(bala))");
    placar(4, l == 3 ? 4 : 2);
}

static u8 dc_novo(s16 x, s16 y, u8 ang, u8 l, u8 v) {
    u8 i;
    for (i = 0; i < MAXDC; ++i) {
        if (dc_s[i] != 255) continue;
        fire1(x, y, ang, v, MLK_CODIGO, F_BIG | F_DESTR);
        if (sp_ret == 0xFFFF) return 255;
        dc_s[i] = (u8)sp_ret;
        bt[sp_ret] = ang;
        dc_a[i] = ang;
        dc_l[i] = l;
        dc_t[i] = dificil ? 30 : 40;
        return i;
    }
    return 255;
}

static void decorator(void) {
    u8 i, k;
    for (i = (u8)boss_t & 1; i < MAXDC; i += 2) {
        k = dc_s[i];
        if (k == 255) continue;
        if (!(bf[k] & F_BIG)) { dc_s[i] = 255; continue; }
        if (dc_l[i] == 3) {                     /* a teleguiada vira por um tempo; depois, reta */
            if (dc_t[i] && !(--dc_t[i] & 1)) persegue(k, 4, 20);
            continue;
        }
        dc_t[i] -= 2;
        if (dc_t[i] > 1) continue;
        ++dc_l[i];
        dc_t[i] = dificil ? 30 : 40;
        composicao(dc_l[i]);
        play(SFX_TOQUE, 1);
        if (dc_l[i] == 1) dirige(k, dc_a[i], 20);
        else if (dc_l[i] == 2) {
            dc_a[i] += 12;
            dirige(k, dc_a[i], 20);
            bt[k] = dc_a[i];
            dc_novo(bx[k] >> 4, by[k] >> 4, dc_a[i] - 24, 2, 20);
        } else dc_t[i] = 70;
    }
    if (--espera) return;
    espera = dificil ? 62 : 80;
    ++passo;
    if (passo & 1) dc_novo(boss_px + 40, 70, 36, 0, 12);
    else dc_novo(boss_px - 40, 70, 92, 0, 12);
    composicao(0);
    if (!(passo & 1)) pergunta(3, 13, 18, K_BOLA_BRANCA);
}

/* ================================================================== o lobisomem */
#define MAXBP 3
static const char* const promessa[6] = { "IA", "Low-code", "Agile", "Microsserviços", "Blockchain", "Reescrever" };
static s16 lo_x, lo_y, lo_vx, lo_vy;
static u8 lo_v, lo_n, lo_some, lo_uiva, bp_s[MAXBP], bp_t[MAXBP], pr;

static void lobisomem(void) {
    u8 i, k, a;
    s16 x, y, dx, dy;
    x = lo_x >> 4;
    y = lo_y >> 4;
    if (wave_r && !lo_some) {                   /* o Ponto Extra o espanta; a complexidade volta */
        lo_some = 110;
        fa_on[0] = 0;
    }
    if (lo_some) {
        if (!--lo_some) { lo_x = boss_px << 4; lo_y = 92 << 4; }
    } else {
        if (lo_uiva) {
            if (--lo_uiva == 12) {
                ring(x, y, 8 + lo_n, (u8)rnd(), 15, K_BOLA_ROXA, 0);
                play(SFX_DISPARO_B, 1);
            }
        } else {
            if (!(boss_t & 7)) {
                a = aim_at(x, y, nearest_player(x, y));
                lo_vx = cosm(a, lo_v);
                lo_vy = sinm(a, lo_v);
            }
            lo_x += lo_vx;
            lo_y += lo_vy;
            if (!(phase_t % 200)) { lo_uiva = 36; ps_reset(); ps_add("Auuuu!"); placar(4, 7); }
        }
        golpe(x - 11, y - 11, x + 11, y + 11);
        if (boss_t & 1) come_tiros(x - 12, y - 12, x + 12, y + 14);
        /* o bot dos testes ve o lobo como uma faixa */
        fa_x[0] = (u8)((x - 12) >> 3); fa_y[0] = (u8)((y - 12) >> 3);
        fa_w[0] = fa_h[0] = 4;
        fa_on[0] = 1; fa_av[0] = 0;
    }
    /* as balas de prata */
    i = (u8)boss_t & 3;
    if (i < MAXBP && bp_s[i] != 255) {
        k = bp_s[i];
        if (!(bf[k] & F_BIG)) bp_s[i] = 255;
        else {
            if (bp_t[i]) { --bp_t[i]; persegue(k, 5, 19); }
            if (!lo_some) {
                dx = (bx[k] >> 4) - x;
                dy = (by[k] >> 4) - y;
                if (dx > -18 && dx < 18 && dy > -18 && dy < 18) {
                    bf[k] = 0;
                    bp_s[i] = 255;
                    if (lo_n < 6) { ++lo_n; ++lo_v; }
                    ps_reset(); ps_add("Não há bala de prata: cresceu!"); placar(4, 4);
                    ring(x, y, dificil ? 9 : 7, (u8)rnd(), 16, K_BOLA_VERDE, 0);
                    play(SFX_PECA, 2);
                }
            }
        }
    }
    if (--espera) return;
    espera = dificil ? 76 : 96;
    for (i = 0; i < MAXBP; ++i) {
        if (bp_s[i] != 255) continue;
        pr = (pr + 1) % 6;
        ps_reset(); ps_add(promessa[pr]); ps_add(": a bala de prata!"); placar(3, 1);
        k = pick_target();
        a = aim_at(boss_px, boss_py + 10, k) + ((passo++ & 1) ? 24 : 232);
        fire1(boss_px, boss_py + 10, a, 19, MLK_BALA, F_BIG | F_DESTR | TGT(k));
        if (sp_ret == 0xFFFF) return;
        bp_s[i] = (u8)sp_ret;
        bt[sp_ret] = a;
        bp_t[i] = 32;
        boss_sound();
        return;
    }
}

/* ================================================================== as entradas */
void marialucia_begin(void) {
    pr = (u8)sorteia(6);
}

void marialucia_phase(void) {
    u8 i;
    quadro_limpo();
    for (i = 10; i < 17; ++i) if (i != 12 && i != 13) clear_row(i);
    espera = 50;
    passo = 0;
    switch (phase) {
    case 0:
        et = 0;
        ped_s = 255;
        ped_t = 70;
        for (i = 0; i < 5; ++i) caixa_da_etapa(i);
        nome_da_caixa(0);
        break;
    case 1:
        for (i = 0; i < NHIST; ++i) hi_s[i] = 255;
        hi_n = sprint = daily = 0;
        sp_t = 0;
        quadro_scrum();
        titulos();
        break;
    case 2:
        for (i = 0; i < 2; ++i) { antes_x[i] = px[i]; rumo[i] = 0; }
        for (i = 0; i < MAXDC; ++i) dc_s[i] = 255;
        avisa = avisa_t = consulta = pisca = 0;
        break;
    default:
        for (i = 0; i < MAXBP; ++i) bp_s[i] = 255;
        lo_x = (boss_px < 128 ? 220 : 36) << 4;
        lo_y = 88 << 4;
        lo_v = dificil ? 9 : 7;
        lo_n = lo_some = lo_uiva = 0;
        lo_vx = lo_vy = 0;
        break;
    }
}

void marialucia_update(void) {
    if (phase) passeia(150, 56); else anda(2);
    if (phase_t < 40) return;
    switch (phase) {
    case 0: cascata(); break;
    case 1:
        scrum();
        confere_quadro();
        if (!(phase_t % 90)) pergunta(3, 12, 17, K_BOLA_BRANCA);
        break;
    case 2:
        if (phase_t < 560) {
            observer();
            if (!(phase_t % 120)) pergunta(3, 16, 16, K_BOLA_BRANCA);
        } else if (phase_t == 560) {
            message("Decorator: tire as camadas!", 1);
            espera = 30;
            passo = 0;
        } else decorator();
        break;
    default: lobisomem(); break;
    }
}

void marialucia_draw(void) {
    u8 i, k;
    s16 x, y;
    switch (phase) {
    case 2:
        if (phase_t < 560) {
            y = pisca ? 62 : 64;
            spr(boss_px - 46, y, MLK_OLHO, 1);
            spr(boss_px + 30, y, MLK_OLHO, 1);
            break;
        }
        for (i = 0; i < MAXDC; ++i) {           /* as camadas, em volta da bala */
            k = dc_s[i];
            if (k == 255 || !dc_l[i] || !(bf[k] & F_ALIVE)) continue;
            x = (bx[k] >> 4) - 4;
            y = (by[k] >> 4) - 4;
            spr(x - 10, y, K_BOLA_AMARELA, 0);
            if (dc_l[i] > 1) spr(x + 10, y, K_BOLA_AZUL, 0);
            if (dc_l[i] > 2) spr(x, y - 11, K_BOLA_VERMELHA, 0);
        }
        break;
    case 3:
        if (lo_some && (lo_some > 30 || (lo_some & 4))) break;
        spr32((lo_x >> 4) - 16, (lo_y >> 4) - 16 - (lo_uiva ? 2 : 0), (boss_t & 16) ? MLK_LOBO0 : MLK_LOBO1);
        break;
    }
}

void marialucia_event(void) {
    u8 i, k = (u8)evc_b;
    if (evc_t != EV_DESTR) return;
    if (phase == 0 && k == ped_s) {
        ped_s = 255;
        ped_t = 80;
        ps_reset(); ps_add(ped_i < 2 ? "cancelado cedo: saiu barato" : "cancelado tarde: saiu caro");
        placar(3, 5);
        return;
    }
    if (phase == 1) {
        for (i = 0; i < NHIST; ++i) if (hi_s[i] == k) hi_s[i] = 255;
        return;
    }
    if (phase == 2) {
        for (i = 0; i < MAXDC; ++i) {
            if (dc_s[i] != k) continue;
            if (!dc_l[i]) { dc_s[i] = 255; return; }
            /* o tiro tira o decorador de fora; a bala continua sem ele */
            --dc_l[i];
            bf[k] = F_ALIVE | F_BIG | F_DESTR;
            dc_a[i] = (u8)bt[k];
            dirige(k, dc_a[i], dc_l[i] ? 20 : 12);
            dc_t[i] = 50;
            evc_used = 1;
            add_nota(nplayers == 1 ? 24 : 12);
            composicao(dc_l[i]);
            play(SFX_TOQUE, 2);
            return;
        }
        return;
    }
    if (phase == 3) {
        for (i = 0; i < MAXBP; ++i) if (bp_s[i] == k) {
            bp_s[i] = 255;
            ps_reset(); ps_add(promessa[pr]); ps_add(": reprovou no teste"); placar(4, 5);
        }
    }
}

void marialucia_end(void) {
    u8 i;
    quadro_limpo();
    for (i = 10; i < 17; ++i) clear_row(i);
}
