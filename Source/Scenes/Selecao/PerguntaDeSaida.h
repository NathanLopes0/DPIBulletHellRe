//
// "Voltar ao menu principal?", na selecao de fases.
//

#pragma once

#include <memory>

#include <SDL_stdinc.h>

#include "../../Entrada/Borda.h"
#include "../Battle/LeitorDoMenu.h"
#include "../PainelDeMenu.h"

class Font;
class Game;
class Scene;

/// O START (no computador, o ESC) pergunta se o aluno quer voltar ao menu principal: o painel, com o foco
/// no "nao", e o Botao 2 ou o START de novo fecham sem sair.
class PerguntaDeSaida {
public:
    enum class Resposta { Nenhuma, Ficar, Sair };

    PerguntaDeSaida(Scene& cena, Font* fonte);

    void Abrir();
    [[nodiscard]] bool Aberta() const { return mAberta; }
    /// Com ela aberta. A resposta a fecha.
    Resposta Ler(const Uint8* keyState, bool startNovo);

private:
    void Fechar();

    Scene& mCena;
    Game* mGame;
    Font* mFonte;
    /// So nascem na primeira vez que ela abre.
    std::unique_ptr<PainelDeMenu> mPainel;
    std::unique_ptr<LeitorDoMenu> mLeitor;
    Borda mBordaDoNao{true};
    bool mAberta = false;
    int mOpcao = 0;   ///< 0: ficar; 1: voltar ao menu
};
