//
// O medidor da dupla: cada ajuda enche um lado, e cheio ele solta o estudo em grupo.
//

#pragma once

#include <array>
#include <cstddef>

/// Na coleta, ajudar mudava pouco: a cobertura nao se relacionava com errar menos, e o premio dela
/// sumia dentro da nota unica (requisitos-coop-2.md, D18). O medidor da a ajuda um lugar onde ela se
/// ve e se acumula: o lado do aluno 1 cresce da esquerda, o do aluno 2 da direita, e quando os dois
/// se encontram a dupla ganha o estudo em grupo (Battle::ComecarOEstudoEmGrupo). Nao conhece aluno,
/// cena nem SDL.
namespace Ajuda {

    /// O que enche o medidor.
    enum class Tipo {
        Cobertura,   ///< desfazer a questao que ia no parceiro (Cobertura.h)
        Corte,       ///< o fio da explicacao desfez uma questao (D21)
        Turma,       ///< uma Duvida da turma acertou o professor (D21)
        Sincronia,   ///< os dois Pontos Extras juntos - metade para cada um (D17)
        Explicacao,  ///< explicar a materia ao colega de branco (D19)
        Cadeado,     ///< o cadeado duplo aberto a tempo (D22)
        Cerco,       ///< o colega saiu da prova oral (D23)
    };

    /// Quanto cada ajuda enche. As raras e decisivas (salvar o colega, abrir o cadeado) valem um
    /// terco do medidor; as do dia a dia, um pouco.
    float Pontos(Tipo t);

    /// O medidor cheio: a soma dos dois lados.
    constexpr float kCapacidade = 10.0f;

    /// O estudo em grupo: quanto dura, e quanto vale cada Duvida respondida enquanto ele dura.
    constexpr float kDuracaoDoEstudo = 6.0f;
    constexpr float kFatorDoEstudo = 2.0f;

    class Medidor {
    public:
        /// O aluno 'quem' (0 ou 1) encheu 'pontos'. Devolve se o medidor acabou de encher: quem chama
        /// solta o estudo em grupo, e o medidor ja volta vazio. Fora de 0 e 1, ou sem pontos, nada.
        bool Somar(std::size_t quem, float pontos);
        /// O que o lado de 'quem' tem agora, em pontos.
        [[nodiscard]] float Lado(std::size_t quem) const { return quem < 2 ? mLados[quem] : 0.0f; }
        /// A fracao da barra que o lado de 'quem' ocupa: o lado dele sobre a capacidade.
        [[nodiscard]] float Fracao(std::size_t quem) const { return Lado(quem) / kCapacidade; }
        void Esvaziar() { mLados = {0.0f, 0.0f}; }

    private:
        std::array<float, 2> mLados{0.0f, 0.0f};
    };
}
