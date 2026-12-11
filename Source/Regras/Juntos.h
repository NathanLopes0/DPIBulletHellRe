//
// O que a dupla faz junta e de perto: o fio da explicacao e a turma.
//

#pragma once

#include "../Motor/Math.h"

/// Os dados da coleta ligaram jogar perto a passar (requisitos-coop-2.md, D21). Duas regras fazem
/// disso algo que se ve:
///   - o fio da explicacao: os dois segurando o foco, a ate kAlcanceDoFio, ficam ligados por uma
///     linha, e a questao que pode ser desfeita (o contorno vermelho) e cruza a linha leva um golpe.
///     A linha vai de borda a borda (kPontaDoFio): e uma rede entre os dois, e nao um escudo em
///     cima de cada um - a questao mirada num aluno chega nele antes de chegar ao fio;
///   - a turma: a ate kAlcanceDaTurma, cada Duvida sai maior e vale kFatorDaTurma.
/// Nao conhece aluno, cena nem SDL.
namespace Juntos {

    constexpr float kAlcanceDoFio = 300.0f;
    /// De cada centro ate onde o fio comeca: o corpo do aluno (o desenho tem 64 px).
    constexpr float kPontaDoFio = 24.0f;
    constexpr float kAlcanceDaTurma = 70.0f;
    constexpr float kFatorDaTurma = 1.5f;
    /// A Duvida da turma: o tamanho do desenho e do alcance, em relacao a de sempre.
    constexpr float kEscalaDaTurma = 1.5f;

    /// Se o fio liga os dois agora: os dois em foco, e a ate kAlcanceDoFio de centro a centro - mas
    /// nao encostados (ate 2 * kPontaDoFio), quando nao sobra fio entre os corpos.
    bool FioLigado(bool focoDeUm, bool focoDoOutro, Vector2 um, Vector2 outro);

    /// O fio de verdade, entre os corpos: de 'um' a 'outro', kPontaDoFio mais para dentro de cada
    /// ponta. So vale com FioLigado.
    struct Trecho {
        Vector2 de;
        Vector2 ate;
    };
    Trecho Aparado(Vector2 um, Vector2 outro);

    /// Se o circulo de 'centro' e 'raio' toca o fio de 'de' a 'ate' - o segmento, e nao a reta.
    bool Cruza(Vector2 de, Vector2 ate, Vector2 centro, float raio);

    /// Se os dois estao de turma: a ate kAlcanceDaTurma de centro a centro.
    bool DeTurma(Vector2 um, Vector2 outro);

    /// O "fio" de um ataque em fases.json: na luta em dupla, se o projetil numero 'soltos' dele
    /// (contando de 0, na ordem em que o ataque os soltou na luta) se desfaz no fio. 'fio' 0 =
    /// nenhum, 1 = todos, N = um em cada N, a comecar pelo primeiro. Uma conta, e nao um sorteio:
    /// tirar um numero do Random mudaria a luta inteira.
    bool NoFio(int fio, int soltos);
}
