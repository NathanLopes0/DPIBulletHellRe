//
// O relatorio da simulacao: a nota a cada 60 quadros de luta, e o fim.
//

#include "RelatorioDaSimulacao.h"

#include <cstdio>
#include <cstdlib>

#include "Battle.h"
#include "../../Motor/Game.h"
#include "../../Simulacao/PilotoQuePreve.h"

namespace {
    /// O piloto que preve, se este processo e uma das copias em que ele joga os futuros: elas nao relatam.
    PilotoQuePreve* NumaCopia(Battle& b) {
        PilotoQuePreve* preve = b.GetGame()->Preve();
        return preve && preve->NumaCopia() ? preve : nullptr;
    }
}

void RelatorioDaSimulacao::AoAntesDasColisoes(Battle& b) {
    if (NumaCopia(b)) return;
    if (++mQuadros % 60 != 0) return;
    std::printf("q%05d nota=%.4f sofridos=%d\n", mQuadros, static_cast<double>(b.NotaAtual()),
                b.AcertosSofridos());
    std::fflush(stdout);
}

void RelatorioDaSimulacao::AoAcertarOProfessor(Battle&, const Actor*, const bool ouviu) {
    if (ouviu) ++mAcertosDados;
}

void RelatorioDaSimulacao::AoDecidir(Battle& b, const bool aprovado) {
    if (auto* preve = NumaCopia(b)) preve->AcabarACopia(b.NotaComAFaseFechada(), b.AcertosSofridos(), aprovado);
    std::printf("FIM nota=%.4f acertos_sofridos=%d acertos_dados=%d aprovado=%d\n",
                static_cast<double>(b.NotaAtual()), b.AcertosSofridos(), mAcertosDados, aprovado ? 1 : 0);
    // A do resultado: a ultima fase, se limpa, ainda paga (Battle::EncerrarBatalha).
    std::printf("RESULTADO nota=%.4f\n", static_cast<double>(b.NotaComAFaseFechada()));
    if (const auto* preve = b.GetGame()->Preve()) std::printf("PREVE desvios=%d\n", preve->Desvios());
    // O que o fio da dupla desfez, so quando desfez (a dupla em foco, --em-foco): sem ele, a saida
    // e a de sempre, e a linha de base nao muda.
    if (b.Feitos().cortes > 0) std::printf("FIO cortes=%d\n", b.Feitos().cortes);
    std::fflush(stdout);
    // Antes de gravar: a medida e so da batalha, e seguir para o resultado gastaria tempo e
    // escreveria fichas e tentativas de teste na pasta de saves.
    if (mSairNoFim) std::exit(0);
}
