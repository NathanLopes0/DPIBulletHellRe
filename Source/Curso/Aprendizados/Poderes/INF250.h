//
// As regras puras dos poderes da INF 250 (o Ricardo): o pipeline, a predicao de desvio, o
// overclock, o ECC, o HLT e o DMA. O lado SDL de cada um esta em Scenes/Battle/PoderesDoAluno/, e a
// previa da carta em Previas/INF250.cpp.
//

#pragma once

#include "../../../Motor/Math.h"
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

    // ---- O overclock (INF 250, o Ricardo): o clock sobe sozinho e, em 8 GHz, arranca ----
    namespace Overclock {
        constexpr float kClockMinimo = 1.0f;
        constexpr float kClockMaximo = 8.0f;
        /// O clock leva kSubida s para ir de 1 a 8 GHz; a menos de kPerto px do professor, sobe kQuente vezes
        /// mais depressa. Em 8 GHz ele espera a primeira corrida do aluno - kCorrida s para o mesmo lado - e
        /// arranca, por kArranque s; depois, volta a 1. Levar tiro na subida corta pela metade o que subiu.
        constexpr float kSubida = 8.0f;
        constexpr float kPerto = 170.0f;
        constexpr float kQuente = 2.0f;
        constexpr float kCorrida = 0.25f;
        constexpr float kArranque = 1.5f;
        /// No arranque, quantas vezes a velocidade de sempre, depois de kEmbalo s para o mesmo lado.
        constexpr float kFator = 1.6f;
        constexpr float kEmbalo = 0.1f;
        /// No arranque, uma Duvida a mais em cada borda do clock: o tempo entre duas (s).
        constexpr float kEntreBordas = 0.125f;
        /// O ciclo: quanto da subida ja andou (s) e quanto falta do arranque (s).
        struct Ciclo {
            float subiu = 0.0f;
            float arranque = 0.0f;
            /// O clock agora (GHz): fica em 8 no arranque.
            [[nodiscard]] float Clock() const;
            [[nodiscard]] bool Arrancando() const { return arranque > 0.0f; }
            /// Mais 'dt' s. 'perto': do professor. 'corre': o aluno esta numa corrida, e nenhum outro impulso
            /// vale; sem isso, o clock espera em 8 GHz. Devolve se arrancou agora.
            bool Andar(float dt, bool perto, bool corre);
            /// Levou tiro. No arranque, nada muda: e com ele que o aluno sai dali.
            void Cair();
            /// A barra: enche com o clock; no arranque, acesa, esvaziando.
            [[nodiscard]] Recarga NaGrade() const;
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
}
