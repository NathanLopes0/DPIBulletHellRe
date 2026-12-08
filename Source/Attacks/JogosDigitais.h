//
// A INF 216 do Lucas Ferreira: as quatro provas que mexem nos sistemas do proprio jogo.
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
/// Digitais pega o jogo que o aluno ja conhece e mexe nele. Cada prova e um sistema:
///   1. a interface (HudHostil): o professor reescreve a sua nota para 100 - e o primeiro acerto da
///      barra, que nao ha como evitar, a derruba para 15 -; a barra da nota -
///      a da HUD, de verdade - sai do rodape e varre o campo, cheia ate a nota do aluno; depois a
///      musica: as notas dela descem do tamanho do volume, e ele pausa o jogo para subir o volume -
///      o aluno abaixa pela pausa de verdade, mas nao tudo; depois ele liga o manche na camera (o
///      aluno fica fixo, e o mundo e que anda), pausa o jogo para mexer nas opcoes dela (que o aluno
///      tambem desfaz em parte) e faz o cenario rolar; e por fim o primeiro inimigo, um fantasma de
///      fliperama gigante, com a IA dele a mostra (IaDoInimigo), que o professor reescreve com o jogo
///      rodando - ele volta na fase das regras;
///   2. a fisica (Gravidade): a prova inteira vira jogo de plataforma, e o professor escolhe para que
///      lado a gravidade puxa - cada lado com o seu desafio;
///   3. as regras (RegrasTrocadas): a nota (acertar tira, os tiros dao), o campo (o tiro que erra
///      volta), o tempo (o FPS: o que foi feito sem deltaTime corre com ele) e o estado (o save que
///      foge ou persegue, e o quick load);
///   4. o lancamento (Lancamento, a repescagem): o Ctrl+D duplica o aluno e a hitbox pula entre os
///      dois, o jogo trava (e a janela travada e arrastada), o jogo vira Space Invaders com o
///      professor de disco voador, e os creditos sobem e ficam.
/// Aqui ficam as contas; quem poe os tiros no campo e o Ferreira (Ferreira.cpp e um arquivo por fase).
namespace JogosDigitais {

    /// As fases dele duram isto, o dobro das dos outros professores (Fase::kDuracao) - menos a da
    /// interface, que tem a etapa da camera (HudHostil::kDuracaoDaFase), a das regras, que tem a do FPS
    /// (RegrasTrocadas::kDuracaoDaFase), e o lancamento, com os creditos (DuracaoDa).
    constexpr float kDuracaoDaFase = 40.0f;
    /// Quanto dura a fase de nome 'fase' (StateOne, StateTwo, StateThree, StateFinal).
    float DuracaoDa(const std::string& fase);
    /// O que cada acerto nele paga do ganho de sempre (Boss::FatorDoGanho): com o dobro do tempo, o
    /// aluno acerta o dobro, e a nota andaria o dobro. Assim ela anda no ritmo das outras materias -
    /// e o perigo dura o dobro.
    constexpr float kFatorDoGanho = 0.55f;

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

// ---- Fase 1: a interface ----

namespace HudHostil {

    /// Os nomes que o codigo e os dados dividem. Um teste confere cada um.
    constexpr const char* kFase = "StateOne";
    constexpr std::array<const char*, 6> kEtapas = {"Abertura", "BarraSobe", "BarraJoga", "Musica", "Camera", "Inimigo"};
    constexpr std::array<float, 6> kDuracoes = {4.5f, 11.0f, 11.0f, 16.0f, 22.0f, 15.5f};
    constexpr float kDuracaoDaFase = 80.0f;
    constexpr int kEtapaDaAbertura = 0;
    constexpr int kEtapaDaBarraDeitada = 1;
    constexpr int kEtapaDaBarraDePe = 2;
    constexpr int kEtapaDaMusica = 3;
    constexpr int kEtapaDaCamera = 4;
    constexpr int kEtapaDoInimigo = 5;
    constexpr const char* kGatilhoDaBarra = "barra";
    constexpr const char* kGatilhoDoLeque = "leque";
    /// O inimigo (IaDoInimigo): cada bloco do corpo, cada olho e o power-up.
    constexpr const char* kGatilhoDoInimigo = "inimigo";
    constexpr const char* kGatilhoDoOlho = "olho";
    constexpr const char* kGatilhoDoPoder = "poder";
    /// A camera: o anel do professor e as caixas paradas do mundo.
    constexpr const char* kGatilhoDoAnelDaCamera = "anel";
    constexpr const char* kGatilhoDaCaixa = "caixa";
    /// A musica: cada bloco de cada nota.
    constexpr const char* kGatilhoDaNota = "nota";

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

    // ---- A camera ----

    /// O professor tira o manche de voce e o liga na camera: o aluno fica fixo na tela (na ancora,
    /// embaixo e no meio), e o manche move a camera - o mundo inteiro (os tiros, as caixas e o proprio
    /// professor) anda ao contrario na tela. Para desviar, mova a camera; para por o professor na
    /// mira, traga-o com ela. A camera nao sai da arena: o professor para na borda da tela. A etapa
    /// vem em tomadas, e entre elas o professor PAUSA o jogo e mexe nas opcoes - no menu de pausa da
    /// propria batalha, com uma opcao a mais, a dele:
    ///   - o aviso (kAvisoDaCamera), forte e sem uma palavra: o visor nas quinas do campo, o REC, um
    ///     icone de camera e a contagem 3-2-1; no fim dele, o aluno desliza ate a ancora. O que muda, o
    ///     aluno descobre;
    ///   - a camera livre;
    ///   - o primeiro menu: PAUSA, "Opcoes da camera", "Inverter eixos: SIM";
    ///   - a camera invertida: o manche para a direita leva a camera para a esquerda;
    ///   - o segundo menu: desinverte (no Dificil, nao), a suavizacao vai a 90% e o tremor liga;
    ///   - a camera suave: ela escorrega - chega devagar a velocidade que o manche pede, e continua
    ///     depois de solto -, e a tela treme, com um tranco a cada pisao do professor;
    ///   - a volta: o visor pisca, e o manche volta para o aluno no fim da etapa.
    /// Com o menu aberto o jogo esta pausado: nada anda, nada machuca, e o professor nao leva tiro.
    /// O aluno, pela pausa de verdade, desfaz o que ele mexeu - mas so ate o piso (GrausDaCamera).
    constexpr float kAvisoDaCamera = 2.4f;
    constexpr float kDeslizaAteAAncora = 0.6f;
    /// Quando cada menu abre, e quanto ele fica aberto.
    constexpr std::array<float, 2> kMenusDaCamera = {7.0f, 14.0f};
    constexpr std::array<float, 2> kDuracaoDosMenus = {2.2f, 2.2f};
    constexpr float kDevolveACamera = 21.0f;
    enum class Camera { Aviso, Livre, Menu, Invertida, Suave, Volta };
    Camera CameraEm(float te);
    /// Se o manche move a camera neste momento (o menu pausa tudo, e o aviso ainda nao a ligou).
    bool CameraAnda(Camera c);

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
    constexpr int kLinhaDoProfessor = 3;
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
    /// A contagem do aviso, nos tres ultimos quartos dele: 3, 2, 1 (zero antes e depois).
    int ContagemDaCamera(float te);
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

    struct Degrau {
        int passadasDeitada = 3;
        int passadasDePe = 4;
        float entreLeques = 1.25f;
        int tirosDoLeque = 3;
        float velocidade = 230.0f;
        // A camera: o anel do professor, as caixas paradas do mundo, e quanto cada uma dura.
        float entreAneisDaCamera = 1.5f;
        int tirosDoAnelDaCamera = 14;
        float velocidadeDaCamera = 160.0f;
        float entreCaixas = 0.9f;
        float vidaDaCaixa = 4.5f;
        float entreLequesDaCamera = 1.7f;
        /// O tremor da camera suave, em px no pisao.
        float tremorDaCamera = 10.0f;
        /// As paredes do cenario: de quanto em quanto tempo, a que velocidade descem e de quantas caixas
        /// e o vao. A primeira so vem depois de 'primeiraParede' segundos de camera livre.
        float entreParedes = 2.6f;
        float velocidadeDaParede = 105.0f;
        int vaoDaParede = 3;
        float primeiraParede = 3.0f;
        /// A musica: de quanto em quanto tempo nasce uma fileira de notas, e a que velocidade elas descem.
        float entreFileiras = 2.0f;
        float quedaDasNotas = 220.0f;
        /// Uma nota no 10 nao tem como ser desviada: cada bloco que acerta tira so uma parte do de
        /// sempre. A licao e a pausa, e quem demora a acha-la nao sai zerado. No Dificil a
        /// invencibilidade e um terco da do Normal (Dificuldade::Invencibilidade), e quem fica dentro
        /// da parede e acertado tres vezes mais: la cada bloco tira a metade, e a parede custa uma vez e
        /// meia a do Normal - e nao o triplo, que zerava quem estava descobrindo a pausa.
        float pesoDaNota = 0.5f;
    };
    Degrau DegrauDo(Dificuldade::Nivel n);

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

    // ---- A musica ----

    /// O professor toca a musica dele, e cada nota e um tiro: um par de colcheias de pixel, feito de
    /// blocos coloridos e do tamanho do volume da musica. As notas descem em fileiras, desencontradas
    /// meio passo de uma fileira para a outra. Elas nascem no volume de sempre (kVolumeDeSempre),
    /// grandes mas com vao entre elas; logo ele PAUSA o jogo - a pausa da batalha, com a linha da musica
    /// - e sobe o volume ate kVolumeMaximo, e elas crescem ate se encostar: no 10, a barra de cima de
    /// cada par encosta na do vizinho, e nao ha por onde passar. A pausa de verdade, a do aluno, tem a
    /// mesma linha: quem abaixa o volume encolhe as notas na hora - mas so ate kPisoDoVolume, que o
    /// professor trancou (o aluno desfaz, mas nao tudo). O piso fica abaixo do volume de sempre:
    /// quem acha a pausa sai com as notas menores do que elas nasceram. Ninguem avisa que a saida e a
    /// pausa - a pista e o proprio professor, que abre a pausa na frente do aluno. Se o aluno ja
    /// abaixou quando chega kSegundoMenuDaMusica, ele pausa de novo e sobe outra vez.
    constexpr int kVolumeDeSempre = 6;
    constexpr int kVolumeMaximo = 10;
    constexpr int kPisoDoVolume = 4;
    /// A primeira fileira, e quando o primeiro menu abre (quanto cada um dura: DuracaoDoMenuDaMusica).
    constexpr float kPrimeiraFileira = 1.0f;
    constexpr float kMenuDaMusica = 3.0f;
    constexpr float kSegundoMenuDaMusica = 9.5f;
    /// O segundo abre de kSegundoMenuDaMusica em diante, com o volume abaixo do maximo, depois de o aluno
    /// jogar kReacaoDoProfessor segundos no volume novo - e so se ainda cabe antes do fim das fileiras.
    constexpr float kReacaoDoProfessor = 1.5f;
    /// Nos ultimos segundos nenhuma fileira nasce, e a musica acaba: as notas que sobraram encolhem
    /// ate sumir (FimDaMusica), e o campo chega vazio na camera.
    constexpr float kSemFileirasNoFim = 2.0f;
    float FimDaMusica(float te);
    /// Fechado o menu, as notas andam ate o tamanho do volume novo nesta rapidez (volume por segundo):
    /// de 6 a 10 em meio segundo. O que o aluno muda na pausa vale na hora.
    constexpr float kRapidezDoVolume = 8.0f;
    /// O lado do bloco de uma nota no volume 'volume' (0 a 10): dobra a cada tres passos, e no maximo e
    /// kLadoNoMaximo.
    constexpr float kLadoNoMaximo = 64.0f;
    float LadoDoBloco(float volume);
    /// O volume da musica da batalha, relativo ao de sempre (Battle::kVolumeDaMusica): ela acompanha o
    /// volume das notas.
    float FatorDaMusica(float volume);
    /// As duas notas, em blocos ('#'), de cima para baixo: o par de colcheias (a barra de cima e
    /// grossa) e o de semicolcheias (duas barras). A barra vai da coluna 2 a 6 nas duas.
    constexpr int kLarguraDaNota = 7;
    constexpr int kAlturaDaNota = 8;
    constexpr std::array<const char*, kAlturaDaNota> kColcheias = {
        "..#####",
        "..#####",
        "..#...#",
        "..#...#",
        "..#...#",
        ".##..##",
        "###.###",
        "##..##.",
    };
    constexpr std::array<const char*, kAlturaDaNota> kSemicolcheias = {
        "..#####",
        "..#...#",
        "..#####",
        "..#...#",
        "..#...#",
        ".##..##",
        "###.###",
        "##..##.",
    };
    /// As cores das notas (as caras do projetil Nota), uma por nota, em roda: do vermelho ao rosa.
    constexpr std::array<const char*, 8> kCoresDasNotas = {"Vermelha", "Laranja", "Amarela", "Verde",
                                                           "Ciano", "Azul", "Roxa", "Rosa"};
    /// Os centros dos blocos da nota 'forma' (0: colcheias; 1: semicolcheias) com o meio em 'centro'.
    std::vector<Vector2> BlocosDaNota(int forma, Vector2 centro, float lado);
    /// A distancia entre os meios de duas notas da mesma fileira: um quarto do campo.
    float PassoDasNotas(const JogosDigitais::Campo& c);
    /// Os meios (x) das notas da fileira 'fileira' no campo 'c': as pares meio passo para o lado, e so
    /// as que, no tamanho maximo, ainda entram no campo.
    std::vector<float> NotasDaFileira(const JogosDigitais::Campo& c, int fileira);

    /// O menu da musica 's' segundos depois de abrir, com o volume em 'de': o cursor desce ate a linha
    /// da musica (kLinhaDoProfessor, a dele), clica para a direita ate o maximo e volta ao Continuar,
    /// que fecha. No segundo (menu 1) ele ja sabe o caminho, e e mais rapido.
    struct QuadroDaMusica {
        bool aberto = true;
        int foco = 0;
        int volume = kVolumeDeSempre;   ///< o que a barra do volume mostra agora
        int cliques = 0;                ///< quem desenha faz o som quando muda
    };
    QuadroDaMusica MenuDaMusica(int menu, float s, int de);
    float DuracaoDoMenuDaMusica(int menu, int de);
    /// A linha da musica, na pausa dele e na de verdade.
    constexpr const char* kLinhaDaMusica = "Música";

    // ---- A pausa de verdade: o aluno desfaz, mas nao tudo ----

    /// A pausa da batalha, a do aluno, ganha a linha do que o professor mexeu - a da musica na etapa
    /// dela, e as opcoes da camera na da camera -, e por ela o aluno desfaz o que ele fez. Mas nao tudo:
    /// cada opcao tem um piso, que o professor trancou (o cadeado). O menu seguinte dele vale por cima
    /// do que o aluno tinha ajustado.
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
    /// O do volume: kPisoDoVolume, depois que o professor subiu acima do de sempre; antes, o dele.
    int PisoDoVolume(int doProfessor);
    /// O aluno moveu o manche ('passo': -1 esquerda, +1 direita) numa opcao: ela anda entre o piso e o
    /// que o professor pos. 'travou' e o cadeado: tentou descer do piso.
    struct AjusteDaCamera {
        GrausDaCamera graus;
        bool mudou = false;
        bool travou = false;
    };
    /// 'linha': 0 inverter, 1 suavizacao, 2 tremor (as de LinhasDoAluno).
    AjusteDaCamera AjustarACamera(const GrausDaCamera& agora, const GrausDaCamera& doProfessor, int linha, int passo);
    struct AjusteDoVolume {
        int volume = kVolumeDeSempre;
        bool mudou = false;
        bool travou = false;
    };
    AjusteDoVolume AjustarOVolume(int agora, int doProfessor, int passo);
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

// ---- Fase 1, a ultima etapa: a IA do inimigo ----

namespace IaDoInimigo {

    /// O primeiro inimigo do jogo, gigante: um fantasma de fliperama - a cupula, os olhos e a barra
    /// ondulando embaixo - feito de blocos da textura que faltou (o xadrez magenta e preto que o motor
    /// poe no lugar da arte que nao carregou). Ele persegue o aluno, e a IA dele e uma maquina de
    /// estados que se ve (o placar diz o estado, e cada troca tem o seu aviso). Ele aparece no fim da
    /// fase 1 e volta na das regras, nas tres primeiras etapas: na inversao vira moeda e foge, e no
    /// FPS anda sem deltaTime (RegrasTrocadas::SemDeltaTime). O diagrama:
    ///   NASCENDO -> PATRULHA: ele ronda os cantos do campo; o circulo e o raio de visao dele;
    ///   PATRULHA -> ALERTA: o aluno entrou no raio (ou a ronda cansou): um "!", e ele treme parado;
    ///   ALERTA -> PERSEGUE: vai atras do aluno mais perto, cada vez mais rapido;
    ///   PERSEGUE -> PATRULHA: o aluno ficou longe (fora do raio de perder) por kParaPerder: "?";
    ///     ou ele acabou de acertar o aluno - e recua para o canto mais longe, sem enxerga-lo por
    ///     kRecuo, como todo inimigo justo faz (sem isso, encostado no aluno, ele o veria na hora e o
    ///     acertaria de novo a cada fim de invencivel);
    ///   PATRULHA, ALERTA ou PERSEGUE -> ATORDOADO: um tiro no olho, o ponto fraco;
    ///   qualquer um, vivo -> FUGINDO: o aluno pegou o power-up - os blocos viram moeda, ele foge, e
    ///     cada bloco que o aluno encosta e nota; no fim do power-up ele pisca e volta a perseguir;
    ///   FUGINDO -> DERROTADO: o aluno pegou o ultimo bloco (sem bloco nenhum - o Ponto Extra tambem
    ///     os desfaz -, ele e derrotado em qualquer estado); DERROTADO -> NASCENDO: o respawn.
    /// No meio da etapa da fase 1 o professor reescreve a IA com o jogo rodando (o hot reload, kRecargas):
    ///   versao 1, a investida: PERSEGUE -> MIRA, com o aluno a raioDaInvestida - ele para, treme e
    ///     traca a linha (que trava no fim); MIRA -> INVESTIDA: avanca em linha reta, muito rapido;
    ///     INVESTIDA -> ATORDOADO, se bate na parede (o tempo que fica tonto e o da parede); senao,
    ///     INVESTIDA -> PERSEGUE. Entre uma investida e outra, o folego;
    ///   versao 2, a previsao: ele persegue (e mira) onde o aluno VAI estar - o aluno andando por
    ///     'previsao' segundos.
    /// Nas regras ele volta sem as recargas: versao 0.
    enum class Estado { Nascendo, Patrulha, Alerta, Persegue, Atordoado, Fugindo, Derrotado, Mira, Investida };
    /// O nome que o placar e a etiqueta em cima dele mostram.
    const char* Nome(Estado e);

    /// O corpo, de cima para baixo: '#' e um bloco, 'O' um olho, '.' nada. A ultima linha e a barra do
    /// fantasma: quatro pes, que ondulam (Onda).
    constexpr int kColunas = 7;
    constexpr int kLinhas = 7;
    constexpr std::array<const char*, kLinhas> kCorpo = {"..###..", ".#####.", "#O###O#", "#######",
                                                        "#######", "#######", "#.#.#.#"};
    /// O lado de um bloco, em px (o sprite e desse tamanho).
    constexpr float kBloco = 20.0f;
    constexpr float kMeiaLargura = kBloco * static_cast<float>(kColunas) / 2.0f;
    constexpr float kMeiaAltura = kBloco * static_cast<float>(kLinhas) / 2.0f;
    /// O lugar de cada bloco e de cada olho, em relacao ao centro dele.
    std::vector<Vector2> LugaresDosBlocos();
    std::vector<Vector2> LugaresDosOlhos();
    /// Se o bloco em 'lugar' (de LugaresDosBlocos) e um pe da barra.
    bool NaBarra(Vector2 lugar);
    /// O fantasma flutua: a barra ondula - o pe da coluna 'coluna' sobe ou desce kOnda px, e os pes
    /// vizinhos andam ao contrario - e o corpo inteiro sobe e desce kFlutua px, devagar.
    constexpr float kOnda = 4.0f;
    constexpr float kFlutua = 3.0f;
    float Onda(int coluna, float relogio);
    float Flutua(float relogio);
    /// A coluna (0 a kColunas - 1) do bloco em 'lugar'.
    int Coluna(Vector2 lugar);

    /// Os tempos (segundos).
    constexpr float kNascendo = 0.9f;     ///< os blocos se juntam no lugar, sem machucar
    constexpr float kAlerta = 0.5f;       ///< o "!": ele treme parado, e ai corre
    constexpr float kRondaCansa = 3.0f;   ///< a patrulha que nao viu ninguem vira alerta assim mesmo
    constexpr float kParaPerder = 1.3f;   ///< longe por tanto tempo, e ele desiste: "?"
    constexpr float kRespawn = 2.2f;
    constexpr float kRecuo = 2.2f;        ///< depois de acertar o aluno, a ronda nao o ve por tanto tempo
    constexpr float kPiscaNoFim = 1.0f;   ///< o fim do power-up: os blocos piscam entre moeda e textura
    /// O que vale: cada bloco pego, o tiro no olho e o inimigo inteiro.
    constexpr float kPremioPorBloco = 0.25f;
    constexpr float kPremioPorOlho = 0.5f;
    constexpr float kPremioPorDerrotar = 2.0f;
    /// A folga do toque num bloco ou no power-up, alem do raio do aluno.
    constexpr float kToque = 14.0f;
    /// Onde o corpo pode andar: o campo sem a faixa de cima (a do professor e do placar).
    constexpr float kTopoDaArena = 170.0f;

    /// O hot reload: em que segundo da etapa cada recarga entra, e quanto tempo o painel de codigo
    /// fica na tela, escrevendo letra por letra (kLetrasPorSegundo).
    constexpr std::array<float, 2> kRecargas = {3.6f, 8.8f};
    constexpr float kMostraARecarga = 2.8f;
    constexpr float kLetrasPorSegundo = 70.0f;
    /// A versao da IA 'te' segundos depois de a etapa comecar: 0, 1 (a investida) ou 2 (a previsao).
    int VersaoEm(float te);
    /// O que o painel ja escreveu 's' segundos depois de abrir: as linhas cortadas na letra em que
    /// ele esta (as linhas seguintes, vazias). Letra e letra: o acento conta um.
    std::vector<std::string> CodigoEscrito(const std::vector<std::string>& linhas, float s);
    /// A previsao: onde o aluno estara andando a 'velocidade' por 'segundos', sem sair do campo 'c'.
    Vector2 Previsao(Vector2 aluno, Vector2 velocidade, float segundos, const JogosDigitais::Campo& c);
    /// Na perseguicao, quanto ele corre antes de poder mirar; e na mira, o fim em que a linha trava.
    constexpr float kPersegueAntesDaMira = 0.5f;
    constexpr float kTravaDaMira = 0.2f;

    struct Degrau {
        float ronda = 100.0f;         ///< px/s na patrulha
        float persegue = 130.0f;      ///< px/s quando comeca a perseguir
        float aceleracao = 8.0f;      ///< a mais por segundo de perseguicao
        float maxima = 180.0f;        ///< o teto (o aluno anda a 300)
        float foge = 190.0f;          ///< fugindo: o aluno alcanca
        float raioDeVisao = 260.0f;
        float raioDePerder = 400.0f;
        float susto = 4.5f;           ///< quanto o power-up dura
        float atordoado = 2.0f;
        float primeiroPoder = 3.2f;   ///< segundos de etapa ate o primeiro power-up
        float entrePoderes = 2.5f;    ///< do fim de um susto ao power-up seguinte
        // A versao 1: a investida.
        float raioDaInvestida = 360.0f;   ///< o aluno mais perto que isto, e ele mira
        float mira = 0.7f;                ///< o tempo parado, tracando a linha
        float investida = 620.0f;         ///< px/s em linha reta
        float duracaoDaInvestida = 0.85f;
        float entreInvestidas = 1.5f;     ///< o folego: de uma investida (ou de acordar) a outra mira
        float tontoNaParede = 1.2f;       ///< quanto fica atordoado quando bate na parede
        // A versao 2: a previsao.
        float previsao = 0.6f;            ///< segundos adiante: onde o aluno vai estar
    };
    Degrau DegrauDo(Dificuldade::Nivel n);
    /// As linhas do codigo de cada recarga (0 ou 1), como o painel as mostra - uma diff: '+' entra,
    /// '-' sai -, com os numeros do degrau.
    std::vector<std::string> CodigoDaRecarga(int k, const Degrau& g);

    /// O que ele percebe num quadro.
    struct Percepcao {
        float distancia = 1e9f;   ///< do centro dele ao aluno mais perto
        bool pegouOPoder = false;
        bool olhoAtingido = false;
        bool acertouOAluno = false;   ///< o corpo dele acabou de acertar o aluno
        bool bateuNaParede = false;   ///< a investida chegou na borda da arena
        Vector2 rumo;             ///< de tamanho 1, dele ate o alvo (o aluno, ou a previsao)
        int blocos = 0;           ///< os que sobram no corpo
        /// Quanto o susto dura, se nao e o do power-up: a inversao das regras manda o dela.
        float susto = 0.0f;
    };
    struct Ia {
        Estado estado = Estado::Nascendo;
        float noEstado = 0.0f;    ///< segundos no estado de agora
        float longe = 0.0f;       ///< segundos com o aluno fora do raio de perder
        float susto = 0.0f;       ///< o que falta do power-up
        float rapidez = 0.0f;     ///< a da perseguicao, que cresce
        float recuo = 0.0f;       ///< o que falta do recuo: a ronda ainda nao ve o aluno
        int versao = 0;           ///< as recargas que ele ja recebeu (o hot reload)
        float folego = 0.0f;      ///< o que falta para poder mirar de novo
        float tontura = 0.0f;     ///< quanto este atordoado dura (o tiro no olho, ou a parede)
        Vector2 rumoDaInvestida;  ///< a linha da mira, que trava no fim e e a da investida
    };
    /// Um passo de 'dt' segundos: as transicoes do diagrama acima. Devolve se o estado mudou.
    bool Passo(Ia& ia, const Percepcao& p, float dt, const Degrau& g);
    /// Se os blocos machucam neste estado: fugindo sao moeda; nascendo e derrotado, ainda nao estao la.
    bool Machuca(Estado e);
    /// A que velocidade ele anda agora (0: parado).
    float Rapidez(const Ia& ia, const Degrau& g);
    /// Se os blocos, fugindo, estao com a cara de textura neste instante: o aviso do fim.
    bool Pisca(const Ia& ia, float relogio);

    /// O centro dele sem o corpo sair da arena.
    Vector2 NaArena(Vector2 centro, const JogosDigitais::Campo& c);
    /// Os cantos da ronda, na ordem em que ele os percorre.
    std::array<Vector2, 4> Ronda(const JogosDigitais::Campo& c);
    /// O canto da ronda mais longe de 'aluno': onde ele nasce.
    int Ninho(const JogosDigitais::Campo& c, Vector2 aluno);
    /// Onde o power-up aparece: longe do inimigo - do outro lado do campo, com um pouco de sorteio.
    Vector2 LugarDoPoder(Variacao::Sorteio& s, const JogosDigitais::Campo& c, Vector2 inimigo);
}

// ---- Fase 2: a fisica ----

namespace Gravidade {

    constexpr const char* kFase = "StateTwo";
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
        float entrePilhasDe = 0.85f;
        float entrePilhasAte = 1.25f;
        float pilhaDe = 300.0f;
        float pilhaAte = 360.0f;
        float entreLancasDe = 0.6f;
        float entreLancasAte = 0.85f;
        float lanca = 540.0f;
        float entreQuedasDe = 0.55f;
        float entreQuedasAte = 0.85f;
        float queda = 360.0f;
        float fagulha = 300.0f;
        float esteira = 130.0f;
        float entreBuracosDe = 0.9f;
        float entreBuracosAte = 1.4f;
        /// O professor, do ceu: um leque mirado no aluno de tanto em tanto.
        float entreLeques = 2.2f;
        int tirosDoLeque = 3;
        float velocidade = 200.0f;
    };
    Degrau DegrauDo(Dificuldade::Nivel n);

    /// O que cada desafio poe no campo, em segundos da etapa (de kComecaODesafio a kAcabaODesafio).
    std::vector<Pilha> Pulos(Variacao::Sorteio& s, const Degrau& g);
    std::vector<Lanca> Lancas(Variacao::Sorteio& s, const Degrau& g);
    std::vector<Queda> Chuva(Variacao::Sorteio& s, const Degrau& g, float comprimento);
    std::vector<Buraco> Buracos(Variacao::Sorteio& s, const Degrau& g);

    /// Se o aluno a 'h' (do centro) e pego por uma peca de raio 'raio' a 'hPeca', na mesma 'u': a
    /// conta que diz o que pular e o que nao (o aluno tem o raio 'raioDoAluno').
    bool Pega(float h, float hPeca, float raio, float raioDoAluno);
}

// ---- Fase 3: as regras ----

namespace RegrasTrocadas {

    constexpr const char* kFase = "StateThree";
    constexpr std::array<const char*, 4> kEtapas = {"Inversao", "FogoAmigo", "Fps", "SaveLoad"};
    /// A fase das regras e a mais longa: o FPS pede tempo para ser entendido, e o save, para ser pego.
    constexpr std::array<float, 4> kDuracoes = {10.0f, 10.0f, 16.0f, 12.0f};
    constexpr float kDuracaoDaFase = 48.0f;
    constexpr int kEtapaDaInversao = 0;
    constexpr int kEtapaDoFogoAmigo = 1;
    constexpr int kEtapaDoFps = 2;
    constexpr int kEtapaDoSave = 3;
    /// O primeiro inimigo volta nas etapas antes desta (o save fica sem ele).
    constexpr int kInimigoAte = kEtapaDoSave;
    constexpr const char* kGatilhoDoAnel = "anel";
    constexpr const char* kGatilhoDoTiro = "tiro";
    constexpr const char* kGatilhoDoRetorno = "retorno";
    constexpr const char* kGatilhoDoDisquete = "disquete";
    /// O FPS: o tiro vermelho, feito sem deltaTime, e o azul, com ele. O primeiro inimigo, que volta
    /// nesta fase, usa os gatilhos da fase 1 (HudHostil::kGatilhoDoInimigo e kGatilhoDoOlho).
    constexpr const char* kGatilhoDoVermelho = "vermelho";
    constexpr const char* kGatilhoDoAzul = "azul";

    // ---- A inversao: a regra da nota ----

    /// As regras da nota viram do avesso por um tempo: o acerto no professor TIRA nota, e o tiro dele
    /// vira moeda - passa pelo aluno e DA nota. Depois elas voltam, com um aviso curto: as moedas que
    /// ainda estao no campo viram tiros de novo.
    enum class Regra { Aviso, Invertida, Voltando, Normal };
    constexpr float kComecaAInversao = 1.2f;
    constexpr float kVoltaEm = 7.8f;
    constexpr float kVoltou = 9.0f;
    Regra RegraEm(float t);
    /// Se o tiro do professor e moeda (passa e paga), e se o acerto no professor cobra.
    bool TiroEMoeda(Regra r);
    bool AcertoCobra(Regra r);
    /// Na volta, a moeda pisca com a cara de tiro: o aviso.
    bool MoedaPisca(Regra r, float t);
    /// A classe da moeda e do aluno enquanto ela vale (BossProjectile::Classe).
    constexpr int kClasseDaMoeda = 6;
    constexpr float kPremioDaMoeda = 0.45f;
    constexpr float kMultaPorAcerto = 1.3f;
    constexpr float kToqueDaMoeda = 10.0f;

    // ---- O fogo amigo: a regra do campo ----

    /// O campo da a volta: o tiro do aluno que sai por cima (o que errou o professor) volta por
    /// baixo, no mesmo x, e machuca; o tiro do professor que sai por baixo reaparece em cima, uma vez.
    constexpr float kAvisoDoFogoAmigo = 1.3f;
    constexpr float kVelocidadeDoRetorno = 330.0f;
    constexpr float kFaixaDeSaida = 30.0f;
    bool SaiuPorCima(float y, float topo);
    bool SaiuPorBaixo(float y, float fundo);
    Vector2 OndeVolta(float x, float fundo);

    // ---- O FPS: a regra do tempo ----

    /// O jogo perde o limite de FPS, e o professor atira de dois jeitos. O VERMELHO foi programado sem
    /// deltaTime: anda tantos px por quadro, gira tantos graus por quadro, dispara a cada tantos
    /// quadros - e entao corre com o FPS (o dobro de quadros, o dobro da velocidade: o desenho e o
    /// mesmo, so o tempo dele muda). O AZUL usa o deltaTime: tantos px por segundo, em qualquer FPS. O
    /// FPS e do aluno: segurar o foco liga o modo economia, e o jogo cai para kFpsMinimo - o vermelho
    /// em camera lenta, mas o aluno devagar (o foco) para as paredes azuis; solto, o FPS sobe ate o
    /// teto do degrau, e o vermelho dispara. O primeiro inimigo, que volta nesta fase, tambem anda
    /// sem deltaTime.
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
    constexpr float kSaveDevagar = 90.0f;
    constexpr float kSavePorPonto = 14.0f;   ///< px/s a mais por ponto de diferenca
    constexpr float kSaveRapido = 215.0f;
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
    /// Quando sai um save: o primeiro logo no comeco da etapa, e um novo kEntreSaves depois de cada
    /// load - enquanto ainda houver tempo para ele andar. 'ultimoLoad' < 0: nenhum ainda.
    constexpr float kPrimeiroSave = 1.0f;
    constexpr float kEntreSaves = 1.4f;
    constexpr float kUltimoSave = 7.6f;
    bool HoraDeSalvar(float te, float ultimoLoad);

    struct Degrau {
        // A inversao e o fogo amigo.
        float entreAneis = 1.0f;
        int tirosDoAnel = 14;
        float velocidade = 190.0f;
        float entreLeques = 1.5f;
        int tirosDoLeque = 5;
        float entreTiros = 0.85f;   ///< no fogo amigo: os leques que dao a volta
        // O save/load.
        float entreAneisDoMotor = 1.15f;
        int tirosDoAnelDoMotor = 12;
        float velocidadeDoMotor = 175.0f;
        float entreLequesDoMotor = 1.6f;
        int tirosDoLequeDoMotor = 3;
        // O FPS: a espiral vermelha (sem deltaTime, em quadros de kFpsDeReferencia) e as paredes azuis.
        float fpsMaximo = 144.0f;          ///< sem foco, o FPS sobe ate aqui
        float entreEspirais = 0.12f;       ///< um par de tiros a cada (a 60 FPS)
        float giroDaEspiral = 17.0f;       ///< graus a cada par
        float velocidadeVermelha = 120.0f; ///< px/s a 60 FPS
        float entreParedes = 2.3f;
        float velocidadeAzul = 205.0f;     ///< px/s, em qualquer FPS
    };
    Degrau DegrauDo(Dificuldade::Nivel n);
}

// ---- A repescagem: o lancamento ----

/// O dia do lancamento: o jogo vai ao ar com bugs, e cada etapa e um. O placar fica apagado - o que
/// acontece se ve no campo, e nao se le - e cada troca de etapa e um glitch na tela:
///   1. a hitbox: o Ctrl+D duplica o aluno, e a hitbox pula de um para o outro;
///   2. o crash: o jogo para de responder e o aluno escolhe a tiro - na segunda vez, com a janela
///      arrastada pelo campo;
///   3. a frota: o jogo vira Space Invaders, com o aluno no trilho e o professor de disco voador;
///   4. os creditos: sobem, param inteiros na tela, e ficam ate o fim.
namespace Lancamento {

    constexpr const char* kFase = "StateFinal";
    constexpr std::array<const char*, 4> kEtapas = {"Hitbox", "Crash", "Frota", "Creditos"};
    /// A frota e a mais longa: zerar uma onda leva tempo, e vale zerar mais de uma. Os creditos sobem
    /// devagar e ficam parados na tela antes do fim (kSegurarOsCreditos).
    constexpr std::array<float, 4> kDuracoes = {14.0f, 14.0f, 24.0f, 18.0f};
    constexpr float kDuracaoDaFase = 70.0f;
    /// O glitch da troca de etapa: faixas da tela deslocadas, por este tempo.
    constexpr float kGlitch = 0.4f;
    constexpr const char* kGatilhoDoAnel = "anel";
    constexpr const char* kGatilhoDoTiro = "tiro";
    constexpr const char* kGatilhoDaChuva = "chuva";
    constexpr const char* kGatilhoDoBotao = "botao";
    constexpr const char* kGatilhoDoEstilhaco = "estilhaco";
    constexpr const char* kGatilhoDoBug = "bug";
    constexpr const char* kGatilhoDaQueda = "queda";
    constexpr const char* kGatilhoDaBarreira = "barreira";
    constexpr const char* kGatilhoDaLetra = "letra";

    // ---- A hitbox: o Ctrl+D ----

    /// Em kDuplica o jogo duplica o aluno: o gemeo e o espelho dele na linha do meio do campo, e anda
    /// junto - ao contrario, no x. So um dos dois tem a hitbox (o circulo do modo debug): o tiro
    /// machuca esse e atravessa o outro, apagado. A hitbox comeca no aluno e pula para o outro em
    /// cada uma das kTrocas, com kAvisoDaTroca de aviso; sao quatro, e ela termina com o aluno.
    /// A chuva cai na metade do campo de quem acabou de receber a hitbox: a cada troca, o aluno cruza
    /// o meio. Ela comeca kAtrasoDaChuva depois da troca e para no aviso da seguinte - na troca so
    /// cai o que ja estava caindo.
    constexpr float kDuplica = 0.6f;
    constexpr std::array<float, 4> kTrocas = {3.8f, 6.6f, 9.2f, 11.6f};
    constexpr float kAvisoDaTroca = 0.9f;
    constexpr float kAtrasoDaChuva = 0.3f;
    /// A chuva seca este tempo antes do fim da etapa: o crash comeca com o campo limpo de gotas.
    constexpr float kSecaDaHitbox = 1.6f;
    /// Quantas trocas ja houve em 'te'; -1 antes de kDuplica (ainda sem gemeo).
    int TrocasAte(float te);
    /// Se a hitbox esta no gemeo em 'te'.
    bool HitboxNoGemeo(float te);
    /// O aviso da proxima troca em 'te': de 0 (comecou) ate 1 (a troca); -1 fora do aviso.
    float AvisoDaTroca(float te);
    /// Se a chuva cai em 'te'.
    bool ChoveEm(float te);
    /// O espelho de 'x' na linha x = 'meio'.
    float Espelhar(float x, float meio);
    /// A metade da chuva: 0 a esquerda do meio, 1 a direita - a de quem esta em 'x'.
    int LadoDaChuva(float x, float meio);

    // ---- O crash ----

    /// O jogo "para de responder": os tiros congelam, a tela embranquece e a janela do sistema abre,
    /// com dois botoes que se derrubam a tiro. ESPERAR destrava do jeito que estava (e vale nota);
    /// FECHAR estilhaca cada tiro congelado; e quem nao escolhe a tempo ve o jogo voltar acelerado.
    /// A janela travada machuca quem encosta. Na segunda travada o professor a pega pela barra do
    /// titulo e a arrasta pelo campo - e ela deixa o rastro do programa que nao redesenha: uma copia
    /// a cada kPassoDoRastro px, que dura kVidaDoRastro e machuca tambem. A escolha redesenha a tela,
    /// e o rastro some.
    constexpr std::array<float, 2> kTravadas = {1.4f, 6.6f};
    constexpr std::array<float, 2> kEsperas = {3.2f, 5.6f};
    /// A travada em curso em 'te' (0 ou 1), ou -1.
    int TravadaEm(float te);
    enum class Escolha { Nenhuma, Esperar, Fechar };
    /// Por quanto a velocidade dos tiros e multiplicada na volta.
    float FatorDaVolta(Escolha e);
    /// De que lado o ESPERAR fica na travada 'k' (0: esquerda; 1: direita): troca de uma para a outra.
    int LadoDoEsperar(int k);
    constexpr float kPremioPorEsperar = 1.5f;
    /// A janela: as meias medidas, onde os botoes ficam a partir do meio dela, e o retangulo que
    /// machuca (o dela, kFolgaDaJanela para dentro de cada lado).
    constexpr float kMeiaLarguraDaJanela = 220.0f;
    constexpr float kMeiaAlturaDaJanela = 78.0f;
    constexpr float kBotaoX = 105.0f;
    constexpr float kBotaoY = 40.0f;
    constexpr float kFolgaDaJanela = 10.0f;
    /// Se o circulo de centro 'p' e raio 'raio' encosta na janela de meio 'meio'.
    bool NaJanela(Vector2 p, float raio, Vector2 meio);
    /// O arrasto: o ponteiro chega em kPegaAJanela; depois a janela vai de um ponto do kCaminho (em
    /// fracoes do campo) ao seguinte em kArraste segundos, e para kPausaDoArraste antes do outro. O
    /// primeiro ponto e onde a janela abre, nas duas travadas.
    constexpr float kPegaAJanela = 0.5f;
    constexpr float kArraste = 0.85f;
    constexpr float kPausaDoArraste = 0.35f;
    constexpr std::array<std::array<float, 2>, 5> kCaminho = {{{0.50f, 0.42f}, {0.27f, 0.60f}, {0.70f, 0.72f},
                                                                {0.66f, 0.36f}, {0.36f, 0.50f}}};
    /// O meio da janela 'desde' segundos depois que a travada abriu, no campo 'c'.
    Vector2 JanelaArrastada(float desde, const JogosDigitais::Campo& c);
    /// Se o ponteiro esta arrastando a janela 'desde' segundos depois que a travada abriu.
    bool Arrastando(float desde);
    constexpr float kPassoDoRastro = 36.0f;
    constexpr float kVidaDoRastro = 1.6f;
    /// O que machuca e nao e projetil, como o piloto da simulacao o ve: circulos.
    struct Perigo {
        Vector2 onde;
        float raio = 0.0f;
    };
    /// A janela de meio 'meio' em circulos que cobrem o retangulo que machuca.
    std::vector<Perigo> CirculosDaJanela(Vector2 meio);

    // ---- A frota: o Space Invaders ----

    /// O jogo troca de genero. O aluno desliza para o trilho (kDescidaAoTrilho segundos) e la fica:
    /// so anda para os lados. A frota de bugs marcha de um lado ao outro, desce a cada batida na
    /// borda e solta tiros - um em kMiraDaFrota da coluna mais perto do aluno. Na frente do aluno ficam
    /// as barreiras, como no fliperama: elas seguram os tiros da frota - e os do aluno tambem -, e cada
    /// bloco se gasta com kVidaDoBloco tiros, de qualquer lado.
    /// Cada bug vale kPremioPorBug, e zerar a frota vale kPremioDaFrotaLimpa; a onda seguinte chega
    /// mais baixa e marcha mais rapido. A frota que chega nas barreiras invade: acerta o aluno e
    /// volta para o alto. O Ponto Extra ajuda - a onda dele desfaz os bugs que alcanca -, mas nao e
    /// preciso: todo bug cai a tiro.
    /// E o professor e o disco voador do fliperama: sai pelo lado e, de kEntreDiscos em kEntreDiscos
    /// segundos, cruza o alto do campo, por cima da frota, soltando bombas. So entao o tiro nele conta
    /// - e vale kFatorDoDisco.
    constexpr float kDescidaAoTrilho = 0.8f;
    /// O trilho fica a isto do fundo do campo.
    constexpr float kTrilhoDoFundo = 58.0f;
    float AlturaDoTrilho(const JogosDigitais::Campo& c);
    constexpr int kFileiras = 3;
    constexpr int kColunasDaFrota = 9;
    constexpr float kEspacoX = 74.0f;
    constexpr float kEspacoY = 50.0f;
    constexpr float kPassoDaFrota = 30.0f;
    constexpr float kDescidaDaFrota = 40.0f;
    constexpr float kChegadaDaFrota = 0.9f;
    /// O meio do desenho de um bug ate a borda dele.
    constexpr float kMeioDoBug = 16.0f;
    struct Marcha {
        float dx = 0.0f;
        int descidas = 0;
    };
    /// Onde a frota esta depois de 'passos' passos, com 'folga' px livres de cada lado.
    Marcha MarchaEm(int passos, float folga);
    /// A altura da primeira fileira da onda 'onda' (0 e a primeira): cada onda, uma descida mais baixa.
    constexpr float kTopoDaFrota = 150.0f;
    constexpr int kOndasMaisBaixas = 3;
    float TopoDaFrota(int onda, const JogosDigitais::Campo& c);
    Vector2 LugarNaFrota(int fileira, int coluna, Vector2 centroDoTopo, const Marcha& m);
    /// O intervalo entre dois passos da frota com 'vivos' de 'total' bugs na onda 'onda' (0 e a
    /// primeira): a frota cheia anda no 'base'; a de um bug so, a 40% dele; cada onda, 80% da anterior.
    float EntrePassos(float base, int vivos, int total, int onda);
    /// Se o bug mais baixo, com o meio em 'y', ja chegou nas barreiras: a invasao.
    bool Invadiu(float y, const JogosDigitais::Campo& c);
    constexpr int kMiraDaFrota = 3;
    constexpr float kPremioPorBug = 0.1f;
    constexpr float kPremioDaFrotaLimpa = 1.5f;
    /// As barreiras: kBarreiras delas, de kFileirasDaBarreira x kColunasDaBarreira blocos de
    /// kBlocoDaBarreira px, espalhadas pela largura do campo, a kAlturaDasBarreiras do fundo.
    constexpr int kBarreiras = 4;
    constexpr int kFileirasDaBarreira = 2;
    constexpr int kColunasDaBarreira = 4;
    constexpr float kBlocoDaBarreira = 24.0f;
    constexpr float kAlturaDasBarreiras = 150.0f;
    constexpr int kVidaDoBloco = 3;
    /// O centro do bloco ('fileira', 'coluna') da barreira 'barreira', no campo 'c'.
    Vector2 LugarNaBarreira(int barreira, int fileira, int coluna, const JogosDigitais::Campo& c);
    /// A cara do bloco com 'vida' tiros de vida: inteiro, rachado e quase caindo.
    const char* CaraDaBarreira(int vida);
    /// O disco: a primeira travessia comeca em kPrimeiroDisco, e cada uma leva kTravessiaDoDisco, de
    /// kForaDoCampo px fora de um lado ate kForaDoCampo px fora do outro, a kAlturaDoDisco do alto. A
    /// travessia que nao acabaria antes do fim da etapa nao comeca.
    constexpr float kPrimeiroDisco = 3.5f;
    constexpr float kEntreDiscos = 6.5f;
    constexpr float kTravessiaDoDisco = 3.0f;
    constexpr float kFatorDoDisco = 2.0f;
    constexpr float kAlturaDoDisco = 52.0f;
    constexpr float kForaDoCampo = 150.0f;
    /// A travessia em curso em 'te' (0, 1, ...), ou -1; em 'u', quanto dela ja foi (de 0 a 1).
    int DiscoEm(float te, float* u = nullptr);
    /// A ultima travessia que ja comecou em 'te' (-1: nenhuma ainda).
    int UltimoDisco(float te);
    /// Onde o disco esta na travessia 'k', 'u' dela: as pares vao da esquerda para a direita.
    Vector2 LugarDoDisco(int k, float u, const JogosDigitais::Campo& c);

    // ---- Os creditos ----

    /// Os creditos sobem de baixo, como no cinema, e cada letra e uma peca de enfeite: o tiro passa.
    /// Sobem juntos ate o obrigado, dourado, chegar a kParadaDoObrigado da altura do campo; ai param
    /// inteiros na tela, e ficam ate o fim - pelo menos kSegurarOsCreditos. E os bugs conhecidos
    /// mergulham no aluno: primeiro um a um, do alto; depois que a linha deles (a que diz que nao ha
    /// nenhum) sobe, em revoadas que saem das letras do NENHUM. Cada um vale kPremioPorBugConhecido,
    /// e encostar machuca. O professor fica de lado, sem levar tiro.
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
    /// A linha dos bugs conhecidos, e quantas letras do fim dela ("NENHUM") soltam os bugs.
    constexpr int kLinhaDosBugs = 6;
    constexpr int kLetrasQueSoltamBugs = 6;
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
    constexpr float kPremioPorBugConhecido = 0.08f;
    /// O mergulho: o bug conhecido vira ate Degrau::giroDoBug graus por segundo para o aluno por
    /// Degrau::cacaDoBug segundos, e depois segue reto. Eles param de sair kFimDosBugs antes do fim.
    constexpr float kFimDosBugs = 1.5f;
    /// O rumo (graus) de quem anda em 'rumo' e quer 'alvo', virando no maximo 'giro' graus.
    float Virar(float rumo, float alvo, float giro);
    /// A revoada sai da linha dos bugs quando ela passa desta fracao da altura do campo, para cima.
    constexpr float kRevoadaDesde = 0.7f;
    /// A letra (de 0, o primeiro N, a kLetrasQueSoltamBugs - 1, o M) de onde sai o bug 'k' de uma
    /// revoada de 'quantos': espalhados pelo NENHUM, e cada revoada comeca uma letra adiante.
    int LetraDaRevoada(int k, int quantos, int revoada);
    /// O rumo de saida do bug da letra 'letra' do NENHUM, com o aluno em 'rumoAoAluno' (graus): a
    /// revoada abre em leque, cada letra kPassoDaRevoada graus para fora, sem um bug cruzar o outro.
    constexpr float kPassoDaRevoada = 18.0f;
    float RumoDaRevoada(int letra, float rumoAoAluno);

    struct Degrau {
        // O que ele atira solto na hitbox e no crash: aneis, e leques mirados em quem tem a hitbox.
        float entreAneis = 1.25f;
        int tirosDoAnel = 14;
        float velocidade = 175.0f;
        float entreLeques = 1.4f;
        int tirosDoLeque = 5;
        // A chuva da hitbox.
        float entreGotas = 0.08f;
        float velocidadeDaChuva = 290.0f;
        // A frota e as bombas do disco.
        float entrePassos = 0.3f;
        float entreQuedas = 0.36f;
        float velocidadeDaQueda = 250.0f;
        float entreBombas = 0.5f;
        // Os creditos: a subida e os bugs conhecidos - os do alto, um a um, e as revoadas do NENHUM.
        float subida = 64.0f;
        float entreBugs = 0.9f;
        float entreRevoadas = 1.6f;
        int bugsDaRevoada = 3;
        float velocidadeDosBugs = 200.0f;
        // O mergulho (graus por segundo, por quantos segundos): mais rapido, o bug vira mais, para a
        // curva nao abrir - mas nunca o bastante para dar a volta.
        float giroDoBug = 80.0f;
        float cacaDoBug = 1.4f;
    };
    Degrau DegrauDo(Dificuldade::Nivel n);
}
