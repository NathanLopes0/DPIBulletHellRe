/*
 * O professor Vitor, INF 310 - Programacao Concorrente e Distribuida.
 *
 * Fase 1 (Attacks/Semaforo.h): quatro threads e a secao critica: o mutex, o s = 2, a espera ocupada e a
 *   condicao de corrida. So atira quem passou pelo P(s).
 * Fase 2 (Attacks/Threads.h): o escalonador. A thread sem nucleo congela, e os tiros dela tambem.
 *   Nas duas, as correntes (Attacks/Correntes.h) saem dos cantos e algemam o aluno.
 * Fase 3 (Attacks/Mensagens.h): cliente e servidor: a caixa postal, o encontro, a rpc e o impasse.
 * Exame (Attacks/Filosofos.h): o jantar dos filosofos, com deadlock e kill -9.
 */
#pragma static-locals(on)
#pragma code-name("VITORCODE")
#pragma rodata-name("VITORRO")
#pragma bss-name("VITORBSS")

#include "game.h"
#include "prof.h"

static u8 espera, passo, rodada;
static u16 rod_t;

static const u16 cara[4] = { VIK_TH1, VIK_TH2, VIK_TH3, VIK_TH4 };
static const u16 bala[4] = { K_BOLA_AZUL, K_BOLA_AMARELA, K_BOLA_VERDE, K_BOLA_ROXA };
static const s16 th_x[4] = { 40, 98, 158, 216 };
#define TH_Y 100

/* conta o tempo da rodada; devolve 1 quando uma comeca */
static u8 vira_rodada(u16 dura) {
    if (rod_t++ < dura) return 0;
    rod_t = 1;
    if (rodada < 3) ++rodada;
    return 1;
}

/* ================================================================== as correntes */
static const s16 cn_x[4] = { 10, 246, 10, 246 };
static const s16 cn_y[4] = { 78, 78, 206, 206 };
static u8 co_e, co_t, co_c, co_f;
static s16 co_dx, co_dy;

static void correntes(void) {
    u8 p;
    s16 x, y;
    if (co_t) { --co_t; if (co_e != 2) return; }
    switch (co_e) {
    case 0:                                     /* arma num canto, com a mira no aluno */
        co_c = (u8)(rnd() >> 4) & 3;
        p = pick_target();
        co_dx = ppx(p) - cn_x[co_c];
        co_dy = ppy(p) - cn_y[co_c];
        co_e = 1;
        co_t = dificil ? 34 : 44;
        co_f = 0;
        play(SFX_TOQUE, 2);
        break;
    case 1:
        co_e = 2;
        play(SFX_DISPARO_B, 2);
        break;
    case 2:                                     /* avanca ate onde ele estava, e nao segue */
        ++co_f;
        x = cn_x[co_c] + ((co_dx * (s16)co_f) >> 4);
        y = cn_y[co_c] + ((co_dy * (s16)co_f) >> 4);
        p = encosta(x, y, 10);
        if (p && !p_freeze[p - 1] && !inv[p - 1]) {
            p_freeze[p - 1] = dificil ? 60 : 42;
            message("Algemado! Concorrentes...", 4);
            play(SFX_PECA, 2);
            co_e = 3;
            co_t = 30;
            break;
        }
        if (co_f >= 16) { co_e = 3; co_t = 14; }
        break;
    case 3:
        if (co_f) { --co_f; return; }
        co_e = 0;
        co_t = 90 + (u8)(rnd() & 63);
        if (dificil) co_t -= 40;
        break;
    }
}

static void desenha_corrente(void) {
    u8 k;
    s16 x, y, dx, dy;
    if (!co_e) return;
    x = cn_x[co_c];
    y = cn_y[co_c];
    if (co_e == 1) {
        spr(x - 8 + (s16)(boss_t & 2) - 1, y - 8, VIK_ELO, 1);
        pontilha(x, y, x + co_dx, y + co_dy, 8, K_PONTO);
        return;
    }
    dx = (co_dx * (s16)co_f) >> 6;              /* de um elo ao outro: um quarto do caminho andado */
    dy = (co_dy * (s16)co_f) >> 6;
    for (k = 0; k < 5; ++k) {
        spr(x - 8, y - 8, VIK_ELO, 1);
        x += dx;
        y += dy;
    }
}

/* ================================================================== os semaforos */
static u8 cr_th[2], cr_t[2], s_livre, ult;

static void mostra_s(void) {
    u8 k;
    clear_row(4);
    if (rodada == 3) { txtc(4, 4, "x++ sem semáforo"); return; }
    ps_reset(); ps_add("s = "); ps_num(s_livre); ps_add("   dentro:");
    for (k = 0; k < 2; ++k) if (cr_th[k] != 255) { ps_add(" T"); ps_num(cr_th[k] + 1); }
    placar(4, s_livre ? 5 : 4);
}

static void semaforos(void) {
    u8 k, i, p;
    s16 x;
    if (vira_rodada(285) || rod_t == 1) {
        cr_th[0] = cr_th[1] = 255;
        cr_t[0] = 24;
        cr_t[1] = 48;
        s_livre = rodada == 1 ? 2 : 1;
        ps_reset();
        ps_add(rodada == 0 ? "mutex: uma de cada vez" : rodada == 1 ? "s = 2: duas de cada vez" :
               rodada == 2 ? "espera ocupada: while(s<=0);" : "condição de corrida!");
        placar(3, rodada == 3 ? 4 : 1);
        mostra_s();
        if (rodada) play(SFX_SINAL, 3);
        return;
    }
    if (rodada == 3) {                          /* a corrida: ninguem espera por ninguem */
        if (--espera) return;
        espera = dificil ? 15 : 20;
        i = (u8)(rnd() >> 6) & 3;
        p = pick_target();
        fan(th_x[i], TH_Y + 6, aim_at(th_x[i], TH_Y + 6, p), 1 + (u8)(rnd() & 1), 9, 20, bala[i], TGT(p));
        cr_th[0] = i;
        play(SFX_DISPARO_A, 1);
        return;
    }
    if (rodada == 2 && !(rod_t % (dificil ? 9 : 12))) {     /* quem espera girando tambem gasta */
        i = (u8)(++passo) & 3;
        if (i != cr_th[0]) solta(th_x[i] + (s16)(rnd() & 15) - 8, TH_Y + 8, 0, 17, K_BOLA_BRANCA, 0);
    }
    for (k = 0; k < (rodada == 1 ? 2 : 1); ++k) {
        --cr_t[k];
        if (cr_th[k] == 255) {
            if (cr_t[k]) continue;
            i = ult;                            /* P(s): entra outra */
            do i = (i + 1 + (u8)(rnd() & 1)) & 3; while (i == cr_th[0] || i == cr_th[1]);
            ult = i;
            cr_th[k] = i;
            cr_t[k] = 62;
            --s_livre;
            mostra_s();
            play(SFX_TOQUE, 1);
            continue;
        }
        i = cr_th[k];
        x = th_x[i];
        p = pick_target();
        if (cr_t[k] == 38 || cr_t[k] == 28 || cr_t[k] == 18) {
            fan(x, TH_Y + 6, aim_at(x, TH_Y + 6, p), dificil ? 3 : 2, 8, 22, bala[i], TGT(p));
            play(SFX_DISPARO_A, 1);
        } else if (cr_t[k] == 6) {              /* V(s): sai com um leque */
            fan(x, TH_Y + 6, 64, 7, 13, 16, bala[i], 0);
            boss_sound();
        } else if (!cr_t[k]) {
            cr_th[k] = 255;
            cr_t[k] = dificil ? 8 : 14;
            ++s_livre;
            mostra_s();
        }
    }
}

/* ================================================================== as threads */
static u8 dono[MAXB], gelo[MAXB], roda, th_t[4], qi, nuc;
static s16 gvx[MAXB], gvy[MAXB];
static const char* const prog[4] = { "produtor", "consumidor", "fork/join", "barreira" };
static const u8 bitde[4] = { 1, 2, 4, 8 };

/* marca de quem sao os tiros que sairam agora: os que ainda nao tem dono */
static void marca(u8 i) {
    if (sp_ret == 0xFFFF) return;
    dono[sp_ret] = i;
    gelo[sp_ret] = 0;
}

static void leque_da(u8 i, u8 ang, u8 n, u8 abre, u8 v, u16 kind, u16 fl) {
    ang -= (u8)(abre * (n - 1)) >> 1;
    for (; n; --n) {
        fire1(th_x[i], TH_Y + 6, ang, v, kind, fl);
        marca(i);
        ang += abre;
    }
}

/* congela e descongela os tiros de quem perdeu ou ganhou o nucleo */
static void troca_contexto(u8 novo) {
    static u8 i, muda;
    muda = roda ^ novo;
    roda = novo;
    if (!muda) return;
    for (i = 0; i < MAXB; ++i) {
        if (!(bf[i] & F_ALIVE)) continue;
        novo = dono[i];
        if (novo > 3 || !(muda & bitde[novo])) continue;
        if (roda & bitde[novo]) {
            if (!gelo[i]) continue;
            gelo[i] = 0;
            bvx[i] = gvx[i];
            bvy[i] = gvy[i];
        } else {
            gelo[i] = 1;
            gvx[i] = bvx[i];
            gvy[i] = bvy[i];
            bvx[i] = bvy[i] = 0;
        }
    }
    play(SFX_TOQUE, 2);
}

static void threads(void) {
    u8 i, k, p, m;
    if (vira_rodada(280) || rod_t == 1) {       /* outro trecho: 1, 2, 1 e 4 nucleos */
        nuc = rodada == 1 ? 2 : rodada == 3 ? 4 : 1;
        espera = 1;
    }
    if (!--espera) {
        espera = nuc == 4 ? 255 : (dificil ? 44 : 58) + (u8)(rnd() & 15);
        m = 0;
        ps_reset(); ps_add(nuc == 1 ? "1 núcleo:" : nuc == 2 ? "2 núcleos:" : "4 núcleos: todas juntas");
        for (k = 0; k < nuc; ++k) {
            i = (qi + k) & 3;
            m |= bitde[i];
            if (nuc < 4) { ps_add(" T"); ps_num(i + 1); }
        }
        placar(3, nuc == 4 ? 4 : 1);
        if (nuc == 1) { ps_reset(); ps_add(prog[qi]); placar(4, 7); } else clear_row(4);
        qi = (qi + nuc) & 3;
        if (nuc == 4) qi = 0;
        troca_contexto(m);
        return;
    }
    i = (u8)rod_t & 3;                          /* uma por quadro: quatro quadros por volta */
    if (!(roda & bitde[i])) return;
    if (th_t[i]) { --th_t[i]; return; }
    p = pick_target();
    k = aim_at(th_x[i], TH_Y + 6, p);
    switch (i) {
    case 0:                                     /* o produtor: um item grande */
        leque_da(0, k, 1, 0, 19, VIK_PRODUTO, F_BIG | TGT(p));
        th_t[0] = 5;
        break;
    case 1:                                     /* o consumidor: rapido e estreito */
        leque_da(1, k, 3, 7, 24, K_BOLA_AMARELA, TGT(p));
        th_t[1] = 7;
        break;
    case 2:                                     /* o fork: um vira cinco */
        leque_da(2, k, 5, 15, 16, K_BOLA_VERDE, 0);
        th_t[2] = 9;
        break;
    default:                                    /* a barreira: todos chegam, todos partem */
        leque_da(3, (u8)rnd(), dificil ? 12 : 9, dificil ? 21 : 28, 14, K_BOLA_ROXA, 0);
        th_t[3] = 13;
        break;
    }
    if (nuc == 4) th_t[i] += dificil ? 6 : 10;
    boss_sound();
}

/* ================================================================== as mensagens */
#define MAXEN 8
static const s16 pr_x[2] = { 18, 238 };
static s16 pr_y[2];
static u8 en_s[MAXEN], en_d[MAXEN], caixa[2], lado, pede, resp, proc_t[2];
static const char* const quem[2] = { "cliente", "servidor" };

static u8 envia(u8 de, u16 kind, u8 v) {
    u8 i;
    for (i = 0; i < MAXEN; ++i) {
        if (en_s[i] != 255) continue;
        en_s[i] = solta(pr_x[de], pr_y[de], de ? -(s16)v : v, 0, kind,
                        rodada == 1 || rodada == 2 ? F_BIG : F_BIG | F_DESTR);       /* na chamada, ninguem a derruba */
        if (en_s[i] == 255) return 255;
        en_d[i] = de ^ 1;
        play(SFX_DISPARO_A, 1);
        return i;
    }
    return 255;
}

static void processa(u8 q, u8 n, u16 kind) {
    u8 p = pick_target();
    fan(pr_x[q], pr_y[q], aim_at(pr_x[q], pr_y[q], p), n, 9, 20, kind, TGT(p));
    boss_sound();
}

/* o envelope i chegou */
static void chegou(u8 i) {
    u8 d = en_d[i], k = en_s[i];
    s16 y = by[k] >> 4;
    bf[k] = 0;
    en_s[i] = 255;
    switch (rodada) {
    case 0:                                     /* assincrona: entra na caixa postal, se couber */
        if (caixa[d] < 4) { ++caixa[d]; play(SFX_TOQUE, 2); break; }
        ps_reset(); ps_add("caixa cheia: descartada"); placar(4, 4);
        fan(pr_x[d], y, d ? 128 : 0, 5, 20, 17, K_BOLA_VERMELHA, 0);
        break;
    case 1:                                     /* sincrona: o encontro */
        ps_reset(); ps_add("encontro: os dois seguem"); placar(4, 5);
        for (k = 0; k < 2; ++k) fan(pr_x[k], pr_y[k], k ? 128 : 0, dificil ? 9 : 7, 14, 17, bala[k], 0);
        boss_sound();
        lado ^= 1;
        pede = 0;
        espera = 26;
        break;
    case 2:                                     /* rpc: o pedido vai, o valor volta */
        if (d) {
            ps_reset(); ps_add("servidor: return "); ps_num(resp); placar(4, 2);
            envia(1, VIK_ACK, 40);
        } else {
            ps_reset(); ps_add("cliente recebeu "); ps_num(resp); placar(4, 5);
            processa(0, resp, K_BOLA_CIANO);
            processa(1, 2, K_BOLA_AMARELA);
            pede = 0;
            espera = 24;
        }
        break;
    }
}

static void mensagens(void) {
    u8 i, k, q;
    s16 y;
    if (vira_rodada(285) || rod_t == 1) {
        for (i = 0; i < MAXEN; ++i) if (en_s[i] != 255) { bf[en_s[i]] = 0; en_s[i] = 255; }
        caixa[0] = caixa[1] = lado = pede = 0;
        proc_t[0] = 50; proc_t[1] = 80;
        espera = 20;
        clear_row(4);
        ps_reset();
        ps_add(rodada == 0 ? "assíncrona: caixa postal" : rodada == 1 ? "síncrona: send espera receive" :
               rodada == 2 ? "rpc: chamada remota" : "impasse: os dois esperam");
        placar(3, rodada == 3 ? 4 : 1);
        play(SFX_SINAL, 3);
        return;
    }
    /* os processos acompanham o aluno, devagar: o envelope cruza na altura dele */
    if (!(boss_t & 1)) {
        q = (u8)(boss_t >> 1) & 1;
        y = ppy(nplayers == 2 ? q : 0);
        if (y < 100) y = 100;
        if (q) y -= 18;
        if (pr_y[q] < y) ++pr_y[q]; else if (pr_y[q] > y) --pr_y[q];
    }
    /* os envelopes: um por quadro */
    i = (u8)boss_t & 7;
    k = en_s[i];
    if (k != 255) {
        if (!(bf[k] & F_BIG)) {                 /* o Ponto Extra a levou: a mensagem se perdeu */
            en_s[i] = 255;
            if (rodada == 1 || rodada == 2) {
                ps_reset(); ps_add("timeout: reenvia"); placar(4, 6);
                pede = 0;
                espera = 30;
            }
        } else {
            y = bx[k] >> 4;
            if (rodada == 3) {                  /* para na porta de quem nao recebe */
                if (bvx[k] > 0 ? y > 200 - (s16)i * 6 : y < 56 + (s16)i * 6) bvx[k] = 0;
            } else if (en_d[i] ? y > 226 : y < 30) chegou(i);
        }
    }
    if (rodada == 0) {                          /* quem tem carta na caixa processa: um leque */
        q = (u8)boss_t & 1;
        if (proc_t[q] > 2) proc_t[q] -= 2;
        else {
            proc_t[q] = dificil ? 50 : 66;
            if (caixa[q]) { --caixa[q]; processa(q, 3 + dificil, bala[q]); }
        }
    }
    if (--espera) return;
    switch (rodada) {
    case 0:
        espera = dificil ? 24 : 32;
        envia((u8)(++passo) & 1, VIK_CARTA, 34);
        break;
    case 1:
        if (pede) { espera = 1; break; }
        pede = 1;
        ps_reset(); ps_add(quem[lado]); ps_add(": send() e espera"); placar(4, 6);
        envia(lado, VIK_CARTA, 44);
        espera = 1;
        break;
    case 2:
        if (pede) { espera = 1; break; }
        pede = 1;
        i = 1 + (u8)sorteia(3);
        k = 2 + (u8)sorteia(dificil ? 5 : 4);
        resp = i + k;
        ps_reset(); ps_add("cliente: soma("); ps_num(i); ps_add(", "); ps_num(k); ps_ch(')'); placar(4, 1);
        envia(0, VIK_CARTA, 44);
        espera = 1;
        break;
    default:
        if (pede < 6) {
            envia(pede & 1, VIK_CARTA, 40);
            ++pede;
            espera = pede & 1 ? 2 : 34;
            if (pede == 6) espera = 70;
        } else if (pede == 6) {
            ps_reset(); ps_add("timeout!"); placar(4, 4);
            pede = 7;
            espera = 10;
        } else {                                /* estouram, um de cada vez */
            for (i = 0; i < MAXEN; ++i) {
                k = en_s[i];
                if (k == 255) continue;
                bk[k] = VIK_CARTAX;
                ring(bx[k] >> 4, by[k] >> 4, dificil ? 9 : 7, (u8)rnd(), 15, K_BOLA_LARANJA, 0);
                bf[k] = 0;
                en_s[i] = 255;
                play(SFX_DISPARO_B, 1);
                espera = 9;
                return;
            }
            pede = 0;
            espera = 24;
        }
        break;
    }
}

/* ================================================================== os filosofos */
#define NF 5
#define PENSA 0
#define QUER1 1
#define QUER2 2
#define COME 3
#define MORTO 4
#define DEPE 5
static s16 fi_x[NF], fi_y[NF], ga_x[NF], ga_y[NF];
static u8 fi_e[NF], fi_t[NF], garfo[NF], fome;

static u8 garfo_de(u8 f, u8 qual) {
    u8 g = f, h = f == NF - 1 ? 0 : f + 1;
    if (rodada == 2 && h < g) { g = h; h = f; }         /* a ordem: pega sempre o de menor numero */
    return qual ? h : g;
}

static void nova_mesa(void) {
    u8 f;
    for (f = 0; f < NF; ++f) {
        garfo[f] = 255;
        fi_e[f] = PENSA;
        fi_t[f] = rodada == 1 ? 20 : 20 + (u8)f * 14 + (u8)(rnd() & 7);
    }
    if (rodada == 3) fi_e[sorteia(NF)] = DEPE;          /* o garcom: no maximo quatro na mesa */
    fome = 0;
    ps_reset();
    ps_add(rodada == 0 ? "jantar: dois garfos por vez" : rodada == 1 ? "todos pegam o da esquerda..." :
           rodada == 2 ? "ordem: o menor garfo antes" : "garçom: só quatro à mesa");
    placar(3, rodada == 1 ? 4 : 1);
    clear_row(4);
}

static void solta_garfos(u8 f) {
    u8 g;
    for (g = 0; g < NF; ++g) if (garfo[g] == f) garfo[g] = 255;
}

static void jantar(void) {
    u8 f, g, p;
    if (vira_rodada(285) || rod_t == 1) { nova_mesa(); if (rodada) play(SFX_SINAL, 3); return; }
    f = (u8)rod_t % NF;                         /* um filosofo por quadro; fi_t em voltas de 5 */
    if (rodada == 1) {
        if (rod_t == 120) {
            ps_reset(); ps_add("DEADLOCK! ninguém solta"); placar(3, 4);
            play(SFX_REPROVADO, 2);
        }
        if (rod_t > 90 && rod_t < 200 && !(rod_t % (dificil ? 14 : 18))) {     /* quem espera reclama */
            fome = (fome + 2) % NF;
            p = pick_target();
            fire1(fi_x[fome], fi_y[fome], aim_at(fi_x[fome], fi_y[fome], p), 18, K_BOLA_BRANCA, TGT(p));
            play(SFX_TOQUE, 1);
        }
        if (rod_t == 200) {                     /* kill -9: solta o que tem, e a mesa anda */
            g = (u8)sorteia(NF);
            fi_e[g] = MORTO;
            solta_garfos(g);
            ring(fi_x[g], fi_y[g], dificil ? 16 : 12, (u8)rnd(), 16, K_BOLA_VERMELHA, 0);
            ps_reset(); ps_add("kill -9 F"); ps_num(g + 1); ps_add(": a mesa anda"); placar(3, 5);
            boss_sound();
        }
    }
    if (fi_t[f] > 5) { fi_t[f] -= 5; if (fi_e[f] != COME || fi_t[f] > 14 || fi_t[f] < 10) return; }
    else fi_t[f] = 0;
    switch (fi_e[f]) {
    case PENSA:
        fi_e[f] = QUER1;
        break;
    case QUER1:
        g = garfo_de(f, 0);
        if (garfo[g] != 255) break;
        garfo[g] = f;
        fi_e[f] = QUER2;
        fi_t[f] = 24;
        play(SFX_TOQUE, 1);
        break;
    case QUER2:
        g = garfo_de(f, 1);
        if (garfo[g] != 255) break;
        garfo[g] = f;
        fi_e[f] = COME;
        fi_t[f] = 34;
        break;
    case COME:
        if (fi_t[f]) {                          /* a garfada: dois garfos e o que ha no prato */
            p = pick_target();
            g = aim_at(fi_x[f], fi_y[f], p);
            fan(fi_x[f], fi_y[f], g, 2, 22, 20, VIK_GARFO, F_BIG | TGT(p));
            fan(fi_x[f], fi_y[f], g, dificil ? 5 : 3, 7, 16, K_BOLA_AMARELA, TGT(p));
            boss_sound();
            break;
        }
        solta_garfos(f);
        fi_e[f] = PENSA;
        fi_t[f] = 40 + (u8)(rnd() & 31);
        if (dificil) fi_t[f] -= 20;
        break;
    }
}

/* ================================================================== as entradas */
void vitor_begin(void) {
}

void vitor_phase(void) {
    u8 i, a;
    quadro_limpo();
    espera = 30;
    passo = rodada = co_e = 0;
    co_t = 130;
    rod_t = 0;
    switch (phase) {
    case 0:
        cr_th[0] = cr_th[1] = 255;
        ult = (u8)rnd() & 3;
        break;
    case 1:
        roda = 0;
        qi = (u8)rnd() & 3;
        for (i = 0; i < 4; ++i) th_t[i] = 1 + i;
        for (i = 0; i < MAXB; ++i) dono[i] = 255;
        break;
    case 2:
        for (i = 0; i < MAXEN; ++i) en_s[i] = 255;
        pr_y[0] = 150; pr_y[1] = 130;
        break;
    default:
        for (i = 0, a = 192; i < NF; ++i, a += 51) {
            fi_x[i] = 128 + cosm(a, 74);
            fi_y[i] = 126 + sinm(a, 34);
            ga_x[i] = 128 + cosm(a - 26, 44);
            ga_y[i] = 126 + sinm(a - 26, 20);
            garfo[i] = 255;
        }
        break;
    }
}

void vitor_update(void) {
    if (phase == 3) balanca(90, 56); else passeia(140, 56);
    if (phase_t < 36) return;
    switch (phase) {
    case 0:
        semaforos();
        correntes();
        if (!(phase_t % 130)) pergunta(3, 13, 17, K_BOLA_BRANCA);
        break;
    case 1: threads(); correntes(); break;
    case 2:
        mensagens();
        if (!(phase_t % 100)) pergunta(3, 14, 17, K_BOLA_BRANCA);
        break;
    default: jantar(); break;
    }
}

void vitor_draw(void) {
    u8 i, on;
    s16 y;
    switch (phase) {
    case 0:
    case 1:
        for (i = 0; i < 4; ++i) {
            if (phase) on = roda & bitde[i];
            else on = i == cr_th[0] || i == cr_th[1] || rodada == 3;
            y = TH_Y;
            if (on) y += (boss_t & 8) ? 2 : -2;
            spr(th_x[i] - 8, y - 8, cara[i], 1);
            if (!on) spr(th_x[i] - 4, y - 18, K_CADEADO, 0);
            else if (!phase) spr(th_x[i] - 8, y - 25, VIK_SEMAFORO, 1);
        }
        desenha_corrente();
        break;
    case 2:
        for (i = 0; i < 2; ++i) {
            spr(pr_x[i] - 8, pr_y[i] - 8, cara[i], 1);
            for (on = 0; on < caixa[i]; ++on) spr(pr_x[i] - 8, pr_y[i] - 22 - ((s16)on << 2), VIK_CARTA, 1);
        }
        break;
    default:
        for (i = 0; i < NF; ++i) {
            on = garfo[i];                      /* o garfo: na mesa, ou na mao de quem o pegou */
            if (on == 255) spr(ga_x[i] - 8, ga_y[i] - 8, VIK_GARFO, 1);
            else spr(fi_x[on] + (on == i ? -16 : 2), fi_y[on] - 14, VIK_GARFO, 1);
            on = fi_e[i];
            if (on == MORTO) { spr(fi_x[i] - 8, fi_y[i] - 8, VIK_QUEBRADO, 1); continue; }
            y = on == DEPE ? fi_y[i] - 14 : fi_y[i];
            if (on == COME && (boss_t & 4)) y -= 2;
            spr(fi_x[i] - 8, y - 8, VIK_PRATO, 1);
            if ((on == QUER1 || on == QUER2) && !fi_t[i]) spr(fi_x[i] - 8, y - 24, VIK_ESPERA, 1);
        }
        break;
    }
}

void vitor_event(void) {
    u8 i;
    if (evc_t != EV_DESTR || phase != 2) return;
    for (i = 0; i < MAXEN; ++i) if (en_s[i] == (u8)evc_b) en_s[i] = 255;
}

void vitor_end(void) {
    quadro_limpo();
}
