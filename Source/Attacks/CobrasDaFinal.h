//
// A prova da cobra (fogoAmigo = true) na prova final do semestre: a INF 216 editada.
//

#pragma once

#include <cstddef>
#include <vector>

#include "../Motor/Math.h"
#include "../Regras/Variacao.h"
#include "JogosDigitais.h"

/// O fogo amigo vale para todo mundo. A prova e a de sempre (JogosDigitais.h, RegrasTrocadas) - o campo da a volta, o
/// tiro de quem joga volta contra ele e as cobras o perseguem -, com o que falta num jogo da cobrinha: macas. Quem joga
/// tambem come, e ganha um rabo, que o segue. A cobra que bate a cabeca num rabo ou no corpo de outra explode em macas.
/// O rabo e a isca: come-se para ele crescer, e se corta a frente delas. Aqui ficam as contas; quem poe em campo e o
/// Ferreira (FerreiraCobras.cpp).
namespace CobrasDaFinal {

    using JogosDigitais::Campo;
    using RegrasTrocadas::Celula;
    using RegrasTrocadas::Cobra;
    using RegrasTrocadas::Grade;

    // ---- As macas ----

    /// Ha sempre uma de kEntreMacas em kEntreMacas, ate kMacasNoCampo; as que saem de uma cobra que explodiu somem em
    /// kDuraAMaca. A de sempre nasce no meio do campo, longe das cobras e ao alcance de quem joga.
    constexpr float kPrimeiraMaca = 1.4f;
    constexpr float kEntreMacas = 1.7f;
    constexpr int kMacasNoCampo = 2;
    constexpr float kDuraAMaca = 6.0f;
    constexpr float kRaioDaMaca = 26.0f;     ///< a quanto do meio dela quem joga a come
    constexpr float kPremioDaMaca = 0.35f;
    /// Onde nasce uma maca: uma celula livre a no maximo kAlcanceDaMaca celulas de 'aluno'.
    constexpr int kAlcanceDaMaca = 11;
    Celula NasceAMaca(Variacao::Sorteio& s, Celula aluno, const std::vector<const Cobra*>& cobras, Grade g);
    /// As macas em que uma cobra se desfaz: uma a cada kCelulasPorMaca celulas do corpo.
    constexpr int kCelulasPorMaca = 4;
    std::vector<Celula> EmMacas(const Cobra& c);

    // ---- O rabo de quem joga ----

    /// Cada maca vale kPedacosPorMaca pedacos do rabo, ate kMaximoDoRabo, um a cada kEntrePedacos px do caminho. A cobra
    /// que bate nele leva junto os pedacos dali para tras.
    constexpr int kPedacosPorMaca = 3;
    constexpr int kMaximoDoRabo = 15;
    constexpr float kEntrePedacos = 24.0f;
    constexpr float kPedaco = 10.0f;         ///< metade do lado do bloco
    /// O pedaco de 'rabo' em que a cabeca, em 'cabeca', bateu; -1 se em nenhum. Os dois primeiros, colados em quem joga,
    /// nao contam: ali a cobra ja o acertou.
    int OndeBateNoRabo(Vector2 cabeca, const std::vector<Vector2>& rabo);

    // ---- As cobras ----

    /// O que a cobra 'k' persegue: a maca mais perto da cabeca, se ela esta a menos da metade do caminho ate quem joga;
    /// senao, quem joga.
    Celula AlvoDa(const Cobra& c, Celula aluno, const std::vector<Celula>& macas, Grade g);
    /// Um passo, como RegrasTrocadas::Andar; so que, na hora de virar, ela desvia do que ja esta no caminho dela
    /// ('ocupadas': os corpos das outras e o rabo de quem joga). Na reta obrigatoria (kReta), nao: e ai que se fecha
    /// a frente dela.
    void Andar(Cobra& c, Celula alvo, const std::vector<Celula>& ocupadas, Grade g, Variacao::Sorteio& s);
    /// Quais das 'cobras' (nulas, as que nao estao em campo) bateram a cabeca no corpo de outra. Cabeca com cabeca, as
    /// duas.
    std::vector<std::size_t> QuemBateu(const std::vector<const Cobra*>& cobras);
    constexpr float kPremioDaBatida = 1.2f;
    /// Quem comeu cresce kCresceComMaca, e quem explodiu volta kVoltaMaior maior e kVoltaMaisRapida mais rapida, ate
    /// kVezesMaior vezes.
    constexpr int kCresceComMaca = 2;
    /// Ela come a maca que a cabeca alcanca: a da celula dela, ou de uma encostada. So na dela, andaria em volta.
    bool Come(const Cobra& c, Celula maca);
    constexpr int kVoltaMaior = 3;
    constexpr float kVoltaMaisRapida = 0.93f;
    constexpr int kVezesMaior = 3;
}
