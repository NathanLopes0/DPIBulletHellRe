//
// A conferencia dos desenhos: na simulacao, acusa o poder que desenha preso ao aluno fora do lugar dele.
//

#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Curso/Aprendizados/DesenhosPresos.h"

namespace PoderesDoAluno {

    class Campo;

    /// So existe com --conferir-desenhos (Simulacao.h), e so olha: nao muda nada da luta. Escreve na saida, uma vez por
    /// poder, "DESENHO visto <poder>" quando algum desenho dele andou com o aluno, e "DESENHO fora <poder> <a caixa, a
    /// partir do aluno>" quando um estava fora do lugar reservado. Quem le e o Ferramentas/desenhos-no-lugar.sh.
    /// O que e um ator, e nao um traco nem um texto do poder, fica de fora.
    class ConferenciaDosDesenhos {
    public:
        /// 'quem' acabou de ser criado: o que apareceu em 'campo' desde o ultimo (lugares e textos) e dele.
        void Acrescentar(const std::string& quem, const Campo& campo);
        /// O de numero 'k' acabou de desenhar: tudo o que ha nas linhas do campo desde 'marca'.
        void Desenhou(std::size_t k, const Campo& campo, const DrawLinhasComponent::Marca& marca);

    private:
        struct Dono {
            std::string quem;
            /// Do que e dele nas listas do campo: o primeiro, e o seguinte ao ultimo.
            std::size_t lugares[2];
            std::size_t proprios[2];
            std::size_t textos[2];
            Aprendizados::DesenhosPresos presos;
        };
        std::vector<Dono> mDonos;
        /// Quanto das listas do campo ja tem dono.
        std::size_t mLugares = 0;
        std::size_t mProprios = 0;
        std::size_t mTextos = 0;
    };
}
