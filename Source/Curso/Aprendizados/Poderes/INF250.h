//
// As regras puras dos poderes da INF 250 (o Ricardo): o pipeline, a predicao de desvio, o
// overclock, o ECC, o HLT, o DMA e o SIMD. O lado SDL de cada um esta em Scenes/Battle/PoderesDoAluno/, e
// a previa da carta em Previas/INF250.cpp.
//

#pragma once

#include "../../../Motor/Math.h"
#include "../Raspoes.h"
#include "../Ritmo.h"

namespace Aprendizados {

    // ---- O pipeline (INF 250, o Ricardo): os cinco estagios enchem, e as Duvidas saem mais rapido ----
    namespace Pipeline {
        constexpr int kEstagios = 5;
        /// "IF", "ID", "EX", "MEM", "WB".
        const char* Estagio(int k);
        /// Cheio, quantas vezes as Duvidas de sempre: uma a mais a cada kCadaQuantas.
        constexpr float kFator = 1.5f;
        constexpr int kCadaQuantas = 2;
        /// Sem Duvida por tanto tempo (s), uma bolha: um estagio esvazia.
        constexpr float kBolha = 0.3f;
        /// Os estagios depois de mais uma Duvida, com 'estagios' cheios.
        int Encher(int estagios);
        /// O pipeline na luta: os estagios cheios, as Duvidas desde que encheu (para a uma a mais a
        /// cada kCadaQuantas) e o tempo sem Duvida (s), para a bolha.
        struct Estado {
            int estagios = 0;
            int cheias = 0;
            float semDuvida = 0.0f;
        };
        /// Mais uma Duvida: enche um estagio. Se ela puxa uma a mais - com o pipeline cheio, uma a
        /// cada kCadaQuantas, e nao a que acabou de encher.
        bool Duvida(Estado& e);
        /// Um quadro de 'dt' s sem Duvida nova: passado kBolha sem nenhuma, a bolha esvazia um estagio,
        /// e a conta das que puxam recomeca.
        void SemDuvida(Estado& e, float dt);
        /// Levar tiro e um hazard: o pipeline esvazia todo (flush). Se havia estagio cheio.
        bool Hazard(Estado& e);
    }

    // ---- A predicao de desvio (INF 250): uma Duvida em cada quatro mira onde o professor vai estar ----
    namespace Predicao {
        /// Se a Duvida de numero 'n' (0, 1, 2...) preve: uma em cada quatro.
        bool Preve(int n);
        /// Onde a Duvida que sai de 'de' a 'rapidez' (px/s) encontra quem esta em 'alvo' andando a
        /// 'velocidade': o encontro, se ha; sem ele (o alvo mais rapido que ela, fugindo), 'alvo'.
        Vector2 Encontro(Vector2 de, Vector2 alvo, Vector2 velocidade, float rapidez);
        /// A velocidade do professor e a media de tantos segundos (s) de passos dele.
        constexpr float kMedia = 0.25f;
        /// Um passo maior que isto (px) num quadro e o professor sumindo e aparecendo, e nao andando.
        constexpr float kSalto = 40.0f;
        /// A media da velocidade (px/s), 'media' ate aqui, depois de mais um 'passo' (px) em 'dt' s: a
        /// de kMedia s de passos. O salto a recomeca do zero; sem tempo, nada muda.
        Vector2 Media(Vector2 media, Vector2 passo, float dt);
        /// O tracejado da predicao fica este tempo (s).
        constexpr float kVidaDaMira = 0.5f;
    }

    // ---- O overclock (INF 250, o Ricardo): cada raspao sobe o clock, e no maximo a prova fica lenta ----
    namespace Overclock {
        /// O clock (GHz): cada raspao o sobe kPorRaspao. Em kMaximo o aluno roda mais depressa que o professor: por
        /// kTurbo (s), ele e os tiros dele andam a kLento da rapidez. Depois o clock volta ao comeco, e so sobe de
        /// novo frio: o descanso conta do comeco do turbo.
        constexpr float kMinimo = 3.0f;
        constexpr float kMaximo = 8.0f;
        constexpr float kPorRaspao = 1.0f;
        constexpr float kTurbo = 2.5f;
        constexpr float kLento = 0.25f;
        /// Os tiros freiam por igual; o professor, aos pulsos do clock dele: de cada kCiclo (s), ele so anda e atira
        /// na parte kLento. Se ele seguisse na rapidez de sempre, os tiros do turbo sairiam uns em cima dos
        /// outros, e chegariam ao aluno num bloco so quando ele acabasse. A parte dele e um pouco mais que um quadro
        /// de 60 por segundo: em cada ciclo ele anda pelo menos um.
        constexpr float kCiclo = 0.07f;
        /// Se o professor anda aos 't' s de luta: o relogio e o da luta, para dois turbos (a dupla) darem os mesmos
        /// pulsos.
        bool ProfessorAnda(float t);
        class Clock {
        public:
            /// O combo da classe (o off-by-one): ele comeca um raspao adiante.
            void ComecarDeUm();
            /// Mais um raspao. Devolve se o turbo comecou agora; nele, o clock ja esta no maximo.
            bool Raspou();
            void Andar(float dt);
            /// Levou tiro: esquentou, e o clock perde metade do que subiu. No turbo, nada muda.
            void Esquentar();
            [[nodiscard]] float Ghz() const { return NoTurbo() ? kMaximo : mGhz; }
            [[nodiscard]] bool NoTurbo() const { return mTurbo > 0.0f; }
            /// Quanto falta do turbo (1 a 0).
            [[nodiscard]] float Resta() const { return mTurbo / kTurbo; }
            /// A barra: enche com o clock; do turbo ate esfriar, a do descanso.
            [[nodiscard]] Recarga NaGrade() const;

        private:
            float mComeca = kMinimo;
            float mGhz = kMinimo;
            float mTurbo = 0.0f;
            Raspoes::Descanso mDescanso;
        };
    }

    // ---- O ECC (INF 250): o codigo de correcao de erro desfaz um acerto ----
    namespace Ecc {
        /// Arma pela primeira vez aos tantos s de luta, e de novo tantos s depois de corrigir.
        constexpr float kPrimeiro = 6.0f;
        constexpr float kRecarga = 15.0f;
        /// Se esta armado aos 't' s, com a ultima correcao aos 'ultima' s (negativo: nenhuma).
        bool Armado(float t, float ultima);
        /// A barra aos 't' s: cheia armado; enchendo ate armar. 'corrigindo': o bit virando de volta.
        Recarga EmT(float t, float ultima);
        /// O bit que vira e e corrigido de volta, neste tempo (s).
        constexpr float kCorrigindo = 0.5f;
        /// A palavra em cima do aluno: os bits e a paridade.
        constexpr int kBits = 8;
    }

    // ---- O HLT (INF 250): o clock para, e o professor e os tiros dele congelam ----
    namespace Hlt {
        /// A cada 18 s, por 1,5 s.
        constexpr Ritmo kRitmo{10.0f, 18.0f, 1.5f};
        /// A onda do clock aparece este tempo (s) antes de parar.
        constexpr float kAntes = 0.6f;
    }

    // ---- O DMA (INF 250): a estrela vem sozinha ate o aluno, sem a CPU buscar ----
    namespace Dma {
        /// A rapidez da transferencia (px/s), e quanto ela vira por segundo (px/s por s): a estrela sai do pulo
        /// de quando nasce numa curva. A menos de kPerto px ela vai reto, e nao da voltas em torno dele.
        constexpr float kRapidez = 600.0f;
        constexpr float kVira = 2400.0f;
        constexpr float kPerto = 120.0f;
        /// A velocidade da estrela em 'onde', que vinha a 'velocidade', depois de 'dt' s indo para 'aluno'.
        Vector2 Transferir(Vector2 onde, Vector2 velocidade, Vector2 aluno, float dt);
        /// Gastar limpa o barramento: a faixa do aluno ao professor, kMeiaFaixa px para cada lado.
        constexpr float kMeiaFaixa = 70.0f;
        /// Se 'onde' esta nela.
        bool NoBarramento(Vector2 onde, Vector2 aluno, Vector2 professor);
    }

    // ---- O SIMD (INF 250): uma instrucao, varios dados ----
    namespace Simd {
        /// Com o foco segurado, cada Duvida do botao sai em kPistas de uma vez, lado a lado, a kEntrePistas
        /// (px) uma da outra. O lote, que no foco nao atira, enche tantas vezes mais depressa.
        constexpr int kPistas = 2;
        constexpr float kEntrePistas = 18.0f;
    }
}
