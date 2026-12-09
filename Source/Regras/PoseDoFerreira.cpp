//
// A animacao do Ferreira: uma para cada comando dele.
//

#include "PoseDoFerreira.h"

#include <array>

namespace PoseDoFerreira {

namespace {
    // As etapas de cada prova, na ordem de Assets/Attacks/ferreira/fases.json.
    constexpr std::array<const char*, 6> kInterface = {"Abertura", "BarraSobe", "BarraJoga", "Musica", "Camera",
                                                       "Inimigo"};
    constexpr std::array<const char*, 4> kRegras = {"Inversao", "FogoAmigo", "Fps", "SaveLoad"};
    constexpr std::array<const char*, 4> kLancamento = {"Hitbox", "Crash", "Frota", "Creditos"};
    constexpr int kLadosDaFisica = 4;

    template <size_t N>
    std::string Da(const std::array<const char*, N>& nomes, const int etapa) {
        if (etapa < 0 || etapa >= static_cast<int>(N)) return {};
        return nomes[static_cast<size_t>(etapa)];
    }

    const char* NomeDoLado(const Plataforma::Lado lado) {
        switch (lado) {
            case Plataforma::Lado::Esquerda: return "Esquerda";
            case Plataforma::Lado::Cima: return "Cima";
            case Plataforma::Lado::Direita: return "Direita";
            case Plataforma::Lado::Baixo: break;
        }
        return "Baixo";
    }
}

std::string Comando(const Prova prova, const int etapa, const Plataforma::Lado lado) {
    switch (prova) {
        case Prova::Interface: return Da(kInterface, etapa);
        case Prova::Regras: return Da(kRegras, etapa);
        case Prova::Lancamento: return Da(kLancamento, etapa);
        case Prova::Fisica:
            if (etapa < 0 || etapa >= kLadosDaFisica) return {};
            return std::string("Gravidade") + NomeDoLado(lado);
    }
    return {};
}

float Ritmo(const std::string& comando) {
    if (comando == "Crash") return kRitmoDaTravada;
    if (comando == "Fps") return kRitmoDoFps;
    return kRitmo;
}

}
