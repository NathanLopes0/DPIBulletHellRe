//
// O desenho com defeito (Defeito.h).
//

#include "Defeito.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace Defeito {

    namespace {
        /// Um numero de 0 a 1 que parece sorteado, da semente e de 'k'.
        float Acaso(const std::uint32_t semente, const std::uint32_t k) {
            std::uint32_t x = semente * 0x9E3779B1u + k * 0x85EBCA77u + 0x27D4EB2Fu;
            x ^= x >> 15;
            x *= 0x2C1B3C6Du;
            x ^= x >> 12;
            x *= 0x297A2D39u;
            x ^= x >> 15;
            return static_cast<float>(x >> 8) / 16777216.0f;
        }

        /// O instante de 'relogio' em pedacos de 1/porSegundo.
        std::uint32_t Pedaco(const float relogio, const float porSegundo) {
            return static_cast<std::uint32_t>(std::max(0.0f, std::floor(relogio * porSegundo)));
        }
    }

    std::uint32_t Semente(const int k, const float relogio) { return Pedaco(relogio, kPorSegundo) * 64u + static_cast<std::uint32_t>(k); }

    float Tique(const int k, const float relogio) {
        // Um em cada cinco pedacos de um quinto de segundo, e nao no mesmo de todas.
        constexpr float kPedacos = 5.0f;
        const std::uint32_t pedaco = Pedaco(relogio, kPedacos) * 64u + static_cast<std::uint32_t>(k);
        if (Acaso(pedaco, 1u) > 0.2f) return 0.0f;
        return 0.5f + 0.5f * Acaso(pedaco, 2u);
    }

    std::vector<Faixa> Faixas(const float forca, const std::uint32_t semente) {
        const float f = std::clamp(forca, 0.0f, 1.0f);
        std::vector<Faixa> faixas;
        float de = 0.0f;
        for (std::uint32_t k = 0; de < 1.0f; ++k) {
            Faixa x;
            x.de = de;
            x.ate = de + 0.08f + 0.20f * Acaso(semente, 10u * k + 3u);
            // O resto que sobraria no pe vai junto com a ultima.
            if (x.ate > 0.93f) x.ate = 1.0f;
            const float meio = (x.de + x.ate) / 2.0f, longe = std::fabs(2.0f * meio - 1.0f);
            const float maximo = kForaNoMeio + (kMaximoDeFora - kForaNoMeio) * longe;
            // Com pouca forca poucas saem; as outras ficam no lugar.
            const bool sai = Acaso(semente, 10u * k + 4u) < 0.25f + 0.6f * f;
            x.fora = sai ? f * maximo * (2.0f * Acaso(semente, 10u * k + 5u) - 1.0f) : 0.0f;
            if (Acaso(semente, 10u * k + 6u) < 0.22f * f) x.cor = Acaso(semente, 10u * k + 7u) < 0.5f ? Faixa::Cor::Ciano : Faixa::Cor::Magenta;
            faixas.push_back(x);
            de = x.ate;
        }
        return faixas;
    }

    float Separacao(const float forca, const std::uint32_t semente) {
        const float f = std::clamp(forca, 0.0f, 1.0f);
        return 0.03f + f * (0.04f + 0.08f * Acaso(semente, 901u));
    }

    std::vector<SemTextura> Buracos(const float forca, const std::uint32_t semente) {
        const float f = std::clamp(forca, 0.0f, 1.0f);
        std::vector<SemTextura> b;
        for (std::uint32_t k = 0; k < 4u; ++k) {
            if (Acaso(semente, 700u + 4u * k) > 0.10f + 0.6f * f) continue;
            b.push_back({0.1f + 0.8f * Acaso(semente, 701u + 4u * k), 0.08f + 0.84f * Acaso(semente, 702u + 4u * k), 0.10f + 0.10f * Acaso(semente, 703u + 4u * k)});
        }
        return b;
    }

    std::string Corromper(const std::string& texto, const float quanto, const std::uint32_t semente) {
        constexpr std::array<char, 10> kLixo = {'#', '%', '&', '@', '$', '0', '1', '?', '/', '*'};
        std::string saida;
        std::uint32_t letra = 0;
        for (std::size_t i = 0; i < texto.size(); ++letra) {
            // Uma letra acentuada sao dois bytes: ela troca, ou fica, inteira.
            std::size_t fim = i + 1;
            while (fim < texto.size() && (static_cast<unsigned char>(texto[fim]) & 0xC0u) == 0x80u) ++fim;
            if (texto[i] != ' ' && Acaso(semente, 2u * letra) < quanto) {
                saida += kLixo[static_cast<std::size_t>(Acaso(semente, 2u * letra + 1u) * static_cast<float>(kLixo.size())) % kLixo.size()];
            } else {
                saida.append(texto, i, fim - i);
            }
            i = fim;
        }
        return saida;
    }
}
