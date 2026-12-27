//
// Os desenhos que andam com o aluno: se cada um esta no lugar que o poder dele reservou.
//

#pragma once

#include <optional>
#include <vector>

#include "../../Motor/Math.h"

namespace Aprendizados {

    /// Confere, quadro a quadro, o que um poder desenha preso ao aluno. O que anda com ele tem de estar num lugar
    /// reservado (Andares.h), que nunca cruza o de outro nem passa do limite, ou num que o poder declarou, de que os
    /// outros desviam. Assim, os poderes conferidos um a um tambem nao se cobrem juntos. Um por poder.
    /// Puro: quem junta o que foi desenhado e o ConferenciaDosDesenhos.
    class DesenhosPresos {
    public:
        /// Dois pontos opostos: as pontas de uma linha, ou os cantos de um retangulo (px).
        struct Traco {
            Vector2 de;
            Vector2 ate;
        };

        /// O que o poder desenhou neste quadro, na tela, com o aluno em 'aluno'. 'lugares': os dele, a partir do aluno.
        void Ver(const Vector2& aluno, const std::vector<Traco>& tracos, const std::vector<Traco>& lugares);

        /// Se algum desenho dele ja andou com o aluno.
        [[nodiscard]] bool Viu() const { return mViu; }
        /// O primeiro que andou com ele fora do lugar, medido a partir do aluno.
        [[nodiscard]] const std::optional<Traco>& Fora() const { return mFora; }

        /// Um desenho anda com o aluno quando fica a mesma distancia dele, com esta folga, enquanto ele vai pelo menos
        /// ate esta distancia de onde estava, e muda de passo: se afasta tanto de onde estaria indo sempre reto (px). O que
        /// esta parado no campo, ou voa ao lado dele por acaso, nao conta.
        static constexpr float kParado = 1.5f;
        static constexpr float kAndou = 60.0f;
        static constexpr float kMudou = 12.0f;
        /// Quanto um desenho pode sair do lugar: a grossura do traco dele (px).
        static constexpr float kFolga = 4.0f;

    private:
        struct Visto {
            Traco traco;     ///< a partir do aluno, quando comecou a contar
            Vector2 aluno;   ///< onde o aluno estava nessa hora
            Vector2 passo;   ///< quanto ele andou no quadro seguinte
            int quadros = 0;
            bool mudouDePasso = false;
        };
        std::vector<Visto> mVistos;
        std::optional<Traco> mFora;
        bool mViu = false;
    };
}
