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
///     depois, coladas em fila, marcham -, e cada uma faz uma coisa com o que ele aprendeu (CopiasDaFinal.h);
///   - atualizar(dt): ele instancia os professores das provas deste semestre, um atras do outro, e cada um sobrescreve a
///     funcao: dali em diante quem poe os blocos na grade sao eles, cada um como na materia dele (AulasDaFinal.h). E no
///     segundo pico o dt e negativo: tudo volta;
///   - desenhar(): a camera vira perspectiva, e a tela tomba e ganha altura: cubos, naves e torres (PalcoEm3D.h);
///     depois ele pega o jogo nas maos e o inclina, e tudo o que esta dentro cai para o lado de baixo;
///   - while (jogando): tudo isso, e no fim a variavel que o laco le fica ao alcance de quem joga.
/// Aqui ficam as contas e os tempos; quem poe em campo e o Ferreira (FerreiraCopias.cpp, FerreiraProfessores.cpp e
/// FerreiraTruques.cpp).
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
    /// andam em duas linhas, de lado, um passo por vez, descem na borda e viram. A de baixo e o espelho da de cima:
    /// quando uma vai a outra volta, e o campo nunca fica tapado.
    constexpr float kMontaAFila = 24.8f;
    constexpr float kEntreColas = 0.07f;
    constexpr int kColunasDaFila = 6;
    constexpr int kLinhasDaFila = 2;
    constexpr int kNaFila = kColunasDaFila * kLinhasDaFila;
    constexpr float kEntreColunas = 96.0f;
    constexpr float kEntreLinhas = 84.0f;
    constexpr float kPassoDaFila = 32.0f;
    constexpr float kDesceDaFila = 30.0f;
    constexpr float kAltoDaFila = 300.0f;
    constexpr int kVidaNaFila = 6;
    constexpr float kPremioDaCopia = 0.15f;      ///< o que se ganha por apagar uma (Battle::Conquistar)
    constexpr float kEntreTirosDaFila = 0.36f;
    constexpr float kTiroDaFila = 290.0f;
    /// Quem apaga a fila inteira ganha outra, kOutraFilaEm depois - se ainda faltarem kFilaCabe para o fim do ato.
    constexpr float kOutraFilaEm = 1.0f;
    constexpr float kFilaCabe = 6.0f;
    bool CabeOutraFila(float te, float acaba);
    struct Fila {
        Vector2 canto;                          ///< onde esta (ou estaria) a primeira copia da linha de cima
        float meio = 0.0f;                      ///< o x em que a linha de baixo se espelha
        float sentido = 1.0f;                   ///< para onde vai a de cima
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
    /// Quem pergunta: uma, sorteada entre as que nao tem outra embaixo; -1 sem ninguem.
    int QuemAtiraNaFila(const Fila& f, Variacao::Sorteio& s);

    // ---- Os professores ----

    /// As 'quantos' provas de menor nota entre 'notas', da menos para a mais dificil; no empate, a que veio depois. No ato
    /// vem as do semestre inteiro, nessa ordem, e de novo do comeco; o laco comeca na kComecamNoLaco-esima.
    std::vector<int> QuemVolta(const std::vector<float>& notas, int quantos);
    constexpr int kQuantosVoltam = 8;
    constexpr int kComecamNoLaco = 4;
    /// O que ele faz em campo - a aula - esta em AulasDaFinal.h.
    constexpr float kRaioDoConvidado = 46.0f;   ///< o que as perguntas acertam
    constexpr float kEscalaDoCorpoDele = 2.4f;  ///< o corpo que machuca, em vezes o colisor sem cara
    constexpr float kEntraOProfessor = 0.9f;    ///< arrastado pelo mouse; ate la, nem ataca nem apanha
    constexpr float kEntraNoLaco = 0.55f;       ///< e no laco, em que cada funcao dura bem menos
    constexpr float kPremioDoConvidado = 1.5f;
    /// Quantas casas o pico 'pico' (0, 1, 2) faz tudo pular de uma vez: no do meio, para tras.
    int CasasNoPico(int pico);

    // ---- A perspectiva ----

    constexpr float kEscuroAte = 9.5f;       ///< ate aqui a tela esta por desenhar, como antes
    constexpr float kTombaEm = 10.0f;
    constexpr float kLevaParaTombar = 1.1f;
    constexpr float kDestombaEm = 44.0f;
    constexpr float kGrausDoTombo = 46.0f;
    /// Aos kCameraDesce, com as naves, a camera chega mais perto do chao: tudo cresce, e o horizonte desce para o meio da
    /// tela.
    constexpr float kCameraDesce = 17.35f;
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
    constexpr float kDesvioDoVao = 285.0f;
    float ProximoVao(Variacao::Sorteio& s, float anterior, const Campo& c);
    std::vector<Vector2> FileiraDeCubos(float vao, const Campo& c);

    // ---- Nas maos dele ----

    constexpr float kPegaEm = 45.0f;
    constexpr float kLevaParaPegar = 0.9f;
    constexpr float kAcabaDeCair = 60.0f;    ///< dai em diante nada mais nasce, nem ele clica
    constexpr float kDevolveEm = 60.4f;
    constexpr float kLevaParaDevolver = 0.8f;
    constexpr float kEscalaNasMaos = 0.62f;
    constexpr float kMolduraNasMaos = 26.0f;
    /// Quantos graus a tela esta girada em 'te' do ato: para um lado, para o outro, e a volta inteira.
    float GiroEm(float te);
    /// A tela inteira ('largura' x 'altura') nas maos dele, 'u' (0 a 1) do caminho, girada de 'gira' graus.
    TelaInclinada::Pose PoseNasMaos(float u, float gira, float largura, float altura);
    /// O que cai la dentro: nasce na beirada de cima de quem segura, e a gravidade a puxa para a de baixo.
    constexpr float kEntreGotas = 0.06f;
    constexpr float kGravidade = 620.0f;
    constexpr float kMaximaDaGota = 255.0f;
    constexpr float kEscorrega = 105.0f;     ///< quem joga tambem escorrega: px/s, com a tela de lado
    Vector2 NasceAGota(Variacao::Sorteio& s, float gira, const Campo& c);
    Vector2 CaindoPor(Vector2 v, float gira, float dt, float maxima = kMaximaDaGota);
    /// Para onde, e quanto, quem joga escorrega: nada com a tela direita.
    Vector2 Escorregao(float gira);
    /// E, no meio delas, as caixas que estavam soltas no jogo: maiores, mais lentas, e as perguntas as quebram.
    constexpr float kEntreCaixas = 0.8f;
    constexpr float kMaximaDaCaixa = 150.0f;
    constexpr float kEscalaDaCaixa = 1.9f;
    constexpr float kRaioDaCaixa = 30.0f;
    constexpr int kVidaDaCaixa = 5;
    constexpr float kPremioDaCaixa = 0.15f;
    /// E a mao do mouse solta a beirada e clica no meio do jogo: mira por kMiraOClique, longe de quem joga, e do clique sai
    /// um anel, que nao cai com o resto.
    constexpr float kPrimeiroClique = 2.5f;      ///< desde que ele pega a tela
    constexpr float kEntreCliques = 2.5f;
    constexpr float kMiraOClique = 0.85f;
    constexpr float kLongeDoClique = 240.0f;
    constexpr int kTirosDoClique = 20;
    constexpr float kVelocidadeDoClique = 155.0f;
    Vector2 OndeClica(Variacao::Sorteio& s, const std::vector<Vector2>& alunos, const Campo& c);
    /// O clique de 'em' sai antes de 'acaba'; o que nao sai, ele nem mira.
    bool CabeOClique(float em, float acaba);

    // ---- while (jogando) ----

    /// O que cada trecho do laco (MotorDoJogo::LacoEm) faz, em segundos desde o comeco dele, tudo na mesma grade da
    /// musica: kPassoNoLaco. Na primeira volta, a fila de copias, os professores e a perspectiva (PalcoEm3D::kNoLaco); na
    /// segunda, as copias atras de quem joga, os professores com um pico de dt, e a tela nas maos dele, a volta inteira.
    constexpr float kPassoNoLaco = 0.3125f;
    constexpr float kPrimeiroPassoNoLaco = 0.625f;
    constexpr float kPicoNoLaco = 3.4375f;
    constexpr float kTravaNoLaco = 0.9375f;
    /// Quando o mouse comeca cada selecao: com a fila, e com as copias.
    constexpr std::array<float, 3> kSelecoesComAFila = {2.5375f, 4.4125f, 6.2875f};
    constexpr std::array<float, 4> kSelecoesComAsCopias = {0.975f, 2.85f, 4.725f, 5.35f};
    constexpr int kCopiasNoLaco = 3;
    constexpr float kEntreCopiasNoLaco = 0.3125f;
    /// Quanto antes do fim do trecho a tela tombada comeca a voltar.
    constexpr float kVoltaATela = 1.25f;
    constexpr float kComecaAGirar = 0.9375f;
    constexpr float kParaDeGirar = 6.5625f;
    /// O giro da tela nas maos dele em 'ha' do trecho: a volta inteira.
    float GiroNoLaco(float ha);

    // ---- bool jogando ----

    /// Depois da ultima volta a variavel do laco fica no meio da tela, e cada pergunta estraga uma letra dela: quando se
    /// le "false", o laco acaba. Quem nao a quebra ate kMaisTardar ve o laco acabar do mesmo jeito.
    constexpr float kVidaDoJogando = 40.0f;
    constexpr float kMaisTardar = 54.1f;
    constexpr float kMeiaLarguraDoJogando = 300.0f;
    constexpr float kMeiaAlturaDoJogando = 40.0f;
    /// O valor dela depois de 'levou' (0 a 1) da vida.
    std::string ValorDoJogando(float levou);
}
