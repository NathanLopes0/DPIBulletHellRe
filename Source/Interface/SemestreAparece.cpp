//
// O Modo Semestre aparecendo na tela de dificuldade.
//

#include "SemestreAparece.h"

#include <algorithm>
#include <cmath>

#include "Destaque.h"

namespace {

    constexpr auto kPixel = static_cast<float>(Destaque::kPixel);

    float NaGrade(const float x) { return std::round(x / kPixel) * kPixel; }
    float Limitar(const float x) { return std::clamp(x, 0.0f, 1.0f); }

    /// Um numero de 0 a 1 que so depende de 'k' e de 'semente': o mesmo instante desenha sempre igual.
    float Sorteio(const int k, const int semente) {
        const float x = std::sin(static_cast<float>(k) * 12.9898f + static_cast<float>(semente) * 78.233f) * 43758.5453f;
        return x - std::floor(x);
    }

    // ---- Os poucos quadros ----
    constexpr int kDegrausDoVeu = 4;
    constexpr float kEstalo = 0.28f;
    constexpr float kPulinho = 0.1f;        ///< a prova quica um pixel ou dois depois de pousar
    constexpr float kAlturaDoPulinho = 2.0f * kPixel;
    constexpr float kQuadroDoTranco = 0.05f;
    constexpr float kTrancoDaProva[] = {1.0f, 0.0f};                          // em pixels de kPixel
    constexpr float kTrancoDoCapelo[] = {4.0f, -3.0f, 3.0f, -2.0f, 1.0f, 0.0f};
    constexpr float kAlonga = 0.18f;        ///< o risco chega a largura inteira
    constexpr float kEngorda = 0.18f;       ///< e depois a janela, a altura inteira
    constexpr float kRisco = 0.06f;         ///< a altura do risco
    constexpr int kDegrausDaJanela = 6;
    constexpr float kQuadroDoClarao = 0.06f;
    constexpr float kTituloDesce = 0.22f;
    constexpr int kDegrausDaIda = 8;

    // ---- Os pixels soltos ----
    constexpr int kGraosDaPoeira = 8;
    constexpr float kGravidade = 900.0f;
}

namespace SemestreAparece {

    float Pousa(const int k, const int quantas) {
        const float ultima = kPrimeiraProva + kEntreProvas * static_cast<float>(quantas - 1);
        return k >= quantas ? ultima + kRespiro : kPrimeiraProva + kEntreProvas * static_cast<float>(k);
    }

    float Abre(const int quantas) { return Pousa(quantas, quantas); }

    float Veu(const float t, const float naIda, const float comAFaixa) {
        const float chegando = Destaque::EmPassos((t - kComecaOEscuro) / (kEscuro - kComecaOEscuro), kDegrausDoVeu);
        return chegando * (kVeuCheio + (comAFaixa - kVeuCheio) * Limitar(naIda));
    }

    Chegada ChegadaDe(const int k, const float t, const int quantas) {
        Chegada c;
        const float d = t - Pousa(k, quantas);
        c.entrou = d >= -kQueda;
        if (!c.entrou) return c;
        if (d < 0.0f) {
            // Cai acelerando.
            const float u = 1.0f + d / kQueda;
            c.altura = NaGrade(kAlturaDaQueda * (1.0f - u * u));
            return c;
        }
        c.pousou = true;
        c.altura = d > 0.0f && d < kPulinho ? NaGrade(kAlturaDoPulinho * std::sin(Math::Pi * d / kPulinho)) : 0.0f;
        c.estalo = Limitar(1.0f - d / kEstalo);
        return c;
    }

    float Tranco(const float t, const int quantas) {
        const auto quadro = [](const float desde, const float* trancos, const int n) {
            const int q = desde < 0.0f ? n : static_cast<int>(desde / kQuadroDoTranco);
            return q < n ? trancos[q] * kPixel : 0.0f;
        };
        float soma = quadro(t - Abre(quantas), kTrancoDoCapelo, static_cast<int>(std::size(kTrancoDoCapelo)));
        for (int k = 0; k < quantas; ++k) {
            soma += quadro(t - Pousa(k, quantas), kTrancoDaProva, static_cast<int>(std::size(kTrancoDaProva)));
        }
        return soma;
    }

    Janela JanelaEm(const float t, const int quantas) {
        Janela j;
        const float d = t - Abre(quantas);
        if (d < 0.0f) return j;
        // O primeiro degrau ja no primeiro quadro.
        j.largura = std::max(1.0f / static_cast<float>(kDegrausDaJanela), Destaque::EmPassos(d / kAlonga, kDegrausDaJanela));
        j.altura = std::max(kRisco, Destaque::EmPassos((d - kAlonga) / kEngorda, kDegrausDaJanela));
        return j;
    }

    bool Aberta(const float t, const int quantas) { return t >= Abre(quantas) + kAlonga + kEngorda; }

    float Clarao(const float t, const int quantas) {
        const float d = t - Abre(quantas);
        if (d < 0.0f) return 0.0f;
        const int quadro = static_cast<int>(d / kQuadroDoClarao);
        return quadro == 0 ? 0.85f : quadro == 1 ? 0.45f : quadro == 2 ? 0.2f : 0.0f;
    }

    std::vector<Pixel> Poeira(const Vector2& pe, const float desde) {
        std::vector<Pixel> graos;
        if (desde < 0.0f || desde >= kVidaDaPoeira) return graos;
        const float u = desde / kVidaDaPoeira;
        for (int k = 0; k < kGraosDaPoeira; ++k) {
            const float lado = k % 2 == 0 ? -1.0f : 1.0f;
            const float longe = 14.0f + (26.0f + 26.0f * Sorteio(k, 1)) * u;
            const float alto = (10.0f + 22.0f * Sorteio(k, 2)) * std::sin(Math::Pi * std::min(1.0f, 0.15f + u));
            Pixel p;
            p.onde = Vector2(NaGrade(pe.x + lado * longe), NaGrade(pe.y - alto));
            p.lado = u < 0.5f ? 2 * Destaque::kPixel : Destaque::kPixel;
            p.cor = k % 3;
            graos.push_back(p);
        }
        return graos;
    }

    std::vector<Pixel> Confete(const Vector2& meio, const float largura, const float desde, const int quantos) {
        std::vector<Pixel> papeis;
        if (desde < 0.0f || desde >= kVidaDoConfete) return papeis;
        for (int k = 0; k < quantos; ++k) {
            const float vida = kVidaDoConfete * (0.6f + 0.4f * Sorteio(k, 3));
            if (desde > vida) continue;
            const float deOnde = Sorteio(k, 4) - 0.5f;
            const float sobe = 380.0f + 320.0f * Sorteio(k, 5);
            const float paraOLado = 2.0f * deOnde * (60.0f + 160.0f * Sorteio(k, 6));
            Pixel p;
            p.onde = Vector2(NaGrade(meio.x + deOnde * largura + paraOLado * desde),
                             NaGrade(meio.y - sobe * desde + 0.5f * kGravidade * desde * desde));
            // No fim da vida, encolhe em vez de apagar.
            p.lado = desde < 0.7f * vida ? 2 * Destaque::kPixel : Destaque::kPixel;
            p.cor = k % 3;
            papeis.push_back(p);
        }
        return papeis;
    }

    float AlturaDoTitulo(const float t, const int quantas) {
        const float d = t - Abre(quantas) - kAnuncio;
        if (d < 0.0f) return -1.0f;
        const float u = Limitar(d / kTituloDesce);
        if (u < 1.0f) return NaGrade(200.0f * (1.0f - u * u));
        const float depois = d - kTituloDesce;
        return depois < kPulinho ? NaGrade(kAlturaDoPulinho * std::sin(Math::Pi * depois / kPulinho)) : 0.0f;
    }

    bool Aviso(const float t, const int quantas) {
        const float d = t - Abre(quantas) - kPodeSeguir;
        return d >= 0.0f && std::fmod(d, 0.9f) < 0.6f;
    }

    float Ida(const float desde) {
        if (desde < 0.0f) return 0.0f;
        const float u = Limitar(desde / kIda);
        return Destaque::EmPassos(u * u, kDegrausDaIda);
    }
}
