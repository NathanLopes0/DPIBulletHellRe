//
// O tutorial da dupla: as etapas que ensinam, sem palavras, o que os dois fazem juntos.
//

#pragma once

#include <array>
#include <cstddef>

/// A primeira partida em dupla de uma matricula passa por aqui (requisitos-coop-2.md, D25), com o
/// professor generico da INF 191 - logo depois do tutorial de sempre, para quem e novo. Cada etapa
/// ensina uma coisa com desenho, e acaba antes do tempo quando a dupla ja mostrou o que ela ensina,
/// como no tutorial do solo (Tutorial.h):
///   - o presente: o Ponto Extra na mao, o Botao 2 em cima e o tracejado ate o colega;
///   - a resposta: o anel do convite acende no parceiro, com o Botao 2 (D17);
///   - a oral: o cerco num aluno; no outro, o Botao 1 e a seta ate o cerco (D23);
///   - o branco: o professor provoca o branco num aluno; no outro, a linha ate o colega (D19);
///   - juntos: os dois Botoes 4 e a linha entre os dois, e a chuva que o fio desfaz (D21);
///   - o trabalho: o cadeado duplo, com o Botao 1 e a seta de cada aluno ate a sua metade (D22);
///   - a festa: o medidor solta o estudo em grupo, e os dois Botoes 3 - o toca aqui (D18).
/// Nao conhece batalha, aluno nem SDL.
namespace TutorialDaDupla {

    enum class Etapa { Chegada, Presente, Resposta, Oral, Branco, Juntos, Trabalho, Festa, Fim };
    constexpr std::size_t kEtapas = 9;

    /// O mais que cada etapa dura, na ordem de Etapa: quem nao mostra o que ela ensina passa assim mesmo.
    constexpr std::array<float, kEtapas> kDuracoes{3.0f, 14.0f, 14.0f, 16.0f, 16.0f, 16.0f, 16.0f, 6.0f, 6.0f};

    /// A etapa 't' segundos depois de a parte da dupla comecar, e quanto dela ja passou.
    Etapa EtapaEm(float t);
    float NaEtapa(float t);
    float ComecoDa(Etapa e);
    /// A soma das etapas: a barra do tempo da parte da dupla.
    float Duracao();

    /// O que a dupla ja fez desde que a etapa comecou.
    struct Desempenho {
        float naEtapa = 0.0f;
        int presentes = 0;
        int sincronias = 0;
        int cercosQuebrados = 0;
        int explicacoes = 0;
        int cortes = 0;
        int cadeadosAbertos = 0;
        int tocaAqui = 0;
    };
    /// Se a etapa pode acabar agora: a dupla ja mostrou o que ela ensina - um presente, uma
    /// sincronia, um cerco quebrado, uma explicacao, kCortesParaPassar cortes, o cadeado aberto, o
    /// toca aqui. Nunca antes de kMinimoNaEtapa, para o desenho dela ser visto. A chegada e o fim
    /// tem o tempo deles.
    constexpr float kMinimoNaEtapa = 3.0f;
    constexpr int kCortesParaPassar = 3;
    bool PodeAvancar(Etapa e, const Desempenho& d);

    /// O professor puxa o momento de cada etapa depois disto, com o desenho dela ja na tela: o cerco,
    /// o branco e o cadeado.
    constexpr float kComecoDoMomento = 1.0f;
    /// Se a etapa tem uma chuva (o gatilho do professor) e em que ritmo: a do fio, que so se desfaz
    /// com os dois em foco; nas outras, uma garoa mansa, para haver o que desviar.
    const char* GatilhoDe(Etapa e);
    float CadenciaDe(Etapa e);

    /// O professor encerra a prova kAplausos segundos depois de o Fim comecar.
    constexpr float kAplausos = 4.0f;
    bool Acabou(float t);
}
