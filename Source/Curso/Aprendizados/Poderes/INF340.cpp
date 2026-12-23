//
// As regras dos poderes da INF 340, o Luizinho (INF340.h).
//

#include "INF340.h"

#include <algorithm>
#include <cmath>
#include <numeric>

namespace Aprendizados {

    namespace {
        /// O rumo da Duvida 'k' de 'n' num leque para cima, 'entre' graus entre uma e a outra: a do meio
        /// sobe reto, e as outras abrem para os lados, da esquerda para a direita.
        Vector2 NoLeque(const int k, const int n, const float entre) {
            const float a = (static_cast<float>(k) - static_cast<float>(n - 1) / 2.0f) * entre * Math::Pi / 180.0f;
            return Vector2(std::sin(a), -std::cos(a));
        }
    }

    bool Preguicosa::Adia(const int n) { return n >= 0 && n % kCadaQuantas == kCadaQuantas - 1; }

    int Preguicosa::Forcados(const int noCampo, const int novos) {
        return std::max(0, noCampo + novos - kNoCampo);
    }

    bool Preguicosa::PassaEmCima(const float xDoThunk, const float x, const float raio) {
        return std::fabs(x - xDoThunk) <= raio;
    }

    bool Preguicosa::Forca(const bool saiu, const bool emCima) { return saiu && emCima; }

    Vector2 Preguicosa::Rumo(const int k) { return NoLeque(k, kRajada, kEntreAsDaRajada); }

    bool Despacho::Perto(const Vector2 aluno, const std::vector<Vector2>& tiros) {
        return std::any_of(tiros.begin(), tiros.end(),
                           [&](const Vector2& p) { return (p - aluno).LengthSq() <= kAlcance * kAlcance; });
    }

    bool Despacho::Pode(const float t, const float ultima) {
        return ultima < 0.0f || t - ultima >= kPressa + kEspera;
    }

    Recarga Despacho::EmT(const float t, const float ultima) {
        if (ultima < 0.0f) return {false, 1.0f};
        const float desde = t - ultima;
        if (desde < kPressa) return {true, 1.0f - desde / kPressa};
        return {false, std::clamp((desde - kPressa) / kEspera, 0.0f, 1.0f)};
    }

    Vector2 TryCatch::Rumo(const int k) { return NoLeque(k, kDuvidas, kEntreAsDoLeque); }

    std::vector<std::size_t> ColetorDeLixo::Marcados(const std::vector<float>& idades) {
        std::vector<std::size_t> ordem(idades.size());
        std::iota(ordem.begin(), ordem.end(), std::size_t{0});
        // Do mais velho ao mais novo; no empate, a ordem de antes (o indice menor).
        std::stable_sort(ordem.begin(), ordem.end(),
                         [&](const std::size_t a, const std::size_t b) { return idades[a] > idades[b]; });
        ordem.resize((idades.size() + 2) / 3);
        return ordem;
    }

    bool Escopo::Dentro(const Vector2 centro, const Vector2 ponto) {
        return std::fabs(ponto.x - centro.x) <= kLargura / 2.0f && std::fabs(ponto.y - centro.y) <= kAltura / 2.0f;
    }

    std::array<Vector2, 2> Sobrecarga::Leque(const Vector2 rumo) {
        const float c = std::cos(kGraus * Math::Pi / 180.0f);
        const float s = std::sin(kGraus * Math::Pi / 180.0f);
        return {Vector2(rumo.x * c + rumo.y * s, rumo.y * c - rumo.x * s),
                Vector2(rumo.x * c - rumo.y * s, rumo.y * c + rumo.x * s)};
    }
}
