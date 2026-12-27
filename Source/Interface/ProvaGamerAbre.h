//
// A prova final do semestre se abrindo: as provas de antes quebram, e o quadro da INF 216 chega.
//

#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <string>

#include "../Motor/Math.h"

/// O momento de quem abriu a prova final (requisitos-semestre.md, D21), na tela do semestre. O semestre acaba como
/// sempre, com os oito cartoes acesos; a tela falha, e o titulo ganha uma interrogacao; os cartoes racham e quebram, de
/// fora para dentro e cada vez mais depressa, e os cacos ficam no chao; no escuro, uma linha de terminal conta que
/// faltou uma fase; os cacos sobem e sao engolidos pelo meio da tela; e, no impacto, o quadro da INF 216 abre do
/// tamanho da tela, com o professor em silhueta, que acende, e mais estrelas de dificuldade do que cabem nele.
/// Tudo e funcao do tempo desde que a tela abriu, em pixels. Puro: so contas. Quem desenha e toca os sons e a cena
/// (Scenes/AberturaDaProvaFinal.h).
namespace ProvaGamerAbre {

    // ---- Os tempos (s) ----
    constexpr float kFalha = 1.15f;             ///< a primeira falha da tela
    constexpr float kSegundaFalha = 1.62f;
    constexpr float kDuracaoDaFalha = 0.16f;
    /// Quando cada cartao quebra, na ordem de VezDe; ele racha kAntesDeQuebrar antes.
    constexpr std::array<float, 8> kQuebras{2.05f, 2.47f, 2.83f, 3.13f, 3.38f, 3.58f, 3.74f, 3.87f};
    constexpr float kAntesDeQuebrar = 0.24f;
    constexpr float kEscuro = 4.30f;            ///< a linha do terminal comeca a ser escrita
    constexpr float kSobe = 5.70f;              ///< os cacos saem do chao
    constexpr float kImpacto = 7.00f;
    // Do impacto em diante, tudo cai nas semicolcheias da musica (Ferramentas/musicas/abertura_gamer.py): 125 batidas por
    // minuto, uma a cada 0,12 s, e o quadro inteiro chega em dois compassos.
    constexpr float kSemicolcheia = 0.12f;
    constexpr float kNome = kImpacto + 2 * kSemicolcheia;        ///< o nome da materia
    constexpr float kLinhas = kImpacto + 6 * kSemicolcheia;      ///< o nome inteiro, e kEntreLinhas depois cada linha
    constexpr float kEntreLinhas = 2 * kSemicolcheia;
    constexpr float kRevela = kImpacto + 12 * kSemicolcheia;     ///< a silhueta do professor acende
    constexpr float kEstrelas = kImpacto + 16 * kSemicolcheia;   ///< a primeira estrela, e uma a cada kEntreEstrelas
    constexpr float kEntreEstrelas = kSemicolcheia;
    constexpr float kFim = kImpacto + 28 * kSemicolcheia;        ///< o ultimo acorde: a frase e os botoes chegam
    constexpr float kMusica = kImpacto + 32 * kSemicolcheia;     ///< e a musica da tela comeca
    /// Antes disto o botao nao pula nada: quem vinha apertando do resultado ainda ve a tela falhar.
    constexpr float kPodePular = kFalha;
    /// De volta a tela com a substitutiva dela por fazer, so do escuro para o impacto.
    constexpr float kDaSubstitutiva = kSobe - 0.25f;

    /// Quantas estrelas a dificuldade tem: as ultimas passam da moldura.
    constexpr int kQuantasEstrelas = 9;

    /// Em que vez (0, 1, 2...) o cartao 'k' de 'quantos' quebra: de fora para dentro, um da esquerda e um da direita.
    inline int VezDe(const int k, const int quantos) {
        const int daDireita = quantos - 1 - k;
        return k <= daDireita ? 2 * k : 2 * daDireita + 1;
    }
    /// E o instante. Um semestre mais curto fica com os ultimos.
    inline float QuandoQuebra(const int k, const int quantos) {
        constexpr int kUltima = static_cast<int>(kQuebras.size()) - 1;
        return kQuebras[static_cast<std::size_t>(std::clamp(VezDe(k, quantos) + kUltima + 1 - quantos, 0, kUltima))];
    }

    /// Se a tela esta falhando em 't', antes do quadro chegar.
    inline bool Falhando(const float t) {
        return (t >= kFalha && t < kFalha + kDuracaoDaFalha) || (t >= kSegundaFalha && t < kSegundaFalha + kDuracaoDaFalha);
    }

    /// Quanto o fundo escurece (0 a 1): meio escuro com os cartoes quebrando, tudo no escuro, e com o quadro na tela um
    /// pouco do corredor volta.
    inline float Veu(const float t) {
        const auto passo = [](const float t0, const float de, const float ate, const float quanto) {
            return de + (ate - de) * std::clamp(t0 / quanto, 0.0f, 1.0f);
        };
        if (t < kFalha) return 0.0f;
        if (t < kQuebras.back()) return passo(t - kFalha, 0.0f, 0.62f, 1.2f);
        if (t < kImpacto) return passo(t - kQuebras.back(), 0.62f, 1.0f, 0.35f);
        return passo(t - kImpacto, 1.0f, 0.80f, 0.8f);
    }

    /// A linha do terminal, com as letras (ASCII) que ja foram escritas. Vazia fora da vez dela.
    constexpr const char* kFaltouUma = "> 8 de 8... faltou uma fase.";
    constexpr const char* kOutraVida = "> game over? ainda resta uma vida.";
    constexpr float kPorLetra = 0.036f;
    inline std::string Terminal(const float t, const std::string& linha) {
        if (t < kEscuro || t >= kImpacto) return "";
        const auto letras = static_cast<std::size_t>((t - kEscuro) / kPorLetra);
        return linha.substr(0, std::min(letras, linha.size()));
    }

    /// O tremor da tela, em pixels: um baque a cada cartao, e o grande no impacto.
    inline Vector2 Tremor(const float t) {
        const auto baque = [t](const float quando, const float forca, const float dura) {
            const float d = t - quando;
            if (d < 0.0f || d >= dura) return Vector2::Zero;
            const float resta = forca * (1.0f - d / dura);
            const int k = static_cast<int>(d / 0.033f);
            return Vector2((Math::RuidoFixo(k, 11) - 0.5f) * 2.0f * resta, (Math::RuidoFixo(k, 12) - 0.5f) * 2.0f * resta);
        };
        Vector2 soma = baque(kImpacto, 26.0f, 0.7f) + baque(kRevela, 8.0f, 0.25f);
        for (const float quando : kQuebras) soma = soma + baque(quando, 7.0f, 0.2f);
        return soma;
    }

    /// O clarao do impacto (0 a 1): um so, para nao piscar a tela.
    inline float Clarao(const float t) {
        const float d = t - kImpacto;
        return d < 0.0f || d >= 0.45f ? 0.0f : 1.0f - d / 0.45f;
    }

    // ---- Os cacos ----

    constexpr int kColunas = 5;
    constexpr int kFileiras = 9;
    constexpr int kCacos = kColunas * kFileiras;
    /// Um caco: onde ele esta na tela, o lado, e quanto a cor dele ja virou neon (0 a 1). Lado zero, ele nao esta la.
    struct Caco {
        Vector2 onde;
        float lado = 0.0f;
        float neon = 0.0f;
    };
    /// O caco 'i' do cartao 'k', de meio 'meio' e 'largura' x 'altura', que quebrou em 'quebra': salta para fora, cai no
    /// 'chao', quica uma vez e fica la ate kSobe; dali ele sobe, solto no ar, e o 'destino' o puxa em espiral ate sumir.
    inline Caco Pedaco(const float t, const int k, const int i, const Vector2& meio, const float largura, const float altura,
                       const float quebra, const float chao, const Vector2& destino) {
        Caco c;
        const float d = t - quebra;
        if (d < 0.0f || t >= kImpacto) return c;
        const int semente = k * kCacos + i;
        const float inteiro = largura / static_cast<float>(kColunas);
        const Vector2 de((static_cast<float>(i % kColunas) + 0.5f) / static_cast<float>(kColunas) - 0.5f,
                         (static_cast<float>(i / kColunas) + 0.5f) / static_cast<float>(kFileiras) - 0.5f);
        constexpr float kGravidade = 1500.0f;
        const float vx = de.x * 380.0f + (Math::RuidoFixo(semente, 1) - 0.5f) * 220.0f;
        const float vy = de.y * 260.0f - 140.0f - 220.0f * Math::RuidoFixo(semente, 2);
        const float y0 = meio.y + de.y * altura;
        const float piso = chao - 34.0f * Math::RuidoFixo(semente, 3);
        // O instante em que ele chega ao chao: y0 + vy t + g t^2 / 2 = piso.
        const float queda = (-vy + std::sqrt(std::max(0.0f, vy * vy + 2.0f * kGravidade * std::max(0.0f, piso - y0)))) / kGravidade;
        const float quique = 0.22f + 0.10f * Math::RuidoFixo(semente, 4);
        float x = meio.x + de.x * largura + vx * std::min(d, queda), y = piso;
        if (d < queda) {
            y = y0 + vy * d + 0.5f * kGravidade * d * d;
        } else {
            const float u = std::min(1.0f, (d - queda) / quique);
            x += 0.35f * vx * quique * u;
            y = piso - 26.0f * std::sin(Math::Pi * u) * (0.4f + 0.6f * Math::RuidoFixo(semente, 5));
        }
        c.lado = std::max(5.0f, inteiro * (0.42f + 0.38f * Math::RuidoFixo(semente, 6)));
        // Primeiro ele flutua, cada um ate a sua altura; depois vai para o meio, cada vez mais depressa.
        const float espera = 0.30f * Math::RuidoFixo(semente, 7);
        const float u = std::clamp((t - kSobe - espera) / (kImpacto - kSobe - espera), 0.0f, 1.0f);
        if (u > 0.0f) {
            const float sobe = std::sin(0.5f * Math::Pi * std::min(1.0f, u / 0.55f));
            y -= sobe * (60.0f + 560.0f * Math::RuidoFixo(semente, 8));
            const float anda = std::pow(std::clamp((u - 0.25f) / 0.75f, 0.0f, 1.0f), 2.5f);
            const Vector2 raio(x - destino.x, y - destino.y);
            const float giro = (1.6f + 2.6f * Math::RuidoFixo(semente, 9)) * anda;
            const float cs = std::cos(giro), sn = std::sin(giro);
            x = destino.x + (raio.x * cs - raio.y * sn) * (1.0f - anda);
            y = destino.y + (raio.x * sn + raio.y * cs) * (1.0f - anda);
            c.lado = std::max(4.0f, c.lado * (1.0f - 0.75f * u));
            c.neon = std::min(1.0f, u * 2.5f);
        }
        c.onde = Vector2(x, y);
        return c;
    }

    // ---- O quadro ----

    /// Quanto do quadro esta aberto, na largura e na altura (0 a 1, passando um pouco): uma linha de luz que se abre,
    /// como uma tela de tubo ligando.
    inline Vector2 Aberto(const float t) {
        const float d = t - kImpacto;
        if (d < 0.0f) return Vector2::Zero;
        const float x = std::min(1.0f, d / 0.07f);
        const float u = std::clamp((d - 0.05f) / 0.20f, 0.0f, 1.0f);
        const float passa = d >= 0.25f && d < 0.40f ? 0.05f * std::sin(Math::Pi * (d - 0.25f) / 0.15f) : 0.0f;
        return Vector2(x, std::max(0.02f, 1.0f - (1.0f - u) * (1.0f - u)) + passa);
    }

    /// Quanto as sombras do nome se afastam dele (px): longe quando ele chega, e quase juntas depois.
    inline float Aberracao(const float t) {
        const float d = t - kNome;
        return d < 0.0f ? 0.0f : 4.0f + 56.0f * std::max(0.0f, 1.0f - d / 0.28f);
    }

    /// Quanto a estrela 'k' da dificuldade ja chegou: 0, ela nao esta la; acima de 1, no estalo de quem pousou; 1, parada.
    inline float Estrela(const float t, const int k) {
        const float d = t - kEstrelas - kEntreEstrelas * static_cast<float>(k);
        return d < 0.0f ? 0.0f : 1.0f + 0.9f * std::max(0.0f, 1.0f - d / 0.14f);
    }
}
