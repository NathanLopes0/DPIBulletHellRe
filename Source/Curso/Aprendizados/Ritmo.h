//
// O ritmo: os poderes que agem sozinhos de tempos em tempos, a barra de cada um na grade e o
// relogio do poder, em que os combos mexem.
//

#pragma once

namespace Aprendizados {

    /// O que a grade do canto da luta mostra de cada poder (S8, V6): se ele esta agindo, e quanto da
    /// barra esta cheia - agindo, o que falta da vez, de 1 a 0; esperando, quanto ja encheu, de 0 a 1.
    struct Recarga {
        bool agindo = false;
        float cheia = 0.0f;
    };

    /// A barra enchendo de 'de' a 'ate' (s de luta), aos 't' s: vazia antes, cheia depois.
    Recarga Enchendo(float de, float ate, float t);

    /// O ritmo de um poder que age sozinho: a primeira vez aos 'primeiro' s de luta, e depois a cada
    /// 'periodo' s, por 'duracao' s cada vez. O relogio e o da luta valendo (Battle::EmCombate).
    struct Ritmo {
        float primeiro = 0.0f;
        float periodo = 1.0f;
        float duracao = 0.0f;
        /// Quantas vezes ja comecou ate 't' (0 antes da primeira).
        [[nodiscard]] int Vezes(float t) const;
        /// Quando comeca a vez 'n' (0, 1, 2...).
        [[nodiscard]] float Comeco(int n) const;
        /// Se esta agindo aos 't' s.
        [[nodiscard]] bool Agindo(float t) const;
        /// A barra aos 't' s: enche da primeira vez (ou do fim da anterior) ate a proxima, e esvazia
        /// enquanto ele age.
        [[nodiscard]] Recarga EmT(float t) const;

        // ---- As alavancas dos combos (S12), no relogio do poder ----

        /// Agir agora: 't' pulado ate o comeco da proxima vez - Vezes conta mais uma, e ele age. Se ele
        /// ja esta agindo, ou se nao ha proxima vez (periodo zero, depois da primeira), 't' mesmo.
        [[nodiscard]] float Pular(float t) const;
        /// Encher 'fracao' (0 a 1) da espera inteira: 't' adiantado, sem passar do comeco da proxima
        /// vez - cheia, ele age. Agindo, 't' mesmo.
        [[nodiscard]] float Adiantar(float t, float fracao) const;

        // ---- A dupla (S11) ----

        /// De onde parte o relogio do segundo aluno quando os dois tem este poder: meio periodo atras do
        /// zero, para a vez de um cair no meio da espera do outro. Juntas, as duas valeriam por uma: o
        /// clock parado duas vezes ao mesmo tempo.
        [[nodiscard]] float ComecoDoSegundo() const { return -periodo / 2.0f; }
    };

    /// O relogio de um poder (S12): anda com o da luta valendo, e e nele que as alavancas dos combos
    /// mexem - mais devagar na vez (a vez mais longa) e aos pulos (Ritmo::Pular e Ritmo::Adiantar). Sem
    /// combo, ele e o relogio da luta.
    struct RelogioDoPoder {
        float t = 0.0f;
        /// De onde ele partiu: do zero, ou de antes dele (Ritmo::ComecoDoSegundo).
        float desde = 0.0f;
        /// Quantas vezes mais longa fica a vez: nela, ele anda 1/naVez do tempo da luta.
        float naVez = 1.0f;
        /// O que um combo puxou neste quadro: pular ate a proxima vez, e quanto encher da espera. Fica para o
        /// quadro seguinte (Puxar): o combo age no meio do quadro, e o poder que ja passou pelo Atualizar veria
        /// a vez comecar primeiro nas colisoes - o HLT parava os tiros e, no comeco da vez dele, um quadro
        /// depois, esquecia a velocidade de todos.
        bool pular = false;
        float encher = 0.0f;
        /// O que ficou do quadro passado, no ritmo do poder: antes de andar e do Atualizar dele.
        void Puxar(const Ritmo& ritmo);
        /// 'dt' s de luta valendo, com o poder agindo ou nao. 'segurada': o HLT parou os tiros de que a vez dele
        /// precisa, e ela nao se gasta ate o clock voltar; fora da vez, a espera anda igual.
        void Andar(float dt, bool agindo, bool segurada = false);
        /// Partir de 'quando' (s), no lugar do zero: antes da luta.
        void Partir(float quando) { t = desde = quando; }
        /// A barra 'dele' (Poder::Recarga), do poder de ritmo 'ritmo', para a grade: a primeira espera de
        /// quem partiu antes do zero e mais longa, e a barra enche nela toda.
        [[nodiscard]] Recarga NaGrade(Recarga dele, const Ritmo* ritmo) const;
    };
}
