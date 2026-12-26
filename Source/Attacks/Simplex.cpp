//
// A fase 1 do Mauro: a programacao linear.
//

#include "Simplex.h"

#include <algorithm>

namespace Simplex {

    namespace {
        /// Quanto uma conta de ponto flutuante pode errar sem mudar a resposta.
        constexpr float kFolga = 1e-2f;
        /// O quadrado de onde os cortes comecam: bem maior que o campo.
        constexpr float kSemLimite = 5000.0f;
    }

    std::vector<Restricao> Regiao(Variacao::Sorteio& s) {
        std::vector<Restricao> rs;
        for (int k = 0; k < kRestricoes; ++k) {
            const float a = Math::ToRadians(360.0f * static_cast<float>(k) / static_cast<float>(kRestricoes) + s.Real(-13.0f, 13.0f));
            rs.push_back({Vector2(Math::Cos(a), Math::Sin(a)), s.Real(kMaisPerto, kMaisLonge)});
        }
        return rs;
    }

    bool Viavel(const std::vector<Restricao>& rs, const Vector2 p) {
        return std::all_of(rs.begin(), rs.end(), [&p](const Restricao& r) { return Vector2::Dot(r.normal, p) <= r.b + kFolga; });
    }

    std::vector<Vector2> Vertices(const std::vector<Restricao>& rs) {
        // Um quadrado enorme, cortado por uma restricao de cada vez.
        std::vector<Vector2> v = {Vector2(-kSemLimite, -kSemLimite), Vector2(kSemLimite, -kSemLimite),
                                  Vector2(kSemLimite, kSemLimite), Vector2(-kSemLimite, kSemLimite)};
        for (const Restricao& r : rs) {
            std::vector<Vector2> dentro;
            for (std::size_t i = 0; i < v.size(); ++i) {
                const Vector2 a = v[i], b = v[(i + 1) % v.size()];
                const float fa = Vector2::Dot(r.normal, a) - r.b, fb = Vector2::Dot(r.normal, b) - r.b;
                if (fa <= 0.0f) dentro.push_back(a);
                if ((fa < 0.0f && fb > 0.0f) || (fa > 0.0f && fb < 0.0f)) dentro.push_back(a + (b - a) * (fa / (fa - fb)));
            }
            v = std::move(dentro);
        }
        // Dois cortes quase no mesmo ponto sao um vertice so.
        std::vector<Vector2> limpos;
        for (const Vector2& p : v) {
            if (limpos.empty() || (p - limpos.back()).Length() > 1.0f) limpos.push_back(p);
        }
        while (limpos.size() > 1 && (limpos.front() - limpos.back()).Length() <= 1.0f) limpos.pop_back();
        return limpos;
    }

    int Otimo(const std::vector<Vector2>& vertices, const Vector2 c) {
        int melhor = -1;
        for (std::size_t i = 0; i < vertices.size(); ++i) {
            if (melhor < 0 || Vector2::Dot(c, vertices[i]) > Vector2::Dot(c, vertices[static_cast<std::size_t>(melhor)])) {
                melhor = static_cast<int>(i);
            }
        }
        return melhor;
    }

    std::vector<int> Caminho(const std::vector<Vector2>& vertices, const int de, const Vector2 c) {
        const int n = static_cast<int>(vertices.size());
        if (de < 0 || de >= n) return {};
        const auto z = [&](const int i) { return Vector2::Dot(c, vertices[static_cast<std::size_t>(i)]); };
        std::vector<int> caminho = {de};
        // Uma regiao convexa nao tem otimo local: o vizinho que melhora sempre leva ao otimo.
        while (static_cast<int>(caminho.size()) <= n) {
            const int aqui = caminho.back();
            const int antes = (aqui + n - 1) % n, depois = (aqui + 1) % n;
            const int melhor = z(antes) > z(depois) ? antes : depois;
            if (z(melhor) <= z(aqui) + kFolga) break;
            caminho.push_back(melhor);
        }
        return caminho;
    }

    int MaisPerto(const std::vector<Vector2>& vertices, const Vector2 p) {
        int melhor = -1;
        for (std::size_t i = 0; i < vertices.size(); ++i) {
            if (melhor < 0 || (vertices[i] - p).LengthSq() < (vertices[static_cast<std::size_t>(melhor)] - p).LengthSq()) {
                melhor = static_cast<int>(i);
            }
        }
        return melhor;
    }

    Vector2 Objetivo(const Vector2 pivo, Variacao::Sorteio& s) {
        const float longe = Math::Atan2(-pivo.y, -pivo.x) + Math::ToRadians(s.Real(-55.0f, 55.0f));
        return Vector2(Math::Cos(longe), Math::Sin(longe));
    }

    float Apertado(const float t, const float quando) {
        return kAperto * Math::Suave(std::clamp((t - quando) / kDuracaoDoAperto, 0.0f, 1.0f));
    }

    Degrau DegrauDo(const Dificuldade::Nivel n) {
        Degrau d;
        if (n != Dificuldade::Nivel::Dificil) return d;
        d.rapidezDoPivo = 420.0f;
        d.paradaNoVertice = 0.36f;
        d.tirosDoAnel = 12;
        d.velocidadeDoAnel = 165.0f;
        d.tirosDoOtimo = 20;
        d.entreGotas = 0.15f;
        d.velocidadeDaGota = 295.0f;
        d.entreLeques = 1.35f;
        d.tirosDoLeque = 5;
        return d;
    }
}
