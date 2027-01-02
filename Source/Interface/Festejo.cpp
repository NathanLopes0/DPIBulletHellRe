//
// Onde cada enfeite das datas do ano esta em cada instante.
//

#include "Festejo.h"

#include <algorithm>
#include <cmath>
#include <cstdint>

#include "../Motor/Math.h"

namespace Festejo {

namespace {
    constexpr double kVoltaInteira = 2.0 * 3.14159265358979;

    float Entre(const float a, const float b, const float t) { return a + (b - a) * t; }

    /// O seno de uma fase que cresce sem parar: a volta inteira sai antes, em double.
    float Seno(const double fase) { return static_cast<float>(std::sin(std::fmod(fase, kVoltaInteira))); }

    // Os fogos, em segundos.
    constexpr double kSubida = 0.9;
    constexpr double kEstouro = 1.7;
    constexpr float kRaioDoFogo = 130.0f;
    constexpr float kPesoDasFaiscas = 34.0f;   ///< quanto elas caem, em pixels por segundo ao quadrado
    constexpr int kCaudaDoRojao = 5;

    // O coelho.
    constexpr double kUmPulo = 0.42;
    constexpr double kDescanso = 0.38;
    constexpr float kLarguraDoPulo = 84.0f;
    constexpr float kAlturaDoPulo = 46.0f;
    constexpr float kForaDaTela = 80.0f;
    constexpr double kSumido = 5.0;
}

float Sorte(const int i, const int qual) {
    // Um embaralhador de bits (o final do MurmurHash3): vizinhos saem sem parecer vizinhos.
    std::uint32_t h = static_cast<std::uint32_t>(i) * 0x9E3779B1u ^ (static_cast<std::uint32_t>(qual) + 1u) * 0x85EBCA77u;
    h ^= h >> 16;
    h *= 0x85EBCA6Bu;
    h ^= h >> 13;
    h *= 0xC2B2AE35u;
    h ^= h >> 16;
    return static_cast<float>(h >> 8) / 16777216.0f;
}

Pedaco Caindo(const Queda& queda, const float largura, const float altura, const int i, const double t) {
    const float perto = Sorte(i, 0);
    const double rapidez = Entre(queda.menorQueda, queda.maiorQueda, perto) * (0.85f + 0.3f * Sorte(i, 1));
    const double percurso = altura + 2.0f * queda.margem;
    const double andado = Sorte(i, 2) * percurso + rapidez * t;
    const int volta = static_cast<int>(std::floor(andado / percurso));

    Pedaco p;
    p.lado = Entre(queda.menorLado, queda.maiorLado, perto);
    p.y = static_cast<float>(andado - volta * percurso) - queda.margem;
    // A cada volta ele nasce noutro lugar.
    p.x = largura * Sorte(i + 977 * volta, 3) +
          queda.balanco * Seno(kVoltaInteira * (Sorte(i, 4) + t * (0.2 + 0.25 * Sorte(i, 5))));
    const double giro = Sorte(i, 6) + t * (0.4 + 0.8 * Sorte(i, 7));
    p.giro = static_cast<float>(giro - std::floor(giro));
    return p;
}

std::vector<Faisca> Fogos(const float largura, const float altura, const double t) {
    std::vector<Faisca> faiscas;
    for (int k = 0; k < kRojoes; ++k) {
        const double ciclo = 3.4 + 0.55 * k;
        const double andado = t + 0.95 * k + 0.4;
        const int vez = static_cast<int>(std::floor(andado / ciclo));
        const double agora = andado - vez * ciclo;
        const int sorte = k + kRojoes * vez;
        const int cor = static_cast<int>(Sorte(sorte, 10) * kCoresDosFogos);

        const float lado = Entre(0.05f, 0.27f, Sorte(sorte, 11));
        const float x = largura * (k % 2 == 0 ? lado : 1.0f - lado);
        const float y = altura * Entre(0.13f, 0.48f, Sorte(sorte, 12));

        if (agora < kSubida) {
            // O rojao, com a cauda.
            for (int c = 0; c < kCaudaDoRojao; ++c) {
                const double quando = agora - 0.035 * c;
                if (quando < 0.0) break;
                const auto u = static_cast<float>(quando / kSubida);
                const float subiu = 1.0f - (1.0f - u) * (1.0f - u);
                faiscas.push_back({x + 3.0f * Seno(quando * 22.0), Entre(altura, y, subiu),
                                   1.0f - 0.18f * static_cast<float>(c), cor});
            }
            continue;
        }
        const double estouro = agora - kSubida;
        if (estouro > kEstouro) continue;
        const auto e = static_cast<float>(estouro);
        // Abre depressa e freia; cai devagar, apagando.
        const float aberto = kRaioDoFogo * (0.8f + 0.5f * Sorte(sorte, 13)) * (1.0f - std::exp(-3.2f * e));
        const auto passou = static_cast<float>(estouro / kEstouro);
        for (int f = 0; f < kFaiscasPorFogo; ++f) {
            // Um terco delas num anel de dentro.
            const float raio = aberto * (f % 3 == 0 ? 0.55f : 1.0f);
            const double angulo = kVoltaInteira * f / kFaiscasPorFogo;
            for (int r = 0; r < kRastroDaFaisca; ++r) {
                const auto atras = static_cast<float>(r);
                const float aqui = raio * (1.0f - 0.085f * atras);
                faiscas.push_back({x + aqui * static_cast<float>(std::cos(angulo)),
                                   y + aqui * static_cast<float>(std::sin(angulo)) + kPesoDasFaiscas * e * e * (1.0f - 0.08f * atras),
                                   (1.0f - passou * passou) * (1.0f - 0.25f * atras),
                                   f % 3 == 0 ? (cor + 1) % kCoresDosFogos : cor});
            }
        }
    }
    return faiscas;
}

Ponto NoVaral(const Ponto de, const Ponto ate, const float barriga, const float u, const double t) {
    // As pontas presas: o balanco, como a barriga, e zero nelas.
    const float solto = 4.0f * u * (1.0f - u);
    return {Entre(de.x, ate.x, u) + 2.0f * solto * Seno(t * 0.9 + 3.0 * u),
            Entre(de.y, ate.y, u) + solto * (barriga + 4.0f * Seno(t * 1.3 + 7.0 * u))};
}

Volta NaSerpentina(const Ponto de, const float comprimento, const float raio, const float u, const double t) {
    constexpr double kVoltas = 4.0;
    const double fase = kVoltaInteira * kVoltas * u + t * 1.1;
    Volta v;
    v.x = de.x + raio * (0.4f + 0.6f * u) * Seno(fase) + 10.0f * u * Seno(t * 0.7 + de.x);
    v.y = de.y + comprimento * u + 0.25f * raio * Seno(fase + kVoltaInteira / 4.0);
    v.frente = Seno(fase + kVoltaInteira / 4.0) > 0.0f;
    return v;
}

Salto Coelho(const float largura, const double t) {
    const double umPasso = kUmPulo + kDescanso;
    const int pulos = static_cast<int>(std::ceil((largura + 2.0f * kForaDaTela) / kLarguraDoPulo));
    const double travessia = pulos * umPasso;
    const double volta = travessia + kSumido;
    const int vez = static_cast<int>(std::floor(t / volta));
    const double agora = t - vez * volta;

    Salto s;
    if (agora >= travessia) return s;
    s.aparece = true;
    s.paraEsquerda = vez % 2 != 0;
    const int feitos = static_cast<int>(agora / umPasso);
    const double noPasso = agora - feitos * umPasso;
    const float u = std::min(1.0f, static_cast<float>(noPasso / kUmPulo));
    const float andou = -kForaDaTela + kLarguraDoPulo * (static_cast<float>(feitos) + u);
    s.x = s.paraEsquerda ? largura - andou : andou;
    s.alto = kAlturaDoPulo * 4.0f * u * (1.0f - u);
    s.pose = u >= 1.0f ? 0 : u < 0.6f ? 1 : 2;
    return s;
}

Voo Morcego(const float largura, const float altura, const int i, const double t) {
    constexpr float kFora = 70.0f;
    Voo v;
    v.perto = Sorte(i, 20);
    v.paraEsquerda = i % 2 != 0;
    const double rapidez = Entre(70.0f, 150.0f, v.perto);
    const double percurso = largura + 2.0f * kFora;
    const double andado = Sorte(i, 21) * percurso + rapidez * t;
    const int volta = static_cast<int>(std::floor(andado / percurso));
    const float x = static_cast<float>(andado - volta * percurso) - kFora;
    v.x = v.paraEsquerda ? largura - x : x;
    v.y = altura * Entre(0.06f, 0.62f, Sorte(i + 53 * volta, 22)) + 26.0f * Seno(t * (1.6 + Sorte(i, 23)) + i);
    // As asas: em cima, no meio, embaixo e no meio de novo.
    constexpr int kBatida[] = {0, 1, 2, 1};
    v.quadro = kBatida[static_cast<std::size_t>(std::fmod(t * 9.0 + 4.0 * Sorte(i, 24), 4.0))];
    return v;
}

std::vector<Bit> ChuvaDeBits(const int colunas, const int linhas, const double t) {
    std::vector<Bit> bits;
    for (int c = 0; c < colunas; ++c) {
        const double rapidez = 5.0 + 8.0 * Sorte(c, 30);   // linhas por segundo
        const int comprimento = 6 + static_cast<int>(10.0f * Sorte(c, 31));
        const double ciclo = linhas + comprimento + 4.0 + 10.0 * Sorte(c, 32);
        const int ponta = static_cast<int>(std::fmod(Sorte(c, 33) * ciclo + rapidez * t, ciclo));
        for (int k = 0; k < comprimento; ++k) {
            const int linha = ponta - k;
            if (linha < 0 || linha >= linhas) continue;
            // O valor de uma casa troca de vez em quando.
            const int troca = static_cast<int>(std::fmod(t * 0.8 + 50.0 * Sorte(c * 64 + linha, 34), 4096.0));
            bits.push_back({c, linha, Sorte(c * 64 + linha, 35 + troca) < 0.5f ? 0 : 1,
                            1.0f - static_cast<float>(k) / static_cast<float>(comprimento), k == 0});
        }
    }
    return bits;
}

bool Bugado(const double t) {
    return t >= kEntreBugues && std::fmod(t, kEntreBugues) < kUmBugue;
}

std::array<std::size_t, 3> LugaresDoDpi(const double t) {
    // Onde fica o D, o P e o I: DPI, PDI, IPD, DIP e PID. De cada uma para a seguinte, sempre muda algo.
    constexpr std::array<std::array<std::size_t, 3>, 5> kLugares{{{0, 1, 2}, {1, 0, 2}, {2, 1, 0}, {0, 2, 1}, {2, 0, 1}}};
    const auto trocas = static_cast<std::size_t>(std::max(0.0, (t - kUmBugue / 2.0) / kEntreBugues));
    return kLugares[trocas % kLugares.size()];
}

void MaquinaDeTuring::Passo() {
    const char lido = Ler(mCabeca);
    if (mEstado == Estado::AcharOFim) {
        // Anda para a direita ate passar do ultimo algarismo.
        if (lido == kVazio) {
            mEstado = Estado::Somar;
            --mCabeca;
        } else {
            ++mCabeca;
        }
        return;
    }
    // Soma 1, da direita para a esquerda: o 1 vira 0 e o "vai um" continua; o 0, ou o vazio, vira 1 e acabou.
    if (lido == '1') {
        mFita[mCabeca--] = '0';
        return;
    }
    mFita[mCabeca++] = '1';
    mEstado = Estado::AcharOFim;
}

char MaquinaDeTuring::Ler(const int casa) const {
    const auto it = mFita.find(casa);
    return it == mFita.end() ? kVazio : it->second;
}

std::string MaquinaDeTuring::Fita() const {
    std::string escrito;
    for (const auto& [casa, letra] : mFita) escrito += letra;
    return escrito;
}

}
