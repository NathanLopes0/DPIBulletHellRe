//
// As regras dos poderes da INF 310, o Vitor (INF310.h).
//

#include "INF310.h"

#include <algorithm>
#include <cmath>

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

    bool Balanceamento::ParaOOutro(const int no, const Vector2 rumo) {
        return (no == 0 ? rumo.x : -rumo.x) >= kDeLado;
    }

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

    bool CondicaoDeCorrida::Cruzam(const Tiro& a, const Tiro& b) {
        const Vector2 entre = b.onde - a.onde;
        const float perto = a.raio + b.raio + kFolga;
        if (entre.LengthSq() > perto * perto) return false;
        if (Vector2::Dot(entre, b.velocidade - a.velocidade) >= 0.0f) return false;
        const float rapidez = a.velocidade.Length() * b.velocidade.Length();
        if (rapidez <= 1.0f) return false;
        static const float kCosseno = std::cos(Math::ToRadians(kAngulo));
        return Vector2::Dot(a.velocidade, b.velocidade) <= rapidez * kCosseno;
    }

    std::optional<std::pair<std::size_t, std::size_t>> CondicaoDeCorrida::Par(const Vector2 aluno,
                                                                               const std::vector<Tiro>& tiros) {
        std::vector<std::size_t> perto;
        for (std::size_t k = 0; k < tiros.size(); ++k) {
            if ((tiros[k].onde - aluno).LengthSq() <= kAlcance * kAlcance) perto.push_back(k);
        }
        std::optional<std::pair<std::size_t, std::size_t>> melhor;
        float menor = 0.0f;
        for (std::size_t i = 0; i < perto.size(); ++i) {
            for (std::size_t j = i + 1; j < perto.size(); ++j) {
                const Tiro& a = tiros[perto[i]];
                const Tiro& b = tiros[perto[j]];
                if (!Cruzam(a, b)) continue;
                const float d = ((a.onde + b.onde) * 0.5f - aluno).LengthSq();
                if (melhor && d >= menor) continue;
                menor = d;
                melhor = {perto[i], perto[j]};
            }
        }
        return melhor;
    }

    bool Semaforo::Chegou(const float antes, const float agora, const float porta) {
        return antes < porta && agora >= porta;
    }

    int Semaforo::Passaram(const float desde) {
        if (desde <= 0.0f) return 0;
        return static_cast<int>(std::floor(desde / kVez + 1.0e-4f));
    }

    float Produtor::AMais(const int noBolso) { return noBolso <= 0 ? kAMais : 0.0f; }

    bool Produtor::Segura(const int noBolso, const int cabem, const int esperando) {
        return noBolso >= cabem && esperando < kEspera;
    }
}
