//
// O Ponto Extra: o bolso, a estrela que cai e a onda; no co-op, o feixe ate o parceiro e o escudo em volta dele.
//

#pragma once

#include <vector>

#include "../Motor/Math.h"
#include "Nota.h"

/// Em dupla, o Ponto Extra e do outro (Battle::AoGastarPontoExtra).
namespace PontoExtra {

    /// O raio do escudo, do centro do aluno. Um pouco maior que o sprite: o projetil some antes de
    /// encostar, e e isso que se le como escudo.
    constexpr float kRaioDoEscudo = 56.0f;

    /// Quanto o feixe leva de quem gastou ate o parceiro, e quanto o rastro
    /// leva para se apagar depois de chegar.
    constexpr float kViagemDoFeixe = 0.35f;
    constexpr float kRastroDoFeixe = 0.4f;

    /// A fracao do caminho que a cabeca do feixe ocupa: um traco curto, e nao
    /// a linha inteira acendendo de uma vez.
    constexpr float kTamanhoDoFeixe = 0.25f;

    /// Se um projetil de raio 'raio' em 'projetil' encosta no escudo de quem esta em 'centro'.
    bool NoEscudo(Vector2 centro, Vector2 projetil, float raio);

    /// O anel do escudo como 'lados' segmentos: pares (de, ate).
    std::vector<std::pair<Vector2, Vector2>> Anel(Vector2 centro, float raio, int lados = 24);

    /// O que o feixe desenha 't' segundos depois do Ponto Extra.
    struct Feixe {
        bool cabeca = false;      ///< a cabeca ainda viaja
        Vector2 cabecaDe, cabecaAte;
        float rastro = 0.0f;      ///< de 1 (aceso) a 0 (apagado): a linha inteira
    };

    /// O feixe de 'de' ate 'ate' no instante 't'. Depois de kViagemDoFeixe + kRastroDoFeixe ele nao
    /// desenha mais nada.
    Feixe FeixeEm(Vector2 de, Vector2 ate, float t);

    /// Se o feixe ainda desenha alguma coisa no instante 't'.
    bool FeixeAceso(float t);

    // ---- O bolso ----

    /// O bolso de um aluno: com quantos Pontos Extras ele comeca a prova, quantos cabem e ate onde ele desce.
    /// O padrao e o de sempre. Com 'cabem' zero ele esta fechado: nao pega, nao ganha e nao gasta nenhum
    /// (o semestre, antes do primeiro aprendizado da classe). Com 'menor' abaixo de zero ele gasta fiado, e
    /// o proximo que entra paga a divida.
    struct Bolso {
        int comeca = 1;
        int cabem = 3;
        int menor = 0;
    };

    /// O bolso com mais um, para quem tem 'tem': cheio, o mesmo.
    [[nodiscard]] int MaisUm(const Bolso& bolso, int tem);

    // ---- O Ponto Extra de solo ----

    /// A cada quantos acertos no professor ele deixa cair um Ponto Extra: 80, com uma folga
    /// sorteada de 8 para cima ou para baixo.
    constexpr int kAcertosParaCair = 80;
    constexpr int kFolgaDaQueda = 8;

    /// Quanto o aluno fica sem atirar depois de um Ponto Extra de solo.
    constexpr float kSobrecarga = 1.5f;

    /// No co-op, quanto o parceiro fica imune e com o escudo - e quanto quem gastou espera para
    /// gastar outro.
    constexpr float kImunidadeDoPresente = 3.0f;

    // ---- A sincronia ----

    /// Na dupla, os dois gastando o Ponto Extra com ate esta diferenca e a sincronia: alem dos dois
    /// escudos, a onda do solo sai do meio dos dois (Battle::AoGastarPontoExtra). Folgada o
    /// bastante para um "Agora!" falado em voz alta. E a janela de quando a sincronia era so
    /// combinada, sem convite - a da condicao sem-convite.
    constexpr float kJanelaDaSincronia = 0.5f;

    /// A sincronia como resposta (requisitos-coop-2.md, D17): quem gasta o Ponto Extra acende o do
    /// parceiro, e o anel do convite se fecha nesta janela. Responder e mais facil que combinar - por
    /// isso ela e maior -, e ainda cabe com folga no escudo do presente e na espera entre dois gastos
    /// do mesmo aluno: cada gasto continua valendo uma sincronia so.
    constexpr float kJanelaDaResposta = 1.2f;

    /// O instante de quem ainda nao gastou nenhum.
    constexpr float kNuncaGastou = -1.0e9f;

    /// Quem gasta em 'agora' sincroniza com o parceiro, que gastou o dele em 'doParceiro', se a
    /// diferenca cabe em 'janela'?
    bool EmSincronia(float agora, float doParceiro, float janela = kJanelaDaSincronia);

    /// O convite de quem gastou em 'deQuem', 'agora': quanto do anel ainda falta fechar, de 1 (acabou
    /// de acender) a 0 (fechou - ou nunca acendeu).
    [[nodiscard]] float RestoDoConvite(float agora, float deQuem, float janela = kJanelaDaResposta);

    /// O intervalo entre dois tiros do aluno (Player::Atirar).
    constexpr float kEntreTiros = 0.12f;

    /// Quantos tiros o aluno daria em 'sobrecarga' segundos.
    int TirosNaSobrecarga(float sobrecarga = kSobrecarga, float entreTiros = kEntreTiros);

    /// A nota depois de 'tiros' acertos de 'porAcerto' bruto cada, partindo de 'nota', com
    /// 'acertosSofridos' (o teto por dano vale).
    float NotaDepois(float nota, int acertosSofridos, float porAcerto, int tiros);

    /// A onda do Ponto Extra: a rapidez com que o raio cresce, e ate onde.
    constexpr float kRapidezDaOnda = 1500.0f;
    constexpr float kDuracaoDaOnda = 1.0f;
    [[nodiscard]] inline float RaioDaOnda(const float t) { return t * kRapidezDaOnda; }

    /// O alcance de uma onda (px): kTelaToda, a de sempre, sem fim; com outro, a onda curta de alguns
    /// aprendizados do semestre, que so limpa em volta. Ela abre mais devagar, para se ver ate onde vai, e
    /// logo depois de chegar la se apaga - nao fica no campo como um escudo.
    constexpr float kTelaToda = 0.0f;
    constexpr float kRapidezDaCurta = 900.0f;
    constexpr float kCurtaSeApaga = 0.12f;
    [[nodiscard]] float RaioDaOnda(float t, float alcance);
    [[nodiscard]] float DuracaoDaOnda(float alcance);
    /// Quao acesa ela esta (0 a 1): a de tela toda apaga enquanto abre; a curta, so depois de chegar.
    [[nodiscard]] float BrilhoDaOnda(float t, float alcance);

    // ---- A estrela que cai (ExtraPointItem) ----

    /// A estrela nasce com um pulinho para longe do chao e cai acelerando kGravidadeDaEstrela por
    /// segundo, ate kQuedaDaEstrela: devagar, para dar tempo de ir busca-la.
    constexpr float kPuloDaEstrela = 150.0f;
    constexpr float kGravidadeDaEstrela = 300.0f;
    constexpr float kQuedaDaEstrela = 100.0f;

    struct Estrela {
        Vector2 posicao;
        Vector2 velocidade;
    };

    /// Perto de um aluno com lugar no bolso, a estrela e puxada para ele: a menos de kPuxaDe px, por cima da queda, com
    /// kPuxaDeLonge px/s na borda ate kPuxaDePerto nele. O aluno anda mais depressa (300): e uma ajuda para quem
    /// foi busca-la, e nao a busca - a que vem sozinha de qualquer lugar e o DMA.
    constexpr float kPuxaDe = 150.0f;
    constexpr float kPuxaDeLonge = 60.0f;
    constexpr float kPuxaDePerto = 240.0f;

    /// Quanto a estrela em 'estrela' anda em 'dt' puxada para 'aluno': zero longe dele, e nunca passa dele.
    [[nodiscard]] Vector2 Puxao(Vector2 estrela, Vector2 aluno, float dt);

    /// O jogo de plataforma do Lucas Ferreira (Plataforma.h, INF 216): a estrela cai para o lado da
    /// gravidade 'g' (unitario) e para no chao, em vez de sair do campo. 'chao' e onde o centro dela
    /// para, contado ao longo de 'g' - Vector2::Dot(ponto, g) - e e o mesmo do centro do aluno em pe,
    /// para que andar ate ela baste. Recebe a estrela depois do quadro de 'dt' (o corpo ja a moveu) e
    /// devolve a velocidade do quadro seguinte; a que chegou ao chao (meio pixel de folga) ou passou
    /// dele fica nele, parada.
    [[nodiscard]] Estrela CairAteOChao(Estrela e, Vector2 g, float chao, float dt);
}
