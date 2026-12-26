/*
 * O professor Daniel, INF 425 - Ciencia de Dados.
 *
 * Todo dado e um monstrinho de fogo, agua ou planta, e o aluno tem um tipo (Attacks/Tipos.h): o tiro
 *   do tipo dele passa, o do tipo que ele vence ele absorve, e o do que vence o dele machuca. Fogo
 *   vence planta, planta vence agua, agua vence fogo.
 * Fase 1 (Attacks/Ecossistema.h): a escolha do monstrinho e a coleta dos dados.
 * Fase 2 (Attacks/Agrupamento.h): as k-medias, com a maioria do grupo e os outliers.
 * Fase 3 (Attacks/Sobreajuste.h): o overfitting. A mira do modelo segue para onde o aluno vai, trava, e
 *   as esferas atiram nela: quem muda o caminho o faz errar, e elas abrem.
 * Da fase 2 em diante, tres esferas do tipo que vence o do aluno giram em volta do professor e atiram;
 *   o dano nelas se guarda, e a quebrada nao volta.
 * Exame (Attacks/Confusao.h): a matriz de confusao, corrigida a tiro.
 */
#pragma static-locals(on)
#pragma code-name("DANIELCODE")
#pragma rodata-name("DANIELRO")
#pragma bss-name("DANIELBSS")

#include "game.h"
#include "prof.h"

static u8 espera, passo;

/* ================================================================== os tipos */
#define SEM_TIPO 3
static const u8 gr_t[3] = { DNT_FOGO, DNT_AGUA, DNT_PLANTA };
static const u8 pq_t[3] = { DNT_PFOGO, DNT_PAGUA, DNT_PPLANTA };
static const u8 ce_t[3] = { DNT_CFOGO, DNT_CAGUA, DNT_CPLANTA };
static const u8 nu_t[3] = { DNT_NFOGO, DNT_NAGUA, DNT_NPLANTA };
static const char* const nome[3] = { "fogo", "água", "planta" };
static const u8 vence[3] = { 2, 0, 1 };         /* fogo vence planta, agua vence fogo... */
static const u8 cor_t[3] = { 3, 2, 5 };         /* a cor do texto de cada um */
static u8 tipo[2], anel[2];                     /* o tipo do aluno e o anel que o escolhe */

#define GRANDE(t) TA(gr_t[t], DNA_FOGO)
#define PEQUENO(t) TA(pq_t[t], DNA_PFOGO)

static u8 um_tipo(void) { return (u8)sorteia(3); }

/* a legenda do aluno, na ultima linha */
static void legenda(void) {
    ps_reset();
    if (nplayers == 1) {
        ps_add("você: "); ps_add(nome[tipo[0]]); ps_add("  absorve: "); ps_add(nome[vence[tipo[0]]]);
        placar(27, cor_t[tipo[0]]);
    } else {
        ps_add("1: "); ps_add(nome[tipo[0]]); ps_add("  2: "); ps_add(nome[tipo[1]]);
        placar(27, 0);
    }
}

/* ================================================================== a escolha e a coleta */
#define XESC(i) (48 + (s16)(i) * 80)
#define YESC 150

static void escolhe(u8 p, u8 t) {
    tipo[p] = t;
    fx_add(FX_SPARK, ppx(p), ppy(p) - 10, TA(T_BRILHO, A_BRILHO), 20);
    play(SFX_PECA, 2);
    legenda();
}

/* devolve 1 enquanto alguem ainda escolhe */
static u8 escolha(void) {
    u8 p, i, falta = 0;
    s16 x, y;
    for (p = 0; p < nplayers; ++p) {
        if (tipo[p] != SEM_TIPO) continue;
        falta = 1;
        y = ppy(p) - YESC;
        if (y < 0) y = -y;
        for (i = 0; i < 3; ++i) {
            x = ppx(p) - XESC(i);
            if (x < 0) x = -x;
            if (x < 16 && y < 20) break;
        }
        if (i == 3) anel[p] = 0;
        else if (++anel[p] > 45) escolhe(p, i);
        if (phase_t > 330 && tipo[p] == SEM_TIPO) {     /* demorou: o mais perto */
            x = ppx(p);
            escolhe(p, x < 88 ? 0 : x < 168 ? 1 : 2);
        }
    }
    if (!falta) return 0;
    if (!(phase_t & 63)) {
        ps_reset();
        ps_add("fique em cima de um deles");
        placar(3, phase_t & 64 ? 1 : 0);
    }
    return 1;
}

static void coleta(void) {
    u8 i, p, t;
    if (--espera) return;
    p = pick_target();
    ps_reset();
    switch (passo++ & 3) {
    case 0:                                     /* uma linha do csv: um leque de tipos misturados */
    case 2:
        t = um_tipo();
        ps_add("df.append("); ps_add(nome[t]); ps_ch(')');
        for (i = 0; i < 5; ++i)
            fire1(boss_px, boss_py + 10, aim_at(boss_px, boss_py + 10, p) + (i << 4) - 32, 17,
                  GRANDE(i == 2 ? t : um_tipo()), F_BIG | TGT(p));
        espera = 46;
        break;
    case 1:                                     /* a chuva do sample(8) */
        ps_add("df.sample(8)");
        t = (u8)rnd() & 15;
        for (i = 0; i < (dificil ? 10 : 8); ++i)
            solta(t + (i << 5), 70 + ((i & 1) << 3), 0, 14 + ((i & 3) << 1), GRANDE(um_tipo()), F_BIG);
        espera = 60;
        break;
    default:                                    /* o dado que falta: NaN, que machuca todo mundo */
        ps_add("df.dropna()  ? = NaN");
        for (i = 0; i < 3; ++i)
            fire1(boss_px, boss_py + 10, aim_at(boss_px, boss_py + 10, p) + (i * 26) - 26, 14,
                  TA(DNT_INTERROGA, DNA_INTERROGA), F_BIG | F_DESTR | TGT(p));
        ring(boss_px, boss_py + 10, 10, (u8)rnd(), 13, PEQUENO(um_tipo()), 0);
        espera = 58;
        break;
    }
    placar(3, 6);
    boss_sound();
}

/* ================================================================== as k-medias */
#define NPT 9
static u8 pt_x[NPT], pt_y[NPT], pt_t[NPT], pt_g[NPT];
static u8 ce_x[3], ce_y[3], ce_tx[3], ce_ty[3], ce_ti[3], km_e, km_i, km_n, km_mudou;
static u8 ou_on, ou_x, ou_y, ou_v, vez;
static const u8 pt_f[NPT] = { 0, 1, 2, 1, 2, 0, 2, 0, 1 };

static void pontos_novos(void) {
    u8 i, k;
    static const u8 gx[3] = { 44, 128, 208 }, gy[3] = { 116, 168, 116 };
    for (i = 0; i < NPT; ++i) {
        k = i % 3;
        pt_x[i] = gx[k] - 28 + (u8)(rnd() & 31) + (u8)(rnd() & 15);
        pt_y[i] = gy[k] - 24 + (u8)(rnd() & 31) + (u8)(rnd() & 15);
        pt_t[i] = (rnd() & 3) ? k : um_tipo();
        pt_g[i] = 3;
    }
    for (k = 0; k < 3; ++k) {
        ce_x[k] = ce_tx[k] = 40 + (rnd() & 127) + (rnd() & 31);
        ce_y[k] = ce_ty[k] = 92 + (rnd() & 63);
        ce_ti[k] = k;
    }
    km_e = km_i = km_n = km_mudou = 0;
}

static u16 longe(u8 i, u8 k) {
    u8 a, b;
    a = pt_x[i]; b = ce_x[k];
    a = a > b ? a - b : b - a;
    b = pt_y[i];
    b = b > ce_y[k] ? b - ce_y[k] : ce_y[k] - b;
    return (u16)a + b;
}

static void kmedias(void) {
    u8 i, k, n, g;
    u16 d, m, a, b;
    static u8 conta[3];
    /* o outlier leva tiro: e o segundo alvo */
    if (ou_on) {
        t2x = (s16)ou_x << 4; t2y = (s16)ou_y << 4;
    }
    t2_on = ou_on;
    switch (km_e) {
    case 0:                                     /* a atribuicao: tres pontos por quadro */
        for (n = 0; n < 3; ++n, ++km_i) {
            if (km_i == NPT) break;
            m = 999; g = 0;
            for (k = 0; k < 3; ++k) {
                d = longe(km_i, k);
                if (d < m) { m = d; g = k; }
            }
            if (pt_g[km_i] != g) { pt_g[km_i] = g; km_mudou = 1; }
        }
        if (km_i < NPT) return;
        ++km_n;
        ps_reset();
        ps_add("iteração "); ps_num(km_n); ps_add(": atribui");
        placar(3, 1);
        play(SFX_TOQUE, 1);
        km_e = 1; km_i = 0;
        espera = phase_t > 1000 ? 26 : 38;
        return;
    case 1:
        if (--espera) return;
        km_e = 2;
        return;
    case 2:                                     /* a atualizacao: uma media por quadro */
        a = b = 0; n = 0;
        conta[0] = conta[1] = conta[2] = 0;
        for (i = 0; i < NPT; ++i) {
            if (pt_g[i] != km_i) continue;
            a += pt_x[i]; b += pt_y[i]; ++n;
            ++conta[pt_t[i]];
        }
        if (ou_on && km_i == ou_on - 1) {        /* o outlier pesa por tres */
            a += (u16)ou_x * 3; b += (u16)ou_y * 3; n += 3;
        }
        if (n) {
            ce_tx[km_i] = (u8)(a / n);
            ce_ty[km_i] = (u8)(b / n);
            g = 0;
            if (conta[1] > conta[0]) g = 1;
            if (conta[2] > conta[g]) g = 2;
            ce_ti[km_i] = g;
        }
        if (++km_i < 3) return;
        km_i = 0;
        km_e = 3;
        espera = 34;
        return;
    case 3:                                     /* os centroides deslizam */
        for (k = 0; k < 3; ++k) {
            if (ce_x[k] + 1 < ce_tx[k]) ce_x[k] += 2; else if (ce_x[k] > ce_tx[k] + 1) ce_x[k] -= 2;
            if (ce_y[k] + 1 < ce_ty[k]) ce_y[k] += 2; else if (ce_y[k] > ce_ty[k] + 1) ce_y[k] -= 2;
        }
        if (--espera) return;
        km_e = 4;
        km_i = 0;
        return;
    default:                                    /* cada grupo ataca com o tipo da maioria */
        if (espera) { --espera; return; }
        k = km_i;
        g = pick_target();
        ring(ce_x[k], ce_y[k], nplayers == 2 ? 5 : dificil ? 8 : 7, (u8)rnd(), 13, PEQUENO(ce_ti[k]), 0);
        fire1(ce_x[k], ce_y[k], aim_at(ce_x[k], ce_y[k], g), 19, GRANDE(ce_ti[k]), F_BIG | TGT(g));
        ps_reset();
        ps_add("grupo "); ps_num(k + 1); ps_add(": maioria "); ps_add(nome[ce_ti[k]]);
        placar(3, cor_t[ce_ti[k]]);
        boss_sound();
        espera = 12;
        if (++km_i < 3) return;
        km_i = 0;
        km_e = 0;
        if (ou_on || km_mudou) { km_mudou = 0; }
        else {                                  /* convergiu: chegam dados novos, ou um outlier */
            if (phase_t > 420 && !(passo++ & 1)) {
                ou_on = 1 + (u8)sorteia(3);
                ou_x = rnd() & 1 ? 18 : 238;
                ou_y = 92 + (rnd() & 63);
                ou_v = 5;
                t2hw = t2hh = 150;
                message("um outlier! derrube", 4);
            } else {
                pontos_novos();
                ps_reset(); ps_add("convergiu: dados novos"); placar(3, 5);
            }
        }
        return;
    }
}

/* ================================================================== as esferas */
static u8 nu_ab, nu_v[3], nu_fecha;             /* a da vez, a vida de cada uma, e se estao fechadas */
static s16 nu_x[3], nu_y[3];

/* o tipo que machuca o aluno; em dupla, elas se dividem entre os dois */
static u8 nu_tipo(u8 i) {
    u8 t = tipo[nplayers == 2 ? i & 1 : 0];
    return t == 0 ? 1 : t == 1 ? 2 : 0;
}

static u8 nu_resta(void) { return nu_v[0] | nu_v[1] | nu_v[2]; }

static void nu_proxima(void) {
    if (!nu_resta()) return;
    do { if (++nu_ab == 3) nu_ab = 0; } while (!nu_v[nu_ab]);
}

/* giram, apanham (uma por quadro) e, com 'atira', soltam um leque da que esta na vez */
static void esferas(u8 atira) {
    u8 i, n, p, a;
    i = (u8)(boss_t % 6);                       /* uma por quadro, quadro sim, quadro nao */
    if (i & 1) goto tiro;
    i >>= 1;
    a = (u8)(boss_t >> 2) + i * 85;
    nu_x[i] = boss_px + cosm(a, 46);
    nu_y[i] = boss_py + 16 + sinm(a, 24);
    if (nu_v[i]) {
        n = come_tiros(nu_x[i] - 13, nu_y[i] - 13, nu_x[i] + 13, nu_y[i] + 13);
        if (n) {
            play(SFX_TOQUE, 2);
            if (!nu_fecha) {
                add_nota((nplayers == 1 ? 24 : 12) * (u16)n);
                if (nu_v[i] > n) nu_v[i] -= n;
                else {
                    nu_v[i] = 0;
                    fx_add(FX_SPARK, nu_x[i], nu_y[i], TA(T_BRILHO, A_BRILHO), 20);
                    message(nu_resta() ? "uma esfera quebrou" : "o modelo ficou sem esferas", 5);
                    play(SFX_PECA, 2);
                    if (i == nu_ab) nu_proxima();
                }
            }
        }
    }
tiro:
    if (!atira || !nu_resta()) return;
    if (!(boss_t % 150)) nu_proxima();
    if (boss_t % (phase == 1 ? 150 : dificil ? 58 : 76)) return;
    p = pick_target();
    fan(nu_x[nu_ab], nu_y[nu_ab], aim_at(nu_x[nu_ab], nu_y[nu_ab], p), 3, 13, 16, PEQUENO(nu_tipo(nu_ab)), TGT(p));
    boss_sound();
}

/* ================================================================== o overfitting */
#define NTR 7
#define SEGUE 60                                /* a mira segue, trava e e julgada */
#define TRAVA 22
#define JULGA 40
static u8 tr_x[NTR], tr_y[NTR], tr_i, mi_e, mi_t, mi_p, mi_ok;
static s16 mi_x, mi_y, ve_x, ve_y;

/* onde o aluno vai estar se continuar andando como agora */
static void preve(void) {
    s16 x = ppx(mi_p), y = ppy(mi_p);
    if (!(mi_t & 7)) {                          /* oito quadros de passo, seis vezes adiante */
        mi_x = x + (x - ve_x) * 6;
        mi_y = y + (y - ve_y) * 6;
        if (mi_x < 14) mi_x = 14; else if (mi_x > 242) mi_x = 242;
        if (mi_y < 90) mi_y = 90; else if (mi_y > 210) mi_y = 210;
        ve_x = x; ve_y = y;
    }
}

static void sobreajuste(void) {
    u8 i, a;
    s16 x, y;
    if (!(phase_t % 24)) {                      /* os dados de treino: por onde os alunos andam */
        i = nplayers == 2 ? (u8)(tr_i & 1) : 0;
        tr_x[tr_i] = (u8)ppx(i); tr_y[tr_i] = (u8)ppy(i);
        if (++tr_i == NTR) tr_i = 0;
    }
    esferas(mi_e == 0);
    if (mi_t) --mi_t;
    switch (mi_e) {
    case 0:                                     /* o treino, no comeco da fase */
        if (phase_t < 220) return;
        break;
    case 1:                                     /* a mira segue o aluno */
        preve();
        if (mi_t) return;
        mi_e = 2;
        mi_t = TRAVA;
        ps_reset(); ps_add("travou: mude o caminho!"); placar(3, 4);
        play(SFX_SINAL, 3);
        return;
    case 2:                                     /* travada: as esferas (ou ele) atiram nela */
        if (mi_t & 7 || mi_t > 16) return;
        for (i = 0; i < 3; ++i) {
            if (nu_resta() && !nu_v[i]) continue;
            x = nu_resta() ? nu_x[i] : boss_px; y = nu_resta() ? nu_y[i] : boss_py + 10;
            aim_x0 = x; aim_y0 = y;
            aim_x1 = mi_x; aim_y1 = mi_y;
            aim_angle();
            a = (u8)aim_ret;
            if (!nu_resta()) a += (i << 4) - 16;
            fire1(x, y, a, 34, PEQUENO(nu_tipo(i)), 0);
        }
        play(SFX_DISPARO_A, 1);
        if (mi_t) return;
        mi_e = 3;
        mi_t = JULGA;
        return;
    case 3:                                     /* os tiros chegam: o aluno estava la? */
        if (mi_t) return;
        x = ppx(mi_p) - mi_x; y = ppy(mi_p) - mi_y;
        if (x < 0) x = -x;
        if (y < 0) y = -y;
        mi_ok = x + y < 36;
        ps_reset();
        if (mi_ok) {
            ps_add("previsível: o modelo acertou"); placar(3, 4);
            ring(mi_x, mi_y - 40, dificil ? 10 : 8, (u8)rnd(), 14, PEQUENO(nu_tipo(0)), 0);
        } else {
            nu_fecha = 0;
            ps_add("o modelo errou: esferas abertas!"); placar(3, 5);
            play(SFX_EXPLICOU, 3);
        }
        mi_e = 4;
        mi_t = mi_ok ? 40 : 130;
        return;
    default:                                    /* as abertas apanham, e vem outra previsao */
        if (mi_t) return;
        break;
    }
    mi_e = 1;
    mi_t = dificil ? SEGUE - 14 : SEGUE;
    mi_p = pick_target();
    ve_x = ppx(mi_p); ve_y = ppy(mi_p);
    mi_x = ve_x; mi_y = ve_y;
    nu_fecha = 1;
    nu_proxima();
    ps_reset(); ps_add("o modelo prevê o seu caminho"); placar(3, 1);
}

/* ================================================================== a matriz de confusao */
#define NAM 8
#define MX(c) (72 + (s16)(c) * 56)
#define MY(l) (100 + (s16)(l) * 34)
static u8 am_e[NAM], am_l[NAM], am_c[NAM], am_t[NAM], am_v[NAM], mc_i;
static s16 am_x[NAM], am_y[NAM];
static u8 mc_certo, mc_total;

static void casa_da_matriz(u8 l, u8 c, u8 pal) {
    bg2_caixa(6 + c * 7, 11 + (l << 2), 6, 4, pal);
}

static void acuracia(void) {
    ps_reset();
    ps_add("acurácia = "); ps_num(mc_certo); ps_ch('/'); ps_num(mc_total);
    placar(3, mc_certo * 2 >= mc_total ? 5 : 4);
}

/* a amostra i vai para a casa dela, 3 pixels por quadro */
static u8 chega(u8 i) {
    s16 tx = MX(am_c[i]) - 10 + ((i & 1) << 4) + (i & 2), ty = MY(am_l[i]) - 4 + (i & 4);
    s16 d = tx - am_x[i];
    if (d > 3) am_x[i] += 3; else if (d < -3) am_x[i] -= 3; else am_x[i] = tx;
    d = ty - am_y[i];
    if (d > 3) am_y[i] += 3; else if (d < -3) am_y[i] -= 3; else am_y[i] = ty;
    return am_x[i] == tx && am_y[i] == ty;
}

static void confusao(void) {
    u8 i, p, n;
    if (espera) --espera;
    else {                                      /* o modelo classifica mais um dado */
        for (i = 0; i < NAM; ++i) if (!am_e[i]) break;
        if (i < NAM) {
            am_e[i] = 1;
            am_x[i] = boss_px; am_y[i] = boss_py + 8;
            am_l[i] = um_tipo();
            am_c[i] = (rnd() & 7) < 3 ? am_l[i] : (am_l[i] + 1 + (u8)(rnd() & 1)) % 3;
            am_t[i] = 0;
            am_v[i] = 3;
            play(SFX_TOQUE, 1);
        }
        espera = dificil ? 44 : 58;
    }
    if (++mc_i == NAM) mc_i = 0;
    for (i = 0; i < NAM; ++i) {
        switch (am_e[i]) {
        case 1:                                 /* voando para a casa que o modelo previu */
            if (!chega(i)) break;
            ++mc_total;
            if (am_l[i] == am_c[i]) { ++mc_certo; am_e[i] = 3; am_t[i] = 150; }
            else { am_e[i] = 2; am_t[i] = 0; }
            acuracia();
            break;
        case 2:                                 /* errado: atira, ate alguem o corrigir */
            if ((boss_t ^ i) & 1) break;
            n = come_tiros(am_x[i] - 11, am_y[i] - 11, am_x[i] + 11, am_y[i] + 11);
            if (n) {
                am_v[i] = am_v[i] > n ? am_v[i] - n : 0;
                play(SFX_TOQUE, 2);
                if (!am_v[i]) {                 /* corrigido: desliza para a diagonal */
                    am_c[i] = am_l[i];
                    am_e[i] = 4;
                    ++mc_certo;
                    add_nota(nplayers == 1 ? 120 : 60);
                    fx_add(FX_SPARK, am_x[i], am_y[i], TA(T_BRILHO, A_BRILHO), 14);
                    play(SFX_PECA, 2);
                    acuracia();
                    break;
                }
            }
            ++am_t[i];
            if ((am_t[i] & 31) == 20) {
                p = pick_target();
                fan(am_x[i], am_y[i], aim_at(am_x[i], am_y[i], p), dificil ? 3 : 2, 20, 16, PEQUENO(am_l[i]), TGT(p));
                fire1(am_x[i], am_y[i], aim_at(am_x[i], am_y[i], p), 20, GRANDE(am_l[i]), F_BIG | TGT(p));
                boss_sound();
            }
            if (am_t[i] >= 120) {               /* vazou para a producao */
                ring(am_x[i], am_y[i], dificil ? 14 : 11, (u8)rnd(), 15, PEQUENO(am_l[i]), 0);
                ps_reset(); ps_add("o erro vazou para a produção"); placar(3, 4);
                am_e[i] = 0;
            }
            break;
        case 3:
            if (!--am_t[i]) am_e[i] = 0;
            break;
        case 4:
            if (chega(i)) { am_e[i] = 3; am_t[i] = 100; }
            break;
        }
    }
}

/* ================================================================== as entradas */
void daniel_begin(void) {
    tipo[0] = tipo[1] = SEM_TIPO;
}

void daniel_phase(void) {
    u8 i, k;
    quadro_limpo();
    espera = 40;
    passo = 0;
    t2_on = 0;
    ou_on = 0;
    nu_fecha = 0;
    if (phase) legenda();
    if (phase == 1) nu_v[0] = nu_v[1] = nu_v[2] = (dificil ? 18 : 14) * nplayers;
    switch (phase) {
    case 1:
        pontos_novos();
        bg2n(2, 25, 28, 0, BG_H, PAL_CINZA);     /* os eixos do grafico de dispersao */
        bg2n(1, 10, 15, 1, BG_V, PAL_CINZA);
        break;
    case 2:
        for (i = 0; i < NTR; ++i) { tr_x[i] = (u8)ppx(0); tr_y[i] = (u8)ppy(0); }
        tr_i = mi_e = mi_t = 0;
        ps_reset(); ps_add("treino: fit(X, y)"); placar(3, 6);
        break;
    case 3:
        memset(am_e, 0, sizeof am_e);
        mc_certo = mc_total = 0;
        for (i = 0; i < 3; ++i)
            for (k = 0; k < 3; ++k) casa_da_matriz(i, k, i == k ? PAL_VERDE : PAL_CINZA);
        break;
    }
}

void daniel_update(void) {
    u8 p;
    if (phase == 1) passeia(130, 56); else balanca(phase == 2 ? 50 : 72, phase == 2 ? 52 : 56);
    if (phase == 0) {
        for (p = 0; p < nplayers; ++p) if (tipo[p] == SEM_TIPO) { escolha(); return; }
        coleta();
        return;
    }
    if (phase_t < 40) return;
    if (phase == 1) { kmedias(); esferas(1); }
    else if (phase == 2) sobreajuste();
    else { confusao(); esferas(1); }
}

void daniel_draw(void) {
    u8 i, p, k;
    s16 x, y;
    /* o tipo do aluno, ao lado da cabeca */
    for (p = 0; p < nplayers; ++p) {
        if (tipo[p] != SEM_TIPO) spr(ppx(p) + 7, ppy(p) - 16, PEQUENO(tipo[p]), 0);
        else if (anel[p]) {
            x = ppx(p); y = ppy(p) - 26;
            for (i = 0; i < 5; ++i)
                spr(x - 20 + (i << 3), y, anel[p] > (u8)(i * 9) ? K_BOLA_AMARELA : K_PONTO, 0);
        }
    }
    if (phase)
        for (i = 0; i < 3; ++i) {
            if (!nu_v[i] || !nu_x[i] || (nu_fecha && (boss_t & 2))) continue;      /* a fechada pisca, apagada */
            spr(nu_x[i] - 8, nu_y[i] - 8, TA(nu_t[nu_tipo(i)], DNA_NFOGO), 1);
        }
    switch (phase) {
    case 0:
        for (p = 0, k = 0; p < nplayers; ++p) if (tipo[p] == SEM_TIPO) k = 1;
        if (!k) break;
        for (i = 0; i < 3; ++i) {
            x = XESC(i);
            spr(x - 8, YESC - 8 - ((boss_t >> 4) + i & 1), GRANDE(i), 1);
            spr(x - 16, YESC - 16, K_PONTO, 0); spr(x + 8, YESC - 16, K_PONTO, 0);
            spr(x - 16, YESC + 8, K_PONTO, 0); spr(x + 8, YESC + 8, K_PONTO, 0);
        }
        break;
    case 1:
        if (++vez == 3) vez = 0;
        for (i = 0; i < 3; ++i) spr((s16)ce_x[i] - 8, (s16)ce_y[i] - 8, TA(ce_t[ce_ti[i]], DNA_CFOGO), 1);
        for (i = 0; i < NPT; ++i) {
            if (nplayers == 2 && ((i ^ (u8)boss_t) & 1)) continue;
            x = pt_x[i]; y = pt_y[i];
            spr(x - 4, y - 4, PEQUENO(pt_t[i]), 0);
            /* a linha da atribuicao: um traco no meio do caminho, um terco dos pontos por quadro */
            if (km_e && km_e < 4 && pt_g[i] < 3 && pt_f[i] == vez)
                pontilha(x, y, ce_x[pt_g[i]], ce_y[pt_g[i]], 2, K_PONTO);
        }
        if (ou_on) {
            spr((s16)ou_x - 8, (s16)ou_y - 8, TA(DNT_OUTLIER, DNA_OUTLIER), 1);
            pontilha(ou_x, ou_y, ce_x[ou_on - 1], ce_y[ou_on - 1], 4, K_BOLA_VERMELHA);
        }
        break;
    case 2:
        /* a curva que passa por todos os dados de treino */
        for (i = 0; i < NTR; ++i) {
            k = i + 1 == NTR ? 0 : i + 1;
            spr((s16)tr_x[i] - 4, (s16)tr_y[i] - 4, K_BOLA_BRANCA, 0);
            if (k != tr_i && ((i ^ (u8)boss_t) & 1)) pontilha(tr_x[i], tr_y[i], tr_x[k], tr_y[k], 3, K_PONTO);
        }
        if (!mi_e || (mi_e == 4 && mi_t < 90 && !mi_ok)) break;
        /* a mira: fecha enquanto segue; travada, pisca; julgada, verde se o modelo errou */
        k = mi_e == 1 ? 10 + (mi_t >> 3) : 10;
        if (mi_e == 2 && (mi_t & 4)) break;
        {
            u16 q = mi_e == 1 ? K_BOLA_AMARELA : mi_e == 4 && !mi_ok ? K_BOLA_VERDE : K_BOLA_VERMELHA;
            spr(mi_x - k - 4, mi_y - 4, q, 0); spr(mi_x + k - 4, mi_y - 4, q, 0);
            spr(mi_x - 4, mi_y - k - 4, q, 0); spr(mi_x - 4, mi_y + k - 4, q, 0);
            if (mi_e == 1) pontilha(ppx(mi_p), ppy(mi_p), mi_x, mi_y, 4, K_PONTO);
        }
        break;
    default:
        for (i = 0; i < 3; ++i) {
            spr(30, MY(i) - 4, PEQUENO(i), 0);          /* a linha: o que e */
            spr(MX(i) - 4, 76, PEQUENO(i), 0);          /* a coluna: o que o modelo diz */
        }
        for (i = 0; i < NAM; ++i) {
            if (!am_e[i]) continue;
            x = am_x[i]; y = am_y[i];
            if (am_e[i] == 2 && (boss_t & 8)) { spr(x + 5, y - 13, K_XIS, 0); }
            spr(x - 8, y - 8, GRANDE(am_l[i]), 1);
        }
        break;
    }
}

/* o triangulo dos tipos: quem levou o que */
void daniel_event(void) {
    u8 t, k, a = evc_a;
    if (evc_t == EV_PLAYERHIT) {
        k = (u8)evc_b;
        for (t = 0; t < 3; ++t) if (k == gr_t[t] || k == pq_t[t]) break;
        if (t == 3 || tipo[a] == SEM_TIPO) return;      /* o NaN machuca todo mundo */
        if (t == tipo[a]) { evc_used = 1; return; }
        if (t == vence[tipo[a]]) {
            evc_used = 1;
            add_nota(nplayers == 1 ? 30 : 15);
            fx_add(FX_RISE, ppx(a), ppy(a) - 12, TA(T_BRILHO, A_BRILHO), 14);
            play(SFX_TOQUE, 2);
        }
        return;
    }
    if (evc_t != EV_T2HIT) return;
    play(SFX_TOQUE, 2);
    if (phase == 1) {
        if (ou_v && !--ou_v) {
            ou_on = 0;
            t2_on = 0;
            add_nota(nplayers == 1 ? 200 : 100);
            message("outlier removido", 5);
            play(SFX_PECA, 2);
        }
    }
}

void daniel_end(void) {
    quadro_limpo();
    clear_row(27);
}
