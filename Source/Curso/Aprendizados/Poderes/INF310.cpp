//
// As regras dos poderes da INF 310, o Vitor (INF310.h).
//

#include "INF310.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <numeric>

namespace Aprendizados {

    int Fork::Pid(const int vez) { return vez + 1; }

    void Fork::Rastro::Guardar(const float t, const Vector2 onde) {
        mPontos.emplace_back(t, onde);
        // O atraso pede o caminho de kAtraso atras, com folga: o mais velho que ainda cerca esse tempo
        // fica.
        constexpr float kFolga = 0.25f;
        while (mPontos.size() >= 2 && mPontos[1].first <= t - kAtraso - kFolga) mPontos.pop_front();
    }

    std::optional<Vector2> Fork::Rastro::Em(const float t) const {
        if (mPontos.empty()) return std::nullopt;
        if (t <= mPontos.front().first) return mPontos.front().second;
        if (t >= mPontos.back().first) return mPontos.back().second;
        // O primeiro guardado depois de 't', e o de antes dele.
        const auto depois = std::upper_bound(mPontos.begin(), mPontos.end(), t,
                                             [](const float x, const std::pair<float, Vector2>& p) { return x < p.first; });
        const auto antes = std::prev(depois);
        const float entre = depois->first - antes->first;
        const float u = entre > 0.0f ? (t - antes->first) / entre : 1.0f;
        return antes->second + (depois->second - antes->second) * u;
    }

    bool Rpc::Remota(const int n) { return n >= 0 && n % kCadaQuantas == kCadaQuantas - 1; }

    std::optional<Vector2> Rpc::Onde(const Vector2 aluno, const Vector2 professor) {
        Vector2 rumo = aluno - professor;
        if (rumo.LengthSq() <= kDoProfessor * kDoProfessor) return std::nullopt;
        rumo.Normalize();
        return professor + rumo * kDoProfessor;
    }

    int Balanceamento::No(const float x, const float esquerda, const float direita) {
        return x < (esquerda + direita) / 2.0f ? 0 : 1;
    }

    std::pair<int, int> Balanceamento::Cargas(const std::vector<Vector2>& tiros, const float esquerda,
                                              const float direita, const float meio) {
        std::pair<int, int> cargas{0, 0};
        for (const Vector2& tiro : tiros) {
            if (tiro.y < meio) continue;
            (No(tiro.x, esquerda, direita) == 0 ? cargas.first : cargas.second) += 1;
        }
        return cargas;
    }

    bool Balanceamento::Migra(const int meus, const int outros) { return meus >= kMinimo && meus >= 2 * outros; }

    bool Balanceamento::Livre(const Vector2 onde, const std::vector<Perigo>& perigos) {
        return std::none_of(perigos.begin(), perigos.end(), [&](const Perigo& perigo) {
            const float longe = kLivre + perigo.raio;
            return (perigo.centro - onde).LengthSq() < longe * longe;
        });
    }

    bool Balanceamento::Armado(const float t, const float ultimo) {
        return t >= (ultimo < 0.0f ? kEspera : ultimo + kEspera);
    }

    Recarga Balanceamento::EmT(const float t, const float ultimo) {
        if (Armado(t, ultimo)) return {true, 1.0f};
        const float de = ultimo < 0.0f ? 0.0f : ultimo;
        return Enchendo(de, de + kEspera, t);
    }

    std::vector<std::size_t> CondicaoDeCorrida::Correm(const Vector2 aluno, const std::vector<Vector2>& tiros) {
        std::vector<std::size_t> perto;
        for (std::size_t k = 0; k < tiros.size(); ++k) {
            if ((tiros[k] - aluno).LengthSq() <= kAlcance * kAlcance) perto.push_back(k);
        }
        std::stable_sort(perto.begin(), perto.end(), [&](const std::size_t a, const std::size_t b) {
            return (tiros[a] - aluno).LengthSq() < (tiros[b] - aluno).LengthSq();
        });
        if (perto.size() > static_cast<std::size_t>(kQuantos)) perto.resize(static_cast<std::size_t>(kQuantos));
        return perto;
    }

    std::vector<std::pair<std::size_t, std::size_t>> CondicaoDeCorrida::Pares(const std::vector<Vector2>& tiros) {
        using Par = std::pair<std::size_t, std::size_t>;
        const auto d = [&](const std::size_t a, const std::size_t b) { return (tiros[a] - tiros[b]).Length(); };
        if (tiros.size() >= 4) {
            // As tres maneiras de juntar quatro em dois pares: a de menor soma.
            using Jeito = std::array<Par, 2>;
            const std::array<Jeito, 3> jeitos{{{{{0, 1}, {2, 3}}}, {{{0, 2}, {1, 3}}}, {{{0, 3}, {1, 2}}}}};
            const auto soma = [&](const Jeito& j) { return d(j[0].first, j[0].second) + d(j[1].first, j[1].second); };
            const auto melhor = std::min_element(jeitos.begin(), jeitos.end(), [&](const auto& a, const auto& b) {
                return soma(a) < soma(b);
            });
            return {(*melhor)[0], (*melhor)[1]};
        }
        if (tiros.size() < 2) return {};
        // Dois ou tres: os dois mais perto entre si.
        Par melhor{0, 1};
        for (std::size_t a = 0; a < tiros.size(); ++a) {
            for (std::size_t b = a + 1; b < tiros.size(); ++b) {
                if (d(a, b) < d(melhor.first, melhor.second)) melhor = {a, b};
            }
        }
        return {melhor};
    }

    Vector2 CondicaoDeCorrida::Correr(const Vector2 de, const Vector2 meio, const float dt) {
        Vector2 falta = meio - de;
        const float longe = falta.Length();
        const float passo = kRapidez * std::max(0.0f, dt);
        if (longe <= passo || longe < 1.0e-4f) return meio;
        return de + falta * (passo / longe);
    }

    bool CondicaoDeCorrida::Cruza(const Vector2 de, const Vector2 ate, const Vector2 aluno, const float raio) {
        // O ponto do caminho mais perto do aluno.
        const Vector2 caminho = ate - de;
        const float comprido = caminho.LengthSq();
        const float u = comprido > 1.0e-6f ? std::clamp(Vector2::Dot(aluno - de, caminho) / comprido, 0.0f, 1.0f) : 0.0f;
        return (de + caminho * u - aluno).LengthSq() < raio * raio;
    }

    bool Semaforo::Chegou(const float antes, const float agora, const float porta) {
        return antes < porta && agora >= porta;
    }

    int Semaforo::Passaram(const float desde) {
        if (desde <= 0.0f) return 0;
        return static_cast<int>(std::floor(desde / kVez + 1.0e-4f));
    }
}
