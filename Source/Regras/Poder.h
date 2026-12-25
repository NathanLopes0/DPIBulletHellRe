//
// O poder do orientador no TCC: o "especial" da materia que ele da.
//

#pragma once

#include <string>
#include <vector>

#include "Golpe.h"
#include "../Motor/Math.h"

/// Escolher o orientador e escolher um poder - e cada poder e um conceito da materia dele, jogavel:
/// os lacos aninhados do Andre, a pilha do Salles, o HLT do Ricardo, a transacao do Thiago, o
/// try/catch do Luizinho, o automato do Vladimir, os agentes do Julio, a bala de prata da Maria
/// Lucia, o Promise.all() do Lucas e o semaforo do Vitor.
namespace Poder {

    enum class Tipo {
        Nenhum, Matriz, Pilha, Congelar, Transacao, TryCatch, Converter, Agentes, BalaDePrata, PromiseAll, Mutex,
        BuscaBinaria, Rodizio, KMedias, CameraEscura, Helice, ModoDeus, Caramelos
    };

    struct Descricao {
        Tipo tipo = Tipo::Nenhum;
        std::string nome;          ///< a primeira linha do placar: "ROLLBACK"
        std::string efeito;        ///< a segunda: "os tiros do Hugo voltam"
        float duracao = 0.0f;      ///< quanto o efeito dura (zero: instantaneo)
        float raio = 0.0f;         ///< o alcance, nos poderes de area
        int tiros = 0;             ///< nos poderes que atiram
        float intervalo = 0.0f;    ///< entre dois tiros
    };

    /// O poder do orientador da materia 'm'.
    Descricao Da(Golpe::Materia m);

    /// Acertos de aluno no Hugo para encher. So o tiro do aluno carrega: o do orientador - o do golpe
    /// e o do proprio poder - nao, senao o poder que ataca se recarregaria sozinho.
    constexpr float kCarga = 70.0f;
    /// O poder tambem enche com o tempo de luta: sem acertar nada, em kEncheSozinhoEm segundos.
    /// Acertar adianta - e assim da para solta-lo em toda fase do TCC, a primeira inclusive.
    constexpr float kEncheSozinhoEm = 24.0f;
    /// A carga (em acertos) que 'segundos' de luta dao.
    float CargaDoTempo(float segundos);

    /// Quanto do poder esta carregado, de 0 a 1.
    float Fracao(float carga);

    /// Se ele ataca (e entao so paga nota com o escudo do Hugo aberto).
    bool Ataca(Tipo t);

    /// A posicao do agente 'k' de 'n', voando em volta de 'centro', 't' segundos depois de solto:
    /// um anel de 'raio' que gira.
    Vector2 Agente(const Vector2& centro, int k, int n, float t, float raio);

    // ---- Andre: os lacos aninhados ----

    /// for (i) for (j): uma matriz de tiros, linha por linha, cada linha da esquerda para a direita.
    constexpr int kLinhasDaMatriz = 5;
    constexpr int kColunasDaMatriz = 8;
    constexpr float kEntreLinhas = 0.09f;       ///< segundos entre duas voltas do laco de fora
    constexpr float kEntreCelulas = 0.006f;     ///< entre duas voltas do de dentro
    constexpr float kEntreColunas = 24.0f;      ///< px entre dois tiros da mesma linha
    /// Mais lenta que o tiro de sempre: a matriz sobe em bloco, e da para ve-la.
    constexpr float kVelocidadeDaMatriz = 430.0f;

    /// O tiro 'k' da matriz (0 e o primeiro): a linha i, a coluna j, quando sai (segundos desde o
    /// poder) e onde, em px a partir do aluno - a matriz e centrada nele.
    struct Celula {
        int i = 0;
        int j = 0;
        float quando = 0.0f;
        float dx = 0.0f;
    };
    Celula CelulaDaMatriz(int k);

    // ---- Salles: a pilha ----

    /// A capivara empilha o que come (push) e, no fim, devolve tudo no Hugo (pop) - o ultimo que
    /// entrou sai primeiro. Cheia, e stack overflow: ela comeca a devolver na hora, e continua
    /// comendo enquanto o poder dura.
    constexpr int kMaiorPilha = 14;
    constexpr float kEntrePops = 0.07f;

    // ---- Luizinho: try / catch ----

    /// O acerto capturado nao tira nota, e o finally responde com um leque no Hugo.
    constexpr float kAberturaDoFinally = 28.0f;   ///< graus

    /// O desvio, em graus, do tiro 'k' de um leque de 'n' com 'abertura': o do meio vai no alvo.
    float DesvioNoLeque(int k, int n, float abertura);

    // ---- Vitor: o semaforo ----

    /// P(s): uma porta acima do aluno, de parede a parede. O tiro do Hugo que chega nela descendo
    /// para e espera; passa um de cada vez. No V(s) quem ainda esperava morre de inanicao.
    constexpr float kPortaAcimaDoAluno = 170.0f;
    constexpr float kEntrePassagens = 0.55f;
    constexpr float kFolgaDaPorta = 16.0f;

    /// O tiro em 'y', andando 'vy' (para baixo e positivo), esta chegando na porta em 'porta'?
    bool NaPorta(float y, float vy, float porta);

    /// Os agentes do Julio: a velocidade 'velocidade' de um tiro em 'de' virada no maximo 'giro'
    /// radianos por segundo, durante 'dt', na direcao de 'alvo'.
    Vector2 Guiar(const Vector2& velocidade, const Vector2& de, const Vector2& alvo, float giro, float dt);
    constexpr float kGiroDosAgentes = 9.0f;   ///< rad/s

    /// O tiro do Hugo em 'tiro' esta no alcance de quem esta em 'centro', com 'raio'?
    bool NoAlcance(const Vector2& centro, const Vector2& tiro, float raio);

    /// A capivara anda no chao, embaixo do aluno, a esta rapidez (px/s).
    constexpr float kRapidezDaCapivara = 420.0f;

    // ---- Arroyo: a busca binaria ----

    /// A cada passo some a metade dos tiros do Hugo - a mais perto do aluno -, ate sobrar quase nada:
    /// n, n/2, n/4... em log2(n) passos.
    constexpr int kPassosDaBusca = 5;
    constexpr float kEntrePassosDaBusca = 0.32f;

    /// Quantos dos 'n' tiros um passo da busca leva (a metade de cima).
    int LevaNoPasso(int n);

    // ---- Goulart: o Round Robin ----

    /// Os tiros do Hugo em kGruposDoRodizio grupos, e so um anda por vez, por kQuantumDoRodizio
    /// segundos - os outros esperam a vez, parados: o campo inteiro anda a um quarto da rapidez, aos
    /// trancos.
    constexpr int kGruposDoRodizio = 4;
    constexpr float kQuantumDoRodizio = 0.35f;

    /// O grupo que tem a CPU 't' segundos depois de o poder sair.
    int GrupoDaVez(float t);

    // ---- Daniel: as k-medias ----

    /// Os tiros do Hugo em campo viram kGruposDasKMedias grupos (as k-medias, Agrupamento.h), e cada
    /// grupo vira um tiro so, no centroide: dezenas de tiros, de uma vez, viram quatro. E de novo: na
    /// hora e a cada kEntreRodadasDasKMedias segundos, kRodadasDasKMedias vezes.
    constexpr int kGruposDasKMedias = 4;
    constexpr int kRodadasDasKMedias = 4;
    constexpr float kEntreRodadasDasKMedias = 2.0f;
    /// Quanto dura a atribuicao em campo: os tiros param, uma linha liga cada um ao centroide dele, e
    /// eles sao puxados ate la - so entao cada grupo vira um tiro so.
    constexpr float kJuntaDasKMedias = 0.4f;
    constexpr int kIteracoesDasKMedias = 6;
    /// Os centroides das k-medias dos 'pontos': as sementes espalhadas (de ponta a ponta, pelo x), e
    /// kIteracoesDasKMedias rodadas. Devolve tambem o grupo de cada ponto.
    std::vector<Vector2> KMedias(const std::vector<Vector2>& pontos, int k, std::vector<int>& grupos);

    // ---- Michel: a camera escura ----

    /// Uma parede com um furo vai com o aluno, kDistanciaDaParede acima dele: o tiro do Hugo que a
    /// cruza descendo sai do outro lado do furo, de cabeca para baixo - o lugar espelhado no furo, e
    /// a velocidade ao contrario. Ele volta para cima.
    constexpr float kDistanciaDaParede = 110.0f;
    /// A faixa logo abaixo da parede em que o tiro e pego (um quadro de voo do tiro mais rapido).
    constexpr float kFaixaDaParede = 26.0f;
    /// Se o tiro em 'y', descendo a 'vy', acabou de cruzar a parede em 'parede'.
    bool CruzouAParede(float y, float vy, float parede);
    /// O lugar de 'p' do outro lado do furo.
    Vector2 PeloFuro(const Vector2& p, const Vector2& furo);

    // ---- Sabrina: a dupla helice ----

    /// Uma dupla helice de tiros sobe do aluno: a cada kEntrePares segundos sai um par de bases - um
    /// tiro em cada fita, dos dois lados da helice -, e os dois sobem girando em volta do eixo, que
    /// fica onde o aluno estava. A base da frente cresce e varre o tiro do Hugo que encosta nela; a de
    /// tras, menor, passa por tras. Cada par tem a ligacao das duas bases (A-T ou C-G), cada fita o
    /// esqueleto dela, e quem anda enquanto a helice sai a entorta: ela e o rastro do aluno.
    constexpr float kDuracaoDaHelice = 4.0f;
    constexpr float kEntrePares = 0.12f;
    constexpr float kRaioDaHelice = 40.0f;
    constexpr float kVoltaDaHelice = 0.9f;        ///< segundos por volta
    constexpr float kSubidaDaHelice = 360.0f;     ///< px por segundo
    constexpr float kVarreduraDaHelice = 18.0f;   ///< o alcance da base da frente nos tiros do Hugo
    /// Quanto da frente (de -1 a 1) a base precisa estar para varrer.
    constexpr float kFrenteQueVarre = 0.2f;
    struct NaHelice {
        float dx = 0.0f;       ///< o desvio do eixo, de -kRaioDaHelice a kRaioDaHelice
        float frente = 0.0f;   ///< de -1 (atras) a 1 (na frente)
    };
    /// Onde a base da fita 'fita' (0 ou 1) esta 'idade' segundos depois de sair: as duas fitas sempre
    /// em lados opostos.
    NaHelice Base(int fita, float idade);
    /// As bases: 0 e A, 1 e T, 2 e C, 3 e G. O par de cada uma: A-T, C-G.
    int Par(int base);
    char LetraDaBase(int base);
    /// A base do par 'k' do gene que a helice escreve (5' ATGGATTACA... 3').
    int BaseDoGene(int k);

    // ---- Lucas Ferreira: o modo deus ----

    /// O professor de jogos digitais conhece os codigos do jogo, e o TCC vira trapaca: por
    /// kDuracaoDoModoDeus os alunos ficam invenciveis e deixam um rastro de sombras coloridas, as
    /// bordas do campo brilham, e a cada kEntreRaios sai de um deles (na dupla, um de cada vez) um raio
    /// que apaga o tiro do Hugo mais perto - e cada tiro apagado vale kNotaPorRaio. A chuva do Hugo e
    /// grossa: em 18 s sao 300 raios, e a nota vai la para cima. Enquanto isso o orientador nao carrega
    /// (CarregaDuranteOPoder).
    constexpr float kDuracaoDoModoDeus = 18.0f;
    constexpr float kEntreRaios = 0.06f;
    constexpr float kNotaPorRaio = 0.30f;
    /// Quanto o raio fica aceso depois de sair.
    constexpr float kVidaDoRaio = 0.18f;
    /// Quantos raios saem no modo deus inteiro.
    int RaiosDoModoDeus();
    /// Os raios que ja sairam 't' segundos depois de o poder sair: o primeiro sai na hora, e nenhum
    /// depois do fim.
    int RaiosAte(float t);
    /// O tiro mais perto de 'de' entre 'tiros' (o indice), ou -1 sem nenhum.
    int MaisPerto(const std::vector<Vector2>& tiros, const Vector2& de);
    /// Se o acerto do aluno carrega o poder 't' enquanto ele esta em curso. O tempo de luta nunca
    /// carrega nesse meio-tempo; o acerto, sim - menos no modo deus, em que cada raio paga nota.
    bool CarregaDuranteOPoder(Tipo t);

    // ---- Mauro: as balas de caramelo ----

    /// Os tiros do Hugo em volta do aluno viram balas de caramelo: no maximo kCaramelos, os mais perto,
    /// ate kAlcanceDosCaramelos dele. Elas caem devagar enquanto o poder dura, vem para quem chega perto,
    /// e cada uma pega vale kNotaPorCaramelo.
    constexpr int kCaramelos = 24;
    constexpr float kAlcanceDosCaramelos = 300.0f;
    constexpr float kDuracaoDosCaramelos = 6.0f;
    constexpr float kNotaPorCaramelo = 0.5f;
    constexpr float kQuedaDosCaramelos = 46.0f;    ///< px por segundo
    constexpr float kPuxaoDosCaramelos = 150.0f;   ///< a essa distancia a bala vem para o aluno
    constexpr float kVemParaOAluno = 330.0f;       ///< px por segundo, na mao dele
    constexpr float kPegaOCaramelo = 30.0f;
    /// Os indices dos tiros que viram balas: os mais perto de 'de' primeiro.
    std::vector<int> ViramCaramelos(const std::vector<Vector2>& tiros, const Vector2& de);
    /// Onde a bala em 'onde' esta 'dt' segundos depois, com o aluno em 'aluno': cai, ou vem para ele.
    Vector2 AndaOCaramelo(const Vector2& onde, const Vector2& aluno, float dt);

    // ---- A cara ----

    /// A folha com o projetil de cada professor (Ferramentas/gerar_hugo.py): o
    /// tiro do orientador tem a cara da materia dele.
    constexpr const char* kFolhaDasMaterias = "Teachers/Projectiles/DPIBHHugoTcc";
    /// O ladrilho do Arroyo na folha: o quadro 22, depois da Caixa; o do Goulart, o 23; o do Daniel, o 24;
    /// o do Michel, o 25; o da Sabrina, o 26; o do Lucas Ferreira, o 27; o do Mauro, o 28.
    constexpr int kQuadroDoArroyo = 22;
    constexpr int kQuadroDoGoulart = 23;
    constexpr int kQuadroDoDaniel = 24;
    constexpr int kQuadroDoMichel = 25;
    constexpr int kQuadroDaSabrina = 26;
    constexpr int kQuadroDoFerreira = 27;
    constexpr int kQuadroDoMauro = 28;

    /// O quadro da materia 'm' em kFolhaDasMaterias; -1 sem materia (o tiro de sempre).
    int QuadroDaMateria(Golpe::Materia m);

    // ---- A previa ----

    /// O poder em miniatura, para a tela em que se escolhe o orientador: um campo de 1 x 1 (o Hugo
    /// em cima, o aluno embaixo) desenhado em pontos e tracos, mais a legenda do passo - um
    /// desenho animado do que o botao 3 vai fazer. Volta ao comeco a cada kCicloDaPrevia.
    enum class Marca { TiroDoHugo, TiroSeu, Aluno, Hugo, Figura, Estrutura, Apagado };
    struct Ponto {
        Marca marca = Marca::TiroDoHugo;
        float x = 0.0f;
        float y = 0.0f;
    };
    struct Traco {
        Marca cor = Marca::Estrutura;
        float x0 = 0.0f;
        float y0 = 0.0f;
        float x1 = 0.0f;
        float y1 = 0.0f;
    };
    struct Quadro {
        std::vector<Ponto> pontos;
        std::vector<Traco> tracos;
        std::string legenda;
    };
    constexpr float kCicloDaPrevia = 4.5f;
    Quadro Previa(Tipo t, float tempo);
}
