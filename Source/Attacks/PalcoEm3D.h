//
// O que acontece na tela em perspectiva da Fase Final da prova final do semestre (INF 216).
//

#pragma once

#include <array>
#include <cstddef>
#include <vector>

#include "../Motor/Math.h"
#include "../Regras/Variacao.h"
#include "JogosDigitais.h"
#include "MotorDoJogo.h"

/// Quando o motor do jogo vira a camera (TruquesDoMotor.h), o campo ganha altura, e o que vem dele tambem:
///   - paredes de cubos (TruquesDoMotor::FileiraDeCubos), com dois cubos de ouro que as perguntas quebram;
///   - naves que chegam do horizonte em formacao, atiram e caem;
///   - torres que sobem do chao, avisam onde vao cair e tombam de um lado ao outro;
///   - cubos que caem do ceu, em cima da propria sombra, e se estilhacam;
///   - o cubo que todo motor poe na cena vazia, enorme, rolando atras de quem joga.
/// A luta continua no plano: o que machuca e sempre o pedaco de chao que o solido ocupa. Aqui ficam as contas e o roteiro;
/// quem poe em campo e o Ferreira (FerreiraPalco.cpp), e os solidos sao os de Interface/Malhas.h.
namespace PalcoEm3D {

    using JogosDigitais::Campo;
    using MotorDoJogo::Caixa;

    /// O gatilho do corpo das naves em fases-final.json: um colisor sem cara. O da parede e o dos tiros sao os de sempre.
    constexpr const char* kGatilhoDaNave = "nave";

    // ---- O roteiro ----

    enum class Coisa { Parede, Cunha, Helice, Roda, Torres, Queda, Rolo };
    struct Chamada {
        float quando;      ///< segundos desde que a tela comecou a tombar
        Coisa coisa;
        int qual;          ///< nas torres, o desenho delas (Derrubar); na queda, quantos cubos
    };
    /// Tudo a cada meio compasso da musica (Ferramentas/musicas/motor_do_jogo.py), e o que cai no chao cai em cima dele.
    constexpr float kMeioCompasso = 1.25f;
    constexpr std::array<Chamada, 16> kNoAto = {{{1.1f, Coisa::Parede, 0},
                                                 {2.35f, Coisa::Parede, 0},
                                                 {3.6f, Coisa::Parede, 0},
                                                 {4.85f, Coisa::Parede, 0},
                                                 {7.35f, Coisa::Cunha, 0},
                                                 {10.475f, Coisa::Helice, 0},
                                                 {14.85f, Coisa::Roda, 0},
                                                 {19.85f, Coisa::Torres, 0},
                                                 {21.1f, Coisa::Torres, 1},
                                                 {22.35f, Coisa::Torres, 2},
                                                 {23.6f, Coisa::Torres, 3},
                                                 {24.85f, Coisa::Torres, 4},
                                                 {26.1f, Coisa::Rolo, 0},
                                                 {27.35f, Coisa::Queda, 2},
                                                 {29.85f, Coisa::Queda, 3},
                                                 {31.75f, Coisa::Queda, 4}}};
    /// No laco, em que ela dura bem menos.
    constexpr std::array<Chamada, 5> kNoLaco = {{{1.25f, Coisa::Helice, 0},
                                                 {2.5f, Coisa::Torres, 0},
                                                 {3.75f, Coisa::Torres, 4},
                                                 {5.0f, Coisa::Torres, 2},
                                                 {5.625f, Coisa::Queda, 2}}};
    /// Quanto o chao corre para baixo (px/s): com as paredes, com elas; com as naves, muito; com as torres, nada.
    float VelocidadeDoChao(Coisa c);
    /// Do horizonte, o proprio motor tambem atira: um leque entre uma parede e a outra, e, com o resto, um anel. So com a
    /// roda, que ja enche o campo, nada.
    constexpr int kTirosEntreParedes = 7;
    constexpr float kLequeEntreParedes = 64.0f;
    constexpr float kVelocidadeDoLeque = 215.0f;
    constexpr int kFotonsDoAnel = 24;
    constexpr float kVelocidadeDoAnel = 145.0f;
    constexpr float kEntreAneisNoLaco = 2.0f * kMeioCompasso;

    // ---- Os cubos de ouro das paredes ----

    /// Os dois cubos vizinhos de 'cubos' (uma fileira, com o vao em 'vao') que as perguntas quebram: longe do vao, para
    /// abrirem outro caminho. Vazio, se nao couberem.
    std::vector<std::size_t> CubosDeOuro(Variacao::Sorteio& s, const std::vector<Vector2>& cubos, float vao);
    constexpr int kVidaDoCubo = 5;
    constexpr float kPremioDoCubo = 0.1f;

    // ---- As naves ----

    /// Cinco em cunha, que param, atiram e mergulham; oito em helice; seis numa roda, que se abre e vai embora.
    int QuantasNaves(Coisa f);
    float DuracaoDas(Coisa f);
    /// O meio da formacao: perto de quem joga, com ela inteira no campo.
    float EixoDas(Coisa f, float aluno, const Campo& c);
    /// Onde esta a nave 'k', 's' segundos depois de a formacao ser chamada: antes de entrar e depois de sair, fora do campo.
    Vector2 OndeANave(Coisa f, int k, float s, float eixo, const Campo& c);
    /// O meio da roda; nas outras, o alto do eixo.
    Vector2 MeioDasNaves(Coisa f, float s, float eixo, const Campo& c);
    constexpr float kRaioDaNave = 28.0f;         ///< o que as perguntas acertam
    constexpr float kTamanhoDaNave = 36.0f;
    constexpr float kAlturaDaNave = 26.0f;
    constexpr int kVidaDaNave = 4;
    constexpr float kPremioDaNave = 0.15f;
    /// Cada formacao atira do jeito dela, de tanto em tanto tempo (EntreTirosDas), e so as que ainda voam: na cunha, todas
    /// de uma vez, em quem joga; na helice, uma por vez, sorteada; na roda, todas para fora, e os tiros saem em espiral.
    /// Abaixo de kNaveAtiraAte da altura do campo, ja em cima de quem joga, nenhuma.
    float EntreTirosDas(Coisa f);
    constexpr float kPrimeiroTiroDasNaves = kMeioCompasso;
    constexpr float kTiroDaNave = 250.0f;
    constexpr float kTiroDaRoda = 185.0f;
    constexpr float kNaveAtiraAte = 0.60f;
    /// Para onde atira a que esta em 'onde': em quem joga, em 'aluno', ou para fora do meio 'meio' da roda.
    Vector2 TiroDaNave(Coisa f, Vector2 onde, Vector2 meio, Vector2 aluno);

    // ---- As torres ----

    struct Torre {
        Vector2 pe;
        Vector2 rumo;         ///< para que lado ela tomba
        float altura = 0.0f;
        float atraso = 0.0f;
    };
    constexpr float kMeiaTorre = 36.0f;
    constexpr float kEntreTorres = 170.0f;       ///< entre as duas que caem de lado
    constexpr float kEntreColunasDeTorres = 230.0f;
    constexpr float kEntreDominos = 0.16f;
    /// As torres da chamada 'qual' (0 a 4), com quem joga em 'aluno'; uma delas sempre cai nele:
    ///   0 e 3: uma de cada lado, a do lado dele na linha dele, e a outra mais para cima (0) ou mais para baixo (3);
    ///   1:     tres do fundo para a frente, a do meio em cima dele;
    ///   2:     uma do fundo e uma do lado, em cruz;
    ///   4:     o domino, do fundo para a frente, uma depois da outra pelo campo inteiro.
    std::vector<Torre> Derrubar(int qual, Vector2 aluno, const Campo& c);
    /// O chao em que ela cai, do pe ate a ponta: o aviso, e depois o que machuca.
    Caixa ChaoDa(const Torre& t);
    /// Onde esta o pe dela, tombada 'graus': ele escorrega para tras, e deitada ela ocupa ChaoDa inteiro.
    Vector2 PeDaTorre(const Torre& t, float graus);
    /// Ela sobe e avisa, tomba, fica deitada e afunda. Cai no chao kMeioCompasso depois de chamada, e so machuca deitada.
    constexpr float kSobeATorre = 0.35f;
    constexpr float kAvisaATorre = 0.875f;
    constexpr float kTombaATorre = 0.375f;
    constexpr float kFicaDeitada = 0.6f;
    constexpr float kAfunda = 0.35f;
    float GrausDaTorre(float s);
    float QuantoDaTorre(float s);
    bool TorreMachuca(float s);
    bool TorreAcabou(float s);

    // ---- Os cubos que caem ----

    constexpr float kMeiaQueda = 42.0f;
    constexpr float kDeQueAltura = 1000.0f;
    constexpr float kCaiEm = kMeioCompasso;      ///< a sombra cresce desde a chamada, e ele chega nela aqui
    constexpr float kQuedaLivre = 0.6f;
    constexpr float kFicaNoChao = 0.8f;
    constexpr float kEntreQuedas = 190.0f;
    constexpr int kEstilhacos = 8;
    constexpr float kVelocidadeDoEstilhaco = 165.0f;
    /// 'quantos' lugares: o primeiro em cima de quem joga, os outros a pelo menos kEntreQuedas um do outro.
    std::vector<Vector2> OndeCaem(Variacao::Sorteio& s, int quantos, Vector2 aluno, const Campo& c);
    float AlturaDaQueda(float s);
    bool QuedaMachuca(float s);
    bool QuedaAcabou(float s);

    // ---- O cubo que rola ----

    constexpr float kMeioRolo = 62.0f;
    constexpr float kPassoDoRolo = kMeioCompasso / 2.0f;
    constexpr float kRola = 0.45f;               ///< e o resto do passo ele fica parado
    constexpr float kVidaDoRolo = 40.0f;
    /// Quebrado, vem outro - Cubo (1), Cubo (2) -, kOutroRolo depois, se ainda houver tempo de ele chegar a quem joga.
    constexpr float kOutroRolo = 0.7f;
    constexpr float kRoloCabe = 3.4f;
    constexpr float kPremioDoRolo = 1.5f;
    constexpr int kLadosSeguidos = 2;
    struct Rolo {
        Vector2 centro;                          ///< de onde ele sai neste passo
        Vector2 rumo{0.0f, 1.0f};
        int lados = 0;                           ///< quantos passos seguidos foram para o lado
    };
    Rolo RoloNovo(float x, const Campo& c);
    /// O passo acabou: ele esta na casa seguinte, e escolhe o rumo do proximo - para o lado de quem joga, no maximo
    /// kLadosSeguidos vezes, e para baixo. Nunca volta, e nunca sai pelos lados.
    void Rolar(Rolo& r, Vector2 aluno, const Campo& c);
    /// Quantos graus ele ja virou, e onde esta o meio dele, 'ha' segundos depois de o passo comecar.
    float GrausDoRolo(float ha);
    Vector2 OndeORolo(const Rolo& r, float ha);
    bool RoloSaiu(const Rolo& r, const Campo& c);
}
