//
// O que o motor do jogo faz com o proprio jogo na Fase Final da prova final do semestre (INF 216).
//

#pragma once

#include <array>
#include <cstddef>
#include <string>
#include <vector>

#include "../Interface/TelaInclinada.h"
#include "../Motor/Math.h"
#include "../Regras/Variacao.h"
#include "JogosDigitais.h"
#include "MotorDoJogo.h"

/// Quem controla o motor nao precisa de tiro: ele mexe no que esta na tela. Cada funcao do laco (MotorDoJogo.h) tem um
/// truque que muda o que e o jogo por uns segundos:
///   - processarEntrada(): ele seleciona quem joga, copia e cola. As copias refazem o caminho dele com atraso - e
///     depois, coladas em fila, marcham e atiram;
///   - atualizar(dt): a cada pico ele instancia um professor de uma prova deste semestre, que anda na grade como uma
///     peca de xadrez. E no segundo pico o dt e negativo: tudo volta;
///   - desenhar(): a camera vira perspectiva, e a tela tomba e ganha cubos; depois ele pega o jogo nas maos e o
///     inclina, e tudo o que esta dentro cai para o lado de baixo;
///   - while (jogando): tudo isso, e no fim a variavel que o laco le fica ao alcance de quem joga.
/// Aqui ficam as contas e os tempos; quem poe em campo e o Ferreira (FerreiraTruques.cpp).
namespace TruquesDoMotor {

    using JogosDigitais::Campo;

    /// Os gatilhos dos corpos que machucam, em fases-final.json: a copia, o professor instanciado e o cubo.
    constexpr const char* kGatilhoDaCopia = "copia";
    constexpr const char* kGatilhoDoProfessor = "professor";
    constexpr const char* kGatilhoDoCubo = "cubo";

    // ---- As copias ----

    /// O mouse arrasta a selecao ate quem joga, por kPegaACopia, e "Ctrl+C": nao machuca.
    constexpr float kCopiaEm = 9.6f;
    constexpr float kPegaACopia = 0.9f;
    /// Cada "Ctrl+V" solta uma copia, que refaz o caminho dele 'atraso' segundos atras. Ate kMaterializa ela e so um
    /// contorno; dai em diante, encostar nela machuca.
    struct Colada {
        float quando;
        float atraso;
    };
    constexpr std::array<Colada, 5> kColadas = {{{11.0f, 0.85f}, {11.35f, 1.45f}, {11.7f, 2.05f}, {18.6f, 2.65f}, {18.95f, 3.25f}}};
    constexpr float kMaterializa = 0.7f;
    constexpr float kApagaAsCopias = 24.4f;

    /// "Ctrl+V" sem parar: uma copia a cada kEntreColas, que tambem so machuca depois de kMaterializa. Prontas, elas
    /// andam em fila: de lado, um passo por vez, descem na borda e viram.
    constexpr float kMontaAFila = 24.8f;
    constexpr float kEntreColas = 0.07f;
    constexpr int kColunasDaFila = 6;
    constexpr int kLinhasDaFila = 2;
    constexpr int kNaFila = kColunasDaFila * kLinhasDaFila;
    constexpr float kEntreColunas = 96.0f;
    constexpr float kEntreLinhas = 76.0f;
    constexpr float kPassoDaFila = 32.0f;
    constexpr float kDesceDaFila = 30.0f;
    constexpr float kAltoDaFila = 300.0f;
    constexpr int kVidaNaFila = 6;
    constexpr float kPremioDaCopia = 0.15f;      ///< o que se ganha por apagar uma (Battle::Conquistar)
    constexpr float kEntreTirosDaFila = 0.28f;
    constexpr float kTiroDaFila = 290.0f;
    struct Fila {
        Vector2 canto;                          ///< onde esta (ou estaria) a copia do alto a esquerda
        float sentido = 1.0f;
        std::array<int, kNaFila> vidas{};       ///< a de cada uma, linha a linha; zero, nao esta mais la
    };
    Fila FilaNova(const Campo& c, float sentido, int vida = kVidaNaFila);
    Vector2 OndeNaFila(const Fila& f, int k);
    int Restam(const Fila& f);
    /// Um passo: para o lado; ou, se a copia da ponta ja encosta na borda, para baixo e virando. Nunca passa de
    /// PisoDaFila.
    void Marchar(Fila& f, const Campo& c);
    float PisoDaFila(const Campo& c);
    /// De um passo ao outro: quanto menos restam, mais depressa.
    float EntrePassosDaFila(const Fila& f);
    /// Quem atira: a mais baixa de uma coluna sorteada entre as que ainda tem alguem; -1 sem ninguem.
    int QuemAtiraNaFila(const Fila& f, Variacao::Sorteio& s);

    // ---- Os professores ----

    /// As 'quantos' provas de menor nota entre 'notas', da menos para a mais dificil; no empate, a que veio depois.
    std::vector<int> QuemVolta(const std::vector<float>& notas, int quantos);
    /// Cada um anda e ataca na grade como uma peca de xadrez.
    enum class Peca { Torre, Bispo, Cavalo, Rei };
    constexpr std::array<Peca, 4> kPecas = {Peca::Torre, Peca::Bispo, Peca::Cavalo, Peca::Rei};
    const char* NomeDa(Peca p);
    constexpr float kVidaDoConvidado = 40.0f;
    constexpr float kRaioDoConvidado = 46.0f;   ///< o que as perguntas acertam
    constexpr float kEscalaDoCorpoDele = 2.4f;  ///< o corpo que machuca, em vezes o colisor sem cara
    constexpr float kEntraOProfessor = 0.9f;    ///< arrastado pelo mouse; ate la, nem ataca nem apanha
    constexpr float kPremioDoConvidado = 1.5f;
    /// A casa para onde a peca vai neste lance, atras do primeiro de 'alunos', dentro da area dela: o meio do campo,
    /// abaixo do motor e longe do rodape. Nunca mais perto de nenhum deles que kDistanciaDoConvidado casas.
    constexpr int kDistanciaDoConvidado = 4;
    using Casas = std::vector<MotorDoJogo::Casa>;
    MotorDoJogo::Casa LanceDa(Peca p, MotorDoJogo::Casa onde, const Casas& alunos, Variacao::Sorteio& s, const Campo& c);
    /// As casas em que ela pode ficar.
    bool NaAreaDela(MotorDoJogo::Casa k, const Campo& c);
    /// Onde ela entra: do lado do campo em que o primeiro de 'alunos' nao esta, longe de 'outras' que ja estejam la.
    MotorDoJogo::Casa EntradaDa(const Casas& alunos, const Casas& outras, const Campo& c);
    /// Se cabe uma peca em 'k' sem encostar em nenhuma de 'outras'.
    bool CabeEm(MotorDoJogo::Casa k, const Casas& outras);
    /// O que sai dela quando ataca: os rumos em que a peca anda.
    std::vector<MotorDoJogo::Andante> AtaqueDa(Peca p, MotorDoJogo::Casa onde);
    constexpr int kPassosEntreLances = 2;
    constexpr int kPassosEntreAtaques = 5;
    /// Quantas casas o pico 'pico' (0, 1, 2) faz tudo pular de uma vez: no do meio, para tras.
    int CasasNoPico(int pico);

    // ---- A perspectiva ----

    constexpr float kEscuroAte = 9.5f;       ///< ate aqui a tela esta por desenhar, como antes
    constexpr float kTombaEm = 10.0f;
    constexpr float kLevaParaTombar = 1.1f;
    constexpr float kDestombaEm = 24.0f;
    constexpr float kGrausDoTombo = 46.0f;
    /// Aos kCameraDesce a camera chega mais perto do chao: os cubos crescem, e o horizonte sobe para o meio da tela.
    constexpr float kCameraDesce = 17.0f;
    constexpr float kLevaParaDescer = 1.6f;
    constexpr float kGrausNoChao = 57.0f;
    /// Os graus do tombo em 'te' do ato 3.
    float TomboEm(float te);
    /// O campo tombado por 'u' (0 a 1) do caminho: o rodape fica no lugar, e o alto vai para longe.
    TelaInclinada::Pose PoseTombada(float u, const Campo& c, float graus = kGrausDoTombo);
    /// A parede de cubos: uma fileira que atravessa o campo, com um vao. O seguinte fica ao alcance de quem esta no
    /// anterior: ate kDesvioDoVao px.
    constexpr float kCubo = 48.0f;
    constexpr float kEscalaDoCubo = 2.0f;   ///< o quadro do passo, crescido ate encher o cubo
    constexpr float kAlturaDoCubo = 46.0f;
    constexpr float kVaoDosCubos = 156.0f;
    constexpr float kVelocidadeDosCubos = 235.0f;
    constexpr float kEntreCubos = 1.25f;
    constexpr float kDesvioDoVao = 285.0f;
    float ProximoVao(Variacao::Sorteio& s, float anterior, const Campo& c);
    std::vector<Vector2> FileiraDeCubos(float vao, const Campo& c);

    // ---- Nas maos dele ----

    constexpr float kPegaEm = 25.0f;
    constexpr float kLevaParaPegar = 0.9f;
    constexpr float kDevolveEm = 40.4f;
    constexpr float kLevaParaDevolver = 0.8f;
    constexpr float kEscalaNasMaos = 0.62f;
    constexpr float kMolduraNasMaos = 26.0f;
    /// Quantos graus a tela esta girada em 'te' do ato: para um lado, para o outro, e a volta inteira.
    float GiroEm(float te);
    /// A tela inteira ('largura' x 'altura') nas maos dele, 'u' (0 a 1) do caminho, girada de 'gira' graus.
    TelaInclinada::Pose PoseNasMaos(float u, float gira, float largura, float altura);
    /// O que cai la dentro: nasce na beirada de cima de quem segura, e a gravidade a puxa para a de baixo.
    constexpr float kEntreGotas = 0.085f;
    constexpr float kGravidade = 620.0f;
    constexpr float kMaximaDaGota = 245.0f;
    constexpr float kEscorrega = 105.0f;     ///< quem joga tambem escorrega: px/s, com a tela de lado
    Vector2 NasceAGota(Variacao::Sorteio& s, float gira, const Campo& c);
    Vector2 CaindoPor(Vector2 v, float gira, float dt);
    /// Para onde, e quanto, quem joga escorrega: nada com a tela direita.
    Vector2 Escorregao(float gira);

    // ---- bool jogando ----

    /// Depois da ultima volta a variavel do laco fica no meio da tela, e cada pergunta estraga uma letra dela: quando se
    /// le "false", o laco acaba. Quem nao a quebra ate kMaisTardar ve o laco acabar do mesmo jeito.
    constexpr float kVidaDoJogando = 40.0f;
    constexpr float kMaisTardar = 37.6f;
    constexpr float kMeiaLarguraDoJogando = 300.0f;
    constexpr float kMeiaAlturaDoJogando = 40.0f;
    /// O valor dela depois de 'levou' (0 a 1) da vida.
    std::string ValorDoJogando(float levou);
}
