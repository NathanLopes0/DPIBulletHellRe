//
// Os aprendizados do Modo Semestre valendo na luta: o overclock, a arvore de busca e o snapshot.
//

#pragma once

#include <cstdint>
#include <deque>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

#include <SDL_pixels.h>

#include "OuvinteDaBatalha.h"
#include "../../Curso/Aprendizados.h"
#include "../../Motor/Math.h"

class Battle;
class DrawLinhasComponent;
class DrawTextComponent;
class Player;

/// O que o aluno aprendeu no semestre, valendo na luta (requisitos-semestre.md, S3). E um ouvinte da
/// batalha que, a cada quadro, le o aluno e mexe nele e nas Duvidas dele pelos ganchos do Player -
/// o molde dos poderes da INF 216 (FerreiraPoderes.cpp) - e desenha cada poder com a cara dele
/// (secao 5.1): em tracos finos, por baixo das Duvidas e dos tiros do professor, na cor do aluno.
/// So existe no semestre e com algum aprendizado: fora dele, a luta e a de sempre (P1).
class AprendizadosEmCampo : public OuvinteDaBatalha {
public:
    AprendizadosEmCampo(Battle& batalha, Player& aluno, const Aprendizados::Caderno& caderno);

    /// O acerto que viria em 'aluno' (Battle::AlunoAcertado pergunta antes de tirar a nota): o
    /// snapshot o desfaz - a VM restaura, e o aluno volta pelo caminho que fez. Devolve se desfez.
    bool DesfazerOAcerto(const Player& aluno);

    void AoPassarOTempo(Battle& b, float deltaTime, bool emPausa) override;
    void AoFimDoQuadro(Battle& b) override;
    void AoSerAcertado(Battle& b, const Player& aluno, bool porUmTiro) override;

    /// A ordem de desenho dos efeitos: em cima do fundo do campo, embaixo das Duvidas (50) e dos
    /// tiros do professor (100) - nada esconde o perigo (V4).
    static constexpr int kOrdem = 30;

private:
    Battle& mBatalha;
    Player& mAluno;
    int mNivelDoOverclock = 0;
    int mNivelDaArvore = 0;
    int mNivelDoSnapshot = 0;
    float mRelogio = 0.0f;

    DrawLinhasComponent* mLinhas = nullptr;
    /// O texto de cada poder: o mostrador do clock, a barra de titulo da janela da VM, o progresso
    /// da restauracao e o carimbo do momento (V5).
    DrawTextComponent* mMostrador = nullptr;
    /// O titulo da janela da VM; restaurando, ele diz quanto ja foi.
    DrawTextComponent* mTituloDaJanela = nullptr;
    DrawTextComponent* mCarimbo = nullptr;
    float mIdadeDoCarimbo = -1.0f;
    Vector2 mOndeDoCarimbo;
    void Carimbar(const std::string& texto, Vector2 onde, SDL_Color cor);
    void AndarOCarimbo(float deltaTime);

    [[nodiscard]] Vector2 Centro() const;
    [[nodiscard]] SDL_Color Cor(Uint8 alfa = 255) const;

    // ---- O overclock ----
    bool mFocadoAntes = false;
    float mSegurado = 0.0f;
    /// A onda e o mostrador vao para cima da cabeca quando nao cabem embaixo; voltam com folga, para
    /// nao trocarem de lado a cada quadro.
    bool mOndaEmCima = false;
    /// Onde o desenho do aluno acaba, no fundo do campo (a moldura cobre o resto).
    float mFundoVisivel = 0.0f;
    float mArranque = 0.0f;
    float mDuracaoDoArranque = 0.0f;
    float mClockDoArranque = 1.0f;
    float mProximaBorda = 0.0f;
    struct PontoDoRastro {
        Vector2 onde;
        float idade = 0.0f;
    };
    std::deque<PontoDoRastro> mRastroDoArranque;
    void AtualizarOOverclock(float deltaTime);
    void DesenharOOverclock();

    // ---- A arvore de busca ----
    struct Busca {
        bool busca = false;
        int passo = 0;
        /// Quanto a Duvida ainda sobe ate a proxima comparacao (px).
        float subida = 0.0f;
        Vector2 ultimoNo;
    };
    std::unordered_map<std::uint64_t, Busca> mBuscas;
    struct Galho {
        Vector2 de;
        Vector2 ate;
        int sinal = 0;
        float idade = 0.0f;
    };
    std::vector<Galho> mGalhos;
    int mDuvidasVistas = 0;
    void AtualizarAArvore(float deltaTime);
    /// O x do corpo do professor mais perto de 'onde', ou o proprio x sem professor.
    [[nodiscard]] float AlvoDe(Vector2 onde) const;
    void CompararEVirar(class PlayerProjectile& duvida, Busca& b);
    void DesenharAArvore();

    // ---- O snapshot ----
    float mSao = 0.0f;
    float mEsperaDaVm = 0.0f;
    std::optional<Vector2> mSnapshot;   ///< a posicao do aluno (Actor) no snapshot
    std::optional<Vector2> mCentroDoSnapshot;
    int mSnapshots = 0;
    std::deque<Vector2> mRastro;
    float mPassoDoRastro = 0.0f;
    float mRestaurando = -1.0f;         ///< >= 0: a volta pelo rastro esta em curso
    std::vector<Vector2> mVolta;
    float mReboot = -1.0f;              ///< >= 0: a onda do reboot abrindo (nivel 3)
    Vector2 mCentroDoReboot;
    void AtualizarOSnapshot(float deltaTime);
    void Restaurar(float deltaTime);
    void DesenharOSnapshot();
};
