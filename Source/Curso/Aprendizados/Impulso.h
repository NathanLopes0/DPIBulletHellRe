//
// O impulso dos poderes de movimento: quando um deles pode impulsionar o aluno, o embalo que ele espera, e o
// raspao que carrega as Duvidas.
//

#pragma once

namespace Aprendizados {

    namespace Impulso {
        /// Se o poder de fator 'meu' pode impulsionar o aluno neste quadro (Player::Impulsionar nao soma
        /// dois impulsos): sem impulso valendo, ou com o impulso valendo sendo o dele - 'dele', ele o
        /// renovou no quadro anterior, e o fator valendo ainda e o seu. Dois poderes podem ter o mesmo
        /// fator (o indice e a analise amortizada, 1,5): por isso o dono, e nao so o fator.
        bool PodeRenovar(bool impulsionado, float fatorValendo, float meu, bool dele);

        /// O embalo: a mesma direcao segurada por tanto (s). Antes dele nenhum poder empurra o aluno, e o toque
        /// curto - acertar a mira, passar numa brecha - sai na velocidade de sempre: 60 px, nesse tempo.
        constexpr float kEmbalo = 0.2f;
        /// Solta por menos que isto (s), a direcao ainda e a mesma.
        constexpr float kSolta = 0.1f;
        class Embalo {
        public:
            /// Mais 'dt' s com o aluno indo em 'direcao' (Kleene::Direcao: 1 a 8, e 0 parado). A direcao vizinha,
            /// a 45 graus, segue o embalo; qualquer outra o recomeca.
            void Andar(float dt, int direcao);
            [[nodiscard]] bool Tem() const { return mDirecao != 0 && mSegura >= kEmbalo; }

        private:
            int mDirecao = 0;
            float mSegura = 0.0f;
            float mSolta = 0.0f;
        };

        /// Depois do salto de um poder (o goto, a migracao, a troca de contexto, a volta da fila), por tanto (s)
        /// o aluno ainda esta no impeto dele.
        constexpr float kDepoisDoSalto = 1.0f;

        /// O raspao no impeto carrega as proximas Duvidas do gatilho: kPorRaspao cada um, ate kCabem. A carregada
        /// vale kPeso acertos. Quem corre pode ser acertado como sempre: o risco e dele, e o premio tambem.
        constexpr int kPorRaspao = 2;
        constexpr int kCabem = 10;
        constexpr float kPeso = 2.0f;
        struct Carga {
            int duvidas = 0;
            /// Um raspao no impeto. Devolve se coube alguma.
            bool Raspou();
            /// Uma Duvida saiu: devolve se ela leva uma carga.
            bool Gastar();
        };
    }
}
