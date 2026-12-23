//
// O Ponto Extra no semestre: quem o liberou, o bolso de cada aluno e a conta da proxima estrela.
//

#pragma once

#include <cstdint>

#include "Caderno.h"
#include "../../Regras/PontoExtra.h"
#include "../../Regras/Variacao.h"

/// No semestre, o aluno comeca sem o Ponto Extra: o primeiro aprendizado da classe (Tipo::PontoExtra), de
/// qualquer materia, o libera - o bolso, as estrelas que caem do professor e o Botao 2 -, e cada um deles
/// muda alguma coisa nele (Poderes/). Aqui mora o que e da classe toda.
namespace Aprendizados::Estrelas {

    /// Se quem tem 'caderno' ja usa o Ponto Extra: tem algum aprendizado da classe.
    bool Liberadas(const Caderno& caderno);
    /// Se 'carta' o libera agora: ela e da classe, e o caderno ainda nao tem nenhum dela.
    bool Libera(const Caderno& caderno, Id carta);

    /// O bolso de quem tem 'caderno' numa prova: fechado sem a classe; com ela, o de sempre, que o vetor
    /// dinamico aumenta, o overcommit deixa dever e o localStorage comeca com as que 'sobraram' da prova
    /// anterior a mais.
    PontoExtra::Bolso BolsoDe(const Caderno& caderno, int sobraram);

    /// A conta da proxima estrela de um aluno: os acertos dele no professor, somados ate cair uma. A de
    /// sempre (Boss::OnCollision): uma a cada PontoExtra::kAcertosParaCair, com a folga sorteada - so que
    /// cada aluno tem a sua, e um acerto pode contar por mais de um.
    class Conta {
    public:
        explicit Conta(std::uint32_t semente);
        /// Mais 'acertos' na conta. Devolve quantas estrelas fecharam agora.
        int Somar(float acertos);
        /// O aluno gastou um Ponto Extra: enquanto dura a sobrecarga dele (PontoExtra::kSobrecarga), os
        /// acertos no professor nao contam para a proxima estrela - como fora do semestre, em que o aluno nem
        /// atira. Sem isso, as Duvidas que o proprio gasto solta (a mochila, o leque da sobrecarga de operador)
        /// pagavam o gasto seguinte, sem fim.
        /// 'sobrecarga': por quanto tempo (s); a mais comprida das que correm e a que vale.
        void Gastou(float sobrecarga = PontoExtra::kSobrecarga);
        void Andar(float deltaTime);
        [[nodiscard]] bool Contando() const { return mSobrecarga <= 0.0f; }
        /// Quanto da proxima ja foi, de 0 a 1.
        [[nodiscard]] float Fracao() const { return mSoma / mFaltam; }

    private:
        [[nodiscard]] float Sortear();
        Variacao::Sorteio mSorteio;
        float mSoma = 0.0f;
        float mFaltam;
        float mSobrecarga = 0.0f;
    };
}
