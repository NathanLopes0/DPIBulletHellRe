//
// O tutorial da dupla.
//

#include "TutorialDaDupla.h"

#include <algorithm>

namespace TutorialDaDupla {

    Etapa EtapaEm(const float t) {
        float fim = 0.0f;
        for (std::size_t k = 0; k < kEtapas; ++k) {
            fim += kDuracoes[k];
            if (t < fim) return static_cast<Etapa>(k);
        }
        return Etapa::Fim;
    }

    float ComecoDa(const Etapa e) {
        float comeco = 0.0f;
        for (std::size_t k = 0; k < static_cast<std::size_t>(e) && k < kEtapas; ++k) comeco += kDuracoes[k];
        return comeco;
    }

    float NaEtapa(const float t) {
        return std::max(0.0f, t - ComecoDa(EtapaEm(t)));
    }

    float Duracao() {
        return ComecoDa(Etapa::Fim) + kDuracoes[static_cast<std::size_t>(Etapa::Fim)];
    }

    bool PodeAvancar(const Etapa e, const Desempenho& d) {
        if (d.naEtapa < kMinimoNaEtapa) return false;
        switch (e) {
            case Etapa::Presente: return d.presentes > 0;
            case Etapa::Resposta: return d.sincronias > 0;
            case Etapa::Oral:     return d.cercosQuebrados > 0;
            case Etapa::Branco:   return d.explicacoes > 0;
            case Etapa::Juntos:   return d.cortes >= kCortesParaPassar;
            case Etapa::Trabalho: return d.cadeadosAbertos > 0;
            case Etapa::Festa:    return d.tocaAqui > 0;
            case Etapa::Chegada:
            case Etapa::Fim:      return false;
        }
        return false;
    }

    const char* GatilhoDe(const Etapa e) {
        switch (e) {
            case Etapa::Juntos:   return "fio";
            case Etapa::Presente:
            case Etapa::Resposta:
            case Etapa::Oral:
            case Etapa::Branco:
            case Etapa::Trabalho: return "garoa";
            default:              return nullptr;
        }
    }

    float CadenciaDe(const Etapa e) {
        switch (e) {
            case Etapa::Juntos: return 0.9f;
            default:            return 2.2f;
        }
    }

    bool Acabou(const float t) {
        return t >= ComecoDa(Etapa::Fim) + kAplausos;
    }
}
