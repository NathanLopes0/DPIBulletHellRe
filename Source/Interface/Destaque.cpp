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

    /// Em quantos degraus cada movimento passa.
    constexpr int kPassosDoPulso = 3;
    constexpr int kPassosDaTrilha = 3;
    constexpr int kPassosDoReflexo = 20;
    constexpr int kPassosDaVirada = 5;
    constexpr int kPassosDoVoo = 9;
    constexpr int kPassosDaOnda = 4;

    /// Uma distancia no pixel mais perto.
    float NaGrade(const float x) {
        constexpr auto kLado = static_cast<float>(Destaque::kPixel);
        return kLado * std::round(x / kLado);
    }
}

namespace Destaque {

    float EmPassos(const float x, const int passos) {
        const auto n = static_cast<float>(std::max(1, passos));
        return std::round(DeZeroAUm(x) * n) / n;
    }

    int QuadroEm(const float t, const float porSegundo, const int quantos) {
        return static_cast<int>(std::max(0.0f, t) * porSegundo) % std::max(1, quantos);
    }

    int FolgaDoCursor(const float t) {
        constexpr float kQuadro = 0.04f;
        constexpr int kDeFora = 3;
        const int quadro = static_cast<int>(std::max(0.0f, t) / kQuadro);
        if (quadro < kDeFora) return kDeFora - quadro;
        return QuadroEm(t, 3.0f, 2);
    }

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
        return EmPassos(0.5f - 0.5f * std::cos(Math::TwoPi * t / kPulso), kPassosDoPulso);
    }

    float Entrada(const float t, const int k) {
        const float parte = kAtrasoDaEntrada + kEntreEntradas * static_cast<float>(std::max(0, k));
        return DeZeroAUm((t - parte) / kDuracaoDaEntrada);
    }

    float DeslocamentoDaEntrada(const float andamento) {
        return NaGrade(kDescida * (1.0f - Estalo(andamento)));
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
        p.aceso = 1.0f - EmPassos(apagando / kTrilhaApaga, kPassosDaTrilha);
        p.estalo = 1.0f - EmPassos((agora - acende) / kDuracaoDoEstalo, kPassosDaTrilha);
        return p;
    }

    float Reflexo(const float t) {
        const float agora = std::fmod(std::max(0.0f, t), kEntreReflexos);
        return agora < kDuracaoDoReflexo ? EmPassos(agora / kDuracaoDoReflexo, kPassosDoReflexo) : -1.0f;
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
        v.largura = EmPassos(std::fabs(std::cos(Math::Pi * u)), kPassosDaVirada);
        v.descida = DeslocamentoDaEntrada(u);
        return v;
    }

    float Desfeita(const float desdeAEscolha) { return DeZeroAUm(desdeAEscolha / kDesfaz); }

    float Voo(const float desdeAEscolha, const float anuncio) {
        const float parte = anuncio - kPousado - kVoo;
        const float u = DeZeroAUm((desdeAEscolha - parte) / kVoo);
        return EmPassos(u * u, kPassosDoVoo);
    }

    float EscalaNoVoo(const float voo) { return 1.0f - (1.0f - kEscalaNoCaderno) * DeZeroAUm(voo); }

    Onda OndaDaCarta(const float desdeAEscolha, const int k) {
        const float u = (desdeAEscolha - kEntreOndas * static_cast<float>(k)) / kVidaDaOnda;
        if (u < 0.0f || u >= 1.0f) return {};
        const float aberta = 1.0f - (1.0f - u) * (1.0f - u);   // sai rapido, e freia
        return {NaGrade(kAlcanceDaOnda * aberta), std::ceil((1.0f - u) * kPassosDaOnda) / kPassosDaOnda};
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
