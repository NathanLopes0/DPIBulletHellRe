//
// As regras puras dos poderes da INF 340 (o Luizinho): a avaliacao preguicosa, o duck typing, o
// try/catch, o coletor de lixo, o escopo, a sobrecarga de operador e o gerador. O lado SDL de cada um esta em
// Scenes/Battle/PoderesDoAluno/, e a previa da carta em Previas/INF340.cpp.
//

#pragma once

#include <array>
#include <cstddef>
#include <vector>

#include "../../../Motor/Math.h"
#include "../Ritmo.h"

namespace Aprendizados {

    // ---- A avaliacao preguicosa (INF 340, o Luizinho): a Duvida que so e avaliada quando precisa ----
    namespace Preguicosa {
        /// Uma Duvida do gatilho em cada tanto nao e avaliada: fica parada onde saiu, como um thunk.
        constexpr int kCadaQuantas = 4;
        bool Adia(int n);
        /// Cabem tantos thunks no campo: o que chega a mais forca o mais velho.
        constexpr int kNoCampo = 4;
        /// Quantos thunks sao forcados para caber 'novos' com 'noCampo' ja esperando: os mais velhos.
        int Forcados(int noCampo, int novos);
        /// O professor, com o centro em 'x' e o raio 'raio' (px), passa em cima do thunk em 'xDoThunk': a
        /// coluna dele cruza a do thunk.
        bool PassaEmCima(float xDoThunk, float x, float raio);
        /// O thunk so e forcado quando o professor chega na coluna dele: o que nasce com o professor em
        /// cima espera ele sair e voltar. 'saiu' diz se o professor ja esteve fora da coluna desde que o
        /// thunk nasceu, e 'emCima' se esta nela agora.
        bool Forca(bool saiu, bool emCima);
        /// Forcado, ele solta tantas Duvidas para o alto, em leque, tanto (graus) entre uma e a outra.
        constexpr int kRajada = 3;
        constexpr float kEntreAsDaRajada = 10.0f;
        /// O rumo da Duvida 'k' (0 a kRajada - 1) da rajada: para cima, da esquerda para a direita.
        Vector2 Rumo(int k);
        /// A alocacao preguicosa solta todas de uma vez, e cada uma persegue um destrutivel: o indice em 'alvos'
        /// do mais perto da Duvida que outra antes dela ainda nao pegou; -1, no professor, quando nao sobra
        /// nenhum. Uma por alvo: as que saem do mesmo lugar iriam todas no mesmo.
        std::vector<int> Repartir(const std::vector<Vector2>& duvidas, const std::vector<Vector2>& alvos);
    }

    // ---- O duck typing (INF 340): se passa rente como um pato, e um pato ----
    namespace DuckTyping {
        /// Cada raspao confere um metodo do tipo Pato; com os tres, os kPatos tiros mais perto do aluno, a ate
        /// kAlcance (px), sao patos: voam para o professor, a kRapidez (px/s), e cada um vale uma Duvida.
        constexpr int kRaspoes = 3;
        constexpr int kPatos = 4;
        constexpr float kAlcance = 150.0f;
        constexpr float kRapidez = 620.0f;
        /// O metodo que o raspao de numero 'n' (1, 2, 3) confere.
        const char* Metodo(int n);
    }

    // ---- O try/catch (INF 340): o bloco em volta do aluno captura um acerto ----
    namespace TryCatch {
        /// A cada 15 s, por 3 s, o bloco try fica aberto; captura um acerto so, e fecha.
        constexpr Ritmo kRitmo{7.5f, 15.0f, 3.0f};
        /// O finally: tantas Duvidas em leque, tanto (graus) entre uma e a outra, em volta do alto.
        constexpr int kDuvidas = 5;
        constexpr float kEntreAsDoLeque = 20.0f;
        /// O rumo da Duvida 'k' (0 a kDuvidas - 1) do leque: para cima, da esquerda para a direita.
        Vector2 Rumo(int k);
        /// Capturado, o aluno fica protegido por tanto (s): o tiro que encostou nao acerta de novo.
        constexpr float kProtecao = 0.6f;
    }

    // ---- O coletor de lixo (INF 340): mark and sweep nos tiros do professor ----
    namespace ColetorDeLixo {
        /// A cada 10 s o coletor passa; a vez e a varredura atravessando o campo, da esquerda para a
        /// direita.
        constexpr Ritmo kRitmo{5.0f, 10.0f, 0.8f};
        /// O mark: os indices, em 'idades' (s no ar de cada tiro), do terco mais velho - arredondado para
        /// cima -, do mais velho ao mais novo; no empate, o de indice menor antes.
        std::vector<std::size_t> Marcados(const std::vector<float>& idades);
    }

    // ---- O escopo (INF 340): o tiro que nasce no bloco do professor morre ao sair dele ----
    namespace Escopo {
        /// A cada 12 s, por 3 s, o bloco { } se abre em volta do professor.
        constexpr Ritmo kRitmo{6.0f, 12.0f, 3.0f};
        /// O bloco: tanto de largura e de altura (px), com o professor no meio.
        constexpr float kLargura = 240.0f;
        constexpr float kAltura = 170.0f;
        /// Se 'ponto' esta dentro do bloco do professor em 'centro' (a borda e dentro).
        bool Dentro(Vector2 centro, Vector2 ponto);
    }

    // ---- A sobrecarga de operador (INF 340): na sobrecarga do Ponto Extra, o tiro ganha outro significado ----
    namespace Sobrecarga {
        /// Por kDuracao s depois de gastar, o aluno atira - a sobrecarga de sempre travaria o tiro na metade
        /// deles (PontoExtra::kSobrecarga) -, e cada Duvida sai com mais uma de cada lado, a kGraus dela.
        /// Enquanto o leque dura, os acertos nao contam para a proxima estrela (Estrelas::Conta::Gastou).
        constexpr float kDuracao = 3.0f;
        constexpr float kGraus = 14.0f;
        /// Os rumos das duas a mais de uma Duvida que sai no rumo 'rumo'.
        std::array<Vector2, 2> Leque(Vector2 rumo);
    }

    // ---- O gerador (INF 340): a funcao que devolve um valor por vez, e lembra onde parou ----
    namespace Gerador {
        /// yield a cada kEntre s com o foco segurado: a sequencia de Fibonacci em Duvidas a mais, abertas em
        /// leque no professor. Depois de kTermos ela recomeca; solto o foco, ele lembra onde parou.
        constexpr float kEntre = 1.0f;
        constexpr int kTermos = 6;
        /// O termo 'n' (0, 1, 2...): 1, 1, 2, 3, 5, 8, e de novo.
        int Termo(int n);
        /// O leque dele: os graus entre uma Duvida e outra.
        constexpr float kGraus = 5.0f;
        /// Puxado por uma conexao, list(g): a sequencia inteira, um termo a cada tanto (s).
        constexpr float kEntreTermos = 0.12f;
    }
}
