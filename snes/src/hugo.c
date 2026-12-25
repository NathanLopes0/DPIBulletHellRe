/*
 * O professor Hugo, o TCC.
 *
 * O Hugo e blindado (Source/Attacks/Objetivo.h): as Duvidas batem no cadeado. Cada etapa de 30 s
 * alterna um objetivo de tiro e um de andar, e cumprir um abre a janela em que ele leva dano: 9 s no
 * Normal (10 nas correcoes) e 6,5 s no Dificil.
 *   Proposta: as assinaturas (tiro) e a reuniao de orientacao (ficar na sala).
 *   Desenvolvimento, na area do orientador: os bugs (tiro) e as referencias (colher).
 *   Defesa, com dois professores na banca: a resposta certa (tiro) e a arguicao (chegar perto).
 *   Correcoes: as marcas em vermelho (tiro) e a entrega da versao final (levar o livro).
 *
 * O poder do orientador (Source/Actors/Orientador) carrega com o tempo e com os acertos e sai no X.
 */
#pragma static-locals(on)
#pragma code-name("HUGOCODE")
#pragma rodata-name("HUGORO")
#pragma bss-name("HUGOBSS")

#include "game.h"
#include "prof.h"

static u8 espera, passo, rodada, parado;

/* ================================================================== os objetivos */
#define OB_NADA 0
#define OB_ASSINA 1
#define OB_REUNIAO 2
#define OB_BUGS 3
#define OB_REFS 4
#define OB_BANCA 5
#define OB_ARGUI 6
#define OB_RASURA 7
#define OB_ENTREGA 8
#define MAXOB 5
static u8 ob, ob_falta, ob_por, ob_s[MAXOB], ob_n, ob_certa, ob_pega, folga;
static u16 ob_t, ob_kind, janela, ob_prog;
static s16 ob_x[MAXOB], ob_y[MAXOB];
static s16 sala_x, sala_y;

typedef struct { const char* q; const char* r; u8 certa; } Questao;
static const Questao questoes[] = {
    { "v[10] em C: o último índice?", "A) 10   B) 9   C) 11", 1 },
    { "busca binária em n itens?", "A) log n   B) n   C) n^2", 0 },
    { "a pilha devolve primeiro o...", "A) menor  B) maior  C) último", 2 },
    { "1011 em decimal?", "A) 13   B) 9   C) 11", 2 },
    { "dois locks trocados dão...", "A) deadlock  B) cache  C) RAII", 0 },
    { "chave primária repete?", "A) sim   B) não   C) às vezes", 1 },
    { "a^n b^n é linguagem...", "A) regular  B) livre  C) vazia", 1 },
    { "testou na sua máquina. E?", "A) chega  B) nada  C) no CI", 2 }
};
#define NQUEST 8
static u8 quest;

static void diz(const char* s, u8 pal) {
    ps_reset();
    ps_add(s);
    placar(3, pal);
}

static void tira_objetos(void) {
    u8 i;
    for (i = 0; i < MAXOB; ++i)
        if (ob_s[i] != 255) { if (bk[ob_s[i]] == ob_kind || ob == OB_BANCA) bf[ob_s[i]] = 0; ob_s[i] = 255; }
}

static void conta(const char* s, u8 n) {
    ps_reset();
    ps_add(s);
    ps_num(n);
    placar(3, 1);
}

/* as Duvidas batem no cadeado antes de chegar nele */
static void blindado_bate(void) {
    if (come_tiros(boss_px - 13, boss_py - 20, boss_px + 13, boss_py + 32)) play(SFX_TOQUE, 2);
}

static void abre_janela(void) {
    tira_objetos();
    ob = OB_NADA;
    bg2_limpa();
    clear_row(4);
    janela = dificil ? 390 : phase == 3 ? 600 : 540;
    boss_flash = 12;
    play(SFX_EXPLICOU, 3);
}

/* o proximo objetivo: um de tiro, um de andar */
static void novo_objetivo(void) {
    u8 i;
    ob = 1 + (phase << 1) + (rodada & 1);
    ++rodada;
    ob_t = ob_prog = 0;
    ob_pega = 0;
    ob_n = ob_por = 0;
    for (i = 0; i < MAXOB; ++i) ob_s[i] = 255;
    switch (ob) {
    case OB_ASSINA:
        ob_n = 3; ob_kind = HUK_GRAFICO;
        for (i = 0; i < 3; ++i) { ob_x[i] = 56 + (s16)i * 72; ob_y[i] = 96 + (s16)(rnd() & 31); }
        break;
    case OB_BUGS:
        ob_n = 4; ob_kind = HUK_BUG;
        for (i = 0; i < 4; ++i) { ob_x[i] = 40 + (s16)i * 56; ob_y[i] = 92 + (s16)(rnd() & 31); }
        break;
    case OB_RASURA:
        ob_n = 5; ob_kind = HUK_RASURA;
        for (i = 0; i < 5; ++i) { ob_x[i] = 48 + (s16)i * 40; ob_y[i] = 100 + (s16)(rnd() & 31); }
        break;
    case OB_BANCA:
        ob_n = 3;
        quest = (quest + 1 + (u8)(rnd() & 3)) % NQUEST;
        ob_certa = questoes[quest].certa;
        for (i = 0; i < 3; ++i) { ob_x[i] = 64 + (s16)i * 64; ob_y[i] = 104; }
        diz(questoes[quest].q, 1);
        ps_reset(); ps_add(questoes[quest].r);
        placar(4, 2);
        break;
    case OB_REUNIAO:
        i = 4 + (u8)sorteia(17);
        sala_x = ((s16)i << 3) + 28;
        sala_y = 180;
        bg2_caixa(i, 20, 7, 5, PAL_VERDE);
        diz("reunião: fique na sala", 5);
        break;
    case OB_REFS:
        for (i = 0; i < 5; ++i) { ob_x[i] = 32 + (s16)i * 48; ob_y[i] = 164 + (s16)(rnd() & 31); }
        ob_falta = 5;
        conta("colha as referências: ", 5);
        break;
    case OB_ARGUI:
        diz("arguição: chegue perto dele", 5);
        break;
    default:
        i = (u8)(rnd() >> 6) & 1;
        ob_x[0] = i ? 216 : 40; ob_y[0] = 192;
        i = i ? 3 : 22;
        sala_x = ((s16)i << 3) + 28;
        sala_y = 124;
        bg2_caixa(i, 13, 7, 5, PAL_VERDE);
        diz("leve a versão final à sala", 5);
        break;
    }
    ob_por = ob_n;
    if (ob_n && ob != OB_BANCA) ob_falta = ob_n;
}

/* poe em campo os que ainda nao entraram, um por quadro; e conta os que sobram */
static u8 vivos(void) {
    u8 i, s, n = 0;
    if (ob_por) {
        i = ob_por - 1;
        if (ob == OB_BANCA) ob_kind = i == 0 ? HUK_RESPA : i == 1 ? HUK_RESPB : HUK_RESPC;
        s = solta(ob_x[i], ob_y[i], ob == OB_BUGS ? ((i & 1) ? 13 : -13) : 0, ob == OB_BUGS ? 7 - (s16)(i * 5) : 0,
                  ob_kind, ob == OB_BUGS ? F_BIG | F_DESTR | F_SOLID : F_BIG | F_DESTR | F_SOLID | F_HARMLESS);
        if (s != 255) { ob_s[i] = s; --ob_por; }
        return ob_n;
    }
    for (i = 0; i < ob_n; ++i) {
        s = ob_s[i];
        if (s == 255) continue;
        if (!bf[s]) { ob_s[i] = 255; continue; }
        ++n;
        if (ob != OB_BUGS) continue;
        /* o bug passeia, sem sair do meio do campo */
        if (bx[s] < (24 << 4)) bvx[s] = 13; else if (bx[s] > (232 << 4)) bvx[s] = -13;
        if (by[s] < (92 << 4)) bvy[s] = 8; else if (by[s] > (150 << 4)) bvy[s] = -8;
    }
    return n;
}

static void objetivo(void) {
    u8 i, n, p;
    if (janela) {                               /* aberto: o tempo que falta */
        if (!(janela % 60)) conta("ele está aberto! ", (u8)(janela / 60));
        if (!--janela) { folga = 48; diz("fechou o cadeado", 6); }
        return;
    }
    blindado_bate();
    if (folga) { if (!--folga) novo_objetivo(); return; }
    if (++ob_t > 660) {                         /* passou o prazo: outro objetivo */
        tira_objetos();
        ob = OB_NADA;
        bg2_limpa();
        clear_row(4);
        diz("perdeu o prazo!", 4);
        ring(boss_px, boss_py + 10, 10, 0, 16, HUK_MEMORANDO, F_BIG);
        folga = 60;
        return;
    }
    switch (ob) {
    case OB_ASSINA: case OB_BUGS: case OB_RASURA:
        n = vivos();
        if (n == ob_falta && ob_t != 1) return;
        ob_falta = n;
        if (!n) { abre_janela(); return; }
        conta(ob == OB_ASSINA ? "colha as assinaturas: " : ob == OB_BUGS ? "cace os bugs: " : "apague o vermelho: ", n);
        break;
    case OB_BANCA:
        vivos();
        break;
    case OB_REUNIAO:
    case OB_ARGUI:
        if (ob == OB_REUNIAO) p = encosta(sala_x, sala_y, 26);
        else p = encosta(boss_px, boss_py + 48, 40);
        if (!p) return;
        if (++ob_prog == 90) { abre_janela(); return; }
        if (!(ob_prog & 15)) {
            ps_reset(); ps_add(ob == OB_REUNIAO ? "reunião: " : "arguição: "); ps_num((ob_prog * 10) / 9); ps_ch('%');
            placar(3, 5);
            play(SFX_TOQUE, 2);
        }
        break;
    case OB_REFS:
        i = (u8)(ob_t % 5);                     /* uma por quadro */
        if (!ob_x[i] || !encosta(ob_x[i], ob_y[i], 13)) return;
        ob_x[i] = 0;
        play(SFX_PECA, 2);
        add_nota(48);
        if (!--ob_falta) { abre_janela(); return; }
        conta("colha as referências: ", ob_falta);
        break;
    case OB_ENTREGA:
        if (!ob_pega) {
            ob_pega = encosta(ob_x[0], ob_y[0], 14);
            if (ob_pega) { play(SFX_PECA, 2); diz("agora entregue na sala", 1); }
        } else {                                /* so vale quem esta com o livro */
            s16 x = ppx(ob_pega - 1) - sala_x, y = ppy(ob_pega - 1) - sala_y;
            if (x > -24 && x < 24 && y > -24 && y < 24) abre_janela();
        }
        break;
    }
}

/* ================================================================== os ataques */
static const char* const tema[19] = {
    "promessas", "matrizes", "pilhas", "clock", "consultas", "exceções", "autômatos", "buscas", "agentes",
    "testes", "semáforos", "escalonador", "", "k-médias", "câmeras", "genomas", "jogos", "", "caramelos"
};
static u8 giro, rajada;

static void ataque(void) {
    u8 i, p, k;
    s16 x;
    if (bullet_count > 58 || --espera) return;
    p = pick_target();
    switch (phase) {
    case 0:                                     /* as folhas da proposta e o rascunho que escorre */
        if (rajada) {
            --rajada;
            solta(boss_px + ((rajada & 1) ? 7 : -7), boss_py + 14, 0, 28, HUK_FOLHA, F_BIG);
            espera = 9;
            if (!rajada) espera = 50;
            return;
        }
        fan(boss_px, boss_py + 10, aim_at(boss_px, boss_py + 10, p), dificil ? 6 : 5, 13, 15, HUK_FOLHA, F_BIG | TGT(p));
        boss_sound();
        espera = dificil ? 62 : 80;
        if (++passo % 3 == 0) rajada = 6;
        break;
    case 1:                                     /* um capitulo da area do orientador, quatro desenhos */
        k = orientador == 255 ? passo & 3 : (orientador + (passo >> 3)) & 3;
        if (!(passo & 7) && orientador != 255) {
            ps_reset(); ps_add("capítulo: "); ps_add(tema[orientador]);
            placar(4, 7);
        }
        ++passo;
        if (k == 0) {                           /* a espiral de dois bracos */
            giro += 17;
            for (i = 0; i < 4; ++i) fire1(boss_px, boss_py + 10, (u8)(giro + (i << 6)), 15, K_BOLA_CIANO, 0);
            espera = 15;
        } else if (k == 1) {                    /* a parede com vao */
            i = 1 + (u8)sorteia(8);
            for (k = 0, x = 14; k < 11; ++k, x += 23)
                if (k != i && k != i + 1) solta(x, 84, 0, 14, K_BLOCO, 0);
            espera = 95;
        } else if (k == 2) {                    /* a rajada mirada */
            k = aim_at(boss_px, boss_py + 10, p);
            for (i = 0; i < 4; ++i) fire1(boss_px, boss_py + 10, k, 16 + (i << 2), K_LOSANGO, TGT(p));
            fan(boss_px, boss_py + 10, k, 4, 22, 17, K_LOSANGO, 0);
            espera = 56;
        } else {                                /* o anel */
            ring(boss_px, boss_py + 10, dificil ? 15 : 12, (u8)rnd(), 14, K_BOLA_ROXA, 0);
            espera = 62;
        }
        play(SFX_DISPARO_A, 1);
        if (dificil) espera -= espera >> 2;
        break;
    case 2:                                     /* a banca pergunta, um de cada vez */
        x = (++passo & 1) ? 32 : 224;
        fan(x, 76, aim_at(x, 76, p), 3, 12, 17, HUK_DUVIDA, F_BIG | TGT(p));
        if (passo % 3 == 0) fan(boss_px, boss_py + 10, 64, dificil ? 7 : 5, 18, 15, HUK_FOLHA, F_BIG);
        boss_sound();
        espera = dificil ? 50 : 66;
        break;
    default:
        if (++passo & 1) ring(boss_px, boss_py + 10, dificil ? 13 : 11, (u8)rnd(), 12, HUK_FOLHA, F_BIG);
        else fan(boss_px, boss_py + 10, aim_at(boss_px, boss_py + 10, p), 3, 15, 21, HUK_MEMORANDO, F_BIG | TGT(p));
        boss_sound();
        espera = dificil ? 64 : 84;
        break;
    }
}

/* ================================================================== o poder do orientador */
/* 15 s sem acertar nada; o modo deus leva o dobro */
#define CARGA (orientador == CH_FERREIRA ? 1800u : 900u)
static const char* const poder[19] = {
    "all()", "for for", "push pop", "HLT", "BEGIN", "catch", "rejeita", "busca", "agentes", "prata", "P(s)",
    "RR", "", "k-médias", "câmera", "hélice", "deus", "", "balas"
};
static u16 pw_carga, pw_t, pw_vistos, pw_nota;
static u8 pw_p, pw_n;
static s16 fz_x[MAXB], fz_y[MAXB];

/* uma Duvida do poder, no lugar livre que houver */
static void duvida(s16 x, s16 y) {
    u8 i;
    if (x < 8 || x > 248) return;
    for (i = 0; i < MAXS; ++i) {
        if (sa[i]) continue;
        sx[i] = x << 4;
        sy[i] = y << 4;
        sk[i] = TA(T_ESTRELA, A_ESTRELA);
        sa[i] = pw_p + 1;
        return;
    }
}

static void para(u8 i, u8 cada) {
    for (; i < MAXB; i += cada) {
        if (!bf[i] || (bf[i] & F_SOLID) || !(bvx[i] | bvy[i])) continue;
        fz_x[i] = bvx[i];
        fz_y[i] = bvy[i];
        bvx[i] = bvy[i] = 0;
    }
}

static void anda_de_novo(u8 i, u8 cada) {
    for (; i < MAXB; i += cada) {
        if (!bf[i] || (bf[i] & F_SOLID) || (bvx[i] | bvy[i])) continue;
        bvx[i] = fz_x[i];
        bvy[i] = fz_y[i];
    }
}

static void barra_do_poder(void) {
    u8 n, i;
    u16 k = pw_carga, sexto = CARGA / 6;
    if (orientador > CH_MAURO || orientador == CH_HUGO) return;
    clear_cols(7, 26, 18);
    ps_reset();
    ps_add("X ");
    ps_add(poder[orientador]);
    ps_ch(' ');
    if (pw_t) {
        ps_add("ativo");
    } else {
        for (n = 0; k >= sexto; k -= sexto) ++n;
        for (i = 0; i < 6; ++i) ps_ch(i < n ? '=' : '-');
    }
    txt(7, 26, pw_t ? 5 : pw_carga >= CARGA ? 1 : 6, ps);
}

static void solta_poder(u8 p) {
    pw_carga = 0;
    pw_p = p;
    pw_n = 0;
    pw_t = 240;
    play(SFX_PONTO_EXTRA, 3);
    fx_add(FX_SPARK, ppx(p), ppy(p) - 16, TA(T_ESTRELA, A_ESTRELA), 24);
    switch (orientador) {
    case CH_LUCAS: pw_t = 96; break;
    case CH_ANDRE: pw_t = 64; break;
    case CH_RICARDO: para(0, 1); parado = 1; pw_t = 150; break;
    case CH_THIAGO: pw_nota = nota; pw_t = 360; break;
    case CH_LUIZINHO: pw_t = 360; break;
    case CH_VLADIMIR: pw_t = 150; break;
    case CH_ARROYO: pw_t = 91; break;
    case CH_JULIO: pw_t = 360; break;
    case CH_MARIALUCIA:                         /* a bala de prata: o cadeado quebra na hora */
        pw_t = 1;
        if (!janela) { folga = 0; abre_janela(); }
        break;
    case CH_GOULART: para(0, 1); break;
    case CH_DANIEL: pw_t = 2; break;
    case CH_MAURO: pw_t = 181; break;
    case CH_FERREIRA: pw_t = 480; pshield[p] = 480; break;
    }
    barra_do_poder();
}

static void atualiza_poder(void) {
    u8 i, p, k;
    s16 x, y, r;
    if (orientador > CH_MAURO || orientador == CH_HUGO) return;
    if (!pw_t) {
        if (pw_carga < CARGA) {
            pw_carga += 1 + 3 * (answered - pw_vistos);
            if (pw_carga >= CARGA) play(SFX_TOQUE, 3);
        } else {
            for (p = 0; p < nplayers; ++p)
                if (pad_new[p] & K_X) { solta_poder(p); break; }
        }
        pw_vistos = answered;
        if (!(boss_t & 31)) barra_do_poder();
        return;
    }
    pw_vistos = answered;
    --pw_t;
    p = pw_p;
    x = ppx(p); y = ppy(p);
    switch (orientador) {
    case CH_LUCAS:                              /* as promessas vao e voltam, e desfazem o que tocam */
        r = pw_t > 48 ? 96 - (s16)pw_t : (s16)pw_t;
        r = 14 + r + (r >> 1);
        come_projeteis(x - r, y - r, x + r, y + r);
        break;
    case CH_ANDRE:                              /* for (i) for (j): uma linha de cinco a cada 8 quadros */
        if (!(pw_t & 7)) { for (i = 0; i < 5; ++i) duvida(x - 32 + ((s16)i << 4), y - 12); play(SFX_TIRO, 0); }
        break;
    case CH_SALLES:                             /* a capivara empilha; no fim, desempilha tudo nele */
        if (pw_t > 30) { pw_n += come_projeteis(x - 24, y - 24, x + 24, y + 24); if (pw_n > 24) pw_n = 24; }
        else if (pw_n && !(pw_t & 1)) { --pw_n; duvida(boss_px + (s16)(pw_n & 3) * 6 - 9, y - 12); }
        break;
    case CH_RICARDO:
        if (!pw_t) { anda_de_novo(0, 1); parado = 0; }
        break;
    case CH_THIAGO:
        if (pw_t) break;
        if (nota < pw_nota) { nota = pw_nota; hud_dirty = 1; message("ROLLBACK: a nota voltou", 5); play(SFX_EXPLICOU, 3); }
        else message("COMMIT", 5);
        break;
    case CH_MAURO:                              /* uma bala por segundo: limpa em volta e adoca a nota */
        if (pw_t % 60) break;
        come_projeteis(x - 44, y - 44, x + 44, y + 44);
        add_nota(100);
        play(SFX_PECA, 2);
        break;
    case CH_VLADIMIR:                           /* o automato rejeita: o que chega perto vira Duvida */
        for (i = come_projeteis(x - 36, y - 36, x + 36, y + 28); i; --i) duvida(x - 24 + (s16)(i & 7) * 7, y - 14);
        break;
    case CH_ARROYO:                             /* a busca binaria: some a metade, e de novo */
        if (pw_t % 30) break;
        for (i = k = 0; i < MAXB; ++i)
            if (bf[i] && !(bf[i] & F_SOLID)) { if (k) bf[i] = 0; k ^= 1; }
        play(SFX_PECA, 2);
        break;
    case CH_JULIO:                              /* os agentes: as Duvidas viram para o alvo */
        r = boss_px;
        for (i = 0; i < ob_n; ++i) if (ob_s[i] != 255 && !janela) { r = bx[ob_s[i]] >> 4; break; }
        r <<= 4;
        for (i = 0; i < MAXS; ++i) {
            if (!sa[i]) continue;
            if (sx[i] < r - 48) sx[i] += 48; else if (sx[i] > r + 48) sx[i] -= 48;
        }
        break;
    case CH_VITOR:                              /* P(s): a porta deixa passar um de cada vez */
        if ((pw_t & 31) > 3) come_projeteis(x - 28, y - 34, x + 28, y - 16);
        break;
    case CH_GOULART:                            /* cada grupo anda o seu quantum */
        if (!pw_t) { anda_de_novo(0, 1); break; }
        k = (u8)pw_t & 15;
        i = (u8)(pw_t >> 4) & 3;
        if (k == 15) anda_de_novo(i, 4);
        else if (k == 0) para(i, 4);
        break;
    case CH_DANIEL:                             /* os quatro grupos: fica um de cada */
        if (pw_t != 1) break;
        for (i = k = 0; i < MAXB; ++i) {
            if (!bf[i] || (bf[i] & F_SOLID)) continue;
            pw_n = 1;
            if (bx[i] > (128 << 4)) pw_n = 2;
            if (by[i] > (130 << 4)) pw_n <<= 2;
            if (k & pw_n) bf[i] = 0;
            k |= pw_n;
        }
        play(SFX_PECA, 2);
        break;
    case CH_MICHEL:                             /* a camera escura: quem cruza a parede volta invertido */
        for (i = (u8)pw_t & 1; i < MAXB; i += 2) {
            if (!bf[i] || (bf[i] & F_SOLID) || bvy[i] <= 0) continue;
            r = by[i] >> 4;
            if (r < y - 34 || r > y - 12) continue;
            r = (bx[i] >> 4) - x;
            if (r < -40 || r > 40) continue;
            bvy[i] = -bvy[i];
            bvx[i] = -bvx[i];
            bf[i] |= F_HARMLESS;
        }
        break;
    case CH_SABRINA:                            /* as duas fitas varrem o campo, de baixo para cima */
        r = 60 + (s16)((pw_t * 3) & 127);
        k = (u8)(pw_t << 3);
        if (pw_t & 1) k += 128;
        r += (s16)(pw_t & 1) << 2;
        come_projeteis(x - 14 + cosm(k, 40), r - 12, x + 14 + cosm(k, 40), r + 12);
        break;
    }
    if (!pw_t) barra_do_poder();
    else if (!(boss_t & 31)) barra_do_poder();
}

static void desenha_poder(void) {
    u8 i, k;
    s16 x = ppx(pw_p), y = ppy(pw_p), r;
    if (!pw_t) return;
    switch (orientador) {
    case CH_LUCAS:
        r = pw_t > 48 ? 96 - (s16)pw_t : (s16)pw_t;
        r = 14 + r + (r >> 1);
        for (i = 0; i < 12; ++i) {
            k = (u8)(i * 21 + (boss_t << 1));
            spr(x - 4 + cosm(k, r), y - 4 + sinm(k, r), TA(T_PROMESSA, A_PROMESSA), 0);
        }
        break;
    case CH_SALLES:
        for (i = 0; i < pw_n && i < 10; ++i) spr(x + 12, y + 4 - (s16)i * 6, K_BLOCO, 0);
        break;
    case CH_VLADIMIR:
        for (i = 0; i < 8; ++i) { k = (i << 5) + (u8)(boss_t << 1); spr(x - 4 + cosm(k, 34), y - 4 + sinm(k, 34), K_BOLA_VERDE, 0); }
        break;
    case CH_VITOR:
    case CH_MICHEL:
        for (i = 0; i < 7; ++i) {
            if (orientador == CH_VITOR && i == 3 && (pw_t & 31) <= 3) continue;
            spr(x - 28 + ((s16)i << 3), y - 28, orientador == CH_VITOR ? K_BLOCO : K_LINHA, 0);
        }
        break;
    case CH_SABRINA:
        for (i = 0; i < 8; ++i) {
            r = 60 + (s16)(((pw_t * 3) + (u16)i * 8) & 127);
            k = (u8)((pw_t << 3) + i * 21);
            if (i & 1) k += 128;
            spr(x - 4 + cosm(k, 40), r - 4, (i & 1) ? K_BOLA_AZUL : K_BOLA_VERMELHA, 0);
        }
        break;
    case CH_MAURO:
        for (i = 0; i < 8; ++i) { k = (i << 5) + (u8)boss_t; r = 60 - (s16)(pw_t % 60); spr(x - 4 + cosm(k, r), y - 4 + sinm(k, r), K_BOLA_LARANJA, 0); }
        break;
    case CH_LUIZINHO:
        spr(x - 14, y - 6, K_SETA, 0);
        spr(x + 6, y - 6, K_SETA, 0);
        break;
    }
}

/* ================================================================== as entradas */
static const char* const nomes[12] = {
    "Lucas", "André", "Salles", "Ricardo", "Thiago", "Luizinho", "Vladimir", "Arroyo", "Júlio", "Maria Lúcia",
    "Vitor", "Goulart"
};

void hugo_begin(void) {
    fases_n = 4;
    tem_exame = 0;
    fase_quadros = 1800;                        /* etapas de 30 s */
    pw_carga = CARGA / 2;
    quest = (u8)sorteia(NQUEST);
}

void hugo_phase(void) {
    u8 i, k;
    quadro_limpo();
    for (i = 0; i < MAXOB; ++i) ob_s[i] = 255;
    ob = OB_NADA;
    ob_n = 0;
    janela = 0;
    folga = 70;
    rodada = passo = rajada = 0;
    espera = 60;
    if (phase == 2) {                           /* a banca: dois, que nao sao o orientador */
        do i = (u8)sorteia(12); while (i == orientador);
        do k = (u8)sorteia(12); while (k == orientador || k == i);
        ps_reset(); ps_add("banca: "); ps_add(nomes[i]); ps_add(" e "); ps_add(nomes[k]);
        placar(4, 7);
    }
}

void hugo_update(void) {
    if (!parado) {
        balanca(phase == 3 ? 70 : 80, phase == 3 ? 60 : 56);
        if (phase_t >= 40) ataque();
    }
    objetivo();
    atualiza_poder();
}

void hugo_draw(void) {
    u8 i, n;
    s16 r;
    if (janela) {                               /* a mira dourada fecha com o tempo */
        r = 18 + (s16)(janela >> 5);
        spr(boss_px - r - 4, boss_py - r - 4, K_BOLA_AMARELA, 0);
        spr(boss_px + r - 4, boss_py - r - 4, K_BOLA_AMARELA, 0);
        spr(boss_px - r - 4, boss_py + r - 4, K_BOLA_AMARELA, 0);
        spr(boss_px + r - 4, boss_py + r - 4, K_BOLA_AMARELA, 0);
    } else {                                    /* o cadeado no peito, e uma placa por coisa a fazer */
        spr(boss_px - 4, boss_py, K_CADEADO, 0);
        n = ob == OB_NADA ? 0 : ob_n || ob == OB_REFS ? ob_falta : 1;
        if (ob == OB_BANCA) n = 1;
        for (i = 0; i < n; ++i) {
            u8 k = (u8)((boss_t << 1) + i * 51);
            spr(boss_px - 4 + cosm(k, 25), boss_py - 4 + sinm(k, 25), TA(T_ESCUDO, A_ESCUDO), 0);
        }
    }
    if (phase == 2) {
        spr(24, 60 + ((boss_t >> 4) & 1), HUK_DUVIDA, 1);
        spr(216, 61 - ((boss_t >> 4) & 1), HUK_DUVIDA, 1);
    }
    switch (ob) {
    case OB_REUNIAO: spr(sala_x - 8, sala_y - 8, HUK_MEMORANDO, 1); break;
    case OB_REFS:
        for (i = 0; i < 5; ++i) if (ob_x[i]) spr(ob_x[i] - 8, ob_y[i] - 8, HUK_REFERENCIA, 1);
        break;
    case OB_ARGUI:
        pontilha(boss_px - 40, boss_py + 88, boss_px + 40, boss_py + 88, 6, K_PONTO);
        break;
    case OB_ENTREGA:
        if (!ob_pega) spr(ob_x[0] - 8, ob_y[0] - 8, HUK_LIVRO, 1);
        else {
            spr(ppx(ob_pega - 1) - 8, ppy(ob_pega - 1) - 26, HUK_LIVRO, 1);
            if (boss_t & 16) spr(sala_x - 4, sala_y - 4, K_SETA, 0);
        }
        break;
    }
    desenha_poder();
}

void hugo_event(void) {
    u8 i, s;
    if (evc_t == EV_PLAYERHIT) {
        if (pw_t && orientador == CH_LUIZINHO) { /* a excecao foi capturada */
            evc_used = 1;
            inv[evc_a] = 40;
            pw_t = 1;
            message("catch (Acerto e) { }", 5);
            for (i = 0; i < 5; ++i) duvida(ppx(evc_a) - 16 + ((s16)i << 3), ppy(evc_a) - 12);
            play(SFX_EXPLICOU, 3);
        } else if (ob_pega == evc_a + 1) {      /* apanhou: o livro volta ao lugar */
            ob_pega = 0;
            diz("o livro caiu: pegue de novo", 4);
        }
        return;
    }
    if (evc_t != EV_DESTR || ob != OB_BANCA) return;
    s = (u8)evc_b;
    for (i = 0; i < 3; ++i) {
        if (ob_s[i] != s) continue;
        ob_s[i] = 255;
        if (i == ob_certa) { abre_janela(); return; }
        tira_objetos();
        ob = OB_NADA;
        clear_row(4);
        diz("resposta errada: outra...", 4);
        ring(boss_px, boss_py + 10, 10, 6, 17, HUK_DUVIDA, F_BIG);
        play(SFX_DANO, 1);
        folga = 50;
        --rodada;                               /* pergunta de novo */
        return;
    }
}

void hugo_end(void) {
    quadro_limpo();
}
