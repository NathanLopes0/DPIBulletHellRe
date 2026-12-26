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
class DrawComponent;
class DrawTextComponent;

namespace Manual {
    struct Pagina;
}

/// O manual, uma pagina por vez (Assets/como-jogar.json): os topicos com imagem ou com botao, e a grade
/// das mencoes.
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

    /// Os topicos de uma pagina, criados uma vez e escondidos nas outras: os de imagem lado a lado, com a
    /// imagem em cima do texto, e os de botao em duas colunas, com o desenho dele do lado.
    void CriarOsTopicos(const Manual::Pagina& pagina, float topo, float meio);
    /// Um texto que quebra linha, encostado a esquerda em x e com a primeira linha em 'topo'.
    DrawTextComponent* Paragrafo(const std::string& conteudo, float x, float topo, int tamanho, int largura);
    /// O que cada pagina desenha, na ordem do manual.
    std::vector<std::vector<DrawComponent*>> mPecas;
    /// Os textos que citam um botao, como estao no arquivo: mudam com o aparelho.
    struct TextoComBotao {
        DrawTextComponent* desenho;
        std::string original;
    };
    std::vector<TextoComBotao> mComBotao;

    /// Mostra a pagina atual: titulo, topicos, indicador, setas e rodape.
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
    /// As paginas que se pode virar: todas, ou so as da entrada.
    int mPrimeira = 0;
    int mUltima = 0;
    /// O manual da entrada (Game::TirarManualDaEntrada): so a pagina das mencoes, ou as da dupla, e no fim
    /// vem a selecao de fases, e nao o menu.
    bool mDaEntrada = false;
    /// A entrada e a da dupla, depois do tutorial dela: as paginas da dupla, e nao a das mencoes.
    bool mEntradaDaDupla = false;
    /// Para onde a tela sai: o menu, ou a selecao na entrada.
    void Sair();

    DrawTextComponent* mTitulo = nullptr;
    DrawTextComponent* mIndicador = nullptr;
    DrawTextComponent* mSetaAnterior = nullptr;
    DrawTextComponent* mSetaProxima = nullptr;
    class DrawRodapeComponent* mRodape = nullptr;
    /// Com que nomes de botao os textos foram escritos: se o aparelho muda, eles sao escritos de novo.
    Painel::Jeito mJeito = Painel::Jeito::ComATecla;

    /// As bordas, para uma acao por toque.
    Borda mBordaVoltar{true};
    Borda mBordaAvancar{true};
    Borda mBordaEsquerda{true};
    Borda mBordaDireita{true};
};
