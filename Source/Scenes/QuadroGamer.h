//
// O neon, a tela de tubo e o glitch da INF 216, desenhados em volta e por cima de um retangulo.
//

#pragma once

#include <SDL_pixels.h>
#include <SDL_stdinc.h>

#include "../Motor/Math.h"

class DrawLinhasComponent;

/// O que faz um quadro da INF 216 ser diferente dos outros: na selecao de fases (CartaoDaMateria), na chegada da prova
/// final do semestre (AberturaDaProvaFinal) e no botao dela (BotaoDasHoras). Tudo e funcao do tempo 't' do quadro (s), e
/// vai para a DrawLinhasComponent do dono; 'de' e 'ate' sao os cantos dele.
namespace QuadroGamer {
    /// O fundo do quadro.
    constexpr SDL_Color kFundo{18, 6, 32, 232};
    constexpr SDL_Color kMagenta{255, 40, 200, 255};
    constexpr SDL_Color kCiano{40, 230, 255, 255};
    /// As duas sombras do titulo com aberracao cromatica, uma para cada lado.
    const Vector3 kSombraVermelha(1.0f, 0.15f, 0.35f);
    const Vector3 kSombraCiano(0.2f, 0.95f, 1.0f);

    /// O neon que corre pelo magenta, o ciano e o amarelo: uma cor por unidade de 't'.
    SDL_Color Neon(float t, Uint8 alfa);
    /// A cor da moldura no tempo 't' do quadro.
    SDL_Color DaMoldura(float t, Uint8 alfa);
    /// Um numero de 0 a 1 que so depende de 'k': cada faisca, cada fatia do glitch.
    float Sorte(float k);
    /// De vez em quando, por um instante, o quadro falha.
    bool Glitch(float t);
    /// Quanto as sombras do titulo se afastam dele (px): mais no glitch.
    float Aberracao(float t);

    void Contorno(DrawLinhasComponent& onde, const Vector2& de, const Vector2& ate, SDL_Color cor);
    /// O brilho em volta da moldura: tres contornos que se apagam para fora.
    void Brilho(DrawLinhasComponent& onde, const Vector2& de, const Vector2& ate, float t);
    /// Os cantos de mira, grossos, com bracos de 'braco' px.
    void Mira(DrawLinhasComponent& onde, const Vector2& de, const Vector2& ate, float braco);
    /// A tela de tubo: as linhas de varredura, e a barra clara que desce.
    void Varredura(DrawLinhasComponent& onde, const Vector2& de, const Vector2& ate, float t);
    /// As fatias do quadro que escorregam para o lado, em magenta e ciano, enquanto ha Glitch.
    void Fatias(DrawLinhasComponent& onde, const Vector2& de, const Vector2& ate, float t);
    /// As faiscas de pixel, correndo pela beira.
    void Faiscas(DrawLinhasComponent& onde, const Vector2& de, const Vector2& ate, float t, int quantas);
}
