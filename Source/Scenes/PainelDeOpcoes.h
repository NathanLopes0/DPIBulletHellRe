//
// As linhas das opcoes: as Opcoes de qualquer tela e a pausa da batalha as mostram.
//

#pragma once

#include <array>
#include <cstddef>
#include <string>
#include <vector>

#include <SDL_stdinc.h>

#include "../Entrada/Borda.h"

class Actor;
class DrawTextComponent;
class Font;
class Game;
class Scene;

/// As configuracoes da maquina (Configuracao.h), uma por linha: o volume da musica e o dos efeitos, a
/// tela cheia e, no submenu "Acessibilidade", o daltonismo e o conforto visual (Conforto.h). Mostra, le os botoes e troca o valor na hora;
/// quem a abriu decide o que fazer quando o jogador volta.
class PainelDeOpcoes {
public:
    /// Onde as opcoes aparecem, sempre com o veu e a placa atras: por cima de uma tela (Opcoes), ja a
    /// vista, ou da batalha pausada, escondidas ate Mostrar(true).
    enum class Lugar { Tela, Pausa };

    /// 'ordem': a de desenho do que fica mais atras; o resto vai ate ordem + 3.
    PainelDeOpcoes(Scene& cena, Font* fonte, Lugar lugar, int ordem);

    /// Mostra ou esconde tudo. Ao mostrar, abre na pagina das opcoes, e o que ja vinha apertado nao conta como batida.
    void Mostrar(bool visivel);

    /// Le os botoes deste quadro; true quando o jogador pediu para sair das opcoes (o Botao 2 ou o SELECT, fora
    /// do submenu). O ESC e de quem a abriu, que chama Voltar: na batalha ele e o mesmo que o START.
    bool Processar(const Uint8* keyState);

    /// Volta um passo: do submenu para as opcoes, e false; das opcoes, true: quem a abriu as fecha.
    bool Voltar();

private:
    enum class Item { Musica, Efeitos, TelaCheia, Acessibilidade, Daltonismo, MenosFlashes, Idioma };

    [[nodiscard]] int Quantos() const { return static_cast<int>(Aberta().linhas.size()); }

    /// Troca a pagina que aparece. Os botoes que ja vinham apertados nao contam nela.
    void Abrir(std::size_t qual);

    /// Cria um ator de texto no tamanho natural dele, por cima do resto.
    Actor* Texto(const std::string& conteudo, float x, float y, int tamanho, int larguraMaxima);

    /// Anda o valor da linha escolhida 'passo' casas. 'peloBotao': o botao 1,
    /// que num volume da a volta.
    void Trocar(int passo, bool peloBotao);

    /// Reescreve o valor de cada linha, destaca a escolhida e escreve o que ela faz.
    void Escrever();

    Scene& mCena;
    Game* mGame;
    Font* mFonte;
    Lugar mLugar;
    int mOrdem;

    /// As linhas desta vez, na ordem da tela. No gabinete a tela cheia nao entra: la o jogo esta
    /// sempre em tela cheia, e a linha nao mudaria nada.
    struct Linha {
        Item item = Item::Musica;
        class DrawCaixaComponent* caixa = nullptr;
        DrawTextComponent* valor = nullptr;
    };
    struct Pagina {
        std::vector<Linha> linhas;
        std::vector<Actor*> atores;
        int escolhida = 0;
    };
    static constexpr std::size_t kOpcoes = 0;
    static constexpr std::size_t kAcessibilidade = 1;
    std::array<Pagina, 2> mPaginas;
    std::size_t mPagina = kOpcoes;
    [[nodiscard]] const Pagina& Aberta() const { return mPaginas[mPagina]; }
    DrawTextComponent* mDescricao = nullptr;

    /// O que aparece nas duas paginas; o de cada uma esta nela.
    std::vector<Actor*> mAtores;

    /// As bordas, para uma acao por toque.
    Borda mBordaVoltar{true};
    Borda mBordaTrocar{true};
    Borda mBordaEsquerda{true};
    Borda mBordaDireita{true};
    Borda mBordaCima{true};
    Borda mBordaBaixo{true};
};
