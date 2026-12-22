//
// Os sinais dos poderes na luta: quando um agiu ou ficou pronto, e a onda que mostra isso.
//

#pragma once

#include <optional>
#include <vector>

#include "Catalogo.h"
#include "Ritmo.h"

/// Todo poder avisa do mesmo jeito que agiu e que terminou de recarregar (requisitos-semestre.md, V10):
/// uma onda com a forma da classe dele em volta do aluno, que abre quando ele age e fecha quando ele
/// fica pronto. Sai do que a grade ja le de cada poder - as vezes e a barra -, sem o poder saber.
namespace Aprendizados::Sinais {

    /// O que se le de um poder num quadro.
    struct Leitura {
        int vezes = 0;   ///< quantas vezes ele ja agiu (Poder::Vezes)
        Recarga barra;
    };

    enum class Sinal { Nenhum, Pronto, Agiu };

    /// O que mudou de um quadro para o outro. Agiu: contou mais uma vez, ou gastou a barra que estava
    /// cheia. Pronto: a barra acabou de encher, e ele espera a hora - ou ja fica armado.
    Sinal Entre(const Leitura& antes, const Leitura& agora);

    /// Le um poder a cada quadro e diz o que mostrar. O que age sem parar - uma Duvida em cada quatro -
    /// so aparece na primeira: ate ficar kDescanso sem agir, ele cala. O rastro das Duvidas dele ja diz.
    class Vigia {
    public:
        Sinal Ler(const Leitura& agora, float deltaTime);
        static constexpr float kDescanso = 3.0f;

    private:
        std::optional<Leitura> mAntes;
        /// Ha quanto tempo ele agiu, e ficou pronto, pela ultima vez (s).
        float mDesdeQueAgiu = kDescanso;
        float mDesdeQueFicouPronto = kDescanso;
    };

    /// Uma onda: a forma da classe com este raio (px) em volta do aluno.
    struct Onda {
        float raio = 0.0f;
        float opacidade = 0.0f;   ///< 0: ela ainda nao saiu, ou ja sumiu
    };
    /// O combo e a conexao soltam tantas ondas, uma atras da outra e maiores; os outros, uma.
    constexpr int kOndasDoGrande = 3;
    /// A onda 'k' de um sinal de 'idade' segundos.
    Onda OndaDe(Sinal sinal, float idade, int k = 0, bool grande = false);
    /// Quanto o sinal inteiro dura (s).
    float Vida(Sinal sinal, bool grande);

    /// Um traco da forma, num circulo de raio 1 em volta do aluno, com y para baixo.
    struct Risco {
        float x0 = 0.0f, y0 = 0.0f, x1 = 0.0f, y1 = 0.0f;
    };
    /// A forma da classe em tracos: a seta (tiro), as duas divisas (movimento), o escudo (defesa) e os
    /// dois aneis (campo). As mesmas do simbolo da carta (SimboloDaClasse).
    const std::vector<Risco>& Forma(Tipo tipo);

    // ---- O rastro das Duvidas mudadas por um poder ----

    /// Se uma Duvida com esta velocidade saiu do rumo dela, que e reto para cima.
    bool ForaDoRumo(float vx, float vy);
    /// Quantos lugares o rastro guarda, e a opacidade do trecho 'k' (0 e o mais novo).
    constexpr int kRastro = 6;
    float OpacidadeDoRastro(int k);

    // ---- A pressa: o aluno que um poder empurra deixa riscos para tras ----

    /// Um risco: a que distancia do aluno comeca e acaba, para tras, e quanto sai para o lado (px).
    struct RiscoDaPressa {
        float de = 0.0f, ate = 0.0f, lado = 0.0f, opacidade = 0.0f;
    };
    constexpr int kRiscos = 5;
    /// O risco 'k' aos 't' segundos: nasce junto do aluno, fica para tras e some, um de cada vez.
    RiscoDaPressa Pressa(float t, int k);
}
