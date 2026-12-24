//
// O cursor da selecao de fases, em volta do losango em foco.
//

#pragma once

#include <SDL_pixels.h>

class Actor;
class DrawCursorDeMenuComponent;
class DrawLinhasComponent;
class Scene;
class StageSelectButton;

/// As garras de pixels e o brilho atras do losango: chegam de fora a cada mudanca de foco. O losango fica na cor
/// dele, e o foco e so a luz em volta. Quando a materia e escolhida, os dois piscam junto com ele
/// (Interface/Confirmacao.h).
class CursorDaGrade {
public:
    explicit CursorDaGrade(Scene& cena);

    /// O foco mudou: o cursor chega de novo.
    void Chegar() { mTempo = 0.0f; }
    /// Depois da camera: segue o losango, que anda com ela e pula na festa. 'escolha': os segundos desde que a
    /// materia foi escolhida; negativo sem nenhuma.
    void Atualizar(float deltaTime, const StageSelectButton& botao, bool fechada, float escolha);
    void Esconder();

private:
    void Brilhar(const StageSelectButton& botao, const SDL_Color& cor);

    static constexpr int kOrdem = 125;            ///< por cima do losango e do nome dele
    static constexpr int kOrdemDoBrilho = 90;     ///< por baixo de todos os losangos
    static constexpr int kCamadas = 5;            ///< o brilho: losangos um dentro do outro
    static constexpr float kEntreCamadas = 4.0f;
    static constexpr float kAlfaDaCamada = 22.0f;
    static constexpr int kPixel = 4;
    static inline const SDL_Color kCor{255, 214, 90, 255};
    static inline const SDL_Color kCorDaFechada{150, 158, 180, 255};

    Actor* mAtor = nullptr;
    DrawCursorDeMenuComponent* mGarras = nullptr;
    DrawLinhasComponent* mBrilho = nullptr;
    float mTempo = 0.0f;
};
