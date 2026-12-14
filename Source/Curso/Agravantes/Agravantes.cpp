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
        if (codigo == "INF425") return Id::Overfitting;
        if (codigo == "INF310") return Id::Deadlock;
        if (codigo == "INF451") return Id::Paginacao;
        if (codigo == "INF429") return Id::Convolucao;
        if (codigo == "INF110") return Id::LacoInfinito;
        if (codigo == "INF340") return Id::Vazamento;
        if (codigo == "INF491") return Id::Mutacao;
        if (codigo == "INF221") return Id::ScopeCreep;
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

    float Overfitting::Periodo(const int nivel) { return PorNivel<float>(nivel, {6.0f, 5.0f, 4.0f}); }
    int Overfitting::Tiros(const int nivel) { return PorNivel<int>(nivel, {3, 4, 5}); }
    float Overfitting::Rapidez(const int nivel) { return PorNivel<float>(nivel, {80.0f, 95.0f, 110.0f}); }

    void Overfitting::Caminho::Guardar(const float t, const Vector2 onde) {
        if (mPontos.empty() || t - mPontos.back().first >= kPasso) mPontos.emplace_back(t, onde);
        while (!mPontos.empty() && mPontos.front().first < t - kJanela) mPontos.pop_front();
    }

    std::vector<Vector2> Overfitting::Caminho::Escolher(const float t, const int n) const {
        std::vector<Vector2> contam;
        for (const auto& [quando, onde] : mPontos) {
            if (quando <= t - kFolga) contam.push_back(onde);
        }
        std::vector<Vector2> escolhidos;
        if (contam.empty() || n <= 0) return escolhidos;
        const int quantos = std::min(n, static_cast<int>(contam.size()));
        for (int k = 0; k < quantos; ++k) {
            // Espalhados do mais velho (0) ao mais novo que conta.
            const std::size_t i = quantos == 1 ? contam.size() - 1
                                               : static_cast<std::size_t>(k) * (contam.size() - 1) /
                                                     static_cast<std::size_t>(quantos - 1);
            escolhidos.push_back(contam[i]);
        }
        return escolhidos;
    }

    int Overfitting::Parede(const float x, const float esquerda, const float direita) {
        return x - esquerda <= direita - x ? -1 : 1;
    }

    float Deadlock::Periodo(const int nivel) { return PorNivel<float>(nivel, {9.0f, 8.0f, 7.0f}); }
    float Deadlock::Rapidez(const int nivel) { return PorNivel<float>(nivel, {45.0f, 55.0f, 65.0f}); }
    int Deadlock::Corredores(const int nivel) { return PorNivel<int>(nivel, {3, 3, 2}); }

    std::vector<int> Deadlock::Vagas(const int nivel, const int parede, const int vez) {
        const int corredores = Corredores(nivel);
        const int passo = kVagas / corredores;
        // O primeiro corredor anda a cada vez; o da direita fica no meio do passo do da esquerda.
        const int inicio = ((vez * 5) % passo + (parede > 0 ? passo / 2 : 0)) % passo;
        std::vector<bool> livre(static_cast<std::size_t>(kVagas), false);
        for (int k = 0; k < corredores; ++k) {
            const int v = inicio + k * passo;
            livre[static_cast<std::size_t>(v % kVagas)] = true;
            livre[static_cast<std::size_t>((v + 1) % kVagas)] = true;
        }
        std::vector<int> vagas;
        for (int v = 0; v < kVagas; ++v) {
            if (!livre[static_cast<std::size_t>(v)]) vagas.push_back(v);
        }
        return vagas;
    }

    float Paginacao::Periodo(const int nivel) { return PorNivel<float>(nivel, {6.0f, 5.0f, 4.5f}); }
    int Paginacao::Tiros(const int nivel) { return PorNivel<int>(nivel, {4, 5, 6}); }
    float Paginacao::Rapidez(const int nivel) { return PorNivel<float>(nivel, {60.0f, 75.0f, 90.0f}); }
    int Paginacao::Fora(const int vez) { return vez < 0 ? 0 : vez % kPaginas; }

    float Convolucao::Periodo(const int nivel) { return PorNivel<float>(nivel, {8.0f, 7.0f, 6.0f}); }
    float Convolucao::Rapidez(const int nivel) { return PorNivel<float>(nivel, {55.0f, 65.0f, 75.0f}); }
    int Convolucao::Faixa(const int vez) { return vez < 0 ? 0 : vez % kFaixas; }
    bool Convolucao::DaEsquerda(const int vez) { return vez < 0 || vez % 2 == 0; }

    std::vector<int> Convolucao::Celulas(const int nivel, const int vez) {
        constexpr int kCelulas = kLado * kLado;
        const int v = vez < 0 ? 0 : vez;
        // O furo comeca no meio e anda 4 celulas por vez (4 e 9 sao primos entre si: passa por todas); o
        // segundo, quando ha, e o lugar do furo na vez seguinte.
        const int furo = (kCelulas / 2 + 4 * v) % kCelulas;
        const int outro = Nivel(nivel) < 3 ? (furo + 4) % kCelulas : furo;
        std::vector<int> celulas;
        for (int c = 0; c < kCelulas; ++c) {
            if (c != furo && c != outro) celulas.push_back(c);
        }
        return celulas;
    }

    int LacoInfinito::ACada(const int nivel) { return PorNivel<int>(nivel, {3, 2, 1}); }

    bool LacoInfinito::Volta(const int nivel, const int n) {
        const int k = ACada(nivel);
        return n >= 0 && n % k == k - 1;
    }

    std::optional<Vector2> LacoInfinito::Dobrar(Vector2 p, const Vector2 v, const float x, const float y,
                                                const float w, const float h) {
        bool dobrou = false;
        if (p.x < x && v.x < 0.0f) { p.x += w; dobrou = true; }
        else if (p.x > x + w && v.x > 0.0f) { p.x -= w; dobrou = true; }
        if (p.y < y && v.y < 0.0f) { p.y += h; dobrou = true; }
        else if (p.y > y + h && v.y > 0.0f) { p.y -= h; dobrou = true; }
        if (!dobrou) return std::nullopt;
        return p;
    }

    int Vazamento::ACada(const int nivel) { return PorNivel<int>(nivel, {3, 2, 2}); }
    float Vazamento::Rapidez(const int nivel) { return PorNivel<float>(nivel, {20.0f, 25.0f, 30.0f}); }
    int Vazamento::Maximo(const int nivel) { return PorNivel<int>(nivel, {6, 9, 12}); }

    bool Vazamento::Vaza(const int nivel, const int n) {
        const int k = ACada(nivel);
        return n >= 0 && n % k == k - 1;
    }

    Vector2 Vazamento::Dentro(const Vector2 p, const float x, const float y, const float w, const float h) {
        return Vector2(std::clamp(p.x, x + kDentro, x + w - kDentro), std::clamp(p.y, y + kDentro, y + h - kDentro));
    }

    Vector2 Vazamento::Boiar(const Vector2 v, const float rapidez) {
        const float comprimento = v.Length();
        if (comprimento <= 0.0f) return Vector2(0.0f, 0.0f);
        return v * (-rapidez / comprimento);
    }

    float Mutacao::Periodo(const int nivel) { return PorNivel<float>(nivel, {6.0f, 5.0f, 4.0f}); }
    int Mutacao::Quantos(const int nivel) { return PorNivel<int>(nivel, {2, 3, 4}); }

    Mutacao::Tipo Mutacao::DaVez(const int vez, const int k) {
        const int i = std::max(0, vez) + std::max(0, k);
        return static_cast<Tipo>(i % 3);
    }

    std::vector<int> Mutacao::Escolher(const int candidatos, const int quantos) {
        std::vector<int> escolhidos;
        const int n = std::min(std::max(0, candidatos), std::max(0, quantos));
        for (int k = 0; k < n; ++k) escolhidos.push_back(k * candidatos / n);
        return escolhidos;
    }

    Vector2 Mutacao::Girar(const Vector2 v, const float graus) {
        const float a = Math::ToRadians(graus);
        const float c = std::cos(a);
        const float s = std::sin(a);
        return Vector2(v.x * c - v.y * s, v.x * s + v.y * c);
    }

    float ScopeCreep::Periodo(const int nivel) { return PorNivel<float>(nivel, {6.0f, 5.0f, 4.0f}); }

    void ScopeCreep::Memoria::Guardar(const int fase, Rajada rajada) {
        if (fase < 0 || rajada.empty()) return;
        if (static_cast<int>(rajada.size()) > kTiros) rajada.resize(static_cast<std::size_t>(kTiros));
        const auto f = static_cast<std::size_t>(fase);
        if (mPorFase.size() <= f) {
            mPorFase.resize(f + 1);
            mProxima.resize(f + 1, 0);
        }
        std::vector<Rajada>& rajadas = mPorFase[f];
        if (static_cast<int>(rajadas.size()) < kGuardadas) {
            rajadas.push_back(std::move(rajada));
            return;
        }
        rajadas[static_cast<std::size_t>(mProxima[f])] = std::move(rajada);
        mProxima[f] = (mProxima[f] + 1) % kGuardadas;
    }

    const ScopeCreep::Rajada* ScopeCreep::Memoria::DaVez(const int atual, const int vez) const {
        // So as anteriores que tem rajada.
        std::vector<int> fases;
        for (int f = 0; f < atual && f < static_cast<int>(mPorFase.size()); ++f) {
            if (!mPorFase[static_cast<std::size_t>(f)].empty()) fases.push_back(f);
        }
        if (fases.empty()) return nullptr;
        const int v = std::max(0, vez);
        const int n = static_cast<int>(fases.size());
        const std::vector<Rajada>& rajadas = mPorFase[static_cast<std::size_t>(fases[static_cast<std::size_t>(v % n)])];
        return &rajadas[static_cast<std::size_t>((v / n) % static_cast<int>(rajadas.size()))];
    }

    int ScopeCreep::Memoria::Guardadas(const int fase) const {
        if (fase < 0 || fase >= static_cast<int>(mPorFase.size())) return 0;
        return static_cast<int>(mPorFase[static_cast<std::size_t>(fase)].size());
    }
}
