//
// Os sinais dos poderes na luta (Sinais.h).
//

#include "Sinais.h"

#include <cmath>
#include <utility>

#include "../../Motor/Math.h"

namespace {
    /// A barra cheia: a conta dela para num fio abaixo de 1.
    constexpr float kCheia = 0.9999f;

    // A onda de quem agiu abre do corpo do aluno para fora; a de quem ficou pronto fecha nele e brilha.
    constexpr float kVidaDoAgiu = 0.45f;
    constexpr float kDoCorpo = 24.0f;
    constexpr float kAbre = 40.0f;
    constexpr float kVidaDoGrande = 0.6f;
    constexpr float kEntreAsDoGrande = 0.13f;
    constexpr float kAbreOGrande = 110.0f;
    constexpr float kFechando = 0.3f;
    constexpr float kBrilhando = 0.22f;
    constexpr float kDeLonge = 60.0f;

    /// Sai rapido e freia.
    float Freando(const float u) { return 1.0f - (1.0f - u) * (1.0f - u); }

    using Aprendizados::Sinais::Risco;

    /// Os tracos de um contorno, ponto a ponto; 'fechado' liga o ultimo ao primeiro.
    void Ligar(std::vector<Risco>& forma, const std::vector<std::pair<float, float>>& pontos, const bool fechado) {
        for (size_t k = 0; k + 1 < pontos.size() + (fechado ? 1 : 0); ++k) {
            const auto& [x0, y0] = pontos[k];
            const auto& [x1, y1] = pontos[(k + 1) % pontos.size()];
            forma.push_back({x0, y0, x1, y1});
        }
    }

    std::vector<std::pair<float, float>> Anel(const float raio, const int lados) {
        std::vector<std::pair<float, float>> pontos;
        for (int k = 0; k < lados; ++k) {
            const float a = Math::TwoPi * static_cast<float>(k) / static_cast<float>(lados);
            pontos.emplace_back(raio * std::cos(a), raio * std::sin(a));
        }
        return pontos;
    }

    std::vector<Risco> Montar(const Aprendizados::Tipo tipo) {
        std::vector<Risco> forma;
        switch (tipo) {
            case Aprendizados::Tipo::Tiro:
                Ligar(forma, {{0.0f, -0.98f}, {0.78f, -0.1f}, {0.3f, -0.1f}, {0.3f, 0.72f}, {-0.3f, 0.72f}, {-0.3f, -0.1f},
                              {-0.78f, -0.1f}}, true);
                break;
            case Aprendizados::Tipo::Raspao:
                // De cada lado, o arco da faixa e o tiro que passa rente a ele, com a ponta para baixo.
                for (const float lado : {-1.0f, 1.0f}) {
                    Ligar(forma, {{0.2f * lado, -0.38f}, {0.34f * lado, -0.21f}, {0.39f * lado, 0.0f}, {0.34f * lado, 0.21f},
                                  {0.2f * lado, 0.38f}}, false);
                    Ligar(forma, {{0.68f * lado, -0.72f}, {0.68f * lado, 0.72f}}, false);
                    Ligar(forma, {{0.52f * lado, 0.48f}, {0.68f * lado, 0.72f}, {0.84f * lado, 0.48f}}, false);
                }
                break;
            case Aprendizados::Tipo::Defesa:
                Ligar(forma, {{-0.76f, -0.64f}, {0.0f, -0.86f}, {0.76f, -0.64f}, {0.74f, 0.1f}, {0.48f, 0.6f}, {0.0f, 0.98f},
                              {-0.48f, 0.6f}, {-0.74f, 0.1f}}, true);
                break;
            case Aprendizados::Tipo::Campo:
                Ligar(forma, Anel(1.0f, 28), true);
                Ligar(forma, Anel(0.72f, 24), true);
                break;
            case Aprendizados::Tipo::PontoExtra: {
                // A estrela de quatro pontas do item: uma ponta e um canto de dentro, oito vezes.
                std::vector<std::pair<float, float>> pontas;
                for (int k = 0; k < 8; ++k) {
                    const float a = 0.78539816f * static_cast<float>(k);
                    const float raio = k % 2 == 0 ? 1.0f : 0.4f;
                    pontas.emplace_back(raio * std::cos(a), raio * std::sin(a));
                }
                Ligar(forma, pontas, true);
                break;
            }
            case Aprendizados::Tipo::Foco:
                // O visor de quem foca: os quatro cantos do quadro, e a mira no meio.
                for (const float x : {-1.0f, 1.0f}) {
                    for (const float y : {-1.0f, 1.0f}) {
                        Ligar(forma, {{0.7f * x, 0.3f * y}, {0.7f * x, 0.7f * y}, {0.3f * x, 0.7f * y}}, false);
                    }
                }
                Ligar(forma, {{-0.16f, 0.0f}, {0.16f, 0.0f}}, false);
                Ligar(forma, {{0.0f, -0.16f}, {0.0f, 0.16f}}, false);
                break;
        }
        return forma;
    }
}

namespace Aprendizados::Sinais {

    Sinal Entre(const Leitura& antes, const Leitura& agora) {
        const bool estavaPronto = !antes.barra.agindo && antes.barra.cheia >= kCheia;
        const bool comecou = agora.barra.agindo && !antes.barra.agindo;
        const bool gastou = estavaPronto && !agora.barra.agindo && agora.barra.cheia < kCheia;
        if (agora.vezes > antes.vezes || (comecou && estavaPronto) || gastou) return Sinal::Agiu;
        const bool encheu = !estavaPronto && !antes.barra.agindo && !agora.barra.agindo && agora.barra.cheia >= kCheia;
        return comecou || encheu ? Sinal::Pronto : Sinal::Nenhum;
    }

    Sinal Vigia::Ler(const Leitura& agora, const float deltaTime) {
        mDesdeQueAgiu += deltaTime;
        mDesdeQueFicouPronto += deltaTime;
        const Sinal sinal = mAntes ? Entre(*mAntes, agora) : Sinal::Nenhum;
        mAntes = agora;
        if (sinal == Sinal::Nenhum) return sinal;
        float& desde = sinal == Sinal::Agiu ? mDesdeQueAgiu : mDesdeQueFicouPronto;
        const bool descansou = desde >= kDescanso;
        desde = 0.0f;
        return descansou ? sinal : Sinal::Nenhum;
    }

    Onda OndaDe(const Sinal sinal, const float idade, const int k, const bool grande) {
        if (sinal == Sinal::Nenhum || idade < 0.0f || k < 0 || k >= (grande && sinal == Sinal::Agiu ? kOndasDoGrande : 1)) {
            return {};
        }
        if (sinal == Sinal::Pronto) {
            if (idade >= kFechando + kBrilhando) return {};
            // Fecha no corpo, cada vez mais acesa, e ali brilha e apaga.
            if (idade < kFechando) {
                const float u = idade / kFechando;
                return {kDeLonge + (kDoCorpo - kDeLonge) * Freando(u), 0.85f * u};
            }
            const float u = (idade - kFechando) / kBrilhando;
            return {kDoCorpo + 3.0f * u, 0.85f * (1.0f - u)};
        }
        const float vida = grande ? kVidaDoGrande : kVidaDoAgiu;
        const float u = (idade - kEntreAsDoGrande * static_cast<float>(k)) / vida;
        if (u < 0.0f || u >= 1.0f) return {};
        return {kDoCorpo + (grande ? kAbreOGrande : kAbre) * Freando(u), (grande ? 0.95f : 0.8f) * (1.0f - u)};
    }

    float Vida(const Sinal sinal, const bool grande) {
        switch (sinal) {
            case Sinal::Nenhum: break;
            case Sinal::Pronto: return kFechando + kBrilhando;
            case Sinal::Agiu:   return grande ? kVidaDoGrande + kEntreAsDoGrande * static_cast<float>(kOndasDoGrande - 1) : kVidaDoAgiu;
        }
        return 0.0f;
    }

    const std::vector<Risco>& Forma(const Tipo tipo) {
        static const std::vector<Risco> kTiro = Montar(Tipo::Tiro);
        static const std::vector<Risco> kRaspao = Montar(Tipo::Raspao);
        static const std::vector<Risco> kDefesa = Montar(Tipo::Defesa);
        static const std::vector<Risco> kCampo = Montar(Tipo::Campo);
        static const std::vector<Risco> kPontoExtra = Montar(Tipo::PontoExtra);
        static const std::vector<Risco> kFoco = Montar(Tipo::Foco);
        switch (tipo) {
            case Tipo::Tiro:       return kTiro;
            case Tipo::Raspao:     return kRaspao;
            case Tipo::Defesa:     return kDefesa;
            case Tipo::PontoExtra: return kPontoExtra;
            case Tipo::Foco:       return kFoco;
            case Tipo::Campo:      break;
        }
        return kCampo;
    }

    bool ForaDoRumo(const float vx, const float vy) {
        // Uns 2 graus de folga: a que so anda mais devagar, ou parou, nao saiu dele.
        return vy > 0.5f || std::fabs(vx) > 0.035f * std::fabs(vy) + 0.5f;
    }

    float OpacidadeDoRastro(const int k) {
        if (k < 0 || k >= kRastro) return 0.0f;
        return 0.6f * (1.0f - static_cast<float>(k) / static_cast<float>(kRastro));
    }
}
