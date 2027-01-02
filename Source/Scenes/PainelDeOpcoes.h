//
// As linhas das opcoes: as Opcoes de qualquer tela e a pausa da batalha as mostram.
//

#pragma once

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
/// tela cheia, o daltonismo e o conforto visual (Conforto.h). Mostra, le os botoes e troca o valor na hora;
/// quem a abriu decide o que fazer quando o jogador volta.
class PainelDeOpcoes {
public:
    /// Onde as opcoes aparecem, sempre com o veu e a placa atras: por cima de uma tela (Opcoes), ja a
    /// vista, ou da batalha pausada, escondidas ate Mostrar(true).
    enum class Lugar { Tela, Pausa };

    /// 'ordem': a de desenho do que fica mais atras; o resto vai ate ordem + 3.
    PainelDeOpcoes(Scene& cena, Font* fonte, Lugar lugar, int ordem);

    /// Mostra ou esconde tudo. Ao mostrar, o que ja vinha apertado nao conta como batida.
    void Mostrar(bool visivel);

    /// Le os botoes deste quadro; true quando o jogador pediu para voltar (o Botao 2 ou o SELECT).
    /// O ESC e de quem a abriu: na batalha ele e o mesmo que o START.
    bool Processar(const Uint8* keyState);

private:
    enum class Item { Musica, Efeitos, TelaCheia, Daltonismo, MenosFlashes };

    [[nodiscard]] int Quantos() const { return static_cast<int>(mLinhas.size()); }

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
    std::vector<Linha> mLinhas;
    DrawTextComponent* mDescricao = nullptr;
    int mEscolhida = 0;

    /// Tudo o que Mostrar liga e desliga.
    std::vector<Actor*> mAtores;

    /// As bordas, para uma acao por toque.
    Borda mBordaVoltar{true};
    Borda mBordaTrocar{true};
    Borda mBordaEsquerda{true};
    Borda mBordaDireita{true};
    Borda mBordaCima{true};
    Borda mBordaBaixo{true};
};
