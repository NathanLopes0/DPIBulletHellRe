//
// O impulso dos poderes de movimento: quando um deles pode impulsionar o aluno.
//

#pragma once

namespace Aprendizados {

    namespace Impulso {
        /// Se o poder de fator 'meu' pode impulsionar o aluno neste quadro (Player::Impulsionar nao soma
        /// dois impulsos): sem impulso valendo, ou com o impulso valendo sendo o dele - 'dele', ele o
        /// renovou no quadro anterior, e o fator valendo ainda e o seu. Dois poderes podem ter o mesmo
        /// fator (o indice e a analise amortizada, 1,5): por isso o dono, e nao so o fator.
        bool PodeRenovar(bool impulsionado, float fatorValendo, float meu, bool dele);
    }
}
