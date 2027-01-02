//
// O conforto visual: a opcao que tira o tremor da tela e enfraquece os claroes e o pisca-pisca.
//

#pragma once

/// So muda o desenho. Desligada (o padrao), cada conta devolve exatamente o que recebeu, e o jogo e o de
/// sempre. Ligada, a tela nao treme, um clarao fica com uma parte da forca, e nada pisca mais de duas
/// vezes por segundo: a recomendacao de acessibilidade (WCAG 2.3.1) e nunca passar de tres.
namespace Conforto {

    /// O ciclo mais curto de um pisca, em segundos, com a opcao ligada.
    constexpr float kCicloMinimo = 0.5f;
    /// Quanto sobra da opacidade de um clarao.
    constexpr float kSobraDoClarao = 0.2f;
    /// Quanto se ve do aluno protegido, que em vez de piscar fica transparente.
    constexpr float kOpacidadeDoProtegido = 0.5f;

    /// A opcao que vale agora - uma so, da maquina, como o daltonismo. Quem desenha pergunta aqui.
    [[nodiscard]] bool Reduzido();
    void Definir(bool reduzido);

    /// A forca (px, ou um fator) de um tremor da tela: nenhuma, com a opcao ligada.
    [[nodiscard]] float Tremor(float forca);

    /// A opacidade de um clarao, na escala que for.
    [[nodiscard]] float Clarao(float opacidade);

    /// Se o que pisca com este 'ciclo', aceso nos primeiros 'aceso' segundos dele, esta aceso em 't'. Com a
    /// opcao ligada o ciclo estica ate kCicloMinimo, e a parte acesa estica junto.
    [[nodiscard]] bool Pisca(float t, float ciclo, float aceso);

    /// Quanto dura cada metade (o aceso e o apagado) de um pisca de metades iguais.
    [[nodiscard]] float Metade(float segundos);

    /// Quantas trocas de quadro por segundo um pisca de dois quadros faz.
    [[nodiscard]] float TrocasPorSegundo(float trocas);

    /// A velocidade de um brilho que pulsa num seno, em radianos por segundo.
    [[nodiscard]] float Pulso(float radianosPorSegundo);

    /// O pisca de um aviso curto, que mais devagar poderia nem chegar a acender: com a opcao ligada, aceso o
    /// tempo todo.
    [[nodiscard]] bool Firme(bool aceso);
}
