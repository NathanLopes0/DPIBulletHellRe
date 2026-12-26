//
// As contas dos cosmeticos da tela da prova.
//

#include "EnfeitesDaTela.h"

#include <algorithm>
#include <cmath>

namespace EnfeitesDaTela {

namespace {
    /// Quanto a janela da loja leva para ir e voltar (s).
    constexpr float kVoltaDaVitrine = 16.0f;
    constexpr float kVolta = 6.2831853f;
}

float SobraDoLado(const int larguraReal, const int alturaReal, const int largura, const int altura) {
    if (larguraReal <= 0 || alturaReal <= 0 || largura <= 0 || altura <= 0) return 0.0f;
    const float escala = std::min(static_cast<float>(larguraReal) / static_cast<float>(largura),
                                  static_cast<float>(alturaReal) / static_cast<float>(altura));
    return std::max(0.0f, (static_cast<float>(larguraReal) / escala - static_cast<float>(largura)) / 2.0f);
}

int AlturaDaVitrine(const float t, const int janela) {
    const float caminho = static_cast<float>(std::max(0, kAlturaDoLado - janela));
    return static_cast<int>(std::lround(caminho * (0.5f - 0.5f * std::cos(kVolta * t / kVoltaDaVitrine))));
}

std::optional<Pecas> PecasDaBarra(const int largura, const int ponta, const int quadros) {
    const int ladrilhos = largura - ponta * quadros;
    if (ponta < 0 || quadros < 1 || ladrilhos <= 0 || ladrilhos % 2 != 0) return std::nullopt;
    return Pecas{ladrilhos / 2, ponta, quadros};
}

int Ponta(const int xNota, const int larguraDaBarra, const int larguraDaPonta, const int alem) {
    constexpr int kSobra = kFolga * kEscala;
    const int ate = std::max(-kSobra, larguraDaBarra + kSobra - larguraDaPonta);
    return std::clamp(xNota + alem - larguraDaPonta, -kSobra, ate);
}

}
