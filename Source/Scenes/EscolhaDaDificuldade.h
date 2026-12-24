//
// A escolha da dificuldade, antes da selecao de fases.
//

#pragma once

#include <array>
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "EntradaEmFila.h"
#include "RevelacaoDoSemestre.h"
#include "Scene.h"
#include "../Curso/Semestre.h"
#include "../Interface/Confirmacao.h"
#include "../Entrada/Borda.h"
#include "../Motor/Math.h"
#include "../Regras/Dificuldade.h"

class Font;
class Actor;
class DrawCaixaComponent;
class DrawCartaoComponent;
class DrawCursorDeMenuComponent;
class DrawFaiscasComponent;
class DrawFiguraDoNivelComponent;
class DrawTextComponent;
class DrawTrilhaDoSemestreComponent;

/// Normal ou Dificil: quem vai jogar escolhe, depois de se identificar e antes da selecao de fases.
/// A dificuldade e de quem joga. Quem ja passou no TCC (em dupla, basta um dos dois) ve uma terceira
/// escolha embaixo dos dois cartoes: o Modo Semestre (Curso/Semestre.h), que tem a curva de
/// dificuldade dele - e a faixa a mostra, com as provas em miniatura acendendo uma a uma -, e embaixo dela o
/// botao das horas complementares, que leva as melhorias dele (TelaDasMelhorias). A
/// escolha em foco cresce, acende a figura dela e ganha a mira (Interface/Destaque.h). Confirmada, ela
/// pisca antes de a tela trocar (Interface/Confirmacao.h), e quem aperta de novo pula o pisca.
/// No dia em que o modo abre, a tela o mostra aparecendo antes de deixar escolher (RevelacaoDoSemestre).
class EscolhaDaDificuldade : public Scene {
public:
    explicit EscolhaDaDificuldade(Game* game);
    ~EscolhaDaDificuldade() override = default;

    void Load() override;
    void OnProcessInput(const Uint8* keyState) override;
    void OnUpdate(float deltaTime) override;

private:
    /// Um texto centrado em (x, y). 'linhas': quantas linhas ele pode ocupar
    /// quando quebra - a caixa do texto e um limite, e o que nao cabe encolhe.
    Actor* Texto(const std::string& conteudo, float x, float y, int tamanho, int larguraMaxima,
                 int linhas = 1, int ordem = kOrdemDoTexto);

    /// Os pixels que saltam de uma caixa quando ela e escolhida, centrados em 'onde'.
    DrawCursorDeMenuComponent* Estouro(const Vector2& onde, int largura, int altura);

    void CriarCartaoDoNivel(int k, float x, float y);
    void CriarFaixaDoSemestre(float x, float y);
    /// O botao das horas complementares, com o saldo de cada aluno; dourado quando elas ja compram alguma coisa.
    void CriarBotaoDasHoras(float x, float y);
    void MostrarBotaoDasHoras(bool mostrar);
    /// Fim da revelacao do modo: vai para as fichas, e a tela passa a ser a de sempre, com o cursor na faixa.
    void TerminarARevelacao();

    /// Se a escolha 'k' (os niveis, e depois deles a faixa do semestre e o botao das horas) esta com o cursor.
    [[nodiscard]] bool ComOCursor(int k) const;
    /// O pisca da escolha feita, e depois dele 'noFim'.
    void Confirmar(std::function<void()> noFim);
    /// O foco de cada escolha, o veu e a trilha como estao agora.
    void Mostrar();

    static constexpr int kFaixa = Dificuldade::kQuantos;   ///< o lugar da faixa em mFocos
    static constexpr int kHoras = kFaixa + 1;              ///< e o do botao das horas
    static constexpr int kLugares = kHoras + 1;

    // Com a faixa ou o botao das horas em foco, o veu cobre os cartoes e o titulo, e os dois ficam por cima
    // dele, com o rodape.
    static constexpr int kOrdemDoTexto = 255;
    static constexpr int kOrdemDoVeu = 260;
    static constexpr int kOrdemDaFaixa = 270;
    static constexpr int kOrdemDaTrilha = 275;
    static constexpr int kOrdemDoTextoDaFaixa = 280;
    static constexpr int kOrdemDoSelo = 285;

    std::unique_ptr<Font> mFonte;
    std::array<DrawCartaoComponent*, Dificuldade::kQuantos> mCartoes{};
    /// As duas figuras de cada cartao, uma de cada lado do nome.
    std::array<std::array<DrawFiguraDoNivelComponent*, 2>, Dificuldade::kQuantos> mFiguras{};
    /// Os pixels que saltam da escolha confirmada.
    std::array<DrawCursorDeMenuComponent*, kLugares> mEstouros{};
    Confirmacao mConfirmacao;
    /// Quanto cada escolha esta em foco (0 a 1): os dois cartoes, a faixa e o botao das horas.
    std::array<float, kLugares> mFocos{};
    float mTempo = 0.0f;
    EntradaEmFila mEntrada;
    /// O que esta em foco: um dos cartoes, a faixa do semestre ou o botao das horas.
    Semestre::Cursor mCursor;

    /// A faixa do semestre: so existe com Game::SemestreLiberado.
    DrawCartaoComponent* mFaixaDoSemestre = nullptr;
    DrawTrilhaDoSemestreComponent* mTrilha = nullptr;
    /// O numero de cada prova da trilha, e se ele esta escrito aceso.
    std::vector<DrawTextComponent*> mNumeros;
    std::vector<bool> mNumerosAcesos;
    /// O titulo e a frase da faixa, e as pecas da novidade (o selo e as faiscas).
    std::vector<DrawTextComponent*> mTextosDaFaixa;
    std::vector<Actor*> mNovidade;
    /// O botao das horas e o texto dele: escondidos na revelacao, e nulos se o semestre.json nao tem horas.
    DrawCartaoComponent* mBotaoDasHoras = nullptr;
    DrawTextComponent* mTextoDasHoras = nullptr;
    DrawCaixaComponent* mVeu = nullptr;
    /// Em volta da faixa, enquanto o modo e novidade para o aluno.
    DrawFaiscasComponent* mFaiscas = nullptr;
    /// O modo aparecendo, so na primeira vez (Game::SemestreParaRevelar); nulo depois.
    std::unique_ptr<RevelacaoDoSemestre> mRevelacao;
    /// O que os botoes fazem, no pe da tela: escondido na revelacao.
    DrawTextComponent* mRodape = nullptr;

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
    /// F8, para quem desenvolve: as horas e as melhorias do semestre voltam ao zero (Game::DesfazerAsMelhorias).
    Borda mBordaDesfazer{true};
};
