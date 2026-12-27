//
// A INF 216 do Lucas Ferreira: as sete provas que mexem nos sistemas do proprio jogo, e os creditos.
//

#pragma once

#include <array>
#include <cstddef>
#include <string>
#include <vector>

#include "../Motor/Math.h"
#include "../Regras/Dificuldade.h"
#include "../Regras/Plataforma.h"
#include "../Regras/Variacao.h"

/// A optativa secreta nao tem materia para ensinar: o professor de Projeto e Implementacao de Jogos
/// Digitais pega o jogo que o aluno ja conhece e mexe nele. Cada prova e um sistema, e cada uma e uma
/// fase inteira (um State), que abre com um glitch na tela:
///   1. a barra (HudHostil, StateOne): o professor reescreve a sua nota para 100 - e o primeiro acerto
///      da barra, que nao ha como evitar, a derruba para 15 -, e a barra da nota - a da HUD, de
///      verdade - sai do rodape e varre o campo, cheia ate a nota do aluno;
///   2. a camera (HudHostil, StateTwo): o manche move a camera, e nao o aluno - o caderno do fundo, os
///      tiros e o professor andam juntos; ele pausa o jogo para mexer nas opcoes dela, e o aluno
///      desfaz em parte pela pausa de verdade;
///   3. a fisica (Gravidade, StateThree): jogo de plataforma, e o professor escolhe para que lado a
///      gravidade puxa - cada lado com o seu desafio;
///   4. o fogo amigo (RegrasTrocadas, StateFour): o campo da a volta - o tiro do aluno que erra volta
///      por baixo, e a cobrinha atravessa as bordas;
///   5. o FPS (RegrasTrocadas, StateFive): o que foi feito sem deltaTime corre com o FPS;
///   6. o quick save (RegrasTrocadas, StateSix): o save que foge ou persegue, e o quick load;
///   7. os poderes (TresPoderes, StateSeven): o aluno escolhe um de tres, e o professor fica com os
///      outros;
///   e os creditos (Lancamento, a prova final): sobem e param, sem perigo, e cada letra acertada vale
///   um pouco.
/// Na prova final do semestre (requisitos-semestre.md, D21) as sete sao as mesmas, no degrau que cada uma da em
/// DegrauDaFinal e com uma peca a mais, a que ela anota; e depois dos creditos vem a Fase Final (MotorDoJogo.h).
/// Aqui ficam as contas; quem poe os tiros no campo e o Ferreira (Ferreira.cpp e um arquivo por prova).
namespace JogosDigitais {

    /// Quanto dura a fase de nome 'fase' (StateOne a StateSeven, e StateFinal).
    float DuracaoDa(const std::string& fase);
    /// O que cada acerto nele paga do ganho de sempre (Boss::FatorDoGanho): as sete provas dele somam
    /// quase o dobro do tempo das tres fases dos outros, e assim a nota anda no ritmo das outras
    /// materias.
    constexpr float kFatorDoGanho = 0.55f;
    /// O fator da fase de nome 'fase': o de cima, e na prova dos poderes so uma parte dele
    /// (TresPoderes::kFatorDoGanhoNosPoderes).
    float FatorDoGanhoDa(const std::string& fase);
    /// As provas regulares. O bonus de fase limpa de cada uma (Boss::FatorDaFaseLimpa) e uma parte do
    /// de sempre: as sete juntas pagam o das tres fases de um professor. Os creditos nao tem perigo, e
    /// nao pagam.
    constexpr int kProvas = 7;
    constexpr float kFatorDaFaseLimpa = 3.0f / static_cast<float>(kProvas);
    float FatorDaFaseLimpa(const std::string& fase);
    /// O glitch que abre cada prova: faixas da tela deslocadas, por este tempo.
    constexpr float kGlitch = 0.4f;

    /// O campo, sem SDL: o retangulo em que o aluno anda (Battle::GetPlayfieldBounds).
    struct Campo {
        float x = 0.0f;
        float y = 0.0f;
        float w = 0.0f;
        float h = 0.0f;
    };

    /// A etapa em 't' segundos de fase, para as duracoes 'd'.
    template <std::size_t N>
    int Etapa(const std::array<float, N>& d, const float t) {
        float fim = 0.0f;
        for (std::size_t k = 0; k < N; ++k) {
            fim += d[k];
            if (t < fim) return static_cast<int>(k);
        }
        return static_cast<int>(N) - 1;
    }

    /// Os segundos desde que a etapa de 't' comecou.
    template <std::size_t N>
    float NaEtapa(const std::array<float, N>& d, const float t) {
        float inicio = 0.0f;
        const int etapa = Etapa(d, t);
        for (int k = 0; k < etapa; ++k) inicio += d[static_cast<std::size_t>(k)];
        return t - inicio < 0.0f ? 0.0f : t - inicio;
    }

    /// O rumo de 'eu' ate 'alvo', de tamanho 1 (zero, se ja chegou).
    Vector2 Rumo(Vector2 eu, Vector2 alvo);
    /// Para onde foge quem esta em 'eu' de quem esta em 'de', sem sair de 'c' ('margem' das bordas):
    /// para longe; na parede, escorrega por ela; encurralado num canto, sai pela parede em que o
    /// perseguidor esta mais longe - e passa por ele, se ele nao fechar o caminho. Tamanho 1.
    Vector2 Fugir(Vector2 eu, Vector2 de, const Campo& c, float margem);
    /// 'p' preso dentro de 'c', a 'mx' das bordas dos lados e a 'my' das de cima e de baixo.
    Vector2 Prender(Vector2 p, const Campo& c, float mx, float my);
}

// ---- Provas 1 e 2: a interface (a barra e a camera) ----

namespace HudHostil {

    /// Os nomes que o codigo e os dados dividem. Um teste confere cada um.
    constexpr const char* kFase = "StateOne";
    constexpr std::array<const char*, 3> kEtapas = {"Abertura", "BarraSobe", "BarraJoga"};
    constexpr std::array<float, 3> kDuracoes = {4.5f, 11.0f, 11.0f};
    constexpr float kDuracaoDaFase = 26.5f;
    constexpr int kEtapaDaAbertura = 0;
    constexpr int kEtapaDaBarraDeitada = 1;
    constexpr int kEtapaDaBarraDePe = 2;
    constexpr const char* kGatilhoDaBarra = "barra";
    constexpr const char* kGatilhoDoLeque = "leque";
    /// A camera e a segunda prova, a fase inteira: o anel do professor e as caixas paradas do mundo.
    constexpr const char* kFaseDaCamera = "StateTwo";
    constexpr float kDuracaoDaCamera = 22.0f;
    constexpr const char* kGatilhoDoAnelDaCamera = "anel";
    constexpr const char* kGatilhoDaCaixa = "caixa";

    // ---- A abertura: a nota editada ----

    /// Antes de qualquer tiro, o professor mostra quem manda no jogo: tira o numero da sua nota da
    /// placa da HUD, leva ate ele, reescreve - o numero vai ate kNotaDaAbertura, a nota cheia - e o
    /// devolve. A placa fica dourada, e o teste final acende (Battle::DesbloquearAFinal): a nota
    /// esteve em 100, e a prova final vem, seja qual for a nota no fim da terceira fase. O 100 e so
    /// da placa (FaixaDaNota::MostrarNoLugar): a conta nao o guarda. E a barra que ele arranca em
    /// seguida e a da placa - cheia de ponta a ponta, sem vao por onde passar: o primeiro acerto dela
    /// e certo, e leva a nota a kNotaDoPrimeiroAcerto. Ele nao e um acerto sofrido - nao conta para os
    /// que custam a nota cheia nem tira a fase limpa (Battle::GolpearSemContar).
    constexpr float kNotaDaAbertura = 100.0f;
    constexpr float kNotaDoPrimeiroAcerto = 15.0f;
    /// Depois do primeiro acerto, o tempo em que a barra ainda nao conta - a que acerta o outro aluno
    /// da dupla logo depois tambem nao -, enquanto ela esvazia ate a nota nova.
    constexpr float kFolgaDoPrimeiroAcerto = 0.8f;
    constexpr float kTremeNaPlaca = 0.6f;   ///< o numero treme na placa: ele vai sair
    constexpr float kVaiAteEle = 0.9f;
    constexpr float kReescreve = 1.5f;
    constexpr float kVoltaAPlaca = 0.8f;
    /// Quando o numero chega de volta a placa: dali em diante a nota e a nova.
    constexpr float kNotaEditada = kTremeNaPlaca + kVaiAteEle + kReescreve + kVoltaAPlaca;
    /// Perto do professor o numero fica deste tamanho (na placa, 1).
    constexpr float kTamanhoNoProfessor = 2.4f;
    enum class Momento { NaPlaca, Indo, Reescrevendo, Voltando, Devolvido };
    struct NumeroDaAbertura {
        Momento momento = Momento::NaPlaca;
        Vector2 onde;
        float valor = 0.0f;     ///< o que o numero mostra agora
        float tamanho = 1.0f;
    };
    /// O numero 'te' segundos depois do comeco da prova: sai da 'placa', vai ate 'professor' (para
    /// baixo dele) por um arco, vai de 'nota' a kNotaDaAbertura e volta.
    NumeroDaAbertura NumeroEm(float te, Vector2 placa, Vector2 professor, float nota);

    // ---- A barra da nota: a de verdade ----

    /// A barra da HUD sai do lugar: o professor a arranca do rodape e varre o campo com ela - cheia
    /// ate a nota do aluno (e ela continua sendo a nota: acertar o professor a enche, apanhar a
    /// esvazia). So o pedaco vazio deixa passar; com 100, nao ha vazio. O que machuca e o desenho
    /// dela mesma: embaixo do cheio vao segmentos sem cara, de kSegmento px.
    constexpr float kSegmento = 28.0f;
    /// Deitada: ela treme no rodape, e arrancada (voa ate o alto do campo, passando pelo aluno sem
    /// machucar) e respira antes de descer.
    constexpr float kTremorDaBarra = 0.7f;
    constexpr float kArrancadaDaBarra = 0.8f;
    constexpr float kRespiroDaBarra = 0.3f;
    /// De pe: o giro (de deitada a de pe, ja num canto) e, no fim, a volta para o rodape.
    constexpr float kGiroDaBarra = 0.9f;
    constexpr float kVoltaDaBarra = 1.0f;
    constexpr float kPausaDaBarra = 0.5f;
    /// A distancia das pontas da varredura ate a borda do campo: ali o aluno nao chega
    /// (Player::PrenderNoCampo), e a barra descansa sem pegar ninguem.
    constexpr float kRecuoDaBarra = 22.0f;

    // ---- A camera: a segunda prova ----

    /// O professor tira o manche de voce e o liga na camera: o aluno fica fixo na tela (na ancora,
    /// embaixo e no meio), e o manche move a camera - o mundo inteiro (o caderno quadriculado do fundo,
    /// os tiros, os do aluno tambem, as caixas e o proprio professor) anda ao contrario na tela. Nada
    /// escrito e nada desenhado por cima: e o fundo andando com o manche que diz que aquilo e a camera.
    /// Para desviar, mova a camera; para por o professor na mira, traga-o com ela. A camera nao sai da
    /// arena: na borda dela o fundo para, e o professor para na borda da tela. A prova vem em tomadas,
    /// e entre elas o professor PAUSA o jogo e mexe nas opcoes - no menu de pausa da propria batalha,
    /// com uma opcao a mais, a dele:
    ///   - o enquadramento (kAvisoDaCamera): o aluno ainda anda; no fim, a camera o enquadra - a tela
    ///     inteira, o fundo junto, desliza ate ele ficar na ancora;
    ///   - a camera livre;
    ///   - o primeiro menu: PAUSA, "Opcoes da camera", "Inverter eixos: SIM";
    ///   - a camera invertida: o manche para a direita leva a camera para a esquerda;
    ///   - o segundo menu: desinverte (no Dificil, nao), a suavizacao vai a 90% e o tremor liga;
    ///   - a camera suave: ela escorrega - chega devagar a velocidade que o manche pede, e continua
    ///     depois de solto -, e a tela treme, com um tranco a cada pisao do professor;
    ///   - a volta: o manche ja nao move nada, e a camera volta sozinha para onde comecou
    ///     (CameraNaVolta); no fim da prova, o aluno e solto.
    /// Com o menu aberto o jogo esta pausado: nada anda, nada machuca, e o professor nao leva tiro.
    /// O aluno, pela pausa de verdade, desfaz o que ele mexeu - mas so ate o piso (GrausDaCamera).
    constexpr float kAvisoDaCamera = 1.6f;
    constexpr float kDeslizaAteAAncora = 0.8f;
    /// Quando cada menu abre, e quanto ele fica aberto.
    constexpr std::array<float, 2> kMenusDaCamera = {6.8f, 13.6f};
    constexpr std::array<float, 2> kDuracaoDosMenus = {2.2f, 2.2f};
    constexpr float kDevolveACamera = 20.0f;
    enum class Camera { Aviso, Livre, Menu, Invertida, Suave, Volta };
    Camera CameraEm(float te);
    /// Se o manche move a camera neste momento (o menu pausa tudo, o enquadramento ainda nao a ligou,
    /// e na volta ela anda sozinha).
    bool CameraAnda(Camera c);
    /// Na volta, a camera que estava em 'de' chega em casa (o zero) em kVoltaDaCamera, devagar no
    /// comeco e no fim: onde ela esta 's' segundos depois de a volta comecar.
    constexpr float kVoltaDaCamera = 1.5f;
    Vector2 CameraNaVolta(Vector2 de, float s);

    /// As opcoes da camera, as que o menu mostra.
    struct OpcoesDaCamera {
        bool inverter = false;
        int suavizacao = 0;   ///< em %: 0 segue o manche na hora; 90 escorrega
        bool tremor = false;
    };
    /// As que valem em 'te': o menu so as aplica quando fecha. No Dificil, o segundo menu nao
    /// desinverte - a camera suave e invertida tambem.
    OpcoesDaCamera OpcoesDaCameraEm(float te, bool dificil);
    /// O menu aberto em 'te' (0 ou 1; -1, nenhum).
    int MenuDaCameraEm(float te);
    /// O menu 's' segundos depois de abrir: a tela (a pausa da batalha, e depois as opcoes da camera),
    /// a linha em foco (o cursor que o professor move), as opcoes como ele as mostra agora (cada
    /// clique muda uma) e quantos cliques ja houve (quem desenha faz o som e a faisca quando muda).
    enum class TelaDoMenu { Pausa, Opcoes, Fechado };
    struct QuadroDoMenu {
        TelaDoMenu tela = TelaDoMenu::Pausa;
        int foco = 0;
        OpcoesDaCamera mostradas;
        int cliques = 0;
    };
    QuadroDoMenu MenuDaCamera(int menu, float s, bool dificil);
    /// A pausa ganha uma linha, depois das de sempre (Pausa::kOpcoes): a dele.
    constexpr const char* kOpcaoDoProfessor = "Opções da câmera";
    constexpr int kLinhaDoProfessor = 4;
    /// As linhas das opcoes da camera, de cima para baixo; a ultima volta ao jogo.
    std::array<std::string, 4> LinhasDasOpcoes(const OpcoesDaCamera& o);
    constexpr int kLinhaDeVoltar = 3;
    /// A velocidade da camera num quadro: vai para a que o manche pede (ao contrario, com os eixos
    /// invertidos). Sem suavizacao, chega na hora; com ela, o que falta cai pela metade a cada
    /// kMeiaVidaDaSuavizacao (a 90%) - e ela continua andando depois de o manche soltar.
    constexpr float kMeiaVidaDaSuavizacao = 0.42f;
    Vector2 VelocidadeDaCamera(Vector2 atual, Vector2 intencao, const OpcoesDaCamera& o, float dt);
    /// O tremor da tela 's' segundos depois de ligar: somas de senos (sem sorteio), de ate
    /// 'amplitude' px. A forca vai de kTremorDeFundo, entre os pisoes, a 1 no pisao (um a cada
    /// kEntrePisoes), e se apaga em kApagaOPisao.
    constexpr float kEntrePisoes = 1.25f;
    constexpr float kApagaOPisao = 0.35f;
    constexpr float kTremorDeFundo = 0.25f;
    float ForcaDoTremor(float s);
    Vector2 Tremor(float s, float amplitude);
    /// Se houve um pisao entre 'antes' e 'agora' (segundos desde que o tremor ligou).
    bool Pisou(float antes, float agora);
    /// A ancora do aluno 'aluno' de 'alunos': embaixo e no meio (na dupla, um de cada lado).
    constexpr float kAlturaDaAncora = 0.78f;
    constexpr float kAfastamentoNaDupla = 110.0f;
    Vector2 AncoraDaCamera(const JogosDigitais::Campo& c, std::size_t aluno, std::size_t alunos);
    /// O passo do mundo num quadro: a camera anda o que o manche pede ('intencao', a velocidade que
    /// o aluno teria, em px/s), e o mundo anda o contrario na tela.
    Vector2 PassoDoMundo(Vector2 intencao, float dt);
    /// A camera nao sai do mundo: o quanto ela anda desde o comeco da etapa fica dentro destes limites.
    /// Sem eles, quem segura o manche para baixo faria o mundo subir para sempre, e nada o alcancaria.
    constexpr float kLimiteDaCameraX = 460.0f;
    constexpr float kLimiteDaCameraY = 220.0f;
    Vector2 CameraNoMundo(Vector2 camera);
    /// O professor, levado pela camera, fica dentro da tela: 'margem' das bordas, e nunca abaixo de
    /// 'fundo' (fracao da altura) - ele nao senta em cima do aluno.
    Vector2 ProfessorNaTela(Vector2 p, const JogosDigitais::Campo& c, float margem, float fundo);
    constexpr float kFundoDoProfessor = 0.55f;
    /// A caixa parada nasce longe do aluno, e so machuca depois de kCaixaAcende (antes, o contorno).
    constexpr float kLongeDaCaixa = 200.0f;
    constexpr float kCaixaAcende = 0.6f;
    /// O cenario rola: uma parede de caixas, presa no mundo, desce do alto com um vao - e o aluno, que
    /// nao sai da ancora, so passa movendo a camera ate o vao chegar nele. Invertida ou escorregando,
    /// e ai que doi. A parede nasce no alto como contorno e acende em kParedeAcende.
    constexpr float kParedeAcende = 0.6f;
    constexpr float kLadoDaCaixaDaParede = 40.0f;
    /// A parede passa kAlemDaBorda da borda do campo, dos dois lados: quem anda com a camera de lado
    /// ate a ponta dela anda mais do que ate o vao.
    constexpr float kAlemDaBorda = 600.0f;
    /// Na dupla a parede tem dois vaos, um para cada aluno: a kEntreOsVaos caixas um do outro (240 px;
    /// as ancoras ficam a 2 x kAfastamentoNaDupla, 220).
    constexpr int kEntreOsVaos = 6;
    /// Os centros das caixas de uma parede no campo 'c', na altura 'y', sem as 'vao' caixas do vao a
    /// partir da caixa 'primeira' (e, na dupla, sem as do segundo vao).
    std::vector<Vector2> CaixasDaParede(const JogosDigitais::Campo& c, float y, int primeira, int vao, bool dupla);
    /// Quantas caixas a parede tem, de ponta a ponta, contando os vaos.
    int CaixasNaParede(const JogosDigitais::Campo& c);
    /// Onde comeca o vao: dentro do campo, a pelo menos quatro caixas das bordas dele, e com o meio
    /// (o do par, na dupla) entre 'deX' e 'ateX' na tela - onde a camera, presa no mundo, ainda o leva
    /// ate os alunos.
    int ComecoDoVao(Variacao::Sorteio& s, const JogosDigitais::Campo& c, int vao, bool dupla, float deX, float ateX);
    /// O meio do vao que comeca na caixa 'primeira' (na dupla, o meio entre os dois).
    float MeioDoVao(const JogosDigitais::Campo& c, int primeira, int vao, bool dupla);
    /// E o vao de uma parede fica ao alcance do da anterior: duas paredes seguidas chegam no aluno
    /// 'entreParedes' segundos uma da outra, e nesse tempo a camera tem de sair de um vao e chegar no
    /// outro - parte dele ainda preso no vao de agora (kPresoNoVao), e com a suavizacao no caminho.
    /// Sem isso, dois vaos sorteados nas pontas da camera pediam mais do que ela anda: um acerto certo.
    /// kRapidezDaCamera e a do aluno sem foco (Player::kVelocidade): e o manche dele que a move.
    constexpr float kRapidezDaCamera = 300.0f;
    constexpr float kPresoNoVao = 0.5f;
    constexpr float kFolgaDoAlcance = 0.7f;
    /// A maior distancia, no mundo, entre os meios de dois vaos seguidos.
    float AlcanceEntreVaos(float entreParedes);
    /// Aperta a faixa [de, ate] (na tela) onde pode ficar o meio do proximo vao para o alcance de
    /// 'antes', o meio do vao anterior na tela de agora. Se nada da faixa esta ao alcance (o aluno longe
    /// de onde devia estar), ela vira o ponto dela mais perto de 'antes'.
    void PertoDoVaoAnterior(float& de, float& ate, float antes, float entreParedes);
    /// A altura, na tela, em que a parede nasce: a partir do alto do campo.
    constexpr float kAlturaDaParede = 150.0f;
    /// E o relogio sozinho nao separa duas paredes: no menu do professor o campo para e o relogio nao, e
    /// a camera que desce traz a parede de antes de volta ao alto. A seguinte so nasce com a de antes
    /// ('yDaMaisAlta', na tela) ja longe de onde ela nasce ('yOndeNasce'): o que a parede desce em
    /// 'entreParedes', com a folga do tremor e do quadro. Senao duas nascem coladas, e os vaos nao casam.
    constexpr float kFolgaEntreAsParedes = 0.9f;
    bool CabeOutraParede(float yDaMaisAlta, float yOndeNasce, float entreParedes, float velocidade);

    struct Degrau {
        int passadasDeitada = 4;
        int passadasDePe = 5;
        float entreLeques = 0.95f;
        int tirosDoLeque = 5;
        float velocidade = 255.0f;
        // A camera: o anel do professor, as caixas paradas do mundo, e quanto cada uma dura.
        float entreAneisDaCamera = 1.2f;
        int tirosDoAnelDaCamera = 16;
        float velocidadeDaCamera = 180.0f;
        float entreCaixas = 0.7f;
        float vidaDaCaixa = 4.5f;
        float entreLequesDaCamera = 1.3f;
        int tirosDoLequeDaCamera = 5;
        /// O tremor da camera suave, em px no pisao.
        float tremorDaCamera = 10.0f;
        /// As paredes do cenario: de quanto em quanto tempo, a que velocidade descem e de quantas caixas
        /// e o vao. A primeira so vem depois de 'primeiraParede' segundos de camera livre.
        float entreParedes = 2.2f;
        float velocidadeDaParede = 120.0f;
        int vaoDaParede = 3;
        float primeiraParede = 2.5f;
    };
    Degrau DegrauDo(Dificuldade::Nivel n);
    /// O da prova final do semestre: quem chega nela tem tudo comprado e o caderno cheio. As paredes da camera nao
    /// chegam mais perto do que isto: abaixo, o vao de uma ficaria fora do alcance do da outra (AlcanceEntreVaos).
    Degrau DegrauDaFinal();
    /// Nela, a ponta do cheio cospe um leque mirado cada vez que a barra vira (kCuspe tiros), e a camera ganha as
    /// tarjas do cinema, que escondem o alto e o pe do campo.
    constexpr int kCuspe = 5;
    constexpr float kAberturaDoCuspe = 44.0f;
    constexpr float kTarja = 84.0f;
    constexpr float kTarjaDesce = 0.8f;

    /// Quanto dura cada passada, deitada e de pe: as passadas e as pausas enchem a etapa.
    float IdaDeitada(const Degrau& g);
    float IdaDePe(const Degrau& g);

    /// Quantos dos 'segmentos' estao cheios com a nota 'nota' (0 a 100).
    int Cheios(float nota, int segmentos);
    /// Se o segmento 'k' esta cheio; a barra 'espelhada' enche a partir do fim.
    bool Cheio(int k, int segmentos, float nota, bool espelhada);
    /// A varredura 't' segundos depois de ela comecar: 'onde' vai de 0 (a ponta de onde ela saiu) a 1
    /// (a outra), indo e voltando, cada passada em 'ida' segundos. A barra espelha a cada passada, ja
    /// no descanso antes dela: quem passou por um lado tem de passar pelo outro na volta.
    struct Varredura {
        float onde = 0.0f;
        int passada = 0;
        bool parada = true;
        bool espelhada = false;
    };
    Varredura NaVarredura(float t, float ida);

    /// Onde a barra esta e como: o centro, o comprimento, o angulo (graus, horario, como o SDL: 0 e
    /// deitada, -90 de pe enchendo de baixo) e se ela enche do outro fim.
    struct PoseDaBarra {
        Vector2 centro;
        float comprimento = 0.0f;
        float angulo = 0.0f;
        bool espelhada = false;
        /// Se o cheio machuca agora: nao no tremor, nem no voo, nem no giro.
        bool perigo = false;
        /// Ainda no rodape (o tremor), ou de volta a ele.
        bool noEncaixe = false;
        /// De 0 a 1: o tremor no rodape antes da arrancada.
        float tremor = 0.0f;
        /// O eixo da barra, do comeco ao fim (o comeco e onde ela enche, sem espelho).
        Vector2 eixo{1.0f, 0.0f};
    };
    /// A barra 'te' segundos depois de a etapa 'etapa' comecar (kEtapaDaBarraDeitada ou
    /// kEtapaDaBarraDePe), no campo 'c'. 'encaixe' e o centro dela no rodape, e 'noEncaixe' o
    /// comprimento que ela tem la.
    PoseDaBarra Pose(int etapa, float te, const JogosDigitais::Campo& c, Vector2 encaixe, float noEncaixe,
                     const Degrau& g);
    /// O centro do segmento 'k' de 'segmentos' numa barra nesta pose.
    Vector2 CentroDoSegmento(const PoseDaBarra& p, int k, int segmentos);

    // ---- A brincadeira: o Ponto Extra que limpa a tela leva a barra junto ----

    /// A onda do Ponto Extra dissolve o que e do chefe, e a barra em campo e um golpe dele: ela se
    /// quebra, os cacos voam por kQuebraDaBarra segundos enquanto a nota escorre, e no fim a nota e
    /// zero e a luta acaba - com kFraseDaNotaDestruida na tela do resultado.
    constexpr float kQuebraDaBarra = 1.6f;
    inline constexpr const char* kFraseDaNotaDestruida = "Você destruiu a sua própria nota.";
    /// Os cacos de cada segmento, e a gravidade que os derruba (px/s^2).
    constexpr int kCacosPorSegmento = 3;
    constexpr float kGravidadeDosCacos = 520.0f;
    /// A nota escorre na primeira parte da quebra; no resto, os cacos terminam de cair.
    constexpr float kEscorreAte = 0.6f;

    struct Caco {
        Vector2 onde;
        Vector2 velocidade;
        /// Graus por segundo.
        float giro = 0.0f;
        float lado = 0.0f;
        /// Do pedaco cheio da barra (a cor da nota), ou do vazio.
        bool cheio = false;
    };
    /// Os cacos da barra nesta pose, com 'segmentos' segmentos e 'mostrada' de nota: espalhados ao
    /// longo dela, saindo dos dois lados e para longe do meio. Sem sorteio: a mesma barra quebra igual.
    std::vector<Caco> Cacos(const PoseDaBarra& p, int segmentos, float mostrada);
    /// Onde o caco esta 't' segundos depois da quebra.
    Vector2 OndeDoCaco(const Caco& c, float t);
    /// A nota 't' segundos depois da quebra, de 'antes' ate quase zero: so no fim (QuebraAcabou) ela
    /// e zero, para a luta nao acabar antes de os cacos cairem.
    float NotaNaQuebra(float antes, float t);
    [[nodiscard]] inline bool QuebraAcabou(const float t) { return t >= kQuebraDaBarra; }

    // ---- A pausa de verdade: o aluno desfaz, mas nao tudo ----

    /// A pausa da batalha, a do aluno, ganha na prova da camera a linha do que o professor mexeu - as
    /// opcoes da camera -, e por ela o aluno desfaz o que ele fez. Mas nao tudo: cada opcao tem um
    /// piso, que o professor trancou (o cadeado). O menu seguinte dele vale por cima do que o aluno
    /// tinha ajustado.
    /// O grau de cada opcao da camera: o inverter e o tremor tem tres (0 nao; 1 so o eixo
    /// horizontal, o X, ou o tremor fraco; 2 os dois eixos, ou o tremor forte - o SIM do professor);
    /// a suavizacao vai de 0 a 90%, de kPassoDaSuavizacao em kPassoDaSuavizacao.
    struct GrausDaCamera {
        int inverter = 0;
        int suavizacao = 0;
        int tremor = 0;
    };
    constexpr int kPassoDaSuavizacao = 10;
    constexpr int kPisoDaSuavizacao = 40;
    /// O tremor fraco treme isto do forte.
    constexpr float kTremorFraco = 0.4f;
    /// Os graus do que o professor escolheu: o SIM e o grau cheio.
    GrausDaCamera GrausDe(const OpcoesDaCamera& o);
    /// Os que valem depois de um menu dele, que mudou as opcoes de 'antes' para 'depois': a opcao
    /// que ele mexeu volta ao que ele pos; a que ele nao tocou fica como o aluno deixou.
    GrausDaCamera GrausDepoisDoMenu(const GrausDaCamera& doAluno, const GrausDaCamera& antes, const GrausDaCamera& depois);
    /// O piso: o grau 1 do inverter e do tremor, e kPisoDaSuavizacao da suavizacao - nunca acima do que
    /// o professor pos.
    GrausDaCamera PisoDe(const GrausDaCamera& doProfessor);
    /// O aluno moveu o manche ('passo': -1 esquerda, +1 direita) numa opcao: ela anda entre o piso e o
    /// que o professor pos. 'travou' e o cadeado: tentou descer do piso.
    struct AjusteDaCamera {
        GrausDaCamera graus;
        bool mudou = false;
        bool travou = false;
    };
    /// 'linha': 0 inverter, 1 suavizacao, 2 tremor (as de LinhasDoAluno).
    AjusteDaCamera AjustarACamera(const GrausDaCamera& agora, const GrausDaCamera& doProfessor, int linha, int passo);
    /// Se a opcao 'linha' esta no piso, com o cadeado: so quando ha piso (o professor mexeu nela).
    bool Travada(const GrausDaCamera& agora, const GrausDaCamera& doProfessor, int linha);
    /// As linhas das opcoes da camera na pausa do aluno, de cima para baixo; a ultima volta a pausa.
    std::array<std::string, 4> LinhasDoAluno(const GrausDaCamera& g);
    /// O titulo do submenu, e o que o rodape da pausa diz na linha que abre.
    constexpr const char* kTituloDasOpcoes = "OPÇÕES DA CÂMERA";
    /// A velocidade da camera nestes graus: o inverter 1 so inverte o eixo horizontal.
    Vector2 VelocidadeDaCamera(Vector2 atual, Vector2 intencao, const GrausDaCamera& g, float dt);
    /// A amplitude do tremor no grau 'grau', de 'amplitude' no forte.
    float AmplitudeDoTremor(int grau, float amplitude);
}

// ---- Prova 3: a fisica ----

namespace Gravidade {

    constexpr const char* kFase = "StateThree";
    /// Os lados sao sorteados (Ordem): a etapa diz a vez, e nao o lado.
    constexpr std::array<const char*, 4> kEtapas = {"Lado1", "Lado2", "Lado3", "Lado4"};
    constexpr std::array<float, 4> kDuracoes = {10.0f, 10.0f, 10.0f, 10.0f};
    constexpr const char* kGatilhoDaCaixa = "caixa";
    constexpr const char* kGatilhoDoEspinho = "espinho";
    constexpr const char* kGatilhoDaLanca = "lanca";
    constexpr const char* kGatilhoDoBloco = "bloco";
    constexpr const char* kGatilhoDaFagulha = "fagulha";
    constexpr const char* kGatilhoDaMoeda = "moeda";
    constexpr const char* kGatilhoDoTiro = "tiro";

    /// A prova inteira e jogo de plataforma (Plataforma.h), e o professor escolhe para que lado a
    /// gravidade puxa. Cada etapa e um lado: a seta aparece no comeco, a gravidade vira em kVirada e
    /// arremessa o aluno no chao novo, e o desafio do lado vai de kComecaODesafio a kAcabaODesafio.
    constexpr float kVirada = 0.9f;
    /// Na virada, os tiros roxos do professor (a cara "Tiro") somem do campo, para qualquer lado que
    /// a gravidade vire: quem e arremessado no chao novo nao cai em cima de um tiro que ja estava la,
    /// sem tempo de desviar. As pecas do desafio (caixas, lancas, blocos...) tem outras caras e ficam.
    constexpr const char* kCaraQueAViradaLimpa = "Tiro";
    constexpr float kComecaODesafio = 1.5f;
    constexpr float kAcabaODesafio = 9.2f;

    /// O desafio de cada lado: no chao de sempre, pular as pilhas que deslizam; na parede esquerda, as
    /// lancas em duas alturas (pule a de baixo, fique para a de cima); no teto, a chuva de blocos (que
    /// estilhacam no chao em fagulhas) e moedas; na parede direita, a esteira - o chao anda ate o
    /// moedor, e os buracos de espinhos vem com ele.
    enum class Desafio { Pulos, Lancas, Chuva, Esteira };
    Desafio DesafioDo(Plataforma::Lado l);
    /// A ordem dos lados: o primeiro e sempre o chao de sempre, para ensinar o pulo; os outros tres,
    /// sorteados.
    std::array<Plataforma::Lado, 4> Ordem(Variacao::Sorteio& s);
    /// O lado oposto: o "ceu", onde o professor fica.
    Plataforma::Lado Oposto(Plataforma::Lado l);

    // ---- O campo visto do chao ----
    //
    // Todo desafio e escrito em (u, h): 'u' ao longo do chao (Plataforma::AoLongo) e 'h' para longe
    // dele, com h = 0 na linha em que o centro do aluno fica quando esta no chao. 'chao' e a distancia
    // entre essa linha e o lado do campo (Player::PrenderNoCampo: o tamanho do desenho).

    /// O comprimento do chao de 'l'.
    float Comprimento(Plataforma::Lado l, const JogosDigitais::Campo& c);
    /// A distancia da linha do aluno no chao ate a linha do lado oposto.
    float Profundidade(Plataforma::Lado l, const JogosDigitais::Campo& c, float chao);
    /// O ponto da tela em (u, h).
    Vector2 Ponto(Plataforma::Lado l, const JogosDigitais::Campo& c, float chao, float u, float h);
    /// E a volta: (u, h) de um ponto da tela.
    Vector2 NoChao(Plataforma::Lado l, const JogosDigitais::Campo& c, float chao, Vector2 p);

    /// As pecas do chao (caixas, espinhos, blocos) tem kPeca px. Os pes do aluno ficam 'pes' px
    /// abaixo do centro dele (meio desenho): e ai que o chao se desenha e as pilhas se apoiam.
    constexpr float kPeca = 28.0f;
    /// A altura do centro da peca 'j' (0 e a de baixo) de uma pilha apoiada no chao.
    float AlturaDaPeca(int j, float pes);

    // ---- Os pulos (o chao de sempre) ----

    /// Uma pilha de caixas de colisao que desliza pelo chao: 'altura' caixas de alto e 'largura' de
    /// largo, vinda de uma ponta ('sentido' +1 anda para u maior).
    struct Pilha {
        float quando = 0.0f;
        float sentido = 1.0f;
        float velocidade = 0.0f;
        int altura = 2;
        int largura = 1;
    };

    // ---- As lancas (a parede esquerda) ----

    /// Uma lanca corre rente ao chao em uma de duas alturas: a de baixo pega quem fica (pule), a de
    /// cima pega quem pula (fique). O aviso aparece na ponta de onde ela vem, kAvisoDaLanca antes.
    constexpr float kLancaBaixa = -4.0f;
    constexpr float kLancaAlta = 52.0f;
    constexpr float kAvisoDaLanca = 0.5f;
    struct Lanca {
        float quando = 0.0f;   ///< quando ela entra no campo
        float sentido = 1.0f;
        float h = kLancaBaixa;
        float velocidade = 0.0f;
    };

    // ---- A chuva (o teto) ----

    /// Um bloco (ou uma moeda) cai do ceu em 'u'; a sombra dele aparece no chao na hora. O bloco
    /// estilhaca no chao em duas fagulhas, que correm pelo chao, uma para cada lado; a moeda paga a
    /// quem a pega.
    struct Queda {
        float quando = 0.0f;
        float u = 0.0f;
        bool moeda = false;
    };
    constexpr float kPremioDaMoedaDaChuva = 0.6f;
    constexpr int kClasseDaMoedaDaChuva = 7;

    // ---- A esteira (a parede direita) ----

    /// O chao anda: quem fica parado e levado ate o moedor, na ponta de baixo da esteira. Os buracos
    /// - fileiras de espinhos - vem com o chao, e quem anda contra ele tem de pula-los.
    struct Buraco {
        float quando = 0.0f;
        int espinhos = 2;
    };
    /// Do moedor: onde o meio dele fica, contado da ponta do chao.
    constexpr float kRecuoDoMoedor = 70.0f;
    constexpr int kPecasDoMoedor = 9;

    struct Degrau {
        float entrePilhasDe = 0.72f;
        float entrePilhasAte = 1.05f;
        float pilhaDe = 330.0f;
        float pilhaAte = 390.0f;
        float entreLancasDe = 0.5f;
        float entreLancasAte = 0.72f;
        float lanca = 590.0f;
        float entreQuedasDe = 0.45f;
        float entreQuedasAte = 0.7f;
        float queda = 400.0f;
        float fagulha = 330.0f;
        float esteira = 150.0f;
        float entreBuracosDe = 0.75f;
        float entreBuracosAte = 1.15f;
        /// O professor, do ceu: um leque mirado no aluno de tanto em tanto.
        float entreLeques = 1.5f;
        int tirosDoLeque = 5;
        float velocidade = 220.0f;
    };
    Degrau DegrauDo(Dificuldade::Nivel n);
    /// O da prova final do semestre.
    Degrau DegrauDaFinal();

    /// O que cada desafio poe no campo, em segundos da etapa (de kComecaODesafio a kAcabaODesafio).
    std::vector<Pilha> Pulos(Variacao::Sorteio& s, const Degrau& g);
    std::vector<Lanca> Lancas(Variacao::Sorteio& s, const Degrau& g);
    std::vector<Queda> Chuva(Variacao::Sorteio& s, const Degrau& g, float comprimento);
    std::vector<Buraco> Buracos(Variacao::Sorteio& s, const Degrau& g);

    /// Se o aluno a 'h' (do centro) e pego por uma peca de raio 'raio' a 'hPeca', na mesma 'u': a
    /// conta que diz o que pular e o que nao (o aluno tem o raio 'raioDoAluno').
    bool Pega(float h, float hPeca, float raio, float raioDoAluno);
}

// ---- Provas 4, 5 e 6: as regras ----

namespace RegrasTrocadas {

    /// Uma regra do jogo por prova: a do campo (o fogo amigo), a do tempo (o FPS) e a do estado (o
    /// save).
    constexpr const char* kFaseDoFogoAmigo = "StateFour";
    constexpr const char* kFaseDoFps = "StateFive";
    constexpr const char* kFaseDoSave = "StateSix";
    /// O FPS pede tempo para ser entendido, e o save, para ser pego.
    constexpr float kDuracaoDoFogoAmigo = 22.0f;
    constexpr float kDuracaoDoFps = 18.0f;
    constexpr float kDuracaoDoSave = 16.0f;
    constexpr const char* kGatilhoDoAnel = "anel";
    constexpr const char* kGatilhoDoTiro = "tiro";
    constexpr const char* kGatilhoDoRetorno = "retorno";
    constexpr const char* kGatilhoDaCobra = "cobra";
    constexpr const char* kGatilhoDoDisquete = "disquete";
    /// O FPS: o tiro vermelho, feito sem deltaTime, e o azul, com ele.
    constexpr const char* kGatilhoDoVermelho = "vermelho";
    constexpr const char* kGatilhoDoAzul = "azul";

    // ---- O fogo amigo: a regra do campo ----

    /// O campo da a volta: o tiro do aluno que sai por cima (o que errou o professor) volta por
    /// baixo, no mesmo x, e machuca; o tiro do professor que sai por baixo reaparece em cima, uma vez.
    constexpr float kAvisoDoFogoAmigo = 1.3f;
    constexpr float kVelocidadeDoRetorno = 330.0f;
    constexpr float kFaixaDeSaida = 30.0f;
    bool SaiuPorCima(float y, float topo);
    bool SaiuPorBaixo(float y, float fundo);
    Vector2 OndeVolta(float x, float fundo);

    // ---- A cobrinha: o desvio da prova do fogo amigo ----

    /// O campo da a volta para ela tambem, pelos quatro lados: uma cobra de blocos anda numa grade de
    /// kCelula px, uma celula por passo, e quem sai por uma borda volta pela do outro lado. A cabeca
    /// vai atras do aluno pelo caminho mais curto - dando a volta pelas bordas, se for mais perto -,
    /// mas anda ao menos kReta celulas antes de virar e nunca entra no proprio corpo: ela e lida de
    /// longe, e o aluno tem tempo de sair da frente. O corpo machuca; o tiro do aluno passa por ele. Ela
    /// entra por uma borda em kEntraACobra e cresce uma celula a cada Degrau::crescer, ate
    /// Degrau::maximoDaCobra. Sao duas, e no Dificil andam mais rapido e crescem mais.
    constexpr float kCelula = 32.0f;
    constexpr int kReta = 3;
    constexpr float kEntraACobra = 1.6f;
    /// A celula da entrada pisca kAvisoDaCobra antes; a segunda cobra entra kEntreCobras depois da
    /// primeira; e a que a onda do Ponto Extra desfez volta, do comeco, kVoltaDaCobra depois.
    constexpr float kAvisoDaCobra = 1.2f;
    constexpr float kEntreCobras = 1.2f;
    constexpr float kVoltaDaCobra = 2.5f;
    /// A grade no campo: quantas celulas cabem.
    struct Grade {
        int colunas = 1;
        int linhas = 1;
    };
    Grade GradeDo(const JogosDigitais::Campo& c);
    struct Celula {
        int coluna = 0;
        int linha = 0;
        bool operator==(const Celula& o) const { return coluna == o.coluna && linha == o.linha; }
    };
    /// O centro da celula 'k' no campo 'c' (a grade fica centrada nele).
    Vector2 CentroDa(Celula k, const JogosDigitais::Campo& c);
    /// A celula do ponto 'p' (preso na grade).
    Celula CelulaDe(Vector2 p, const JogosDigitais::Campo& c);
    /// Os rumos: 0 direita, 1 baixo, 2 esquerda, 3 cima.
    Celula Vizinha(Celula k, int rumo, Grade g);
    /// A distancia de 'a' a 'b' em celulas (os dois eixos somados), dando a volta se for mais perto.
    int DistanciaNaVolta(Celula a, Celula b, Grade g);
    struct Cobra {
        std::vector<Celula> corpo;   ///< corpo[0] e a cabeca
        int rumo = 0;
        int reta = 0;                ///< celulas andadas desde a ultima curva
        int comprimento = 1;         ///< o que ela quer ter: o corpo cresce ate la
    };
    /// A cobra 'k' (0 ou 1) entra pela borda dela - a primeira pela esquerda, a segunda pela direita -,
    /// na linha 'linha', com 'comprimento' celulas: o corpo todo comeca na celula da entrada.
    Cobra CobraNova(int k, int linha, int comprimento, Grade g);
    /// Um passo: a cabeca escolhe entre seguir, virar a esquerda e virar a direita - a que chega mais
    /// perto de 'alvo' (com a volta), sem entrar no corpo; no empate, o sorteio. Antes de kReta
    /// celulas desde a ultima curva, so segue (a nao ser que bata no corpo).
    void Andar(Cobra& c, Celula alvo, Grade g, Variacao::Sorteio& s);

    // ---- O FPS: a regra do tempo ----

    /// O jogo perde o limite de FPS, e o professor atira de dois jeitos. O VERMELHO foi programado sem
    /// deltaTime: anda tantos px por quadro, gira tantos graus por quadro, dispara a cada tantos
    /// quadros - e entao corre com o FPS (o dobro de quadros, o dobro da velocidade: o desenho e o
    /// mesmo, so o tempo dele muda). O AZUL usa o deltaTime: tantos px por segundo, em qualquer FPS. O
    /// FPS e do aluno: segurar o foco liga o modo economia, e o jogo cai para kFpsMinimo - o vermelho
    /// em camera lenta, mas o aluno devagar (o foco) para as paredes azuis; solto, o FPS sobe ate o
    /// teto do degrau, e o vermelho dispara.
    constexpr float kFpsDeReferencia = 60.0f;   ///< o FPS em que o vermelho anda o que esta escrito nele
    constexpr float kFpsMinimo = 30.0f;
    /// Os segundos para o FPS ir de um extremo ao outro (na escala log): cai rapido, sobe devagar.
    constexpr float kQuedaDoFps = 0.35f;
    constexpr float kSubidaDoFps = 1.1f;
    /// O aviso do comeco: o contador aparece, e o vermelho so comeca depois.
    constexpr float kComecaOFps = 1.4f;
    /// O FPS que o jogo procura com 'focados' (de 0 a 1) dos alunos segurando o foco: ninguem, o
    /// 'teto'; todos, kFpsMinimo; no meio, a media geometrica.
    float FpsAlvo(float focados, float teto);
    /// O FPS 'fps' um passo de 'dt' segundos mais perto de 'alvo'.
    float PassoDoFps(float fps, float alvo, float teto, float dt);
    /// Soltar o foco nao acelera o jogo na hora: por kFolgaAoSoltar o FPS segura onde esta, e so
    /// depois volta a subir - o respiro de quem solta o foco para correr. Apertar vale na hora.
    constexpr float kFolgaAoSoltar = 0.4f;
    struct Folga {
        float focados = 0.0f;   ///< a fracao de focados que ainda vale
        float ha = 0.0f;        ///< ha quanto tempo menos alunos seguram o foco
    };
    /// A fracao de focados que o FPS deve seguir, com 'agora' focados neste quadro.
    float FocadosComFolga(Folga& f, float agora, float dt);
    /// E quem solta o foco ganha um impulso: kImpulso segundos a kFatorDoImpulso da velocidade -
    /// o arranque para atravessar o campo ate o vao da parede azul. So vale para quem segurou o foco
    /// por kFocoParaImpulso: tocar o foco sem parar nao da impulso sem fim.
    constexpr float kImpulso = 0.6f;
    constexpr float kFatorDoImpulso = 1.7f;
    constexpr float kFocoParaImpulso = 0.3f;
    struct Arranque {
        float focado = 0.0f;    ///< ha quanto tempo o foco esta seguro
    };
    /// Um quadro do foco de um aluno: se ele soltou agora, depois de segurar o bastante - o impulso.
    bool Impulsiona(Arranque& a, bool focadoAgora, float dt);
    /// O quanto anda, neste FPS, quem foi feito sem deltaTime: 1 a kFpsDeReferencia.
    float SemDeltaTime(float fps);
    /// A altura de 'fps' no grafico do contador: 0 em kFpsMinimo, 1 no 'teto' (escala log).
    float NoGrafico(float fps, float teto);
    /// O contador e de sete segmentos - a (o de cima), b (cima a direita), c (baixo a direita), d (o
    /// de baixo), e (baixo a esquerda), f (cima a esquerda) e g (o do meio) -, e escreve os digitos e
    /// as letras F, P e S; o resto fica apagado.
    std::array<bool, 7> Segmentos(char c);
    /// A parede azul: uma fileira de tiros de borda a borda com um vao de kVaoDaParede px, que desce
    /// com deltaTime. Os tiros ficam juntos o bastante para o aluno nao passar entre dois (so pelo
    /// vao). O vao novo fica a pelo menos 'longe' do anterior - focado, nao se chega a tempo: e
    /// preciso soltar o foco e correr -, e a no maximo 'perto', o que o aluno sem foco alcanca antes
    /// de a parede chegar nele (VaoAlcancavel).
    constexpr float kVaoDaParede = 120.0f;
    constexpr float kEntreTirosDaParede = 26.0f;
    float VaoDaParede(Variacao::Sorteio& s, float anterior, float de, float ate, float longe, float perto);
    /// A distancia maxima entre dois vaos seguidos: o que o aluno anda a 'velocidade' em 85% do
    /// intervalo entre as paredes (nunca menos que 'longe' e um pouco).
    float VaoAlcancavel(float velocidade, float entreParedes, float longe);
    /// A velocidade do aluno sem o foco (Player::kVelocidade); com ele, a metade.
    constexpr float kAlunoSemFoco = 300.0f;

    // ---- O quick save: a regra do estado ----

    /// O professor salva a nota do aluno num disquete - e o disquete fica no campo, vivo, comparando a
    /// nota dele com a de agora. Se a do save e MAIOR (o aluno perdeu nota desde o save), ele vale
    /// mais: foge do aluno. Se e MENOR (o aluno ganhou), ele persegue. Encostar e o quick load: o
    /// aluno volta para onde estava no save, com a nota do save - para o bem e para o mal.
    enum class Humor { Parado, Foge, Persegue };
    /// Ate esta diferenca de nota, ele fica parado.
    constexpr float kEmpate = 0.5f;
    Humor HumorDoSave(float salva, float agora);
    /// A que velocidade ele anda: quanto maior a diferenca, mais rapido - ate o teto, que fica bem
    /// abaixo da do aluno (fugindo, ele e alcancavel; perseguindo, da para escapar).
    float RapidezDoSave(float salva, float agora);
    constexpr float kSaveDevagar = 75.0f;
    constexpr float kSavePorPonto = 12.0f;   ///< px/s a mais por ponto de diferenca
    constexpr float kSaveRapido = 180.0f;
    /// Onde o save anda: so onde o centro do aluno chega (Player::PrenderNoCampo para o centro dele a
    /// 'chao' px das bordas - o tamanho do desenho), e nunca acima de kTopoDoSave do alto do campo.
    /// Fora disso, o save que fugisse para a borda ficaria onde o aluno nao o alcanca.
    constexpr float kTopoDoSave = 150.0f;
    JogosDigitais::Campo AreaDoSave(const JogosDigitais::Campo& c, Vector2 chao);
    /// E a fuga e vencivel: o disquete encurralado - num canto da area (a kNoCanto das duas paredes),
    /// com o aluno a menos de kPertoDoCanto - trava por kEncurralado, tremendo, antes de escorregar
    /// pela parede, e o canto so volta a prende-lo kRecargaDoCanto depois. E o tiro do aluno o faz
    /// engasgar (o drive lendo): cada tiro que o acerta o para por kEngasgo mais, ate kEngasgoMaximo
    /// desde o comeco do engasgo - fugindo ou perseguindo -, e depois de um engasgo ele anda
    /// kImuneAoTiro sem parar: atirar sem parar faz o save andar aos trancos, e o aluno ganha terreno.
    constexpr float kNoCanto = 48.0f;
    constexpr float kPertoDoCanto = 200.0f;
    constexpr float kEncurralado = 1.0f;
    constexpr float kRecargaDoCanto = 1.6f;
    constexpr float kEngasgo = 0.15f;
    constexpr float kEngasgoMaximo = 0.45f;
    constexpr float kImuneAoTiro = 0.5f;
    /// Se 'eu' esta num canto de 'area' com o aluno em 'aluno' perto.
    bool Encurralado(Vector2 eu, Vector2 aluno, const JogosDigitais::Campo& area);
    struct Fuga {
        float travado = 0.0f;   ///< o que falta do canto
        float recarga = 0.0f;   ///< o que falta para o canto prender de novo
        float engasgo = 0.0f;   ///< o que falta do engasgo
        float engasgado = 0.0f; ///< quanto o engasgo de agora ja durou
        float imune = 0.0f;     ///< o que falta para o tiro voltar a engasga-lo
    };
    /// O passo do save: parado se engasgado ou encurralado; senao foge pela parede, ou vai atras do
    /// aluno. 'tiros': os tiros do aluno que o acertaram neste quadro. Devolve o deslocamento.
    Vector2 PassoDoSave(Fuga& f, Humor h, Vector2 eu, Vector2 aluno, const JogosDigitais::Campo& area, float rapidez,
                        int tiros, float dt);
    /// Se o save treme agora (engasgado ou encurralado): o aviso de que e a hora de pega-lo.
    bool Treme(const Fuga& f);
    /// O raio do disquete (o sprite tem 34 px): encostar e ficar a menos disto mais o raio do aluno.
    constexpr float kRaioDoSave = 17.0f;
    bool Encostou(Vector2 save, Vector2 aluno, float raioDoAluno);
    /// O save recem-feito ainda esta gravando: por este tempo, encostar nele nao carrega.
    constexpr float kGravando = 0.8f;
    /// Quando sai um save: o primeiro logo no comeco da prova, e um novo kEntreSaves depois de cada
    /// load - enquanto ainda houver tempo para ele andar. 'ultimoLoad' < 0: nenhum ainda.
    constexpr float kPrimeiroSave = 1.0f;
    constexpr float kEntreSaves = 1.4f;
    constexpr float kUltimoSave = 11.6f;
    bool HoraDeSalvar(float te, float ultimoLoad);

    struct Degrau {
        // O fogo amigo: os leques do professor que dao a volta, e as cobrinhas.
        float velocidade = 205.0f;
        float entreTiros = 1.05f;
        int tirosDoLeque = 5;
        int cobras = 2;
        float passoDaCobra = 0.14f;   ///< segundos por celula
        int comprimentoDaCobra = 9;
        float crescer = 1.8f;         ///< uma celula a mais a cada
        int maximoDaCobra = 17;
        // O save/load.
        float entreAneisDoMotor = 0.64f;
        int tirosDoAnelDoMotor = 22;
        float velocidadeDoMotor = 215.0f;
        float entreLequesDoMotor = 0.8f;
        int tirosDoLequeDoMotor = 8;
        // O FPS: a espiral vermelha (sem deltaTime, em quadros de kFpsDeReferencia) e as paredes azuis.
        float fpsMaximo = 165.0f;          ///< sem foco, o FPS sobe ate aqui
        float entreEspirais = 0.1f;        ///< um par de tiros a cada (a 60 FPS)
        float giroDaEspiral = 16.0f;       ///< graus a cada par
        float velocidadeVermelha = 130.0f; ///< px/s a 60 FPS
        float entreParedes = 2.0f;
        float velocidadeAzul = 225.0f;     ///< px/s, em qualquer FPS
    };
    Degrau DegrauDo(Dificuldade::Nivel n);

    // ---- As mesmas regras, na prova final do semestre ----

    /// O da prova final do semestre: tres cobras.
    Degrau DegrauDaFinal();
    /// O fogo amigo volta mirando: o rumo de um tiro do aluno que volta de 'de', ate kMiraDoRetorno graus
    /// virado para 'aluno'.
    constexpr float kMiraDoRetorno = 24.0f;
    Vector2 RumoDoRetorno(Vector2 de, Vector2 aluno);
    /// O FPS engasga: a cada kEntreEngasgos, o vermelho para por kDuracaoDoEngasgo e depois anda, em kDuracaoDoSalto,
    /// tudo o que ficou devendo - o quadro longo de quem nao usa deltaTime. O fator do relogio dele em 'te': zero
    /// parado, 1 fora do engasgo, e o que falta para cobrir a parada no salto. O primeiro vem em kPrimeiroEngasgo.
    constexpr float kPrimeiroEngasgo = 4.0f;
    constexpr float kEntreEngasgos = 3.4f;
    constexpr float kDuracaoDoEngasgo = 0.55f;
    constexpr float kDuracaoDoSalto = 0.16f;
    enum class Quadro { Normal, Parado, Salto };
    Quadro QuadroEm(float te);
    float FatorDoEngasgo(float te);
    /// Quantos segundos do vermelho faltam para o fim do salto, com 'te' no engasgo: ate onde o aviso dele vai.
    float DevendoNoEngasgo(float te);
    /// O save corrompido: um disquete a mais, que nunca foge - persegue, machuca, e volta kVoltaDoCorrompido depois de
    /// pegar alguem ou de a onda do Ponto Extra o levar. Mais devagar que o aluno, sempre.
    constexpr float kPrimeiroCorrompido = 3.0f;
    constexpr float kVoltaDoCorrompido = 1.6f;
    constexpr float kCorrompidoDe = 120.0f;
    constexpr float kCorrompidoAte = 190.0f;
    /// A velocidade dele 's' segundos depois de nascer: de kCorrompidoDe a kCorrompidoAte em kCorrompidoAcelera.
    constexpr float kCorrompidoAcelera = 5.0f;
    float RapidezDoCorrompido(float s);
}

// ---- Prova 7: os poderes ----

namespace TresPoderes {

    constexpr const char* kFase = "StateSeven";
    constexpr float kDuracaoDaFase = 26.0f;
    constexpr const char* kGatilhoDaCapsula = "capsula";
    constexpr const char* kGatilhoDoAnel = "anel";
    constexpr const char* kGatilhoDoTiro = "tiro";
    constexpr const char* kGatilhoDoDrone = "drone";

    /// O jogo ganha um sistema de poderes, e o professor o usa contra o aluno: tres capsulas descem
    /// no campo, cada uma com um poder sorteado, e o aluno escolhe uma encostando nela. O que ele nao
    /// escolher, o professor ganha - e quem nao escolhe ate kFimDaEscolha deixa os tres para ele. Na
    /// dupla, cada um pega a sua, e o professor fica com o que sobrar. Escolhidos, a luta vai ate o fim
    /// da prova: o aluno com o dele, o professor com os dele.
    enum class Poder { TiroDuplo, Leque, Escudo, Teleguiado, Ricochete, Gigante, Drone };
    constexpr int kPoderes = 7;
    /// Os tres da luta, sem repetir.
    std::array<Poder, 3> Sortear(Variacao::Sorteio& s);
    /// O que a capsula mostra.
    const char* NomeDo(Poder p);

    /// As capsulas descem do alto ate kAlturaDasCapsulas da altura do campo em kChegadaDasCapsulas, a
    /// um quarto, a metade e tres quartos da largura, e boiam ali. Pega a capsula quem encosta nela (a
    /// menos de kRaioDaCapsula mais o raio dele). A que ninguem pega voa para o professor.
    constexpr float kChegadaDasCapsulas = 1.2f;
    constexpr float kAlturaDasCapsulas = 0.56f;
    constexpr float kRaioDaCapsula = 30.0f;
    constexpr float kFimDaEscolha = 7.5f;
    constexpr float kVooDaCapsula = 0.45f;
    /// Onde a capsula 'k' (0 a 2) esta 'te' segundos depois do comeco da prova.
    Vector2 LugarDaCapsula(int k, float te, const JogosDigitais::Campo& c);
    /// O voo da capsula de 'de' ate 'para', 's' segundos depois de ela ser pega.
    Vector2 NoVoo(Vector2 de, Vector2 para, float s);
    /// Escolhidos os poderes, o professor respira isto antes de atirar.
    constexpr float kRespiro = 0.8f;

    // ---- O que cada poder faz: no aluno, e no professor ----

    /// Tiro duplo: o aluno atira duas duvidas lado a lado (o reforco, Player::Reforcar); o professor
    /// solta cada leque duas vezes, kSegundoLeque depois.
    constexpr float kSegundoLeque = 0.22f;
    /// Leque: cada tiro do aluno sai com kTirosDoLeque - 1 vizinhos, a kAberturaDoLeque graus um do
    /// outro; o anel do professor ganha kAnelDoLeque vezes os tiros, e o leque dele abre o dobro.
    constexpr int kTirosDoLeque = 5;
    constexpr float kAberturaDoLeque = 16.0f;
    constexpr float kAnelDoLeque = 1.5f;
    /// Escudo: a cada kCicloDoEscudo, kEscudo segundos invencivel - o aluno nao apanha; no professor, o
    /// tiro nao conta. 's': segundos desde que o poder comecou.
    constexpr float kCicloDoEscudo = 4.0f;
    constexpr float kEscudo = 1.5f;
    bool EscudoLigado(float s);
    /// Teleguiado: o tiro do aluno vira ate kGiroDoAluno graus por segundo para o professor; o do
    /// professor vira ate kGiroDoProfessor para o aluno, nos primeiros kCacaDoProfessor segundos.
    constexpr float kGiroDoAluno = 600.0f;
    constexpr float kGiroDoProfessor = 60.0f;
    constexpr float kCacaDoProfessor = 1.1f;
    /// A velocidade 'v' de quem esta em 'p', virada ate 'giro' graus para 'alvo' (o tamanho fica).
    Vector2 Guiar(Vector2 p, Vector2 v, Vector2 alvo, float giro);
    /// Ricochete: o tiro quica nas bordas - o do aluno nos lados e no alto, kQuiquesDoAluno vezes; o
    /// do professor nos lados e no fundo, kQuiquesDoProfessor vez.
    constexpr int kQuiquesDoAluno = 2;
    constexpr int kQuiquesDoProfessor = 1;
    /// A velocidade 'v' de quem esta em 'p' depois de bater nas bordas do campo 'c' que valem: a
    /// mesma, se nao bateu (ou se ja estava voltando).
    Vector2 Quicar(Vector2 p, Vector2 v, const JogosDigitais::Campo& c, bool lados, bool alto, bool fundo);
    /// Gigante: o tiro do aluno fica kGiganteDoAluno vezes maior (o desenho e o alcance); o do
    /// professor, kGiganteDoProfessor.
    constexpr float kGiganteDoAluno = 2.2f;
    constexpr float kGiganteDoProfessor = 1.7f;
    /// Drone: orbita quem o ganhou a kRaioDoDrone px, uma volta a cada kVoltaDoDrone, e atira - o do
    /// aluno no professor, a cada kTiroDoDroneDoAluno; o do professor no aluno, a cada
    /// kTiroDoDroneDoProfessor.
    constexpr float kRaioDoDrone = 56.0f;
    constexpr float kVoltaDoDrone = 2.2f;
    constexpr float kTiroDoDroneDoAluno = 0.45f;
    constexpr float kTiroDoDroneDoProfessor = 0.9f;
    Vector2 LugarDoDrone(Vector2 dono, float s);

    /// Com o poder o aluno acerta mais - o leque, o drone e o tiro duplo multiplicam os tiros, e o
    /// teleguiado nao erra -, e cada acerto nesta prova paga so esta parte do de sempre dele
    /// (JogosDigitais::FatorDoGanhoDa). Sem isso, a prova dos poderes era a que mais pagava: ficar
    /// parado embaixo do professor, com o poder trabalhando, valia dezenas de pontos.
    constexpr float kFatorDoGanhoNosPoderes = 0.55f;

    struct Degrau {
        // O que o professor atira, antes dos poderes dele: o anel e o leque mirado.
        float entreAneis = 0.9f;
        int tirosDoAnel = 20;
        float velocidade = 205.0f;
        float entreLeques = 1.0f;
        int tirosDoLeque = 7;
    };
    Degrau DegrauDo(Dificuldade::Nivel n);

    /// O da prova final do semestre, em que ele ainda compra um poder a mais: o conteudo adicional, um dos que nao
    /// estavam nas capsulas ('tres').
    Degrau DegrauDaFinal();
    Poder ConteudoAdicional(Variacao::Sorteio& s, const std::array<Poder, 3>& tres);
    constexpr float kAvisoDoConteudo = 2.4f;
}

// ---- A prova final: os creditos ----

/// O jogo foi lancado: os creditos sobem, param inteiros na tela, e ficam ate o fim. Sem perigo - e,
/// sem perigo, o que se ganha e pouco: as letras acertadas.
namespace Lancamento {

    constexpr const char* kFase = "StateFinal";
    constexpr float kDuracaoDaFase = 20.0f;
    constexpr const char* kGatilhoDaLetra = "letra";

    // ---- Os creditos ----

    /// Os creditos sobem de baixo, como no cinema, e cada letra e uma peca de enfeite. Sobem juntos ate
    /// o obrigado, dourado, chegar a kParadaDoObrigado da altura do campo; ai param inteiros na tela,
    /// com o confete, e ficam ate o fim - pelo menos kSegurarOsCreditos. Nada machuca, e o professor
    /// fica de lado, sem levar tiro. O tiro do aluno que acerta uma letra apagada a acende (dourada) e
    /// vale kPremioPorLetra, uma vez por letra: sem perigo, vale pouco - todas juntas, uns cinco pontos.
    /// O obrigado ja nasce dourado.
    constexpr std::array<const char*, 8> kCreditos = {
        "UMA PARÓDIA DA VIDA ACADÊMICA",
        "PROGRAMAÇÃO · NATHAN LOPES",
        "ARTE · FEITA NO ASEPRITE",
        "IDE · CLION, EM C++17 E SDL2",
        "COMEÇOU NA · INF 216, JOGOS DIGITAIS",
        "ELENCO · OS PROFESSORES DO DPI",
        "BUGS CONHECIDOS · NENHUM",
        "OBRIGADO POR JOGAR"};
    /// A ultima linha dos creditos: o obrigado.
    constexpr bool UltimaLinha(const int linha) { return linha == static_cast<int>(kCreditos.size()) - 1; }
    /// Os glifos da folha das letras (Ferramentas/gerar_ferreira.py desenha os mesmos, na mesma ordem).
    constexpr const char* kGlifos = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789ÁÉÍÓÚÂÊÔÃÕÇ+,.-·";
    /// A distancia de uma letra a seguinte, na linha.
    constexpr float kPassoDaLetra = 26.0f;
    /// As letras de um texto em UTF-8, uma por caractere.
    std::vector<char32_t> Letras(const std::string& texto);
    /// Se a letra 'c' tem desenho: o espaco e o ponto do meio nao tem bloco.
    bool LetraSolida(char32_t c);
    /// O nome da animacao da letra 'c' na folha (Letra: "L65"; dourada, "O65"); vazio sem glifo.
    std::string CaraDaLetra(char32_t c, bool dourada);
    /// O x da letra 'i' de uma linha de 'n' letras, centrada em 'meio'.
    float XDaLetra(int i, int n, float meio);
    /// O espaco de uma linha a seguinte; antes do obrigado, maior. A primeira linha nasce
    /// kEntradaDosCreditos px abaixo do campo, em kComecoDosCreditos.
    constexpr float kEntreLinhas = 50.0f;
    constexpr float kAntesDoObrigado = 88.0f;
    constexpr float kEntradaDosCreditos = 24.0f;
    constexpr float kComecoDosCreditos = 0.6f;
    constexpr float kParadaDoObrigado = 0.66f;
    constexpr float kSegurarOsCreditos = 5.0f;
    /// O quanto a linha 'linha' fica abaixo da primeira.
    float DeslocamentoDaLinha(int linha);
    /// Quando os creditos param: o obrigado chega a parada dele, subindo a 'subida' px/s.
    float ParadaDosCreditos(float subida, const JogosDigitais::Campo& c);
    /// O y da linha 'linha' em 'te'.
    float YDaLinha(int linha, float te, float subida, const JogosDigitais::Campo& c);
    /// O que cada letra acesa paga: um tiro no professor paga uns nove disto.
    constexpr float kPremioPorLetra = 0.03f;
    /// Quantas letras os creditos tem para acender: as com desenho, fora as do obrigado.
    int LetrasDosCreditos();

    struct Degrau {
        /// A subida dos creditos, em px/s.
        float subida = 64.0f;
        /// O que cada letra acesa paga.
        float premio = kPremioPorLetra;
        /// De quanto em quanto tempo uma letra apagada cai em quem joga; zero, nenhuma cai.
        float entreQuedas = 0.0f;
        float entreQuedasNoFim = 0.0f;
        float velocidadeDaQueda = 0.0f;
    };
    Degrau DegrauDo(Dificuldade::Nivel n);

    // ---- Os creditos da prova final do semestre ----

    /// La eles nao sao um descanso: a letra que ninguem acendeu pisca por kAvisoDaLetra e cai em quem joga. A acesa
    /// fica. E valem mais: quem chegou neles sem a nota de passar ainda a alcanca aqui.
    Degrau DegrauDaFinal();
    constexpr float kComecamACair = 3.2f;
    constexpr float kAvisoDaLetra = 0.55f;
    /// So cai a letra que esta ao menos isto acima do aluno.
    constexpr float kAcimaDoAluno = 190.0f;
    /// Quanto falta para a proxima queda em 'te', com a prova de 'duracao' segundos.
    float EntreQuedasEm(float te, float duracao, const Degrau& g);
    /// E o fim deles e mentira: nos ultimos kSegundosDoBug a linha dos bugs volta sozinha, e se corrige.
    constexpr float kSegundosDoBug = 3.4f;
    constexpr float kCorrigeOBug = 1.7f;   ///< desde o comeco do trecho
    constexpr const char* kSemBugs = "BUGS CONHECIDOS · NENHUM";
    constexpr const char* kComUmBug = "BUGS CONHECIDOS · 1";
}
