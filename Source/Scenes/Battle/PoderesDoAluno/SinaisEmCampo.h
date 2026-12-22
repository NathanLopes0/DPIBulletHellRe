//
// Os sinais dos poderes na luta: as ondas em volta do aluno e o rastro das Duvidas mudadas.
//

#pragma once

#include <array>
#include <cstdint>
#include <unordered_map>
#include <vector>

#include <SDL_pixels.h>

#include "../../../Curso/Aprendizados/Catalogo.h"
#include "../../../Curso/Aprendizados/Sinais.h"
#include "../../../Motor/Math.h"

namespace PoderesDoAluno {
    class Campo;
    class Poder;

    /// O que todos os poderes mostram igual (Aprendizados::Sinais): a onda com a forma da classe quando
    /// um age ou fica pronto, o rastro das Duvidas que um poder soltou ou desviou, e os riscos do aluno
    /// que um poder empurra. So le os poderes, as Duvidas e o aluno, e desenha nas linhas do Campo, por
    /// baixo dos tracos de cada poder: nada disso muda a luta.
    class SinaisEmCampo {
    public:
        /// Passa a vigiar 'poder', com as formas das classes dele - a conexao tem as das duas pecas.
        /// 'grande': o combo e a conexao, com mais ondas e maiores.
        void Vigiar(const Poder& poder, std::vector<Aprendizados::Tipo> formas, bool grande, SDL_Color cor);

        /// Le os poderes, depois de eles andarem no quadro.
        void Atualizar(const Campo& campo, float deltaTime);
        /// No fim do quadro, antes de os poderes se desenharem.
        void Desenhar(Campo& campo);

    private:
        struct Vigiado {
            const Poder* poder = nullptr;
            std::vector<Aprendizados::Tipo> formas;
            bool grande = false;
            SDL_Color cor{};
            Aprendizados::Sinais::Vigia vigia;
            /// O sinal no ar, e ha quanto tempo (s).
            Aprendizados::Sinais::Sinal sinal = Aprendizados::Sinais::Sinal::Nenhum;
            float idade = 0.0f;
        };
        std::vector<Vigiado> mVigiados;

        /// Os ultimos lugares de uma Duvida, do mais novo ao mais velho.
        struct Rastro {
            std::array<Vector2, Aprendizados::Sinais::kRastro + 1> lugares{};
            int quantos = 0;
            bool viva = false;
        };
        std::unordered_map<std::uint64_t, Rastro> mRastros;

        void DesenharAsOndas(Campo& campo) const;
        void RiscarAPressa(Campo& campo) const;
        void SeguirAsDuvidas(Campo& campo);
    };
}
