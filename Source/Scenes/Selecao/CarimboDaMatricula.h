//
// O carimbo de "MATRICULADO", quando a materia e escolhida.
//

#pragma once

class Actor;
class DrawAnimatedComponent;
class DrawLinhasComponent;
class Game;
class Scene;

/// Bate no meio da tela entre a escolha e a batalha (Interface/Carimbo.h): o fundo escurece, o carimbo cai,
/// espirra tinta e fica ate a tela trocar.
class CarimboDaMatricula {
public:
    explicit CarimboDaMatricula(Scene& cena);

    /// 'tempo': os segundos desde a escolha (Confirmacao::Tempo); negativo sem nenhuma, e nada aparece.
    void Atualizar(float tempo);

private:
    static constexpr int kOrdem = 300;          ///< por cima da grade, dos cartoes e dos textos
    static constexpr float kEscala = 3.0f;      ///< a arte (DPIBHCarimbo) e pixel art
    static constexpr int kLargura = 224;        ///< o quadro da arte, em pixels dela
    static constexpr int kAltura = 78;
    static constexpr int kRespingos = 26;

    void Respingar(float tempo);

    Game* mGame;
    Actor* mAtor = nullptr;
    DrawAnimatedComponent* mDesenho = nullptr;
    DrawLinhasComponent* mFundo = nullptr;
    bool mBateu = false;
};
