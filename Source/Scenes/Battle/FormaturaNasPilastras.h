//
// A formatura nas Quatro Pilastras: quem poe em cena.
//

#pragma once

#include <array>
#include <cstddef>
#include <functional>
#include <iterator>
#include <memory>
#include <vector>

#include <SDL_stdinc.h>

#include "../EnfeitesDoAluno.h"
#include "../../Entrada/Borda.h"
#include "../../Entrada/Painel.h"
#include "../../Interface/NasPilastras.h"
#include "../../Motor/AudioSystem.h"
#include "../../Motor/Math.h"

class Actor;
class DrawAnimatedComponent;
class DrawFigurinhasComponent;
class DrawLinhasComponent;
class DrawTextComponent;
class Font;
class Game;
class Scene;

/// A cena de quem passa no TCC, por cima do campo parado e por baixo do painel do resultado. Os tempos, os
/// lugares e quem vem sao do Interface/NasPilastras.h; o cenario, as pilastras e o diploma, de
/// Ferramentas/gerar_formatura.py. Acabada, ou pulada com o botao, ela continua na tela: a festa segue em
/// volta do resultado, que a batalha abre quando Terminou.
class FormaturaNasPilastras {
public:
    /// 'tcc': a materia desta luta, que forma. Os alunos e o orientador sao os da sessao. 'aoTocarAMarcha':
    /// chamado quando ela comeca.
    FormaturaNasPilastras(Scene& cena, Font* fonte, int tcc, std::function<void()> aoTocarAMarcha);

    /// O Botao 1 de qualquer painel, o START ou o Enter pula para o fim.
    void Processar(const Uint8* keyState);
    void Atualizar(float deltaTime);
    [[nodiscard]] bool Terminou() const { return mTempo >= NasPilastras::kFim; }

private:
    struct Aluno {
        Actor* ator = nullptr;
        DrawAnimatedComponent* desenho = nullptr;
        bool comCapelo = false;
        /// O mascote e o rastro dele, se usa, que seguem um ator sem desenho: sao do tamanho da luta, e ele aqui
        /// e maior.
        Actor* guia = nullptr;
        std::unique_ptr<EnfeitesDoAluno> enfeites;
    };
    struct Professor {
        Actor* ator = nullptr;
        DrawAnimatedComponent* desenho = nullptr;
        Vector2 pes;
    };

    /// A avenida e quem esta nela. So quando os blocos ja cobrem a tela inteira: ler todos os professores
    /// demora uns quadros, e assim ninguem ve o jogo parar.
    void Montar();
    void ReceberOsAlunos();
    void Acompanhar(Aluno& a, std::size_t quem, const Vector2& pes);
    /// O professor da materia 'materia', com os pes em 'lugar'; sem desenho, 'ator' e nulo.
    [[nodiscard]] Professor Chamar(int materia, const NasPilastras::Lugar& lugar);

    void MoverOsAlunos(float deltaTime);
    void MoverOsProfessores();
    void PorOCapelo(std::size_t quem);
    void DesenharASombra(const Vector2& pes, float altura, float meiaLargura);
    void DesenharAsPilastras();
    void DesenharOQueVoa();
    void DesenharOPapelPicado();
    void DesenharOsBlocos();

    Scene& mCena;
    Game& mJogo;
    Font* mFonte = nullptr;
    int mTcc = -1;
    std::function<void()> mAoTocarAMarcha;
    std::vector<Aluno> mAlunos;
    Professor mDoCapelo;
    Professor mDoDiploma;
    std::vector<Professor> mConvidados;

    DrawLinhasComponent* mSombras = nullptr;
    DrawFigurinhasComponent* mPilastras = nullptr;
    DrawFigurinhasComponent* mNoAr = nullptr;     ///< os capelos e os diplomas
    DrawLinhasComponent* mPapel = nullptr;
    DrawLinhasComponent* mBlocos = nullptr;
    class DrawRodapeComponent* mAviso = nullptr;

    float mTempo = 0.0f;
    bool mMontada = false;
    bool mTocou = false;
    SoundHandle mMarcha;
    Borda mStart{true};
    std::array<Borda, std::size(Painel::kJogadores)> mBotoes{Borda{true}, Borda{true}};
};
