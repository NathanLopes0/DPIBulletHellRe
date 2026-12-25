//
// A tela "Como Jogar", do menu principal.
//

#pragma once

#include <memory>
#include <string>
#include <vector>

#include "Scene.h"
#include "../Entrada/Painel.h"
#include "../Entrada/Borda.h"

class Font;
class Actor;
class DrawAnimatedComponent;
class DrawTextComponent;

/// O manual, uma pagina por vez: o objetivo, os controles, a nota, o que se destroi, a dupla e o
/// curso.
class TelaComoJogar : public Scene {
public:
    explicit TelaComoJogar(Game* game);
    ~TelaComoJogar() override = default;

    void Load() override;
    void OnProcessInput(const Uint8* keyState) override;

private:
    /// Cria um texto centrado no ponto, no tamanho natural dele.
    DrawTextComponent* Texto(const std::string& conteudo, float x, float y, int tamanho, int larguraMaxima);

    /// Um texto encostado a esquerda a partir de x.
    DrawTextComponent* TextoAEsquerda(const std::string& conteudo, float x, float y, int tamanho, int largura);

    /// Escreve a pagina atual: titulo, linhas, indicador, setas e rodape.
    void Mostrar();

    /// A pagina das mencoes (Manual::Pagina::mencoes): cada selo aceso, o nome na cor dele e como se
    /// ganha. As notas e os modos numa coluna, os desafios na outra. Criada uma vez, escondida nas
    /// outras paginas.
    void CriarAsMencoes(float topo, float meio);
    void MostrarAsMencoes(bool mostrar);
    std::vector<DrawAnimatedComponent*> mSelos;
    std::vector<DrawTextComponent*> mTextosDasMencoes;

    std::unique_ptr<Font> mFonte;

    int mPagina = 0;
    /// O manual da entrada (Game::TirarManualDaEntrada): so a pagina das mencoes, e os dois botoes
    /// levam a selecao de fases, e nao ao menu.
    bool mDaEntrada = false;
    /// A entrada e a da dupla, depois do tutorial dela: a pagina da dupla, e nao a das mencoes.
    bool mEntradaDaDupla = false;
    /// Para onde a tela sai: o menu, ou a selecao na entrada.
    void Sair();

    DrawTextComponent* mTitulo = nullptr;
    std::vector<DrawTextComponent*> mLinhas;
    DrawTextComponent* mIndicador = nullptr;
    DrawTextComponent* mSetaAnterior = nullptr;
    DrawTextComponent* mSetaProxima = nullptr;
    class DrawRodapeComponent* mRodape = nullptr;
    /// Com que nomes de botao as linhas foram escritas: se o aparelho muda, elas sao escritas de novo.
    Painel::Jeito mJeito = Painel::Jeito::ComATecla;

    /// As bordas, para uma acao por toque.
    Borda mBordaVoltar{true};
    Borda mBordaAvancar{true};
    Borda mBordaEsquerda{true};
    Borda mBordaDireita{true};
};
