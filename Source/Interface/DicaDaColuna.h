//
// A dica do Botao 3 na criacao de personagem: quando o disco pisca, e por onde a moldura passa.
//

#pragma once

/// Na criacao de personagem, o Botao 3 leva a moldura da coluna do OBJETO para a da COR, e quem
/// joga nao descobria isso pelo rodape. A dica fica na propria linha em foco: o disco do botao entre
/// as duas colunas, que pisca enquanto o aluno ainda nao usou o 3, e a moldura que desliza de uma
/// celula para a outra quando ele aperta. Aqui fica so o tempo disso; quem desenha e a cena. Nao
/// conhece SDL nem cena.
namespace DicaDaColuna {

    /// Quanto o disco pisca depois de a dica mudar de linha, ou de a peca trocar: duas piscadas.
    inline constexpr float kPiscando = 1.0f;
    /// O ritmo da piscada: aceso meio periodo, apagado o outro - o ritmo de quem aperta.
    inline constexpr float kPeriodo = 0.5f;
    /// Quanto o disco fica aceso depois de apertado de verdade.
    inline constexpr float kApertado = 0.18f;
    /// Quanto a moldura leva de uma coluna para a outra.
    inline constexpr float kDeslize = 0.14f;

    /// Se o disco esta aceso agora. `desdeQueChegou`: segundos desde que a dica chegou na linha (ou
    /// desde a ultima troca de peca); `desdeQueApertou`: desde o ultimo Botao 3; `jaUsou`: o aluno
    /// ja apertou o 3 nesta tela - quem ja sabe nao precisa de piscada, so do aceso ao apertar.
    [[nodiscard]] bool Aceso(float desdeQueChegou, float desdeQueApertou, bool jaUsou);

    /// Onde a moldura esta `desde` segundos depois do Botao 3: 0 na coluna de onde saiu, 1 na de
    /// destino. Sai rapido e desacelera na chegada.
    [[nodiscard]] float Deslize(float desde);
}
