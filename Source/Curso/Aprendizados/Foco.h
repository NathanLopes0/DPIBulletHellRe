//
// O Modo Foco no semestre: quem o liberou, e as contas que os poderes da classe dividem.
//

#pragma once

#include "Caderno.h"

/// No semestre, o aluno comeca sem o Modo Foco: o primeiro aprendizado da classe (Tipo::Foco), de qualquer
/// materia, o libera - o Botao 4, que segurado o faz andar pela metade e ver onde pode ser acertado -, e cada
/// um deles faz alguma coisa enquanto o aluno segura, ou quando ele solta (Poderes/). Aqui mora o que e da
/// classe toda.
namespace Aprendizados::Foco {

    /// Se quem tem 'caderno' ja usa o Modo Foco: tem algum aprendizado da classe.
    bool Liberado(const Caderno& caderno);
    /// Se 'carta' o libera agora: ela e da classe, e o caderno ainda nao tem nenhum dela.
    bool Libera(const Caderno& caderno, Id carta);

    /// O que enche com o foco segurado: a batida de um poder ("a cada 2 s no foco") ou a carga dele ("ate 3 s").
    /// Com o foco solto ela para onde esta: quem o solta para desviar nao perde o que ja esperou.
    class Conta {
    public:
        explicit Conta(const float cheia) : mCheia(cheia) {}
        /// Mais 'dt' s com o foco segurado. Cheia, ela espera.
        void Andar(float dt);
        /// Mais 'fracao' (0 a 1) dela: as conexoes.
        void Encher(float fracao);
        [[nodiscard]] bool Cheia() const { return mSegundos >= mCheia; }
        /// Os segundos que ela tinha; ela volta ao zero.
        float Esvaziar();
        [[nodiscard]] float Segundos() const { return mSegundos; }
        [[nodiscard]] float Fracao() const { return mSegundos / mCheia; }

    private:
        float mCheia;
        float mSegundos = 0.0f;
    };

    /// O efeito que dura enquanto o aluno segura: abre em 'tempo' s com o foco segurado, e fecha no mesmo tanto.
    class Abertura {
    public:
        explicit Abertura(const float tempo) : mTempo(tempo) {}
        void Andar(bool aberto, float dt);
        /// Quanto ja abriu, de 0 a 1.
        [[nodiscard]] float Quanto() const { return mQuanto; }

    private:
        float mTempo;
        float mQuanto = 0.0f;
    };
}
