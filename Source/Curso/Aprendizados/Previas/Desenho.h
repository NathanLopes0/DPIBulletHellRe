//
// Os tracos que as previas de varias materias dividem. Interno a Previas/: quem mostra a carta
// usa Previa.h.
//

#pragma once

#include <utility>
#include <vector>

#include "Previa.h"

namespace Aprendizados {
    namespace Previas {
        /// Quanto de [a, b] o tempo 't' ja andou, de 0 a 1.
        float Fase(float t, float a, float b);
        /// O traco de (x0, y0) a (x1, y1).
        void Tracar(Quadro& q, Marca cor, float x0, float y0, float x1, float y1);
        /// O circulo de centro (cx, cy), em 'lados' tracos. O pedaco que sairia do campo nao entra.
        void Circulo(Quadro& q, Marca cor, float cx, float cy, float raio, int lados = 12);

        /// O campo da previa e uns 1,4 vez mais largo que alto: um quadrado tem 1,4 vez mais de altura,
        /// na conta, que de largura.
        constexpr float kAspecto = 1.4f;

        /// O retangulo de (x0, y0) a (x1, y1).
        void Retangulo(Quadro& q, Marca cor, float x0, float y0, float x1, float y1);
        /// O X de meia largura 'r' em volta de (x, y), quadrado no campo (kAspecto).
        void Xis(Quadro& q, Marca cor, float x, float y, float r);
        /// A seta de (x0, y0) a (x1, y1), com a ponta em (x1, y1).
        void Seta(Quadro& q, Marca cor, float x0, float y0, float x1, float y1);
        /// A reta tracejada de (x0, y0) a (x1, y1): tracos de 'traco' com vaos iguais.
        void RetaTracejada(Quadro& q, Marca cor, float x0, float y0, float x1, float y1, float traco);
        /// O RETANGULO tracejado de 'x0' a 'x1' e de 'y0' a 'y1', no mesmo traco.
        void Tracejado(Quadro& q, Marca cor, float x0, float y0, float x1, float y1, float traco);
        /// Um ponto da previa so entra se estiver dentro do campo.
        void NoCampo(Quadro& q, Marca marca, float x, float y);
        /// Uma onda, redonda na tela (kAspecto): abre de (cx, cy), com 'raio' na largura. Zero, nada. Sem dizer a
        /// cor, a do Ponto Extra.
        void Onda(Quadro& q, float cx, float cy, float raio, Marca cor = Marca::Estrela);
        /// Os 'tiros' que a onda de (cx, cy) com 'raio' ainda nao apagou.
        void ForaDaOnda(Quadro& q, const std::vector<std::pair<float, float>>& tiros, float cx, float cy, float raio);
        /// O aluno da classe Raspao em (x, y), com a faixa em volta dele, e os tiros que passam rente: o de
        /// 'quando' s, por 'lado' (-1 a esquerda, 1 a direita). A faixa acende em cada um. Devolve quantos ja
        /// passaram.
        struct Rente {
            float quando = 0.0f;
            float lado = 1.0f;
        };
        int Raspar(Quadro& q, float x, float y, const std::vector<Rente>& tiros, float t);
        /// "2/5", ao lado do aluno em (x, y): a conta dos raspoes.
        void Contar(Quadro& q, float x, float y, int raspoes, int precisa);
        /// O aluno da classe Foco em (x, y): com o botao segurado, o visor em volta dele.
        void Focar(Quadro& q, float x, float y, bool segurando);
        /// Os px da luta na largura do campo da previa: o alcance de um poder, no tamanho dele.
        constexpr float kPorPixel = 0.0012f;
        /// Um campo cheio de tiros do professor, para as previas do Ponto Extra limparem.
        const std::vector<std::pair<float, float>>& CampoCheio();
    }
}
