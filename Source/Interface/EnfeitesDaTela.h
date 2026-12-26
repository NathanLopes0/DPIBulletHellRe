//
// As contas dos cosmeticos da tela da prova: a moldura do campo e a barra da nota.
//

#pragma once

#include <optional>

/// Puro: quem desenha sao o DrawMolduraEnfeitadaComponent e o DrawBarraDaNotaComponent. As medidas sao as
/// mesmas do Ferramentas/gerar_cosmeticos_da_tela.py.
namespace EnfeitesDaTela {

    /// Um pixel da arte vale dois da tela, como no desenho do aluno.
    constexpr int kEscala = 2;

    // ---- A moldura ----
    //
    // Nada dela entra no campo. A arte de um lado tem a altura da tela, e a beirada de dentro encosta na linha
    // do trilho: as kTrilho colunas de dentro cobrem o trilho, e as kFora do outro lado so aparecem em tela
    // cheia, na faixa que sobra ao lado do jogo (110 px num monitor 16:9).
    constexpr int kTrilho = 14;
    constexpr int kFora = 66;
    constexpr int kLado = kTrilho + kFora;
    constexpr int kAlturaDoLado = 400;
    /// A largura de um quadro da arte: o lado esquerdo e o direito, um depois do outro.
    constexpr int kLarguraDaMoldura = 2 * kLado;
    /// O rodape, embaixo da barra da nota: um ladrilho que se repete de ponta a ponta.
    constexpr int kAlturaDoRodape = 11;

    /// Quantos pixels do jogo sobram de cada lado dele numa tela de 'larguraReal' x 'alturaReal'. Zero na janela,
    /// e num monitor mais alto que o jogo.
    float SobraDoLado(int larguraReal, int alturaReal, int largura, int altura);

    /// Na loja se ve uma janela de 'janela' pixels da arte de um lado: a altura em que ela comeca aos 't'
    /// segundos. Vai de uma ponta a outra e volta, devagar.
    int AlturaDaVitrine(float t, int janela);

    // ---- A barra da nota ----
    //
    // A arte tem kAlturaDaBarra linhas: a altura da barra e kFolga em cima e embaixo, para o que escorre dela.
    constexpr int kFolga = 3;
    constexpr int kAlturaDaBarra = 14 + 2 * kFolga;

    /// O que ha na arte de uma barra, da esquerda para a direita: o ladrilho do cheio, o do vazio, do mesmo
    /// tamanho, e os quadros da ponta.
    struct Pecas {
        int ladrilho = 0;
        int ponta = 0;
        int quadros = 1;
    };
    /// As pecas de uma arte de 'largura' pixels; vazio se a conta nao fecha.
    std::optional<Pecas> PecasDaBarra(int largura, int ponta, int quadros);

    /// Onde comeca o desenho da ponta, do comeco da barra (px da tela): ele acaba na nota, em 'xNota', e 'alem'
    /// passa a frente dela. Nas pontas da barra, so sai dela o que a folga deixa.
    int Ponta(int xNota, int larguraDaBarra, int larguraDaPonta, int alem);
}
