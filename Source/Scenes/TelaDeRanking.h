//
// A tela que mostra as maiores notas de cada materia.
//

#pragma once

#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

#include "Scene.h"
#include "../Entrada/Borda.h"
#include "../Aluno/Exportacao.h"
#include "../Aluno/Ranking.h"
#include "../Motor/Game.h"
#include "../Personagem/Personagens.h"

class Font;
class Actor;

/// As maiores notas, uma materia por vez, em quatro listas: Normal, Dificil, Normal em dupla e
/// Dificil em dupla (Ranking::kListas). A do curso tem mais duas, as dos melhores semestres, sozinho e
/// em dupla, se alguem ja liberou o Modo Semestre; aberta do fim de um semestre, so estas (Ranking::Abas).
class TelaDeRanking : public Scene {
public:
    explicit TelaDeRanking(Game* game);
    ~TelaDeRanking() override = default;

    void Load() override;
    void OnProcessInput(const Uint8* keyState) override;

private:

    Actor* Texto(const std::string& conteudo, float x, float y, int tamanho,
                 int larguraMaxima, bool aEsquerda = false);

    static void Escrever(Actor* ator, const std::string& texto);
    static void Pintar(Actor* ator, const Vector3& cor);
    void ApagarAvatares();

    /// Reescreve as linhas a partir da materia selecionada e da lista.
    void Redesenhar();
    /// O ranking de semestres (Ranking::DeSemestres e DuplasNosSemestres; S9, S11).
    void RedesenharSemestres();
    /// No rodape, a posicao de quem esta jogando, quando ela nao cabe no topo. 'contadas': as materias da media.
    void EscreverASuaPosicao(const std::vector<int>& contadas);
    /// A aba aberta acende.
    void AcenderAAba();

    /// A personagem do aluno 'matricula' em 'onde' - de capelo, se ele se formou. Quem nao tem ficha
    /// (o visitante) nao tem avatar.
    void Avatar(const std::string& matricula, const Vector2& onde);

    /// A lista em exibicao.
    [[nodiscard]] const Ranking::Lista& ListaAtual() const { return mListas[static_cast<size_t>(mLista)]; }
    [[nodiscard]] bool EmDupla() const { return ListaAtual().modo == Progresso::Modo::Dupla; }
    /// Se as listas dos semestres entram: o modo e segredo ate alguem da turma, ou em jogo, o liberar.
    [[nodiscard]] bool ComSemestres() const;

    std::unique_ptr<Font> mFonte;

    /// A turma inteira, lida uma vez.
    std::vector<Exportacao::FichaDeAluno> mFichas;
    /// A aparencia de cada um, e quem ja se formou (Personagens::Formatura).
    std::map<std::string, Personagens::Aparencia> mAparencias;
    std::set<std::string> mFormados;

    /// Os avatares das linhas: refeitos a cada troca de lista, porque cada um e de um aluno.
    std::vector<Actor*> mAvatares;

    /// O que mostrar e para onde voltar, posto por quem pediu a tela.
    Game::PedidoDeRanking mPedido{};

    /// As listas desta tela (Ranking::Abas), e o indice da que esta aberta.
    std::vector<Ranking::Lista> mListas;
    int mLista = 0;

    /// As abas, na ordem das listas: a moldura e o nome de cada uma.
    std::vector<class DrawCaixaComponent*> mAbas;
    std::vector<class DrawTextComponent*> mNomesDasAbas;

    Actor* mTituloAtor{};
    Actor* mSubtituloAtor{};
    Actor* mVazioAtor{};
    Actor* mSuaPosicaoAtor{};

    /// Uma linha de texto por posicao do ranking, criadas uma vez e reescritas.
    /// Criar e destruir atores a cada troca de materia deixaria lixo na cena.
    std::vector<Actor*> mPosicaoAtores;
    std::vector<Actor*> mMatriculaAtores;

    std::vector<Actor*> mDuplaAtores;
    std::vector<Actor*> mJogadasAtores;
    std::vector<Actor*> mNotaAtores;

    Actor* mRodapeAtor{};

    Borda mBordaVoltar{true};
    Borda mBordaAlternar{true};
    Borda mBordaEsquerda{true};
    Borda mBordaDireita{true};
};
