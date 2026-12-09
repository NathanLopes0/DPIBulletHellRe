//
// A animacao do Ferreira: uma para cada comando dele.
//

#include "PoseDoFerreira.h"

#include <array>

namespace PoseDoFerreira {

namespace {
    // As etapas da barra, na ordem de Assets/Attacks/ferreira/fases.json.
    constexpr std::array<const char*, 3> kBarra = {"Abertura", "BarraSobe", "BarraJoga"};
    constexpr int kLadosDaFisica = 4;

    const char* NomeDoLado(const Plataforma::Lado lado) {
        switch (lado) {
            case Plataforma::Lado::Esquerda: return "Esquerda";
            case Plataforma::Lado::Cima: return "Cima";
            case Plataforma::Lado::Direita: return "Direita";
            case Plataforma::Lado::Baixo: break;
        }
        return "Baixo";
    }

    // As provas sem etapas so tem a etapa 0.
    std::string So(const char* nome, const int etapa) {
        return etapa == 0 ? std::string(nome) : std::string();
    }
}

std::string Comando(const Prova prova, const int etapa, const Plataforma::Lado lado) {
    switch (prova) {
        case Prova::Barra:
            if (etapa < 0 || etapa >= static_cast<int>(kBarra.size())) return {};
            return kBarra[static_cast<size_t>(etapa)];
        case Prova::Camera: return So("Camera", etapa);
        case Prova::Fisica:
            if (etapa < 0 || etapa >= kLadosDaFisica) return {};
            return std::string("Gravidade") + NomeDoLado(lado);
        case Prova::FogoAmigo: return So("FogoAmigo", etapa);
        case Prova::Fps: return So("Fps", etapa);
        case Prova::Save: return So("SaveLoad", etapa);
        case Prova::Poderes: return {};
        case Prova::Creditos: return So("Creditos", etapa);
    }
    return {};
}

float Ritmo(const std::string& comando) {
    if (comando == "Fps") return kRitmoDoFps;
    return kRitmo;
}

}
