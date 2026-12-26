//
// Os andares em volta do aluno: o lugar de cada desenho e de cada carimbo dos poderes.
//

#pragma once

#include <vector>

namespace Aprendizados {

    /// Os poderes desenham em volta do aluno, e varios ao mesmo tempo: sem ordem, um ficaria por cima do outro.
    /// Cada desenho reserva um andar quando o poder e criado, e os carimbos do momento se empilham depois do
    /// ultimo. Puro: so distancias (px), do centro do aluno para fora - para cima, ou para um dos lados.
    class Andares {
    public:
        explicit Andares(float comeca) : mComeca(comeca) {}

        /// Reserva um andar de 'altura' px, e devolve o numero dele. 'sempre': o desenho fica a luta toda, e
        /// mora perto do aluno; o que so aparece quando o poder age vem depois desses.
        int Reservar(float altura, bool sempre);
        /// Reserva um andar que vem antes de todos os outros: o de quem solta Duvidas de perto do aluno.
        int Colar(float altura);
        /// Ate 'ate' px do aluno ha outra coisa, que nao sai do lugar: os andares comecam depois dela.
        void Livrar(float ate);
        /// Onde comeca o andar.
        [[nodiscard]] float Pe(int andar) const;
        /// Onde acaba o ultimo.
        [[nodiscard]] float Topo() const;

        /// A linha do carimbo batido em 'agora', que se le por 'dura' (s): a primeira sem outro.
        int Linha(float agora, float dura);
        /// Quantas linhas os carimbos que ainda se leem em 'agora' ocupam, ate a mais alta.
        [[nodiscard]] int Linhas(float agora) const;

    private:
        /// Do mais perto do aluno ao mais longe.
        enum class Vez { Colado, Sempre, SoAoAgir };
        struct Andar {
            float altura;
            Vez vez;
        };
        int Por(float altura, Vez vez);
        float mComeca;
        std::vector<Andar> mAndares;
        /// Ate quando cada linha de carimbo esta tomada (s).
        std::vector<float> mTomadas;
    };
}
