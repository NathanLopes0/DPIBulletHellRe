//
// A barra do volume das linhas de musica: a pausa de verdade e o menu do Lucas Ferreira.
//

#pragma once

#include <SDL_pixels.h>

#include "../../Motor/Math.h"

class DrawLinhasComponent;

/// A barra colorida (o arco-iris dos teclados de quem joga): um segmento por passo do volume, cheios
/// ate ele, e o cadeado no piso. A mesma no menu falso do professor e na pausa de verdade - e e ela
/// que diz ao aluno onde mexer.
namespace BarraDoVolume {

    constexpr float kLargura = 214.0f;
    constexpr float kAltura = 24.0f;
    constexpr float kEntreSegmentos = 4.0f;

    /// A cor do segmento 'k' (0 a maximo - 1): do vermelho ao rosa, e 'brilho' (segundos) faz o
    /// arco-iris andar devagar.
    SDL_Color CorDoSegmento(int k, int maximo, float brilho);

    /// A barra com a ponta esquerda (o meio dela) em 'esquerda'. 'piso' > 0 poe o cadeado depois do
    /// segmento do piso: aceso com a barra nele ('travada'), e vermelho e tremendo enquanto 'tremor' > 0
    /// (o aluno acabou de bater nele).
    void Desenhar(DrawLinhasComponent& d, Vector2 esquerda, int volume, int maximo, int piso, bool travada,
                  float brilho, float tremor);

    /// O cadeado de pixel, de uns 16 x 18 px, com o meio em 'centro'.
    void Cadeado(DrawLinhasComponent& d, Vector2 centro, SDL_Color cor);

    /// Onde cada coisa vai numa linha de menu com a barra, sendo 'meio' o centro da moldura de foco e
    /// 'meiaLargura' a metade dela: o texto sai do meio para a esquerda, a barra fica no meio, o numero
    /// a direita dela, e as setas do ajuste do lado de fora da moldura.
    struct NaLinha {
        float dxDoTexto = 0.0f;
        Vector2 barra;         ///< a ponta esquerda da barra (Desenhar)
        Vector2 numero;
        Vector2 setaEsquerda;
        Vector2 setaDireita;
    };
    NaLinha Arrumar(Vector2 meio, float meiaLargura);

    /// As setas do ajuste, uma de cada lado: a ponta da esquerda em 'esquerda', a da direita em 'direita'.
    /// A seta de um lado que nao anda mais (o piso, o zero, o teto) vem apagada.
    void Setas(DrawLinhasComponent& d, Vector2 esquerda, Vector2 direita, SDL_Color cor,
               bool esquerdaApagada, bool direitaApagada);
}
