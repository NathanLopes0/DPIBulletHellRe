//
// As regras dos poderes da INF 331, o Vladimir (INF331.h).
//

#include "INF331.h"

#include <algorithm>
#include <cmath>

namespace Aprendizados {

    int Turing::Cabeca(const int passo) {
        const int p = ((passo % kPassosPorVolta) + kPassosPorVolta) % kPassosPorVolta;
        return p < kCasas ? p : kPassosPorVolta - p;
    }

    int Turing::Uns(const int volta) {
        return 1 + ((volta % kCasas) + kCasas) % kCasas;
    }

    bool Turing::Um(const int casa, const int uns) {
        if (casa < 0 || casa >= kCasas) return false;
        // Do meio para as pontas, a esquerda antes: a posicao de cada casa nessa ordem.
        const float meio = static_cast<float>(kCasas - 1) / 2.0f;
        const auto anel = static_cast<int>(std::fabs(static_cast<float>(casa) - meio));
        const int ordem = 2 * anel + (static_cast<float>(casa) > meio ? 1 : 0);
        return ordem < uns;
    }

    int Turing::Estado(const int passo) {
        return (std::max(0, passo) / kPassosPorVolta) % kCasas;
    }

    int Kleene::Direcao(const Vector2 velocidade) {
        if (velocidade.LengthSq() < kParado * kParado) return 0;
        const float angulo = std::atan2(velocidade.y, velocidade.x);
        const auto setor = static_cast<int>(std::lround(angulo / (Math::Pi / 4.0f)));
        return ((setor % 8) + 8) % 8 + 1;
    }

    Kleene::Palavra Kleene::Ler(Palavra palavra, const int direcao, const float dt) {
        if (direcao != palavra.direcao) {
            palavra.fora += dt;
            // Sem palavra, ou fora do lado dela por kTolerancia: comeca outra, do lado novo.
            if (palavra.direcao == 0 || palavra.fora >= kTolerancia) return Palavra{direcao, 0, 0.0f, 0.0f};
        } else {
            if (direcao == 0) return palavra;
            palavra.fora = 0.0f;
        }
        palavra.tempo += dt;
        while (palavra.tempo >= kLetra) {
            palavra.tempo -= kLetra;
            palavra.letras = std::min(kMaximo, palavra.letras + 1);
        }
        return palavra;
    }

    bool Kleene::Arranca(const Palavra& palavra) {
        return palavra.letras >= kParaArrancar;
    }

    Vector2 NaoDeterminismo::Espelho(const Vector2 aluno, const float esquerda, const float direita) {
        return Vector2(esquerda + direita - aluno.x, aluno.y);
    }

    std::vector<std::size_t> Rejeita::Lidos(const Vector2 aluno, const std::vector<Vector2>& tiros) {
        std::vector<std::size_t> lidos;
        for (std::size_t k = 0; k < tiros.size(); ++k) {
            if ((tiros[k] - aluno).LengthSq() <= kAlcance * kAlcance) lidos.push_back(k);
        }
        std::stable_sort(lidos.begin(), lidos.end(), [&](const std::size_t a, const std::size_t b) {
            return (tiros[a] - aluno).LengthSq() < (tiros[b] - aluno).LengthSq();
        });
        if (lidos.size() > static_cast<std::size_t>(kMaximo)) lidos.resize(static_cast<std::size_t>(kMaximo));
        return lidos;
    }
}
