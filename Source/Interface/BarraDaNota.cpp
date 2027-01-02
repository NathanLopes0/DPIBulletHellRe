//
// A barra da nota: o que ela mostra entre um quadro e outro.
//

#include "BarraDaNota.h"

#include <algorithm>
#include <cmath>
#include <cstdint>

#include "../Regras/Nota.h"

namespace {
    /// Um numero de 0 a 1 que so depende de 'a', 'b' e 'c'.
    float Ruido(const std::uint32_t a, const std::uint32_t b, const std::uint32_t c) {
        std::uint32_t h = a * 374761393u + b * 668265263u + c * 2246822519u;
        h = (h ^ (h >> 13)) * 1274126177u;
        h ^= h >> 16;
        return static_cast<float>(h & 0xFFFFu) / 65535.0f;
    }
}

namespace BarraDaNota {

    Tom Cor(const float nota) {
        constexpr Tom kReprovadoDe{100, 0, 0}, kReprovadoAte{255, 0, 0};
        constexpr Tom kFinalDe{180, 150, 0}, kFinalAte{255, 140, 0};
        constexpr Tom kAprovadoDe{144, 238, 144}, kAprovadoAte{0, 255, 128};
        constexpr Tom kCheia{255, 200, 30};
        if (Nota::ECheia(nota)) return kCheia;
        const auto entre = [](const Tom de, const Tom ate, const float fracao) {
            const auto canal = [fracao](const std::uint8_t a, const std::uint8_t b) {
                return static_cast<std::uint8_t>(static_cast<float>(a) + (static_cast<float>(b) - static_cast<float>(a)) * fracao);
            };
            return Tom{canal(de.r, ate.r), canal(de.g, ate.g), canal(de.b, ate.b)};
        };
        if (nota < kMarcaDoExame) return entre(kReprovadoDe, kReprovadoAte, nota / kMarcaDoExame);
        if (nota < kMarcaDaAprovacao) {
            return entre(kFinalDe, kFinalAte, (nota - kMarcaDoExame) / (kMarcaDaAprovacao - kMarcaDoExame));
        }
        return entre(kAprovadoDe, kAprovadoAte, (nota - kMarcaDaAprovacao) / (100.0f - kMarcaDaAprovacao));
    }

    Estado Comecar(const float nota) {
        Estado e;
        e.mostrada = e.rastro = e.nota = nota;
        return e;
    }

    void Dourar(Estado& e) { e.dourado = 1.0f; }

    void Avancar(Estado& e, const float nota, const float dt) {
        // Subiu: o clarao, e o rastro vai junto (nao ha o que mostrar perdido).
        if (nota > e.nota + 1e-4f) e.brilho = 1.0f;
        // Caiu: o rastro fica onde a nota estava, e a barra sacode.
        if (nota < e.nota - 1e-4f) {
            e.rastro = std::max(e.rastro, e.nota);
            e.rastroParado = kRastroParado;
            if (e.nota - nota >= kQuedaQueSacode) e.tremor = 1.0f;
        }
        e.nota = nota;

        // O preenchimento corre atras da nota: rapido, mas nao de uma vez.
        const float passo = std::min(1.0f, kPerseguicao * dt);
        e.mostrada += (nota - e.mostrada) * passo;
        if (std::fabs(nota - e.mostrada) < 0.01f) e.mostrada = nota;

        // O rastro: parado um instante, depois encolhe ate o preenchimento.
        if (e.rastro <= e.mostrada) {
            e.rastro = e.mostrada;
        } else if (e.rastroParado > 0.0f) {
            e.rastroParado = std::max(0.0f, e.rastroParado - dt);
        } else {
            e.rastro = std::max(e.mostrada, e.rastro - kRastroEncolhe * dt);
        }

        e.brilho = std::max(0.0f, e.brilho - kApagaBrilho * dt);
        e.tremor = std::max(0.0f, e.tremor - kApagaTremor * dt);
        e.dourado = std::max(0.0f, e.dourado - kApagaDourado * dt);
    }

    std::array<Ponto, kPontosDoRaio> Raio(const int qual, const float tempo, const int largura, const int altura) {
        // Cada um na sua rapidez, para nao andarem em fila.
        const float rapidez = 520.0f + 110.0f * static_cast<float>(qual);
        const float percurso = static_cast<float>(largura) + kComprimentoDoRaio;
        const float saida = percurso * static_cast<float>(qual) / static_cast<float>(kRaios);
        const float comeco = std::fmod(tempo * rapidez + saida, percurso) - kComprimentoDoRaio;
        const auto forma = static_cast<std::uint32_t>(tempo * kFormasPorSegundo);

        std::array<Ponto, kPontosDoRaio> pontos;
        const float meio = static_cast<float>(altura) / 2.0f;
        for (int i = 0; i < kPontosDoRaio; ++i) {
            // Um ponto para cima, o outro para baixo: e o ziguezague. As pontas ficam perto do meio.
            const float lado = i % 2 == 0 ? -1.0f : 1.0f;
            const bool ponta = i == 0 || i == kPontosDoRaio - 1;
            const float tamanho = ponta ? 0.15f : 0.10f + 0.90f * Ruido(static_cast<std::uint32_t>(qual), forma, static_cast<std::uint32_t>(i));
            // Os passos desiguais: iguais, seria uma serra, e nao um raio.
            const float passo = ponta ? 0.0f : 0.8f * (Ruido(static_cast<std::uint32_t>(qual) + 17u, forma, static_cast<std::uint32_t>(i)) - 0.5f);
            pontos[static_cast<std::size_t>(i)] = {
                comeco + kComprimentoDoRaio * (static_cast<float>(i) + passo) / static_cast<float>(kPontosDoRaio - 1),
                meio + lado * tamanho * (meio + kSobraDoRaio)};
        }
        return pontos;
    }

    Quebra QuebraDoCem(const float t) {
        Quebra q;
        if (t < 0.0f || t >= kDuracaoDaQuebra) return q;
        q.opacidade = 1.0f;
        if (t < kRachaEm) return q;
        const float s = t - kRachaEm;
        const float u = s / (kDuracaoDaQuebra - kRachaEm);
        q.afastamento = 5.0f + 30.0f * u;
        q.queda = 70.0f * s * s;
        q.giro = 0.55f * u;
        q.cinza = std::min(1.0f, u * 2.0f);
        q.opacidade = 1.0f - u * u;
        return q;
    }

    float X(const float nota, const int largura) {
        return std::clamp(nota, 0.0f, 100.0f) / 100.0f * static_cast<float>(largura);
    }
}
