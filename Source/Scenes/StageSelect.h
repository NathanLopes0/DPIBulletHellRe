//
// Created by nslop on 14/10/2025.
//

#pragma once

#include <memory>
#include <string>
#include <vector>

#include "Scene.h"
#include "../Entrada/Borda.h"
#include "../Entrada/Navegacao.h"
#include "../Interface/Confirmacao.h"
#include "../Motor/Math.h"

class Actor;
class CameraDaGrade;
class CartaoDaMateria;
class CarimboDaMatricula;
class CartaoDaProvaDaSemana;
class CursorDaGrade;
class Font;
class LigacoesDaGrade;
class MateriaAberta;
class FestasNaCena;
class PainelDaOptativa;
class PerguntaDeSaida;
class RevelacaoDaSecreta;
class RotulosDaGrade;
class StageSelectButton;

/// A selecao de fases: monta a grade das materias, le o painel e guarda qual esta em foco. O resto da tela
/// e dos colaboradores (Selecao/), que so sabem da materia que ela manda mostrar.
class StageSelect : public Scene {
public:
    explicit StageSelect(Game* game);

    ~StageSelect() override;

    // Funções do contrato da Scene.
    void Load() override;
    void OnProcessInput(const Uint8* keyState) override;

    void OnUpdate(float deltaTime) override;

private:

    // ---- Constantes de Design ----
    static constexpr int RESERVA_DE_BOTOES = 16;
    static constexpr float INPUT_DELAY = 0.2f; // Exemplo de constante para o timer

    /// Quanto uma linha de aluno fica abaixo da anterior, quando ha dois. O
    /// rotulo tem 44 de altura, entao 38 os encosta sem os sobrepor.
    static constexpr float kEntreOsAlunos = 38.0f;

    /// O rodape, numa linha so.
    static constexpr int kLarguraDoRodape = 1170;

    // ---- A montagem da tela ----
    /// Os losangos, nas colunas dos pre-requisitos (Materias) e nos lugares que o mapa da (MapaDaGrade).
    void CreateStageButtons();
    void CreateButton(const std::string& text, int subject, const Vector2& position);
    /// O titulo e o avanco no curso.
    void CreateStaticUI();
    /// Quem esta jogando, e o aviso de que visitante nao salva. Uma linha por
    /// posicao do painel.
    void CriarIdentificacaoNaTela();

    // ---- O foco ----
    void HandleSelectionInput(const Uint8* keyState);
    /// Para onde a seta leva. A regra esta em Navegacao; aqui so entra a tecla.
    [[nodiscard]] size_t HandleSelectedChange(const Uint8* keyState, size_t currSelected) const;
    /// Poe o cursor na materia, e a camera vai atras. Devolve o botao dela, ou nulo se ela nao esta na tela.
    StageSelectButton* LevarOCursorPara(int materia);
    /// Tudo o que fala da materia em foco: as linhas que saem dela, os rotulos, o cartao e o painel ao lado.
    /// 'anterior': o botao de onde o foco veio, com o risco de luz entre os dois; -1, de lugar nenhum.
    void MostrarAMateria(int anterior);
    /// A camera vai para a pagina da coluna do botao em foco.
    void SeguirOFoco(bool deUmaVez);

    [[nodiscard]] static bool EntrarApertado(const Uint8* keyState);
    /// O que ja esta apertado agora nao conta aqui: quem fechou uma pergunta, ou seguiu a revelacao, ainda esta com
    /// o dedo no botao que respondeu.
    void SegurarOsBotoes();
    /// A materia em foco, aberta: a batalha, ou antes dela a escolha do orientador.
    void EntrarNaMateria();
    /// A secreta foi revelada: a festa, a faixa e a marca de que nao se repete.
    void TerminarARevelacao();

    /// A materia escolhida: o cursor pisca, o carimbo bate, e so entao a tela troca.
    Confirmacao mConfirmacao;
    /// A tela ja vai trocar: o carimbo fica nela enquanto a transicao a cobre.
    bool mMatriculado = false;

    std::unique_ptr<Font> mStageSelectFont{};
    size_t mSelectedIndex{};
    int mSelectedSubject{};
    float mInputTimer{}; // Timer pra mudar de botão selecionado

    // Vetor de ponteiros observadores para fácil acesso aos botões. A memória real é gerenciada
    // pelo vetor mActors.
    std::vector<StageSelectButton*> mButtonObservers;

    /// A forma da grade, montada em CreateStageButtons junto com os botoes. mGrade[coluna][linha] =
    /// indice em mButtonObservers.
    Navegacao::Grade mGrade;
    std::vector<float> mAlturas;   ///< o y de cada botao, na ordem deles
    std::vector<float> mLados;     ///< e o x
    Navegacao::Separados mSeparados;   ///< a secreta a vista, embaixo das optativas da pagina dela

    Actor* mTituloAtor = nullptr;

    // ---- Os colaboradores (Selecao/), criados no Load ----
    std::unique_ptr<FestasNaCena> mFestas;         ///< os enfeites da data de hoje
    std::unique_ptr<CameraDaGrade> mCamera;
    std::unique_ptr<LigacoesDaGrade> mLigacoes;
    std::unique_ptr<RotulosDaGrade> mRotulos;
    std::unique_ptr<CursorDaGrade> mCursor;
    std::unique_ptr<CartaoDaMateria> mCartao;
    std::unique_ptr<PainelDaOptativa> mPainelDaOptativa;
    std::unique_ptr<CartaoDaProvaDaSemana> mProvaDaSemana;
    std::unique_ptr<MateriaAberta> mMateriaAberta;
    std::unique_ptr<RevelacaoDaSecreta> mRevelacao;   ///< so enquanto ela acontece
    std::unique_ptr<CarimboDaMatricula> mCarimbo;
    std::unique_ptr<PerguntaDeSaida> mPerguntaDeSaida;

    // ---- As bordas ----
    /// Com a borda em false, voltar do ranking com o botao ainda apertado jogava o aluno direto
    /// para a tela de matricula.
    Borda mBordaTrocar{true};
    Borda mBordaRanking{true};
    Borda mBordaDoStart{true};
    /// O Botao 4: a troca de aluno(s) (TrocaDeAlunos).
    Borda mBordaTrocarAlunos{true};

    /// F9, para quem desenvolve: as festas das optativas e as revelacoes acontecem de novo
    /// (Game::RefazerAsFestas).
    Borda mBordaRefazer{true};

    /// F10, para quem desenvolve: abre as materias secretas sem a regra (Game::LiberarSecretas).
    Borda mBordaLiberar{true};

    /// F8, para quem desenvolve: as horas e as melhorias do semestre voltam ao zero (Game::DesfazerAsMelhorias).
    Borda mBordaDesfazer{true};

    /// Borda do enter, e comeca em true. A cena anterior (identificacao) termina com o enter
    /// apertado - e ele que manda para ca.
    Borda mBordaEntrar{true};
};
