//
// As regras dos poderes da INF 213, o Salles (INF213.h).
//

#include "INF213.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace Aprendizados {

    // ---- A arvore de busca ----

    float ArvoreDeBusca::Lado(const int k) {
        return kAlcance * std::pow(0.5f, static_cast<float>(std::max(0, k) + 1));
    }

    bool ArvoreDeBusca::Busca(const int n) {
        return n >= 0 && n % 2 == 0;
    }

    int ArvoreDeBusca::Comparar(const float x, const float alvo) {
        const float d = alvo - x;
        if (std::fabs(d) < kAchou) return 0;
        return d < 0.0f ? -1 : 1;
    }

    Vector2 ArvoreDeBusca::Rumo(const int k, const int sinal) {
        Vector2 v(static_cast<float>(sinal) * Lado(k), -kAlturaDoPasso);
        v.Normalize();
        return v;
    }

    // ---- A fila circular ----

    std::optional<float> FilaCircular::Volta(const float x, const float vx, const float minimo, const float maximo) {
        if (maximo <= minimo) return std::nullopt;
        if (x <= minimo + kEncostado && vx < -kAndando) return maximo;
        if (x >= maximo - kEncostado && vx > kAndando) return minimo;
        return std::nullopt;
    }

    // ---- A lista encadeada ----

    Vector2 Lista::Lugar(const int k, const int n) {
        const float meio = static_cast<float>(std::max(1, n) - 1) / 2.0f;
        const float a = -Math::Pi / 2.0f + kEntreNos * (static_cast<float>(k) - meio);
        return Vector2(std::cos(a), std::sin(a)) * kRaio;
    }

    bool Lista::Encosta(const Vector2 no, const Vector2 onde, const float raio) {
        const float alcance = kRaioDoNo + std::max(0.0f, raio);
        return (onde - no).LengthSq() <= alcance * alcance;
    }

    // ---- A heap ----

    std::vector<std::size_t> Heap::Montar(const Vector2 aluno, const std::vector<Vector2>& tiros) {
        std::vector<std::pair<float, std::size_t>> perto;
        for (std::size_t i = 0; i < tiros.size(); ++i) {
            const float d = (tiros[i] - aluno).LengthSq();
            if (d <= kAlcance * kAlcance) perto.emplace_back(d, i);
        }
        std::sort(perto.begin(), perto.end());
        if (perto.size() > static_cast<std::size_t>(kNaHeap)) perto.resize(static_cast<std::size_t>(kNaHeap));
        std::vector<std::size_t> heap;
        heap.reserve(perto.size());
        for (const auto& [d, i] : perto) heap.push_back(i);
        return heap;
    }

    int Heap::Pai(const int k) {
        return k <= 0 ? -1 : (k - 1) / 2;
    }

    // ---- A pilha ----

    bool Pilha::Devolve(const int pilha, const float desde) {
        return pilha >= kMaior || (pilha > 0 && desde >= kPop);
    }

    // ---- O vetor dinamico ----

    float VetorDinamico::Onda(const int havia) {
        return kOnda + kPorEstrela * static_cast<float>(std::clamp(havia, 0, kMaximo));
    }

    int VetorDinamico::Casas(int casas, const int estrelas) {
        casas = std::max(casas, kCapacidade);
        while (casas < estrelas && casas < kMaximo) casas *= 2;
        return std::min(casas, kMaximo);
    }
}
