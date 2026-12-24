//
// O que os poderes de raspao dividem na luta: a faixa em volta do aluno, e o molde dos que agem a cada tantos
// raspoes.
//

#pragma once

#include <string>

#include "Campo.h"
#include "../../../Curso/Aprendizados/Raspoes.h"

namespace PoderesDoAluno {

    /// A faixa do raspao em volta do aluno: ate onde o tiro pode chegar, e de que lado passou o ultimo. So se
    /// ve com algum poder da classe no caderno.
    class FaixaDoRaspao {
    public:
        void Raspou(const Aprendizados::Raspoes::TiroRente& rente);
        void Atualizar(float deltaTime);
        void Desenhar(const Campo& campo) const;

    private:
        /// Por quanto tempo o arco do ultimo raspao fica aceso (s).
        static constexpr float kVida = 0.3f;

        float mIdade = kVida;
        /// Para que lado do aluno (rad).
        float mAngulo = 0.0f;
    };

    /// O molde dos que agem a cada tantos raspoes, e descansam (Aprendizados::Raspoes::Conta). O raspao vem no
    /// meio das colisoes: a conta fecha ali, e o poder age no quadro seguinte. Sem nada em que agir, ele espera,
    /// com a barra cheia, e os raspoes enquanto isso nao contam.
    class ACadaRaspoes : public Poder {
    public:
        ACadaRaspoes(const Campo& campo, const int raspoes) : mCarimbo(campo), mConta(raspoes) {}

        void Atualizar(Campo& campo, float deltaTime) final;
        void AoRaspar(Campo& campo, const BossProjectile& tiro, const Aprendizados::Raspoes::TiroRente& rente) final;
        void ComecarDeUm() final { mConta.ComecarDeUm(); }
        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override { return mConta.NaGrade(); }

    protected:
        /// A conta fechou, no raspao 'rente'. Devolve se agiu.
        virtual bool Agir(Campo& campo, const Aprendizados::Raspoes::TiroRente& rente) = 0;
        /// O que ele faz a cada quadro, depois de agir ou nao.
        virtual void Andar(Campo& /*campo*/, float /*deltaTime*/) {}
        /// Contou o raspao de numero 'n' (1 e o primeiro).
        virtual void Contou(Campo& /*campo*/, const Aprendizados::Raspoes::TiroRente& /*rente*/, int /*n*/) {}
        void Carimbar(Campo& campo, const std::string& texto) {
            mCarimbo.Bater(texto, campo.LugarDoCarimbo(), campo.Cor());
        }

    private:
        Carimbo mCarimbo;
        Aprendizados::Raspoes::Conta mConta;
        /// O raspao que fechou a conta.
        Aprendizados::Raspoes::TiroRente mUltimo;
    };
}
