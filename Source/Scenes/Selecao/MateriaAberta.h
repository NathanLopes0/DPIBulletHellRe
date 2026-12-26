//
// A materia que acabou de abrir, na selecao de fases: a faixa e a festa.
//

#pragma once

#include <string>

class Actor;
class CameraDaGrade;
class DrawLinhasComponent;
class Font;
class Game;
class Scene;
class StageSelectButton;

/// A faixa que diz que a materia abriu, com o nome dela no meio, e a festa (FestaDaMatricula.h): o losango
/// dela da dois pulinhos com o anel e as faiscas.
class MateriaAberta {
public:
    MateriaAberta(Scene& cena, Font* fonte, const CameraDaGrade& camera);

    /// 'antes' e 'depois' ficam em volta do nome da materia. Sem 'botao', so a faixa.
    void Comemorar(int materia, StageSelectButton* botao, const std::string& antes, const std::string& depois);
    /// Depois da camera: o pulo parte de onde ela deixou o losango.
    void Atualizar(float deltaTime);

private:
    /// A faixa fica isto na tela.
    static constexpr float kDuracaoDaFaixa = 2.6f;
    static constexpr int kOrdem = 260;

    void AtualizarAFaixa(float deltaTime);
    void AtualizarAFesta(float deltaTime);

    Scene& mCena;
    Game* mGame;
    Font* mFonte;
    const CameraDaGrade& mCamera;
    Actor* mFaixa = nullptr;
    float mFaixaAte = -1.0f;
    StageSelectButton* mBotao = nullptr;
    DrawLinhasComponent* mDesenho = nullptr;
    float mTempo = -1.0f;
    bool mCarimbou = false;
};
