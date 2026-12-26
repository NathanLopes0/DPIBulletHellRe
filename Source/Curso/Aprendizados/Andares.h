//
// Os andares em cima do aluno: o lugar de cada desenho e de cada carimbo dos poderes do Ponto Extra.
//

#pragma once

#include <vector>

namespace Aprendizados {

    /// Os poderes do Ponto Extra desenham em cima do aluno, e agem todos no mesmo gasto: sem ordem, um ficaria
    /// por cima do outro. Cada desenho reserva um andar quando o poder e criado, e os carimbos do momento se
    /// empilham depois do ultimo. Puro: so distancias (px), do centro do aluno para cima.
    class Andares {
    public:
        explicit Andares(float comeca) : mComeca(comeca) {}

        /// Reserva um andar de 'altura' px, e devolve o numero dele. 'sempre': o desenho fica a luta toda, e
        /// mora perto do aluno; o que so aparece quando o poder age vem depois desses.
        int Reservar(float altura, bool sempre);
        /// Onde comeca o andar.
        [[nodiscard]] float Pe(int andar) const;
        /// Onde acaba o ultimo.
        [[nodiscard]] float Topo() const;

        /// A linha do carimbo batido em 'agora', que se le por 'dura' (s): a primeira sem outro.
        int Linha(float agora, float dura);
        /// Quantas linhas os carimbos que ainda se leem em 'agora' ocupam, ate a mais alta.
        [[nodiscard]] int Linhas(float agora) const;

    private:
        struct Andar {
            float altura;
            bool sempre;
        };
        float mComeca;
        std::vector<Andar> mAndares;
        /// Ate quando cada linha de carimbo esta tomada (s).
        std::vector<float> mTomadas;
    };
}
