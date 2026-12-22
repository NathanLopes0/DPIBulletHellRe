//
// A escolha da dificuldade, antes da selecao de fases.
//

#pragma once

#include <array>
#include <memory>
#include <string>

#include "Scene.h"
#include "../Curso/Semestre.h"
#include "../Entrada/Borda.h"
#include "../Regras/Dificuldade.h"

class Font;
class Actor;
class DrawCaixaComponent;

/// Normal ou Dificil: quem vai jogar escolhe, depois de se identificar e antes da selecao de fases.
/// A dificuldade e de quem joga. Quem ja passou numa secreta, jogando sozinho, ve uma terceira
/// escolha embaixo dos dois cartoes: o Modo Semestre (Curso/Semestre.h), que tem a curva de
/// dificuldade dele.
class EscolhaDaDificuldade : public Scene {
public:
    explicit EscolhaDaDificuldade(Game* game);
    ~EscolhaDaDificuldade() override = default;

    void Load() override;
    void OnProcessInput(const Uint8* keyState) override;

private:
    /// Um texto centrado em (x, y). 'linhas': quantas linhas ele pode ocupar
    /// quando quebra - a caixa do texto e um limite, e o que nao cabe encolhe.
    Actor* Texto(const std::string& conteudo, float x, float y, int tamanho, int larguraMaxima,
                 int linhas = 1);

    /// Destaca o cartao escolhido.
    void Mostrar();

    std::unique_ptr<Font> mFonte;
    std::array<DrawCaixaComponent*, Dificuldade::kQuantos> mCartoes{};
    /// O que esta em foco: um dos cartoes, ou a faixa do semestre.
    Semestre::Cursor mCursor;

    /// A faixa do semestre: so existe com Game::SemestreLiberado.
    DrawCaixaComponent* mFaixaDoSemestre = nullptr;

    /// As bordas, para uma acao por toque. Comecam em true: o botao 1 que confirmou a matricula nao
    /// confirma a dificuldade junto.
    Borda mBordaConfirmar{true};
    Borda mBordaVoltar{true};
    Borda mBordaEsquerda{true};
    Borda mBordaDireita{true};
    Borda mBordaCima{true};
    Borda mBordaBaixo{true};
    /// O Botao 3 de cada painel abre a personagem daquele aluno.
    Borda mBordaPersonagemUm{true};
    Borda mBordaPersonagemDois{true};
};
