//
// A barra do volume das linhas de musica.
//

#include "BarraDoVolume.h"

#include <algorithm>
#include <cmath>

#include "../../Components/DrawComponents/DrawLinhasComponent.h"

namespace BarraDoVolume {

    namespace {
        Uint8 Canal(const float v) {
            return static_cast<Uint8>(std::clamp(v, 0.0f, 1.0f) * 255.0f + 0.5f);
        }

        /// Matiz (0 a 360), saturacao e valor de 0 a 1.
        SDL_Color DoMatiz(const float matiz, const float s, const float v) {
            const float h = std::fmod(std::fmod(matiz, 360.0f) + 360.0f, 360.0f) / 60.0f;
            const float c = v * s;
            const float x = c * (1.0f - std::fabs(std::fmod(h, 2.0f) - 1.0f));
            float r = 0.0f, g = 0.0f, b = 0.0f;
            if (h < 1.0f) { r = c; g = x; }
            else if (h < 2.0f) { r = x; g = c; }
            else if (h < 3.0f) { g = c; b = x; }
            else if (h < 4.0f) { g = x; b = c; }
            else if (h < 5.0f) { r = x; b = c; }
            else { r = c; b = x; }
            const float m = v - c;
            return SDL_Color{Canal(r + m), Canal(g + m), Canal(b + m), 255};
        }

        void Moldura(DrawLinhasComponent& d, const Vector2 a, const Vector2 b, const SDL_Color cor) {
            d.Acrescentar(Vector2(a.x, a.y), Vector2(b.x, a.y), cor);
            d.Acrescentar(Vector2(b.x, a.y), Vector2(b.x, b.y), cor);
            d.Acrescentar(Vector2(b.x, b.y), Vector2(a.x, b.y), cor);
            d.Acrescentar(Vector2(a.x, b.y), Vector2(a.x, a.y), cor);
        }
    }

    SDL_Color CorDoSegmento(const int k, const int maximo, const float brilho) {
        const float u = maximo > 1 ? static_cast<float>(k) / static_cast<float>(maximo - 1) : 0.0f;
        // Do vermelho ao rosa (330 graus), andando 40 graus por segundo.
        return DoMatiz(u * 330.0f + brilho * 40.0f, 0.85f, 1.0f);
    }

    void Desenhar(DrawLinhasComponent& d, const Vector2 esquerda, const int volume, const int maximo, const int piso,
                  const bool travada, const float brilho, const float tremor) {
        if (maximo <= 0) return;
        const float passo = (kLargura + kEntreSegmentos) / static_cast<float>(maximo);
        const float largura = passo - kEntreSegmentos;
        for (int k = 0; k < maximo; ++k) {
            const float x0 = esquerda.x + static_cast<float>(k) * passo;
            // Os segmentos sobem como os de um equalizador: o ultimo e o mais alto.
            const float alto = kAltura * (0.55f + 0.45f * static_cast<float>(k + 1) / static_cast<float>(maximo));
            const Vector2 a(x0, esquerda.y + kAltura / 2.0f - alto);
            const Vector2 b(x0 + largura, esquerda.y + kAltura / 2.0f);
            const SDL_Color cor = CorDoSegmento(k, maximo, brilho);
            if (k < volume) {
                d.Preencher(a, b, cor);
                // O brilho de cima, como o de uma tecla acesa.
                d.Acrescentar(Vector2(a.x + 1.0f, a.y + 1.0f), Vector2(b.x - 1.0f, a.y + 1.0f), SDL_Color{255, 255, 255, 170});
            } else {
                d.Preencher(a, b, SDL_Color{20, 22, 34, 230});
                Moldura(d, a, b, SDL_Color{cor.r, cor.g, cor.b, 120});
            }
        }
        if (piso <= 0 || piso > maximo) return;
        // O cadeado, em cima da divisa entre o piso e o segmento seguinte: dali a barra nao desce.
        const float divisa = esquerda.x + static_cast<float>(piso) * passo - kEntreSegmentos / 2.0f;
        const SDL_Color ouro{255, 214, 90, 255}, cinza{150, 155, 170, 200}, vermelho{255, 70, 60, 255};
        const SDL_Color cor = tremor > 0.0f ? vermelho : (travada ? ouro : cinza);
        const float sacode = tremor > 0.0f ? 3.0f * std::sin(tremor * 70.0f) : 0.0f;
        for (int e = -1; e <= 1; ++e) {
            d.Acrescentar(Vector2(divisa + static_cast<float>(e) * 0.5f, esquerda.y - kAltura / 2.0f - 2.0f),
                          Vector2(divisa + static_cast<float>(e) * 0.5f, esquerda.y + kAltura / 2.0f + 2.0f), cor);
        }
        Cadeado(d, Vector2(divisa + sacode, esquerda.y - kAltura / 2.0f - 13.0f), cor);
    }

    NaLinha Arrumar(const Vector2 meio, const float meiaLargura) {
        NaLinha l;
        l.dxDoTexto = -0.64f * meiaLargura;
        l.barra = Vector2(meio.x - 0.28f * meiaLargura, meio.y + 2.0f);
        l.numero = Vector2(l.barra.x + kLargura + 0.15f * meiaLargura, meio.y);
        l.setaEsquerda = Vector2(meio.x - meiaLargura - 24.0f, meio.y);
        l.setaDireita = Vector2(meio.x + meiaLargura + 24.0f, meio.y);
        return l;
    }

    void Cadeado(DrawLinhasComponent& d, const Vector2 c, const SDL_Color cor) {
        // O corpo, cheio, com o buraco da chave; e a alca em arco, por cima.
        const SDL_Color escuro{10, 12, 24, 255};
        d.Preencher(c + Vector2(-8.0f, -1.0f), c + Vector2(8.0f, 9.0f), cor);
        d.Acrescentar(c + Vector2(0.0f, 2.0f), c + Vector2(0.0f, 6.0f), escuro);
        d.Acrescentar(c + Vector2(-1.0f, 2.0f), c + Vector2(1.0f, 2.0f), escuro);
        for (int k = 0; k < 12; ++k) {
            const float a0 = Math::Pi * static_cast<float>(k) / 12.0f, a1 = Math::Pi * static_cast<float>(k + 1) / 12.0f;
            for (float r = 4.0f; r <= 6.0f; r += 1.0f) {
                d.Acrescentar(c + Vector2(-std::cos(a0) * r, -1.0f - std::sin(a0) * r * 1.2f),
                              c + Vector2(-std::cos(a1) * r, -1.0f - std::sin(a1) * r * 1.2f), cor);
            }
        }
    }

    void Setas(DrawLinhasComponent& d, const Vector2 esquerda, const Vector2 direita, const SDL_Color cor,
               const bool esquerdaApagada, const bool direitaApagada) {
        const SDL_Color fraca{cor.r, cor.g, cor.b, 60};
        // Dois triangulos cheios, de linhas que se estreitam: a ponta para fora.
        for (int k = 0; k <= 10; ++k) {
            const float x = static_cast<float>(k), meia = static_cast<float>(k);
            d.Acrescentar(esquerda + Vector2(x, -meia), esquerda + Vector2(x, meia), esquerdaApagada ? fraca : cor);
            d.Acrescentar(direita + Vector2(-x, -meia), direita + Vector2(-x, meia), direitaApagada ? fraca : cor);
        }
    }
}
