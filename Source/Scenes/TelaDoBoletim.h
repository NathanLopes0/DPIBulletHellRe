//
// A tela do boletim do semestre: as materias do aluno, periodo a periodo.
//

#pragma once

#include <memory>
#include <string>
#include <vector>

#include "Scene.h"
#include "FileiraDeBroches.h"
#include "SelosDeMencao.h"
#include "../Entrada/Borda.h"
#include "../Aluno/Boletim.h"
#include "../Aluno/Exportacao.h"
#include "../Motor/Math.h"

class Font;
class Actor;

/// O boletim de quem esta jogando (Boletim.h): a melhor nota, a situacao, as tentativas e as
/// mencoes (Mencoes.h) de cada materia, periodo a periodo, e embaixo o CR, as aprovadas, as mencoes
/// do curso e a posicao nele. Embaixo do nome, os broches do Modo Semestre (FileiraDeBroches) de quem ja o
/// abriu: o Botao 1 leva o cursor a eles, que dizem como se ganha cada um, e la ele poe um ao lado do nome.
/// Abre da selecao
/// de materias (Botao 3); dali, o Botao 3 leva ao ranking da materia em foco. Na dupla, o manche
/// troca de aluno.
class TelaDoBoletim : public Scene {
public:
    explicit TelaDoBoletim(Game* game);
    ~TelaDoBoletim() override = default;

    void Load() override;
    void OnProcessInput(const Uint8* keyState) override;

private:
    Actor* Texto(const std::string& conteudo, float x, float y, int tamanho, int larguraMaxima,
                 bool aEsquerda = false);
    static void Escrever(Actor* ator, const std::string& texto, const Vector3& cor);

    /// O aluno do boletim ja abriu o Modo Semestre: ate la, os broches sao segredo.
    [[nodiscard]] bool TemBroches() const;
    void CriarBroches();
    /// O broche do cursor, e o que o quadro diz dele. Fora dos broches, sem cursor e sem quadro.
    void MostrarOBroche();
    /// O manche e os botoes com o cursor nos broches.
    void NosBroches(bool confirmou, bool voltou, bool esquerda, bool direita);
    void EscreverRodape();

    /// Reescreve a tela com o boletim do aluno 'mAluno'.
    void Redesenhar();

    std::unique_ptr<Font> mFonte;
    /// A turma, lida uma vez: a posicao no curso sai dela.
    std::vector<Exportacao::FichaDeAluno> mFichas;
    /// De quem e o boletim na tela: a posicao no painel.
    size_t mAluno = 0;

    Actor* mTituloAtor = nullptr;
    Actor* mAlunoAtor = nullptr;
    /// Uma linha da tabela por linha de tela: uma materia nas colunas, e o periodo na primeira dele.
    struct LinhaDeTela {
        Actor* periodo = nullptr;   ///< so na primeira materia do periodo
        Actor* materia = nullptr;
        Actor* professor = nullptr;
        Actor* nota = nullptr;
        Actor* situacao = nullptr;
        Actor* tentativas = nullptr;
        std::unique_ptr<SelosDeMencao> mencoes;
    };
    std::vector<LinhaDeTela> mLinhas;
    Actor* mResumoAtor = nullptr;
    Actor* mPosicaoAtor = nullptr;
    class DrawRodapeComponent* mRodape = nullptr;

    std::unique_ptr<FileiraDeBroches> mBroches;
    class DrawAnimatedComponent* mBrocheDoNome = nullptr;
    /// O cursor nos broches; -1 fora deles.
    int mNoBroche = -1;
    /// O quadro por cima da tabela: o nome da mencao do cursor, como se ganha e se ele a tem.
    class DrawCaixaComponent* mQuadro = nullptr;
    Actor* mNomeDoBroche = nullptr;
    Actor* mComoGanhar = nullptr;
    Actor* mSituacaoDoBroche = nullptr;

    Borda mBordaConfirmar{true};
    Borda mBordaVoltar{true};
    Borda mBordaRanking{true};
    Borda mBordaPersonagem{true};
    Borda mBordaEsquerda{true};
    Borda mBordaDireita{true};

    /// Quantas linhas a tabela reserva: uma por materia (o periodo vai na propria linha). As 15 de
    /// hoje, e folga para mais optativas, acima do resumo.
    static constexpr size_t kLinhasDaTabela = 19;
    /// Os fios entre um periodo e outro.
    class DrawLinhasComponent* mFios = nullptr;
};
