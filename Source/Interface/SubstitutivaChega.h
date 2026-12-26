//
// A Prova Substitutiva chegando no lugar da prova reprovada, na tela do semestre.
//

#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

#include "../Motor/Math.h"

/// Quem reprova e tem a Prova Substitutiva (Curso/Semestre.h) volta para a tela do semestre, e ela conta o que
/// aconteceu sem uma palavra a mais: o cartao da prova aparece reprovado, com a nota, num fundo que escurece; racha
/// duas vezes, cada uma com um tranco; se desfaz em cacos; e um cartao novo desce por uma coluna de luz e bate no
/// lugar dele. Tudo e funcao do tempo desde que a tela abriu, em pixels de Destaque::kPixel. Puro: so contas. Quem
/// desenha e a cena (Scenes/ChegadaDaSubstitutiva.h).
namespace SubstitutivaChega {

    // ---- Os tempos (s) ----
    constexpr float kRachas[] = {0.60f, 0.88f};   ///< a primeira racha, depois de dar para ler a nota
    constexpr float kQuebra = 1.18f;
    constexpr float kDesce = 1.50f;               ///< o cartao novo aponta no alto
    constexpr float kPousa = 1.74f;
    constexpr float kClareia = 2.40f;             ///< o fundo comeca a voltar
    constexpr float kFim = 3.00f;
    /// Antes disto o botao nao pula: quem vinha apertando do resultado ainda ve o que houve.
    constexpr float kPodePular = kRachas[0];

    constexpr float kPixel = 4.0f;
    inline float NaGrade(const float x) { return std::round(x / kPixel) * kPixel; }

    /// Quanto o fundo escurece (0 a 1).
    inline float Veu(const float t) {
        if (t >= kClareia) return std::clamp((kFim - t) / (kFim - kClareia), 0.0f, 1.0f);
        return std::clamp(t / 0.3f, 0.0f, 1.0f);
    }

    /// O tranco de cada racha: quantos pixels para o lado o cartao velho esta. Mais forte na segunda.
    constexpr float kVidaDoTranco = 0.20f;
    inline float Tranco(const float t) {
        for (int k = 1; k >= 0; --k) {
            const float d = t - kRachas[k];
            if (d < 0.0f) continue;
            if (d >= kVidaDoTranco) return 0.0f;
            const float forca = (k == 0 ? 8.0f : 12.0f) * (1.0f - d / kVidaDoTranco);
            return NaGrade(static_cast<int>(d / 0.04f) % 2 == 0 ? forca : -forca);
        }
        return 0.0f;
    }

    /// Os pontos da racha 'k' (0 ou 1), do meio do cartao, em fracoes da largura e da altura: a primeira corta de
    /// cima a baixo, e a segunda atravessa.
    inline std::vector<Vector2> Racha(const int k) {
        if (k == 0) {
            return {Vector2(0.18f, -0.5f), Vector2(-0.02f, -0.33f), Vector2(0.20f, -0.17f), Vector2(-0.12f, 0.02f),
                    Vector2(0.10f, 0.20f), Vector2(-0.16f, 0.34f), Vector2(-0.06f, 0.5f)};
        }
        return {Vector2(-0.5f, -0.16f), Vector2(-0.30f, -0.06f), Vector2(-0.12f, 0.02f), Vector2(0.14f, -0.05f),
                Vector2(0.30f, 0.09f), Vector2(0.5f, 0.04f)};
    }

    /// Um caco do cartao velho: o meio dele, contado do meio do cartao, o lado, e se era da moldura.
    struct Caco {
        Vector2 onde;
        float lado = 0.0f;
        bool moldura = false;
    };
    constexpr int kColunas = 6;
    constexpr int kFileiras = 11;
    constexpr float kVidaDosCacos = 0.75f;
    /// Os cacos de um cartao de 'largura' x 'altura' no instante 't': saltam para fora, caem e encolhem.
    inline std::vector<Caco> Cacos(const float t, const float largura, const float altura) {
        std::vector<Caco> cacos;
        const float d = t - kQuebra;
        if (d < 0.0f || d >= kVidaDosCacos) return cacos;
        const float inteiro = largura / static_cast<float>(kColunas);
        for (int f = 0; f < kFileiras; ++f) {
            for (int c = 0; c < kColunas; ++c) {
                const int k = f * kColunas + c;
                const Vector2 de((static_cast<float>(c) + 0.5f) / static_cast<float>(kColunas) - 0.5f,
                                 (static_cast<float>(f) + 0.5f) / static_cast<float>(kFileiras) - 0.5f);
                const float vx = de.x * 420.0f + (Math::RuidoFixo(k, 1) - 0.5f) * 160.0f;
                const float vy = de.y * 200.0f - 120.0f - 180.0f * Math::RuidoFixo(k, 2);
                Caco p;
                p.onde = Vector2(NaGrade(de.x * largura + vx * d), NaGrade(de.y * altura + vy * d + 700.0f * d * d));
                p.lado = std::max(kPixel, NaGrade(inteiro * (1.0f - d / kVidaDosCacos)));
                p.moldura = f == 0 || c == 0 || f == kFileiras - 1 || c == kColunas - 1;
                cacos.push_back(p);
            }
        }
        return cacos;
    }

    /// Quantos pixels acima do lugar o cartao novo esta; negativo, ele ainda nao apareceu. Cai acelerando, e quica
    /// uma vez.
    constexpr float kAlturaDaQueda = 520.0f;
    inline float AlturaDaNova(const float t) {
        if (t < kDesce) return -1.0f;
        if (t < kPousa) {
            const float u = (t - kDesce) / (kPousa - kDesce);
            return NaGrade(kAlturaDaQueda * (1.0f - u * u));
        }
        constexpr float kQuique = 0.14f;
        const float d = t - kPousa;
        return d < kQuique ? NaGrade(12.0f * std::sin(Math::Pi * d / kQuique)) : 0.0f;
    }

    /// A coluna de luz por onde ele desce (0 a 1): abre com o lugar vazio, e fecha depois do pouso.
    inline float Coluna(const float t) {
        constexpr float kAbre = kQuebra + 0.12f, kFecha = 0.35f;
        if (t < kAbre) return 0.0f;
        if (t < kPousa) return std::min(1.0f, (t - kAbre) / 0.2f);
        return std::max(0.0f, 1.0f - (t - kPousa) / kFecha);
    }

    /// O clarao do pouso (0 a 1), em tres quadros.
    inline float Clarao(const float t) {
        const float d = t - kPousa;
        return d < 0.0f ? 0.0f : d < 0.05f ? 1.0f : d < 0.10f ? 0.5f : d < 0.15f ? 0.2f : 0.0f;
    }
}
