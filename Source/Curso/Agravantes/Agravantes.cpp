//
// As regras puras dos agravantes do semestre. Ver Agravantes.h.
//

#include "Agravantes.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace Agravantes {

    std::optional<Id> DaMateria(const std::string& codigo) {
        if (codigo == "INF420") return Id::MapaDeCalor;
        return std::nullopt;
    }

    int Nivel(const int nivel) { return std::clamp(nivel, 1, 3); }

    bool Derrubavel(const int n) { return n >= 0 && n % kDerrubavelACada == kDerrubavelACada - 1; }

    namespace {
        template <typename T>
        T PorNivel(const int nivel, const std::array<T, 3>& valores) {
            return valores[static_cast<std::size_t>(Nivel(nivel) - 1)];
        }
    }

    float MapaDeCalor::Periodo(const int nivel) { return PorNivel<float>(nivel, {7.0f, 5.5f, 4.5f}); }
    int MapaDeCalor::Tiros(const int nivel) { return PorNivel<int>(nivel, {3, 4, 5}); }
    float MapaDeCalor::Rapidez(const int nivel) { return PorNivel<float>(nivel, {70.0f, 85.0f, 100.0f}); }

    MapaDeCalor::Mapa::Mapa() : mCalor(static_cast<std::size_t>(kColunas * kLinhas), 0.0f) {}

    void MapaDeCalor::Mapa::Aquecer(const int coluna, const int linha, const float dt) {
        if (dt <= 0.0f) return;
        const float esquece = std::pow(0.5f, dt / kMeiaVida);
        for (float& c : mCalor) c *= esquece;
        if (coluna < 0 || coluna >= kColunas || linha < 0 || linha >= kLinhas) return;
        mCalor[static_cast<std::size_t>(linha * kColunas + coluna)] += dt;
    }

    float MapaDeCalor::Mapa::Calor(const int coluna, const int linha) const {
        if (coluna < 0 || coluna >= kColunas || linha < 0 || linha >= kLinhas) return 0.0f;
        return mCalor[static_cast<std::size_t>(linha * kColunas + coluna)];
    }

    std::optional<std::pair<int, int>> MapaDeCalor::Mapa::MaisQuente() const {
        std::optional<std::pair<int, int>> melhor;
        float maior = 0.0f;
        for (int l = 0; l < kLinhas; ++l) {
            for (int c = 0; c < kColunas; ++c) {
                const float v = Calor(c, l);
                if (v > maior) {
                    maior = v;
                    melhor = std::make_pair(c, l);
                }
            }
        }
        return melhor;
    }

    std::pair<int, int> MapaDeCalor::Celula(const Vector2 onde, const Vector2 minimo, const Vector2 maximo) {
        const float largura = maximo.x - minimo.x;
        const float altura = maximo.y - minimo.y;
        const int c = largura > 0.0f ? static_cast<int>(std::floor((onde.x - minimo.x) / largura * kColunas)) : 0;
        const int l = altura > 0.0f ? static_cast<int>(std::floor((onde.y - minimo.y) / altura * kLinhas)) : 0;
        return {std::clamp(c, 0, kColunas - 1), std::clamp(l, 0, kLinhas - 1)};
    }
}
