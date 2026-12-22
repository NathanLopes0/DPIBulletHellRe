//
// O movimento das telas de escolha.
//

#include "Destaque.h"

#include <algorithm>
#include <cmath>

#include "../Motor/Math.h"

namespace {
    float DeZeroAUm(const float x) { return std::clamp(x, 0.0f, 1.0f); }

    /// Quanto do passo leva o estalo de quem acendeu.
    constexpr float kDuracaoDoEstalo = 0.28f;
}

namespace Destaque {

    float Suave(const float x) {
        const float u = DeZeroAUm(x);
        return u * u * (3.0f - 2.0f * u);
    }

    float Estalo(const float x) {
        const float u = DeZeroAUm(x);
        // A curva classica de quem passa do lugar e volta; com este puxao, passa kPassada.
        constexpr float kPuxao = 1.70158f;
        const float v = u - 1.0f;
        return 1.0f + (kPuxao + 1.0f) * v * v * v + kPuxao * v * v;
    }

    float Andar(const float foco, const bool comOCursor, const float deltaTime) {
        const float passo = deltaTime / kFoco;
        return DeZeroAUm(foco + (comOCursor ? passo : -passo));
    }

    float Pulso(const float t) {
        return 0.5f - 0.5f * std::cos(Math::TwoPi * t / kPulso);
    }

    float Entrada(const float t, const int k) {
        const float parte = kAtrasoDaEntrada + kEntreEntradas * static_cast<float>(std::max(0, k));
        return DeZeroAUm((t - parte) / kDuracaoDaEntrada);
    }

    float DeslocamentoDaEntrada(const float andamento) {
        return kDescida * (1.0f - Estalo(andamento));
    }

    float VoltaDaTrilha(const int quantos) {
        return kEntrePassos * static_cast<float>(std::max(1, quantos)) + kTrilhaAcesa + kTrilhaApaga;
    }

    Passo PassoDaTrilha(const float t, const int k, const int quantos) {
        const float volta = VoltaDaTrilha(quantos);
        const float agora = std::fmod(std::max(0.0f, t), volta);
        const float acende = kEntrePassos * static_cast<float>(k);
        if (agora < acende) return {};

        Passo p;
        const float apagando = agora - (volta - kTrilhaApaga);
        p.aceso = 1.0f - Suave(apagando / kTrilhaApaga);
        p.estalo = 1.0f - DeZeroAUm((agora - acende) / kDuracaoDoEstalo);
        return p;
    }

    float Reflexo(const float t) {
        const float agora = std::fmod(std::max(0.0f, t), kEntreReflexos);
        return agora < kDuracaoDoReflexo ? Suave(agora / kDuracaoDoReflexo) : -1.0f;
    }

    float AndamentoDaVirada(const float t, const int k) {
        const float parte = kAtrasoDaEntrada + kEntreCartas * static_cast<float>(std::max(0, k));
        return DeZeroAUm((t - parte) / kDuracaoDaVirada);
    }

    Virada ViradaEm(const float andamento) {
        const float u = DeZeroAUm(andamento);
        Virada v;
        v.frente = u >= 0.5f;
        // De lado no meio do caminho; a largura de uma carta que gira e o cosseno do angulo dela.
        v.largura = std::fabs(std::cos(Math::Pi * u));
        v.descida = DeslocamentoDaEntrada(u);
        return v;
    }

    float Desfeita(const float desdeAEscolha) { return DeZeroAUm(desdeAEscolha / kDesfaz); }

    float Voo(const float desdeAEscolha, const float anuncio) {
        const float parte = anuncio - kPousado - kVoo;
        const float u = DeZeroAUm((desdeAEscolha - parte) / kVoo);
        return u * u;
    }

    float EscalaNoVoo(const float voo) { return 1.0f - (1.0f - kEscalaNoCaderno) * DeZeroAUm(voo); }

    Onda OndaDaCarta(const float desdeAEscolha, const int k) {
        const float u = (desdeAEscolha - kEntreOndas * static_cast<float>(k)) / kVidaDaOnda;
        if (u < 0.0f || u >= 1.0f) return {};
        const float aberta = 1.0f - (1.0f - u) * (1.0f - u);   // sai rapido, e freia
        return {kAlcanceDaOnda * aberta, 1.0f - u};
    }

    std::vector<NaFila> Fila(const std::vector<float>& focos, const float largura) {
        std::vector<NaFila> fila;
        float total = -kVaoDaFila;   // um vao a menos que as cartas
        for (const float foco : focos) {
            fila.push_back({0.0f, kEncolhida + (1.0f - kEncolhida) * Suave(foco)});
            total += largura * fila.back().escala + kVaoDaFila;
        }
        float esquerda = -total / 2.0f;
        for (NaFila& carta : fila) {
            const float dela = largura * carta.escala;
            carta.x = esquerda + dela / 2.0f;
            esquerda += dela + kVaoDaFila;
        }
        return fila;
    }
}
