//
// O contorno de quem o tiro do aluno destroi.
//

#pragma once

#include <cstdint>

/// Todo projetil que o tiro do aluno destroi ganha um contorno vermelho - e, na dupla, o fio da
/// explicacao o desfaz tambem (Colisoes::Fio, com a mesma regra Pode). O contorno quer dizer isso em
/// toda fase, e so isso.
namespace Destrutivel {

    /// O tiro do aluno destroi este projetil?
    bool Pode(bool derrubavel, bool blindado, bool abrigo, bool enfeite);

    /// O tiro do aluno para neste projetil (derruba-o, ou some nele)? A bala comum e o enfeite deixam o
    /// tiro passar - a nao ser o enfeite blindado: a pilha de Hanoi nao machuca o aluno, mas tapa o
    /// professor de quem se esconde nela.
    bool Para(bool derrubavel, bool blindado, bool abrigo, bool enfeite);

    /// A espessura do contorno, em pixels de tela, e a cor: um vermelho que se
    /// le no fundo escuro sem gritar.
    constexpr int kEspessura = 2;
    /// No modo daltonismo o vermelho se confunde com o desenho de alguns tiros: o contorno vira um anel, com
    /// este vao escuro entre ele e o tiro, em pixels de tela.
    constexpr int kVao = 3;
    constexpr std::uint8_t kVermelho = 235;
    constexpr std::uint8_t kVerde = 75;
    constexpr std::uint8_t kAzul = 75;
    constexpr std::uint8_t kOpacidade = 210;

    /// O alfa da silhueta de um pixel com alfa 'a': opaco ou nada. A borda meio transparente do
    /// sprite viraria um contorno borrado.
    constexpr std::uint8_t kLimiarDaSilhueta = 64;
    std::uint8_t AlfaDaSilhueta(std::uint8_t a);
}
