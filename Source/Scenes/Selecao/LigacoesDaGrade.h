//
// As linhas entre as colunas da selecao de fases, e a luz que corre por elas.
//

#pragma once

#include <vector>

#include <SDL_pixels.h>

#include "../../Curso/MapaDaGrade.h"
#include "../../Entrada/Navegacao.h"

class CameraDaGrade;
class DrawCaixaComponent;
class Scene;
class StageSelectButton;

/// O curso como mapa, e nao como losangos soltos: o tronco entre duas colunas, com um ramo para cada
/// materia dos dois lados: a que pede alguma coisa da coluna de tras, e a que ela pede. Na troca de foco, a luz corre pelo caminho (MapaDaGrade::Caminho).
class LigacoesDaGrade {
public:
    /// Le a posicao dos 'botoes', ja no lugar. 'grade'[coluna][linha] e um indice deles.
    LigacoesDaGrade(Scene& cena, CameraDaGrade& camera, const Navegacao::Grade& grade,
                    const std::vector<StageSelectButton*>& botoes);

    /// Acende o caminho do botao 'anterior' ao 'novo'.
    void Acender(int anterior, int novo);
    void Atualizar(float deltaTime);

private:
    /// A ordem de desenho e crescente: o menor fica por baixo.
    static constexpr int kOrdem = 60;
    static constexpr float kGrossura = 2.0f;

    /// As linhas entre colunas: azul frio e discreto. Elas sao cenario, e nao
    /// podem competir com os losangos nem com o texto.
    static inline const SDL_Color kCor{72, 92, 140, 200};

    /// A luz: no pico, a linha fica quase branca, e o brilho em volta e um ciano eletrico saturado,
    /// em duas camadas (o brilho e o halo, mais largo e mais fraco).
    static inline const SDL_Color kCorAcesa{0, 236, 255, 255};
    static inline const SDL_Color kNucleoAceso{235, 255, 255, 255};
    static constexpr float kGrossuraDoBrilho = 6.0f;
    static constexpr float kGrossuraDoHalo = 14.0f;
    static constexpr Uint8 kAlfaDoBrilho = 210;
    static constexpr Uint8 kAlfaDoHalo = 90;

    static constexpr float kApagada = 1000.0f;
    /// Um segmento das ligacoes, e quanto ele esta aceso.
    struct Ligacao {
        DrawCaixaComponent* linha = nullptr;
        DrawCaixaComponent* brilho = nullptr;
        DrawCaixaComponent* halo = nullptr;
        /// Os segundos desde que acendeu (MapaDaGrade::Luz); negativo enquanto espera a vez.
        float relogio = kApagada;
    };

    /// Um segmento, como caixa preenchida sem moldura, com o brilho por baixo. 'trecho' diz a que tronco e
    /// a que botao ele pertence (MapaDaGrade::Trecho).
    void Linha(float x, float y, float largura, float altura, MapaDaGrade::Trecho trecho);

    Scene& mCena;
    CameraDaGrade& mCamera;
    std::vector<Ligacao> mLigacoes;
    std::vector<MapaDaGrade::Trecho> mTrechos;
};
