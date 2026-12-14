//
// As regras puras dos agravantes do semestre (requisitos-semestre.md, S7 e secao 5.4): a mecanica a mais
// das tres ultimas etapas, uma por materia, com tres niveis - mais coisa, mais rapido, mais vezes. O lado
// SDL esta em Scenes/Battle/Agravantes/.
//

#pragma once

#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "../../Motor/Math.h"

namespace Agravantes {

    /// Os agravantes que ja existem, um por materia.
    enum class Id { MapaDeCalor };

    /// O agravante da materia de codigo 'codigo' ("INF420"); sem um ainda, nada - a etapa vale so pelo
    /// nivel.
    std::optional<Id> DaMateria(const std::string& codigo);

    /// O nivel (1 a 3) dentro do que existe: abaixo de 1, 1; acima de 3, 3.
    int Nivel(int nivel);

    /// Parte dos tiros de cada agravante e derrubavel (o contorno vermelho): um em cada tanto.
    constexpr int kDerrubavelACada = 3;
    /// Se o tiro de numero 'n' (0, 1, 2...) de um agravante e derrubavel.
    bool Derrubavel(int n);

    // ---- O mapa de calor (INF 420, o Julio): o professor aprende onde o aluno fica ----
    namespace MapaDeCalor {
        /// O campo vira uma grade de kColunas por kLinhas, e cada celula guarda o calor: os segundos que
        /// o aluno passou nela, esquecidos aos poucos (a metade a cada kMeiaVida s).
        constexpr int kColunas = 8;
        constexpr int kLinhas = 6;
        constexpr float kMeiaVida = 8.0f;
        /// Antes de kAprende (s) de luta, o professor ainda nao aprendeu nada.
        constexpr float kAprende = 6.0f;
        /// A cada tanto (s), por nivel, ele enche a celula mais quente: kTiros tiros lentos caem do alto
        /// da coluna dela, espalhados na largura da celula, a kRapidez (px/s).
        float Periodo(int nivel);
        int Tiros(int nivel);
        float Rapidez(int nivel);

        class Mapa {
        public:
            Mapa();
            /// O aluno ficou 'dt' s na celula ('coluna', 'linha'); o calor de todas esquece um pouco.
            void Aquecer(int coluna, int linha, float dt);
            [[nodiscard]] float Calor(int coluna, int linha) const;
            /// A celula mais quente (coluna, linha); no empate, a primeira (de cima, da esquerda). Sem
            /// calor nenhum, nada.
            [[nodiscard]] std::optional<std::pair<int, int>> MaisQuente() const;

        private:
            std::vector<float> mCalor;
        };

        /// A celula de 'onde' no campo de 'minimo' a 'maximo' (coluna, linha), presa dentro da grade.
        std::pair<int, int> Celula(Vector2 onde, Vector2 minimo, Vector2 maximo);
    }
}
