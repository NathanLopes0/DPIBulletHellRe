//
// O que os poderes da classe Foco dividem na luta: o visor em volta de quem segura o foco, o molde deles e as
// Duvidas do botao, que alguns dobram.
//

#pragma once

#include <cstdint>
#include <string>
#include <unordered_set>
#include <vector>

#include "Campo.h"
#include "../../../Curso/Aprendizados/Foco.h"

namespace PoderesDoAluno {

    /// O visor de quem segura o foco: os quatro cantos em volta do aluno, a forma da classe, que fecham nele
    /// enquanto ele segura. So se ve com algum poder da classe no caderno.
    class VisorDoFoco {
    public:
        void Atualizar(const Campo& campo, float deltaTime);
        void Desenhar(const Campo& campo) const;

    private:
        Aprendizados::Foco::Abertura mFechado{0.12f};
    };

    /// O molde deles: o que cada um conta com o foco segurado, e o que faz na hora em que o aluno o solta.
    class PoderDoFoco : public Poder {
    public:
        explicit PoderDoFoco(const Campo& campo) : mCarimbo(campo) {}

        void Atualizar(Campo& campo, float deltaTime) final;
        void AcelerarNoFoco(const float vezes) final { mRapidez = vezes; }

    protected:
        /// Mais 'segundos' com o foco segurado: os da luta ou, com o modo kernel, mais que isso.
        virtual void NoFoco(Campo& /*campo*/, float /*segundos*/) {}
        /// O aluno acabou de soltar o foco.
        virtual void AoSoltar(Campo& /*campo*/) {}
        /// O que ele faz a cada quadro, com o foco ou sem ele, depois dos dois de cima.
        virtual void Andar(Campo& /*campo*/, float /*deltaTime*/) {}
        [[nodiscard]] bool Segurando() const { return mSegurando; }
        void Carimbar(Campo& campo, const std::string& texto) { mCarimbo.Bater(texto, campo.LugarDoCarimbo(), campo.Cor()); }
        /// O mesmo, em outro lugar do campo, em volta de 'onde'.
        void CarimbarEm(const Campo& campo, const std::string& texto, const Vector2 onde) {
            mCarimbo.Bater(texto, onde, campo.Cor());
        }

    private:
        Carimbo mCarimbo;
        float mRapidez = 1.0f;
        bool mSegurando = false;
    };

    /// As Duvidas do botao, cada uma no quadro em que sai. As que um poder soltou ficam de fora: quem dobra (o
    /// SIMD, o sleep()) nao multiplica o que o outro soltou.
    class DuvidasDoBotao {
    public:
        [[nodiscard]] std::vector<PlayerProjectile*> Novas(const Campo& campo);

    private:
        std::unordered_set<std::uint64_t> mVistas;
    };

    /// Mais uma Duvida igual a 'duvida', com a velocidade dela, a 'desvio' px.
    void Repetir(const Campo& campo, const PlayerProjectile& duvida, Vector2 desvio);
}
