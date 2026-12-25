//
// As regras puras dos poderes da INF 110 (o Andre): o return, o ponteiro, o malloc sem free, o breakpoint,
// o erro de compilacao, o acumulador e o while. O lado SDL de cada um esta em Scenes/Battle/PoderesDoAluno/,
// e a previa da carta em Previas/INF110.cpp.
//

#pragma once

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

    // ---- O malloc sem free (INF 110): a memoria do professor vaza, e ele vai ficando sem ela ----
    namespace Malloc {
        constexpr int kRaspoes = 4;
        /// Cada vazamento tira do professor um acerto a cada kEntre (s), por kDura (s). Cabem kCabem ao mesmo
        /// tempo; mais um recomeca o mais velho.
        constexpr float kEntre = 1.0f;
        constexpr float kDura = 8.0f;
        constexpr int kCabem = 4;
        class Memoria {
        public:
            void Vazar();
            /// Mais 'dt' s. Devolve quantos acertos sairam agora.
            int Andar(float dt);
            [[nodiscard]] int Abertos() const { return static_cast<int>(mAbertos.size()); }
            /// Quanto falta do mais novo (1 a 0); zero sem nenhum.
            [[nodiscard]] float Resta() const;

        private:
            /// Ha quanto tempo cada um vaza (s), do mais velho ao mais novo.
            std::vector<float> mAbertos;
        };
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

    // ---- O while (INF 110): enquanto o aluno segura o foco, o laco roda ----
    namespace While {
        /// A cada volta de kVolta (s) entra mais uma Duvida no laco, ate kMaximo; todas giram a kRaio (px) do
        /// aluno. Ao soltar o foco, break: elas vao no professor.
        constexpr float kVolta = 0.8f;
        constexpr int kMaximo = 4;
        constexpr float kRaio = 46.0f;
        /// Cada uma barra um tiro que encoste nela, e os dois somem: o raio dela (px).
        constexpr float kRaioDaDuvida = 14.0f;
        /// Onde esta a Duvida 'k' das 'n' do laco, com ele rodando ha 't' s, do centro do aluno: uma volta
        /// inteira a cada kVolta s, e a mesma distancia de uma a outra.
        Vector2 Lugar(int k, int n, float t);
        /// Se o tiro em 'tiro', de raio 'raio', encosta na Duvida em 'duvida'.
        bool Encosta(Vector2 duvida, Vector2 tiro, float raio);
    }
}
