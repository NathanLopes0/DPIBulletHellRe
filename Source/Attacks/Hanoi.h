//
// A fase 1 do Arroyo: as Torres de Hanoi.
//

#pragma once

#include <array>
#include <string>
#include <vector>

#include "../Motor/Math.h"
#include "../Regras/Dificuldade.h"
#include "../Regras/Variacao.h"
#include "Fase.h"

/// Tres pinos no chao do campo e uma torre de discos, o maior embaixo. O professor resolve a torre
/// como se resolve em sala - T(n) = 2T(n - 1) + 1, 2^n - 1 lances -, mas e gente: de vez em quando
/// ele se distrai e faz um lance que nao estava no plano (o desvio), ou tenta por um disco maior
/// sobre um menor (o erro), que bate e volta pelo mesmo caminho. Depois de um desvio, o algoritmo
/// recalcula a partir de onde os discos estao: a torre nem sempre fica pronta nos 20 s, e cada luta
/// tem a sua sequencia.
///
/// O perigo sao os proprios discos: o disco no ar e uma fileira de contas grandes que machuca, e o
/// aluno desvia dele no caminho que faz de um pino ao outro. Os das pilhas, parados, nao machucam,
/// mas tapam o tiro de quem se esconde no pe da torre (Destrutivel::Para).
/// Nenhum disco mira o aluno nem atira: o caminho de cada lance e sorteado no plano (Forma) - rente
/// as pilhas, alto no campo, rente aos pes do professor ou num arco -, de modo que nenhum canto do
/// campo fica seguro: quem fica parado embaixo dele, atirando, e varrido. O caminho aparece desenhado
/// um pouco antes de o disco sair (Degrau::aviso), mesmo com o disco anterior ainda no ar.
namespace Hanoi {

    /// Os nomes que o codigo e os dados dividem. Um teste confere cada um.
    constexpr const char* kFase = "StateOne";
    constexpr const char* kGatilhoDaConta = "bloco";
    constexpr const char* kGatilhoDoPino = "rotulo";

    constexpr int kPinos = 3;

    /// As tres pilhas, cada uma do disco de baixo ao de cima. O disco 1 e o menor.
    using Torres = std::array<std::vector<int>, kPinos>;

    /// Os discos 'discos'..1 empilhados no pino 'pino'.
    Torres Inicio(int discos, int pino);

    /// O pino em que o disco 'disco' esta, ou -1.
    int PinoDo(const Torres& t, int disco);

    /// Os discos todos no pino 'destino'?
    bool Pronta(const Torres& t, int discos, int destino);

    /// O disco de cima do pino 'de' cabe no pino 'para' (vazio, ou com um maior em cima)?
    bool Cabe(const Torres& t, int de, int para);

    enum class Tipo {
        Certo,    ///< o lance do algoritmo
        Desvio,   ///< um lance que vale, mas nao e o do algoritmo
        Erro,     ///< um disco maior sobre um menor: bate e volta
    };

    /// O caminho do disco no ar.
    enum class Forma {
        Rasante,   ///< sobe so o bastante para passar por cima das pilhas
        Alta,      ///< sobe reto, atravessa o campo numa altura sorteada e desce reto
        Teto,      ///< sobe ate o teto e atravessa rente aos pes do professor: quem fica ali e varrido
        Arco,      ///< sobe ate a saida e faz uma parabola ate o outro pino, com o alto no meio
    };

    struct Lance {
        int disco = 0;
        int de = 0;
        int para = 0;
        Tipo tipo = Tipo::Certo;
        Forma forma = Forma::Rasante;
        float folga = 0.5f;       ///< de 0 a 1: quao alto dentro da forma (0 e o mais alto)
        int destino = 0;          ///< o pino para onde a torre ia quando o lance saiu
        bool completou = false;   ///< com este lance a torre ficou pronta
    };

    /// O lance do algoritmo a partir de qualquer arrumacao valida: o maior disco fora do lugar vai para
    /// o destino, e os menores que estao no caminho vao antes para o pino que sobra. E o lance otimo.
    Lance Proximo(const Torres& t, int discos, int destino);

    /// Quantos lances o algoritmo ainda faz ate a torre ficar pronta em 'destino'.
    int Faltam(const Torres& t, int discos, int destino);

    /// 2^n - 1.
    constexpr int Minimo(int discos) { return (1 << discos) - 1; }

    /// Faz o lance. O erro nao muda nada: o disco volta para onde estava.
    void Aplicar(Torres& t, const Lance& l);

    /// O plano de uma luta: os discos comecam num pino da ponta (A ou C - o aluno nasce no meio do
    /// campo, em cima do B), e cada lance tem 'chanceDeErro' de sair torto - metade desvio, metade
    /// erro -, menos os kSemErro primeiros (o conceito primeiro) e o lance logo depois de um torto.
    /// Quando a torre fica pronta, o destino seguinte e sorteado. Cada lance sorteia o seu caminho: o
    /// teto, o alto e o arco, que varrem o campo, quase sempre; o rente, de vez em quando. O professor
    /// fica em cima do pino de destino: dos lances que passam por ele (de ou para esse pino, ou por
    /// cima dele), nunca mais de kForaDoTeto seguidos ficam longe do teto.
    struct Plano {
        int discos = 0;
        int origem = 0;
        std::vector<Lance> lances;
    };
    constexpr int kSemErro = 2;
    constexpr float kChanceDoTeto = 0.35f;
    constexpr float kChanceDaAlta = 0.25f;
    constexpr float kChanceDoArco = 0.3f;
    constexpr int kForaDoTeto = 2;
    Plano Planejar(Variacao::Sorteio& s, int discos, float chanceDeErro, int lances);

    /// "A", "B" ou "C".
    std::string NomeDoPino(int pino);

    // ---- O palco ----

    constexpr float kLarguraDaConta = 36.0f;
    constexpr float kAlturaDoDisco = 36.0f;
    /// Metade da altura do corpo da conta (gerar_arroyo.py: as linhas 3 a 32 do quadro de 36).
    constexpr float kMeiaAlturaDoCorpo = 15.0f;

    /// Quantas contas o disco tem: 2 * disco + 1.
    constexpr int Contas(int disco) { return 2 * disco + 1; }

    /// Metade da largura do disco, de ponta a ponta.
    constexpr float MeiaLargura(int disco) { return static_cast<float>(Contas(disco)) * kLarguraDaConta / 2.0f; }

    /// O x do pino, com os tres espalhados na largura do campo.
    float XDoPino(int pino, float esquerda, float largura);

    /// O y do centro do disco na altura 'altura' da pilha (0 e o de baixo).
    float YNaAltura(int altura, float base);

    /// O x da conta 'j' (0 a Contas - 1) do disco centrado em 'cx'.
    float XDaConta(int j, int disco, float cx);

    /// Onde a torre fica no campo: os pinos no chao, a base (o y de baixo das pilhas) e o teto (o mais
    /// alto que um caminho sobe: logo abaixo do professor, que fica no alto do campo, em cima de um
    /// pino - Arroyo::AlturaDoProfessor, 62 px, com o colisor de raio 58).
    struct Palco {
        float esquerda = 0.0f;
        float largura = 0.0f;
        float base = 0.0f;
        float teto = 0.0f;
        int discos = 0;
    };
    constexpr float kChao = 30.0f;            ///< da base ao fundo do campo: o nome do pino fica ai
    constexpr float kTeto = 140.0f;           ///< do alto do campo ao teto: o disco passa rente aos pes dele
    Palco PalcoDo(float x, float y, float largura, float altura, int discos);

    /// O y por onde passa o caminho rente: um pouco acima de uma torre inteira.
    constexpr float kFolgaDaSaida = 24.0f;
    float Saida(const Palco& p);

    /// O caminho do centro do disco, do lugar dele na pilha de 'de' ao lugar no topo de 'para' (no
    /// erro, o topo do menor em que ele bate), com as quinas arredondadas.
    using Rota = std::vector<Vector2>;
    constexpr float kSubidaRasante = 60.0f;   ///< o rente sobe ate isso acima da saida
    constexpr float kAltaMinima = 150.0f;     ///< o alto e o arco passam pelo menos isso acima da saida
    constexpr int kPassosDoArco = 16;         ///< os pontos da parabola
    constexpr float kRaioDaQuina = 26.0f;
    Rota Tracar(const Torres& t, const Lance& l, const Palco& p);

    /// As rotas de todos os lances do plano, cada uma com as torres de quando ela sai.
    std::vector<Rota> Rotas(const Plano& plano, const Palco& p);

    float Comprimento(const Rota& r);

    /// O ponto a 'u' (0 a 1) do comprimento da rota.
    Vector2 NaRota(const Rota& r, float u);

    // ---- O tempo ----

    /// O que o Dificil muda.
    struct Degrau {
        int discos = 3;
        float chanceDeErro = 0.16f;
        float porLance = 0.2f;        ///< segundos que todo lance leva, alem do caminho
        float velocidade = 1500.0f;   ///< px/s do caminho: o longo e mais rapido, mas nao muito mais demorado
        float aviso = 0.6f;           ///< segundos que o caminho aparece antes de o disco sair
        float pausa = 0.2f;           ///< segundos entre um disco pousar e o seguinte sair
    };
    Degrau DegrauDo(Dificuldade::Nivel n);

    /// Quanto o disco leva para ir da ponta da rota a outra.
    float Ida(const Rota& r, const Degrau& d);

    /// Quanto o lance dura no ar. O erro vai, bate, para um instante e volta pelo mesmo caminho, mais
    /// depressa (kVolta vezes).
    constexpr float kPausaDaBatida = 0.2f;
    constexpr float kVolta = 1.5f;
    float Duracao(const Lance& l, float ida);

    /// Onde o disco esta na rota (0 a 1) 'decorrido' segundos depois de sair.
    float Avanco(const Lance& l, float decorrido, float ida);

    /// A pausa de quando a torre fica pronta, e a do primeiro lance.
    constexpr float kTorrePronta = 0.9f;
    constexpr float kPrimeiroLance = 1.0f;

    /// Quando cada lance sai, em segundos desde o comeco da fase. Entre um pouso e a saida seguinte vai
    /// a pausa; o aviso do caminho seguinte comeca antes, com o disco anterior ainda no ar.
    std::vector<float> Inicios(const Plano& p, const std::vector<Rota>& rotas, const Degrau& d);
}
