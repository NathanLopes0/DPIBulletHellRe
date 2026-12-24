//
// As linhas entre as colunas da selecao de fases, e a luz que corre por elas.
//

#pragma once

#include <vector>

#include <SDL_pixels.h>

#include "../../Curso/CaminhoDaGrade.h"
#include "../../Entrada/Navegacao.h"

class CameraDaGrade;
class DrawLinhasComponent;
class Scene;
class StageSelectButton;

/// O curso como mapa, e nao como losangos soltos: o tronco entre duas colunas, com um ramo para cada
/// materia dos dois lados: a que pede alguma coisa da coluna de tras, e a que ela pede. Na troca de foco, um
/// risco de luz corre de uma materia a outra, e o caminho ate o que a nova abre acende e fica
/// (CaminhoDaGrade.h).
class LigacoesDaGrade {
public:
    /// Le a posicao dos 'botoes', ja no lugar. 'grade'[coluna][linha] e um indice deles.
    LigacoesDaGrade(Scene& cena, CameraDaGrade& camera, const Navegacao::Grade& grade,
                    const std::vector<StageSelectButton*>& botoes);

    /// O foco foi do botao 'anterior' (-1: de lugar nenhum, sem o risco de luz) ao 'novo'.
    void Focar(int anterior, int novo);
    /// Depois da camera: a luz anda com as linhas.
    void Atualizar(float deltaTime);

private:
    /// A ordem de desenho e crescente: o menor fica por baixo.
    static constexpr int kOrdem = 60;
    static constexpr float kGrossura = 2.0f;

    /// As linhas entre colunas: azul frio e discreto. Elas sao cenario, e nao
    /// podem competir com os losangos nem com o texto.
    static inline const SDL_Color kCor{72, 92, 140, 200};

    /// Uma luz em camadas, da mais larga e fraca a mais fina e forte: um halo, um brilho e o fio.
    struct Camada {
        float grossura;
        SDL_Color cor;   ///< com a opacidade do pico
    };
    /// O risco: um ciano eletrico, com o fio quase branco.
    static inline const std::vector<Camada> kPulso{{14.0f, {0, 200, 255, 90}}, {6.0f, {0, 236, 255, 210}}, {2.0f, {235, 255, 255, 255}}};
    /// O que a materia abre: a mesma luz, calma, para nao brigar com o risco nem com o cursor.
    static inline const std::vector<Camada> kAdiante{{10.0f, {0, 170, 255, 46}}, {2.0f, {120, 214, 255, 235}}};
    /// A ponta do risco.
    static constexpr float kRaioDaCabeca = 13.0f;
    static inline const SDL_Color kCorDaCabeca{120, 235, 255, 120};
    /// A luz e desenhada em pedacos deste comprimento, cada um com o seu brilho.
    static constexpr float kPedaco = 4.0f;

    /// Uma luz andando por um caminho.
    struct Luz {
        std::vector<CaminhoDaGrade::Fio> caminho;
        float alcance = 0.0f;
        float tempo = 0.0f;      ///< negativo enquanto espera a vez
        float sumindo = -1.0f;   ///< os segundos desde que comecou a sumir; negativo, ainda nao
    };

    /// Uma linha parada, de 'de' a 'ate', como caixa que a camera leva.
    void Linha(const MapaDaGrade::Ponto& de, const MapaDaGrade::Ponto& ate);
    /// Desenha 'luz' nas 'camadas', com o brilho (0 a 1) que 'brilho' da a cada distancia do comeco.
    template <typename Brilho>
    void Desenhar(const Luz& luz, const std::vector<Camada>& camadas, Brilho brilho);

    Scene& mCena;
    CameraDaGrade& mCamera;
    DrawLinhasComponent* mLuz = nullptr;
    std::vector<CaminhoDaGrade::Ramo> mRamos;
    /// O que cada botao abre na coluna seguinte (indices dos botoes).
    std::vector<std::vector<int>> mAbre;
    std::vector<Luz> mPulsos;
    std::vector<Luz> mAdiante;   ///< o ultimo e o da materia em foco; os outros estao sumindo
};
