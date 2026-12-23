//
// O que os poderes de movimento dividem na luta: o embalo e a carga do raspao.
//

#pragma once

#include <cstdint>
#include <unordered_set>

#include "Campo.h"
#include "../../../Curso/Aprendizados/Impulso.h"

namespace PoderesDoAluno {
    /// O embalo do aluno, que os poderes de movimento esperam para o empurrar, e as Duvidas que o raspao no
    /// impeto deles carrega (Aprendizados::Impulso). So existe com algum poder de movimento no caderno.
    class EmbaloEmCampo {
    public:
        explicit EmbaloEmCampo(const Campo& campo) : mCarimbo(campo) {}

        /// Antes dos poderes do quadro: mede o embalo e passa a carga para as Duvidas do gatilho que sairam.
        void Atualizar(Campo& campo, float deltaTime);
        /// O aluno raspou um tiro: no impeto de um poder, carrega.
        void Raspou(const Campo& campo);
        /// Um risco por Duvida carregada, em arco embaixo do aluno, e o anel nas que voam.
        void Desenhar(const Campo& campo) const;

    private:
        void Carregar(const Campo& campo);

        Aprendizados::Impulso::Embalo mEmbalo;
        Aprendizados::Impulso::Carga mCarga;
        /// As Duvidas do aluno ja vistas, pelo Id: cada uma se carrega, ou nao, quando sai.
        std::unordered_set<std::uint64_t> mVistas;
        /// Quanto falta do clarao do ultimo raspao que carregou (s).
        float mClarao = 0.0f;
        /// O nome do premio, quando a carga comeca do zero.
        Carimbo mCarimbo;
    };
}
