//
// A Fase Final da prova final do semestre (INF 216): o motor do jogo, um ato para cada funcao do laco dele.
//

#pragma once

#include <array>
#include <cstddef>
#include <string>
#include <vector>

#include "../Motor/Math.h"
#include "../Regras/Variacao.h"
#include "JogosDigitais.h"

/// Na prova final do semestre (requisitos-semestre.md, D21) os creditos mentem: ha um bug conhecido, o jogo cai
/// (segmentation fault), e quem o reabre e o depurador. O campo deixa de ser o caderno e vira o editor do motor, o
/// professor vira o proprio motor, e a luta segue pelo laco que todo jogo tem:
///   - processarEntrada() (Entrada, StateTen): o mouse arrasta uma selecao em cima de quem joga, e o direcional
///     dita uma sequencia de setas, cada uma uma parede de pixels para aquele lado;
///   - atualizar() (Atualizacao, StateEleven): nada anda entre um passo do laco e o outro - e no passo tudo pula
///     uma casa da grade de uma vez, para onde o contorno ja mostrava;
///   - desenhar() (Desenho, StateTwelve): a tela nao foi desenhada; so se ve em volta de cada aluno, onde a linha de
///     varredura passa, e o raio que o motor traca;
///   - while (jogando) (Laco, StateFinal): os tres, cada volta mais depressa, ate o break.
/// Cada ato tem a integridade do motor: quem a zera passa para a funcao seguinte antes do tempo, e ganha por isso.
/// Aqui ficam as contas; quem poe os tiros no campo e o Ferreira (FerreiraMotor.cpp).
namespace MotorDoJogo {

    using JogosDigitais::Campo;

    // ---- As fases ----

    /// As sete provas ficam onde sempre estiveram (JogosDigitais.h). Os creditos passam a oitava, e a Fase Final vem
    /// depois deles. Os nomes que o codigo e os dados dividem: um teste confere cada um.
    constexpr const char* kFaseDosCreditos = "StateEight";
    constexpr const char* kFaseDaQueda = "StateNine";
    constexpr const char* kFaseDaEntrada = "StateTen";
    constexpr const char* kFaseDaAtualizacao = "StateEleven";
    constexpr const char* kFaseDoDesenho = "StateTwelve";
    constexpr const char* kFaseDoLaco = "StateFinal";
    constexpr float kDuracaoDosCreditos = 24.0f;
    constexpr float kDuracaoDaQueda = 8.0f;
    constexpr float kDuracaoDoAto = 42.0f;
    constexpr float kDuracaoDoDesenho = 62.0f;   ///< a tela em perspectiva pede mais tempo (PalcoEm3D.h)
    constexpr float kDuracaoDoLaco = 56.5f;
    /// Quanto dura a fase 'fase' na prova final do semestre: as sete provas, o de sempre.
    float DuracaoDa(const std::string& fase);

    enum class Ato { Nenhum, Entrada, Atualizacao, Desenho, Laco };
    Ato AtoDa(const std::string& fase);
    /// A funcao do laco de cada ato, como ela se escreve; no Laco, o proprio while.
    const char* NomeDo(Ato a);

    /// As linhas do laco, no fundo do campo, e a que o ato 'a' executa agora.
    constexpr std::array<const char*, 6> kCodigo = {"while (jogando) {", "    processarEntrada();", "    atualizar(dt);",
                                                    "    desenhar();", "}", "return 0;"};
    int LinhaDo(Ato a);
    constexpr int kLinhaDoBreak = 4;
    constexpr const char* kBreak = "    break;";

    /// A nota que cada fase pede no fim dela para a luta seguir (Boss::NotaMinimaNoFimDe): a de exame na setima prova,
    /// como sempre, e a de aprovacao nos creditos - so quem passou na INF 216 ve o que vem depois. Nas outras, zero.
    float NotaMinimaNoFimDe(const std::string& fase);
    /// O que cada acerto no motor paga do ganho de sempre, e o fator da fase limpa de cada ato. Quem chega nele traz a
    /// nota das provas: aqui ela so tem de aguentar.
    constexpr float kFatorDoGanho = 0.22f;
    constexpr float kFatorDaFaseLimpa = 0.5f;
    float FatorDoGanhoDa(const std::string& fase);
    float FatorDaFaseLimpaDa(const std::string& fase);

    /// Os gatilhos dos tiros dele, em fases-final.json: o pixel da parede do direcional, a alca da selecao, o bloco do
    /// passo, o foton do anel, e o lixo de memoria dos leques mirados.
    constexpr const char* kGatilhoDoPixel = "pixel";
    constexpr const char* kGatilhoDaAlca = "alca";
    constexpr const char* kGatilhoDoQuadro = "quadro";
    constexpr const char* kGatilhoDoFoton = "foton";
    constexpr const char* kGatilhoDoLixo = "lixo";

    // ---- A queda do jogo ----

    /// O campo apaga, o terminal escreve o que aconteceu, uma linha a cada kEntreLinhasDoTerminal, e em kAcende o
    /// motor aparece no lugar do jogo. Nada machuca, e ele nao leva tiro.
    constexpr std::array<const char*, 7> kTerminal = {"$ ./DPIBulletHellRe --semestre",
                                                      "Segmentation fault (core dumped)",
                                                      "$ gdb ./DPIBulletHellRe core",
                                                      "#0  MotorDoJogo::Executar (jogando=true) at Motor.cpp:216",
                                                      "#1  main () at Main.cpp:42",
                                                      "(gdb) print bugsConhecidos",
                                                      "$1 = 1   // o professor"};
    constexpr float kApaga = 0.35f;
    constexpr float kPrimeiraLinha = 0.6f;
    constexpr float kEntreLinhasDoTerminal = 0.55f;
    constexpr float kAcende = 5.0f;
    constexpr float kMontagem = 1.6f;   ///< ele se monta, de baixo para cima, desde kAcende
    /// Quantas letras da linha 'linha' do terminal ja foram escritas em 'te'.
    int LetrasNoTerminal(int linha, int quantas, float te);
    /// Quanto do motor ja esta montado, de 0 a 1.
    float Montado(float te);

    // ---- A integridade ----

    /// Os acertos que cada ato aguenta, sozinho e em dupla. O laco nao tem os dele: so o break o quebra.
    float IntegridadeDo(Ato a, std::size_t alunos);
    constexpr float kNaDupla = 1.7f;
    /// Nenhum ato acaba antes de kMinimoDoAto da duracao dele: ate la a integridade nao cai abaixo de PisoEm (uma
    /// fracao dela), por mais que se acerte - todo mundo ve o que cada funcao faz, e o truque dela (TruquesDoMotor.h).
    constexpr float kMinimoDoAto = 0.9f;
    float PisoEm(float te, float duracao);
    /// O que se ganha por zera-la antes do fim do ato (Battle::Conquistar).
    constexpr float kPremioDoAto = 3.0f;

    // ---- Ato 1: processarEntrada() ----

    struct Caixa {
        Vector2 de;
        Vector2 ate;
        [[nodiscard]] float Largura() const { return ate.x - de.x; }
        [[nodiscard]] float Altura() const { return ate.y - de.y; }
        [[nodiscard]] Vector2 Centro() const { return (de + ate) * 0.5f; }
    };
    /// Se 'p' esta em 'c', com 'folga' px para fora.
    bool Dentro(const Caixa& c, Vector2 p, float folga = 0.0f);

    /// O que o ato faz, e quando: a selecao do mouse ('quantas', uma atras da outra) e a sequencia do direcional
    /// ('quantas' setas).
    enum class Comando { Selecao, Sequencia };
    struct Evento {
        float quando;
        Comando comando;
        int quantas;
    };
    /// Dos 9,6 em diante as selecoes dividem o campo com as copias, e aos 24,8 elas dao lugar a fila (TruquesDoMotor.h).
    constexpr std::array<Evento, 8> kEventos = {{{1.2f, Comando::Selecao, 1},
                                                 {2.8f, Comando::Selecao, 1},
                                                 {4.4f, Comando::Sequencia, 3},
                                                 {12.8f, Comando::Selecao, 1},
                                                 {14.5f, Comando::Selecao, 2},
                                                 {16.4f, Comando::Selecao, 2},
                                                 {20.4f, Comando::Selecao, 2},
                                                 {22.4f, Comando::Selecao, 1}}};

    /// O mouse aperta num canto, arrasta ate o outro por kArrasta e solta: tudo o que esta dentro e selecionado - o
    /// acerto -, por kSolta. Quem esta dentro quando ele aperta tem tempo de sair por algum lado (Saida). E as alcas
    /// da selecao, uma em cada canto e no meio de cada lado, saem voando quando ele solta.
    constexpr float kArrasta = 0.9f;
    constexpr float kSolta = 0.14f;
    constexpr float kEntreSelecoes = 0.42f;
    constexpr float kMeiaLargura = 185.0f;
    constexpr float kMeiaAltura = 120.0f;
    constexpr float kAlcasAndam = 190.0f;
    /// A selecao em cima de quem esta em 'aluno', um pouco fora do meio (o sorteio), dentro do campo. A saida mais perto
    /// nunca fica a mais de kSaidaMaxima: no canto, com a parede de dois lados, a selecao encolhe.
    constexpr float kSaidaMaxima = 170.0f;
    constexpr float kFolgaDaSaida = 26.0f;   ///< o corpo de quem sai
    Caixa SelecaoEm(Variacao::Sorteio& s, Vector2 aluno, const Campo& c);
    /// O pedaco que o mouse ja cobriu, 's' segundos depois de apertar: do canto de cima a esquerda para baixo.
    Caixa Arrastada(const Caixa& c, float s);
    /// As oito alcas.
    std::array<Vector2, 8> Alcas(const Caixa& c);
    /// O ponto de fora de 'c' (a 'folga' px dela) mais perto de 'p' e dentro do campo: por onde se sai.
    Vector2 Saida(const Caixa& c, Vector2 p, const Campo& campo, float folga);

    /// Uma seta do direcional: para onde a parede de pixels anda, e onde fica o vao dela - o x, na que sobe ou desce;
    /// o y, na que vai para os lados.
    enum class Seta { Cima, Baixo, Esquerda, Direita };
    struct Tecla {
        Seta seta = Seta::Baixo;
        float vao = 0.0f;
    };
    Vector2 RumoDa(Seta s);
    bool NaVertical(Seta s);
    constexpr float kVaoDaTecla = 132.0f;
    constexpr float kEntrePixels = 32.0f;
    constexpr float kPixelNaVertical = 330.0f;
    constexpr float kPixelNaHorizontal = 430.0f;
    /// O direcional mostra as setas uma a uma (kMostraCadaSeta), respira, e so entao as aperta, na mesma ordem; o
    /// corredor de cada uma acende kAvisoDaTecla antes de a parede entrar.
    constexpr float kMostraCadaSeta = 0.34f;
    constexpr float kRespiroDaSequencia = 0.5f;
    constexpr float kEntreTeclas = 0.82f;
    constexpr float kAvisoDaTecla = 0.6f;
    /// As teclas de uma sequencia, com um ponto que serve para todas: os vaos andam pouco (kPassoDoSeguro) em volta de
    /// 'seguro', que Sequencia sorteia ao alcance de quem esta em 'aluno'. Duas seguidas nunca sao a mesma.
    constexpr float kPassoDoSeguro = 26.0f;
    struct Sequencia {
        std::vector<Tecla> teclas;
        Vector2 seguro;
    };
    Sequencia Digitar(Variacao::Sorteio& s, int quantas, Vector2 aluno, const Campo& c);
    /// Quando a tecla 'k' de 'quantas' e apertada, em segundos desde o comeco da sequencia.
    float QuandoAperta(int k, int quantas);
    /// Onde nascem os pixels da parede da tecla 't': na borda de onde ela vem, sem os do vao.
    std::vector<Vector2> ParedeDa(const Tecla& t, const Campo& c);

    /// O leque de lixo da memoria, mirado, enquanto o direcional nao dita nada.
    constexpr float kEntreLeques = 1.15f;
    constexpr int kTirosDoLeque = 7;
    constexpr float kAberturaDoLeque = 74.0f;
    constexpr float kVelocidadeDoLeque = 225.0f;

    // ---- Ato 2: atualizar() ----

    /// A grade do passo: a do caderno, que agora manda.
    constexpr float kCasa = 40.0f;
    /// Quanto o bloco cresce para encher a casa dele.
    constexpr float kTamanhoDoQuadro = 1.6f;
    struct Casa {
        int coluna = 0;
        int linha = 0;
        bool operator==(const Casa& o) const { return coluna == o.coluna && linha == o.linha; }
    };
    int Colunas(const Campo& c);
    int Linhas(const Campo& c);
    Vector2 CentroDa(Casa k, const Campo& c);
    Casa CasaDe(Vector2 p, const Campo& c);
    /// Uma peca do ato: onde esta e quantas casas anda por passo.
    struct Andante {
        Casa onde;
        int dc = 0;
        int dl = 1;
    };
    bool NoCampo(Casa k, const Campo& c, int folga = 1);

    /// O intervalo ate o proximo passo, em 'te' de um ato de 'duracao': de kPassoLento a kPassoRapido.
    constexpr float kPassoLento = 0.38f;
    constexpr float kPassoRapido = 0.25f;
    float EntrePassos(float te, float duracao);
    /// O pico de dt: o laco trava por kTravado, com o contorno mostrando tres casas adiante, e o passo seguinte vale
    /// kCasasNoPico. Em 'te', se o proximo passo e um pico: um por instante de kPicos.
    constexpr std::array<float, 3> kPicos = {6.5f, 18.0f, 29.5f};
    constexpr float kTravado = 1.05f;
    constexpr int kCasasNoPico = 3;
    /// Quantos picos ja deviam ter vindo ate 'te'.
    int PicosAte(float te);

    /// A fileira que desce: blocos de kCheias casas com vaos de kVazias, a partir de 'comeco'. A seguinte comeca ate
    /// kDesvioDaFileira casas para o lado: quem esta num vao chega ao de baixo dela.
    constexpr int kCheias = 5;
    constexpr int kVazias = 2;
    constexpr int kDesvioDaFileira = 2;
    std::vector<Andante> Fileira(int comeco, const Campo& c);
    int ProximoComeco(Variacao::Sorteio& s, int comeco);
    constexpr int kPassosEntreFileiras = 4;
    /// Se a coluna 'coluna' e um vao da fileira que comeca em 'comeco'.
    bool EhVao(int coluna, int comeco);
    /// O anel que sai do motor: doze rumos da grade.
    std::vector<Andante> AnelNaGrade(Casa centro);
    constexpr int kPassosEntreAneis = 8;
    /// O trem: kVagoes casas seguidas, na linha 'linha', de um lado ao outro, duas casas por passo.
    constexpr int kVagoes = 6;
    constexpr int kPassosEntreTrens = 5;
    std::vector<Andante> Trem(int linha, bool daDireita, const Campo& c);

    // ---- Ato 3: desenhar() ----

    /// So se ve a kLuz px de cada aluno, e atras da linha de varredura, que desce o campo em kVarredura segundos e
    /// deixa kRastro px acesos.
    constexpr float kLuz = 150.0f;
    constexpr float kLuzDoMotor = 118.0f;
    constexpr float kVarredura = 2.3f;
    constexpr float kRastro = 190.0f;
    float LinhaDeVarredura(float te, const Campo& c);
    /// Quanto se ve do que esta na altura 'y', de 0 a 1, com a varredura em 'linha'.
    float LuzDaVarredura(float y, float linha);
    /// Os raios que o motor traca: um leque de 'quantos', a kEntreRaios graus um do outro, com o do meio em quem joga.
    /// Por kTraca segundos sao so o traco; por kAcesos, o raio inteiro, de kMeioRaio px para cada lado.
    constexpr float kEntreRaios = 19.0f;
    constexpr float kTraca = 0.85f;
    constexpr float kAcesos = 0.42f;
    constexpr float kMeioRaio = 13.0f;
    constexpr float kPrimeiroRaio = 1.6f;
    float EntreRaiosEm(float te, float duracao);
    std::vector<float> Raios(float centro, int quantos);
    /// A distancia de 'p' ao raio que sai de 'de' no rumo 'graus' (atras dele, a 'de').
    float DistanciaAoRaio(Vector2 p, Vector2 de, float graus);
    constexpr float kEntreAneis = 0.95f;
    constexpr int kTirosDoAnel = 20;
    constexpr float kVelocidadeDoAnel = 142.0f;

    // ---- Ato 4: while (jogando) ----

    /// As voltas do laco, cada uma mais curta, e depois delas o fim. Cada volta reparte o tempo dela entre os tres atos.
    constexpr std::array<float, 2> kVoltas = {26.25f, 22.5f};
    constexpr float kFimDoLaco = 48.75f;
    struct NoLaco {
        int volta = 0;           ///< 0, 1; e 2 depois do fim
        Ato ato = Ato::Entrada;  ///< Nenhum depois do fim
        float ha = 0.0f;         ///< segundos desde que o ato da volta comecou
        float dura = 0.0f;       ///< quanto ele dura
    };
    NoLaco LacoEm(float te);

    // ---- O fim ----

    /// O break: o motor para, racha por kRacha e estoura. So com a nota de passar; sem ela, a luta acaba ali.
    constexpr float kRacha = 1.7f;
}
