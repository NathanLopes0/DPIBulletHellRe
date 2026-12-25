//
// As regras dos poderes da INF 331, o Vladimir (INF331.h).
//

#include "INF331.h"

#include <algorithm>
#include <cmath>

#include "../Alvos.h"
#include "../Rumo.h"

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

    int Kleene::Vale(const int letras) { return letras >= kDobra ? 2 * letras : letras; }

    void Kleene::Palavra::Ler(const int lado) {
        if (mDescanso.Valendo()) return;
        const char letra = lado < 0 ? 'a' : 'b';
        if (mLetras.empty() && mDeGraca) mLetras += letra;
        mLetras += letra;
        mResta = kPausa;
    }

    int Kleene::Palavra::Andar(const float dt) {
        mDescanso.Andar(dt);
        if (mLetras.empty()) return 0;
        mResta -= dt;
        const int letras = static_cast<int>(mLetras.size());
        if (mResta > 0.0f && letras < kMaximo) return 0;
        mLetras.clear();
        mDescanso.Comecar();
        return std::min(letras, kMaximo);
    }

    bool Kleene::Palavra::Rejeitar() {
        const bool havia = !mLetras.empty();
        mLetras.clear();
        return havia;
    }

    Recarga Kleene::Palavra::NaGrade() const {
        if (mDescanso.Valendo()) return mDescanso.NaGrade();
        return {false, std::min(1.0f, static_cast<float>(mLetras.size()) / static_cast<float>(kDobra))};
    }

    Vector2 NaoDeterminismo::Espelho(const Vector2 aluno, const float esquerda, const float direita) {
        return Vector2(esquerda + direita - aluno.x, aluno.y);
    }

    bool EstadoMorto::Ler(Leitura& leitura, const Vector2 velocidade, const float dt) {
        for (float& idade : leitura.letras) idade += dt;
        while (!leitura.letras.empty() && leitura.letras.front() > kPrazo) leitura.letras.erase(leitura.letras.begin());
        const int lado = Rumo::Direcao(velocidade);
        if (lado == 0) return false;
        if (lado != leitura.lado) {
            leitura.lado = lado;
            leitura.andou = 0.0f;
        }
        leitura.andou += velocidade.Length() * dt;
        if (lado == leitura.ultimo || leitura.andou < kLetra) return false;
        const bool virou = leitura.ultimo != 0;
        leitura.ultimo = lado;
        if (!virou) return false;
        leitura.letras.push_back(0.0f);
        if (static_cast<int>(leitura.letras.size()) < kPalavra) return false;
        leitura.letras.clear();
        return true;
    }

    Recarga EstadoMorto::EmT(const float t, const float comecou, const float le) {
        if (comecou >= 0.0f && t - comecou < kDuracao) return {true, 1.0f - (t - comecou) / kDuracao};
        if (t >= le) return {false, 1.0f};
        // Antes da primeira leitura, enche do comeco da luta; depois, do fim do ultimo estado morto.
        return Enchendo(le <= kPrimeiro ? 0.0f : le - kEspera + kDuracao, le, t);
    }

    std::vector<std::size_t> Rejeita::Lidos(const Vector2 aluno, const std::vector<Vector2>& tiros) {
        return Alvos::OsMaisPerto(aluno, tiros, kAlcance, kMaximo);
    }

    std::string Bombeamento::Palavra(const int i) {
        const std::size_t vezes = static_cast<std::size_t>(std::max(0, i));
        return "u" + std::string(vezes, 'v') + "w" + std::string(vezes, 'x') + "y";
    }

    int Bombeamento::Sairam(const float desde) {
        return std::clamp(static_cast<int>(std::floor(desde / kEntre)), 0, kVezes);
    }

    float PalavraVazia::Raio(const float inteiro, const float aberta) {
        return inteiro - std::max(0.0f, inteiro - kRaio) * std::clamp(aberta, 0.0f, 1.0f);
    }

    bool PalavraVazia::Salvou(const float distancia, const float raio, const float inteiro, const float agora) {
        return distancia <= inteiro + raio && distancia > agora + raio;
    }
}
