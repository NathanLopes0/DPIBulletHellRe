//
// O cartao da materia em foco, na selecao de fases.
//

#pragma once

#include <memory>
#include <string>
#include <vector>

#include <SDL_pixels.h>

#include "../../Aluno/Exportacao.h"
#include "../../Curso/MapaDaGrade.h"
#include "../../Motor/Math.h"
#include "../SelosDeMencao.h"

class Actor;
class DrawAnimatedComponent;
class DrawCaixaComponent;
class DrawLinhasComponent;
class Font;
class Game;
class Scene;

/// O codigo, o nome, o professor, a nota (ou o que falta para abrir), o rival e as mencoes da materia em
/// foco, no canto que a grade deixa vazio.
class CartaoDaMateria {
public:
    CartaoDaMateria(Scene& cena, Font* fonte);

    void Mostrar(int materia);
    /// 'escondido': a revelacao esta na frente, e o neon espera.
    void Atualizar(float deltaTime, bool escondido);

    /// O canto da tela que ele cobre: a grade fica acima dele.
    [[nodiscard]] static MapaDaGrade::Cartao Canto() {
        return {kX - kLargura / 2.0f, kX + kLargura / 2.0f, kY - kAltura / 2.0f};
    }

private:
    static constexpr float kX = 268.0f;
    static constexpr float kY = 622.0f;
    static constexpr float kLargura = 400.0f;
    static constexpr float kAltura = 242.0f;
    static constexpr int kOrdem = 70;
    static constexpr int kOrdemDoNeon = 72;
    static constexpr int kOrdemDaMedalha = 260;
    static inline const SDL_Color kCorDaMoldura{96, 118, 170, 220};
    static inline const SDL_Color kCorDoFundo{10, 14, 30, 215};

    /// Com o cursor na secreta (aberta), o cartao vira outro, com cara de fliperama: a moldura em neon que
    /// troca de cor, as linhas de varredura de uma tela de tubo, um glitch de vez em quando, os cantos de
    /// mira, as faiscas de pixel e o titulo com aberracao cromatica - e as linhas falam como jogo: CHEFE
    /// SECRETO, HI-SCORE, NOVO DESAFIANTE. Algo diferente vai acontecer.
    [[nodiscard]] bool Gamer() const;
    void DesenharONeon(float t);
    void CriarONeon();
    void CriarAMedalha();

    /// Cria uma das linhas do cartao e devolve o observador dela.
    Actor* Linha(float y, int tamanho, const Vector3& cor);
    /// Reescreve tudo, para a materia da vez.
    void Escrever();
    void EscreverOEstado();
    /// O rival da turma (Rival.h): quem esta logo acima no ranking da materia, no modo e nivel da vez.
    void EscreverORival();

    Scene& mCena;
    Game* mGame;
    Font* mFonte;
    int mMateria = 0;

    DrawCaixaComponent* mMoldura = nullptr;
    Actor* mCodigoAtor = nullptr;
    Actor* mNomeAtor = nullptr;
    Actor* mProfessorAtor = nullptr;
    Actor* mEstadoAtor = nullptr;
    Actor* mRivalAtor = nullptr;
    /// As fichas da turma, lidas uma vez ao abrir a tela.
    std::vector<Exportacao::FichaDeAluno> mFichas;
    /// As mencoes da materia (Mencoes.h), na ultima linha: o que ainda ha para buscar nela.
    std::unique_ptr<SelosDeMencao> mMencoes;
    /// A medalha do 100 no Dificil, no canto de cima a esquerda do cartao: so quando o aluno tirou a
    /// nota cheia na materia no Dificil (Progresso::CemNoDificil). Pixel art de
    /// Ferramentas/gerar_interface.py (DPIBHMedalha), com um reflexo que passa de vez em quando.
    DrawAnimatedComponent* mMedalha = nullptr;

    DrawLinhasComponent* mNeon = nullptr;
    Actor* mSombraVermelha = nullptr;
    Actor* mSombraCiano = nullptr;
    Actor* mSeloSecreto = nullptr;
    float mTempo = 0.0f;
    bool mEraGamer = false;
};
