//
// As regras puras dos poderes da INF 110 (o Andre): o return, o ponteiro, o goto, o breakpoint, o
// erro de compilacao e o acumulador. O lado SDL de cada um esta em Scenes/Battle/PoderesDoAluno/, e a
// previa da carta em Previas/INF110.cpp.
//

#pragma once

#include <optional>
#include <vector>

#include "../../../Motor/Math.h"
#include "../Ritmo.h"

namespace Aprendizados {

    // ---- O return (INF 110, o Andre): a chamada sobe, acerta e volta como retorno ----
    namespace Return {
        /// Uma Duvida do gatilho em cada tanto sai como chamada: o cartao f(x).
        constexpr int kCadaQuantas = 6;
        bool Chama(int n);
        /// A chamada voa a esta fracao da rapidez da Duvida; cada chamada seguida (o retorno pego
        /// chama de novo) e mais rapida, ate o teto.
        constexpr float kRapidez = 0.5f;
        constexpr float kAMaisPorChamada = 0.25f;
        constexpr float kTeto = 2.0f;
        /// A rapidez da 'seguidas'-esima chamada seguida (1 a primeira), em fracao da da Duvida.
        float Rapidez(int seguidas);
        /// O retorno cai do lugar do acerto ate o meio do campo, a esta rapidez (px/s), derrubando os
        /// derrubaveis que tocar (o raio dele, px); la, espera ser pego por tanto (s), e some.
        constexpr float kQueda = 280.0f;
        constexpr float kRaio = 18.0f;
        constexpr float kEspera = 5.0f;
        /// O aluno pega o retorno a ate tanto (px) do centro dele.
        constexpr float kPegar = 38.0f;
        /// Onde o retorno esta 'desde' s depois do acerto em 'de', caindo ate a altura 'meio'.
        Vector2 Queda(Vector2 de, float meio, float desde);
    }

    // ---- O ponteiro (INF 110): a Duvida que sabe onde o professor esta ----
    namespace Ponteiro {
        /// Uma Duvida do gatilho em cada tanto e um ponteiro. Ele aponta para o ultimo alvo que o aluno acertou:
        /// o professor, ou, se foi um derrubavel, o seguinte (p++): o mais perto de onde aquele caiu, a ate
        /// kVizinho (px). Sem vizinho, o professor.
        constexpr int kCadaQuantas = 5;
        constexpr float kVizinho = 360.0f;
        /// De um quadro para o outro, o alvo dele e o derrubavel a ate tanto (px) de onde estava.
        constexpr float kMesmo = 45.0f;
        bool Aponta(int n);
        /// Ela vira ate tanto (graus por s) para o professor, sem perder a rapidez.
        constexpr float kGiro = 240.0f;
        /// A velocidade 'velocidade' virada para o rumo de 'ate' (do tiro ao professor), no maximo
        /// kGiro * 'dt' graus, com o mesmo comprimento. Sem rumo (ate zero), nao vira.
        Vector2 Virar(Vector2 velocidade, Vector2 ate, float dt);
    }

    // ---- O goto (INF 110): o salto para o rotulo a frente ----
    namespace Goto {
        /// A cada 8 s o goto fica armado; armado, salta quando o aluno anda e ha lugar.
        constexpr float kEspera = 8.0f;
        /// O salto: ate kAlcance (px) no rumo em que o aluno anda, de kPasso em kPasso, para o lugar
        /// mais longe sem perigo a menos de kLivre (px) da borda dele.
        constexpr float kAlcance = 110.0f;
        constexpr float kPasso = 22.0f;
        constexpr float kLivre = 28.0f;
        /// O rumo unitario da direcao 'direcao' (Kleene::Direcao: 1 a 8, a cada 45 graus; 0 parado).
        Vector2 Rumo(int direcao);
        /// O que machuca no caminho (um tiro ou o corpo do professor): o centro e o raio (px).
        struct Perigo {
            Vector2 centro;
            float raio = 0.0f;
        };
        /// Para onde o centro do aluno salta de 'de', andando no rumo 'rumo' (unitario), com os perigos
        /// em 'perigos', dentro de 'minimo' a 'maximo' (a borda e dentro). Sem lugar, nada.
        std::optional<Vector2> Destino(Vector2 de, Vector2 rumo, const std::vector<Perigo>& perigos, Vector2 minimo,
                                       Vector2 maximo);
        /// Se esta armado aos 't' s do relogio do poder, com o ultimo salto aos 'ultimo' (negativo:
        /// nenhum).
        bool Armado(float t, float ultimo);
        /// A barra: cheia e acesa armado; depois do salto, enchendo ate armar de novo.
        Recarga EmT(float t, float ultimo);
    }

    // ---- O breakpoint (INF 110): o tiro para, como num depurador ----
    namespace Breakpoint {
        /// O primeiro tiro que chega a ate kAlcance (px) do aluno para ali por kParada (s); um a cada
        /// kEntre (s), contados de quando o anterior parou.
        constexpr float kAlcance = 60.0f;
        constexpr float kParada = 1.5f;
        constexpr float kEntre = 2.0f;
        /// Se pode parar outro aos 't' s, com o ultimo parado aos 'ultimo' (negativo: nenhum).
        bool Pode(float t, float ultimo);
        /// A barra: acesa com o tiro parado, o que falta da parada; depois, enchendo ate poder.
        Recarga EmT(float t, float ultimo);
        /// O numero da linha do breakpoint, no rotulo: muda a cada vez, de 'vez' (0, 1, ...).
        int Linha(int vez);
    }

    // ---- O erro de compilacao (INF 110): com tres erros, o compilador desiste ----
    namespace ErroDeCompilacao {
        /// Cada projetil derrubado e um erro do professor, e cada kAcertos acertos nele, outro. Com kErros ele
        /// trava por kTrava (s) - nao anda nem atira -, e a proxima trava so vem kEntre (s) depois.
        constexpr int kErros = 3;
        constexpr int kAcertos = 15;
        constexpr float kTrava = 1.5f;
        constexpr float kEntre = 8.0f;
        class Compilador {
        public:
            void Acertou();
            void Derrubou();
            /// Mais 'dt' s. Devolve se o professor trava agora.
            bool Andar(float dt);
            [[nodiscard]] int Erros() const { return mErros; }
            /// Quanto falta para travar, de 0 a 1 (1: trava).
            [[nodiscard]] float Fracao() const;

        private:
            int mErros = 0;
            int mAcertos = 0;
            float mEspera = 0.0f;
        };
    }

    // ---- O acumulador (INF 110): cada Ponto Extra gasto na prova vale mais que o anterior ----
    namespace Acumulador {
        /// soma = soma + kPasso: o gasto paga os acertos da sobrecarga (PontoExtra::TirosNaSobrecarga) e mais
        /// estes - nenhum no primeiro, kPasso no segundo... ate kTeto, que e o dobro.
        constexpr int kPasso = 2;
        constexpr int kTeto = 12;
        /// Quantos acertos a mais vale o gasto 'n' da prova (0, 1, 2...).
        int AMais(int n);
        /// E limpa mais longe: ate onde vai a onda do gasto 'n' (px), de kOnda no primeiro a mais kPorGasto em
        /// cada um, enquanto a nota tambem cresce.
        constexpr float kOnda = 140.0f;
        constexpr float kPorGasto = 40.0f;
        float Onda(int n);
    }
}
