//
// As correntes do Vitor: saem dos quatro cantos do campo e prendem o aluno.
//

#pragma once

#include <array>
#include <string>
#include <vector>

#include "../Regras/Dificuldade.h"
#include "../Regras/Variacao.h"

/// A piada de "concorrentes", agora inteira: nas fases 1 e 2 do Vitor as correntes saem dos quatro
/// cantos do campo, uma de cada canto, numa rajada. Cada uma avisa - armada no canto, tremendo, com a
/// linha da mira no aluno - e entao avanca, bem rapido, ate onde o aluno estava na hora em que ela
/// saiu: ela nao segue. A que pega prende o aluno no lugar, e os tiros da fase vao atras dele; a que
/// erra fica um instante esticada e recua para o canto.
namespace Correntes {

    /// Os nomes que o codigo e os dados dividem. Um teste confere cada um.
    constexpr const char* kGatilhoDaCorrente = "corrente";
    constexpr const char* kCaraDaCorrente = "Algema";

    /// As fases em que as correntes saem: a dos semaforos e a das threads.
    constexpr std::array<const char*, 2> kFases = {"StateOne", "StateTwo"};
    [[nodiscard]] bool FaseDasCorrentes(const std::string& fase);

    struct Ponto {
        float x = 0.0f;
        float y = 0.0f;
    };
    struct Campo {
        float x = 0.0f;
        float y = 0.0f;
        float w = 0.0f;
        float h = 0.0f;
    };

    // ---- Os cantos ----

    enum class Canto { CimaEsquerda, CimaDireita, BaixoDireita, BaixoEsquerda };
    constexpr int kCantos = 4;
    /// Onde a corrente do canto 'c' fica presa: kRecuoDoCanto px para dentro do campo, nos dois eixos.
    [[nodiscard]] Ponto NoCanto(Canto c, const Campo& campo);
    constexpr float kRecuoDoCanto = 22.0f;

    // ---- O degrau (Dificuldade.h) ----

    struct Degrau {
        /// A primeira rajada da fase comeca entre 'primeira' e 'primeira' + kFolgaDaPrimeira segundos.
        float primeira = 2.6f;
        /// Da ultima corrente de uma rajada sair (ou desistir) a rajada seguinte comecar.
        float entreRajadasMenor = 4.2f;
        float entreRajadasMaior = 6.0f;
        /// De uma corrente da rajada sair a seguinte sair.
        float entreCorrentesMenor = 0.42f;
        float entreCorrentesMaior = 0.66f;
        /// Quanto cada uma avisa antes de sair.
        float aviso = 0.85f;
        /// O avanco e o recuo, em px/s.
        float velocidade = 1150.0f;
        float recuo = 720.0f;
    };
    [[nodiscard]] Degrau DegrauDo(Dificuldade::Nivel n);
    constexpr float kFolgaDaPrimeira = 0.8f;

    // ---- A rajada ----

    /// As quatro, uma de cada canto, numa ordem sorteada: 'saida' e quando cada uma avanca, contado do
    /// comeco da rajada. A primeira avisa desde o comeco, e cada uma avisa 'aviso' segundos antes de
    /// sair.
    struct Rajada {
        std::array<Canto, kCantos> ordem{};
        std::array<float, kCantos> saida{};
    };
    [[nodiscard]] Rajada SortearRajada(Variacao::Sorteio& s, const Degrau& d);
    /// Quanto depois de uma rajada acabar de sair a seguinte comeca.
    [[nodiscard]] float EntreRajadas(Variacao::Sorteio& s, const Degrau& d);
    /// Uma rajada so comeca se cabe na fase: a ultima corrente dela sai ate kFimDasRajadas antes do fim.
    [[nodiscard]] bool CabeNaFase(const Rajada& r, float agora, float duracaoDaFase);
    constexpr float kFimDasRajadas = 1.2f;

    // ---- Uma corrente ----

    enum class Estado {
        Esperando,   ///< a rajada ja comecou, e a vez dela ainda nao chegou: nada aparece
        Avisando,    ///< armada no canto, tremendo, com a linha da mira no aluno
        Avancando,   ///< a ponta corre ate o alvo, que ja nao muda
        NaPonta,     ///< esticada no alvo, um instante
        Presa,       ///< pegou: a ponta fica no aluno enquanto ele esta acorrentado
        Recuando,    ///< a ponta volta para o canto
        Acabou
    };

    struct Corrente {
        Canto canto = Canto::CimaEsquerda;
        Estado estado = Estado::Esperando;
        float t = 0.0f;        ///< segundos no estado
        float espera = 0.0f;   ///< Esperando: quanto falta para avisar
        Ponto de;              ///< o canto
        Ponto mira;            ///< Avisando: onde o aluno esta; depois, onde ele estava quando ela saiu
        Ponto alvo;            ///< onde a ponta para: a mira e kAlem adiante, dentro do campo
        Ponto ponta;           ///< onde a ponta esta
        Ponto recuaDe;         ///< Recuando: de onde a ponta voltou
        int aluno = -1;        ///< quem ela mira, e quem ela prende
    };

    /// A corrente 'k' da rajada 'r', no canto dela, esperando a vez.
    [[nodiscard]] Corrente Nova(const Rajada& r, int k, const Degrau& d, const Campo& campo);

    /// Um quadro de 'dt'. 'aluno' e onde esta quem ela mira: no aviso a mira o acompanha, e na saida
    /// ela trava. Devolve true no quadro em que ela sai - e so dai ate o alvo a ponta machuca.
    bool Avancar(Corrente& c, float dt, Ponto aluno, const Degrau& d, const Campo& campo);

    /// Pegou o aluno 'quem' em 'onde': a ponta fica nele.
    void Prender(Corrente& c, int quem, Ponto onde);
    /// Presa, a ponta acompanha o aluno.
    void Puxar(Corrente& c, Ponto onde);
    /// Desiste: a que ainda nao apareceu some, e a que apareceu volta para o canto de onde esta.
    void Recolher(Corrente& c);

    /// Se a ponta machuca agora: so avancando.
    [[nodiscard]] bool Machuca(const Corrente& c);
    /// Se ela aparece: depois da espera e antes de acabar.
    [[nodiscard]] bool Aparece(const Corrente& c);
    /// Se ela ja saiu (ou ja desistiu): a rajada so acaba quando todas sairam.
    [[nodiscard]] bool Saiu(const Corrente& c);
    /// O alvo do avanco: de 'de' na direcao de 'mira', kAlem alem dela, e nunca fora do campo.
    [[nodiscard]] Ponto AlvoDoAvanco(Ponto de, Ponto mira, const Campo& campo);
    constexpr float kAlem = 80.0f;
    /// Quanto a ponta fica esticada no alvo antes de recuar.
    constexpr float kNaPonta = 0.16f;
    /// No aviso a ponta fica armada kArmado px fora do canto, apontada para o aluno, e treme kTremor px.
    constexpr float kArmado = 18.0f;
    constexpr float kTremor = 3.0f;
    constexpr float kRitmoDoTremor = 38.0f;
    [[nodiscard]] Ponto Tremor(float t);
    /// A linha da mira pisca cada vez mais depressa ate a saida: acesa ou apagada em 't' segundos de aviso.
    [[nodiscard]] bool MiraAcesa(float t, float aviso);
    /// A ponta que some avancando pegou quem esta acorrentado a ate kPegaAte px de onde ela estava.
    constexpr float kPegaAte = 70.0f;

    // ---- O desenho ----

    /// Um traco do desenho; os escuros sao o contorno, os claros o brilho do ferro.
    struct Traco {
        Ponto de;
        Ponto ate;
        bool claro = false;
    };
    /// Os centros dos elos de 'de' ate 'ate', um a cada kPassoDoElo, o primeiro em 'de'.
    [[nodiscard]] std::vector<Ponto> Elos(Ponto de, Ponto ate);
    constexpr float kPassoDoElo = 13.0f;
    /// A corrente de 'de' ate 'ate': os elos alternam de frente (um oval) e de lado (uma barra), e cada
    /// um passa por dentro dos vizinhos - de longe, e corrente.
    [[nodiscard]] std::vector<Traco> Tracos(Ponto de, Ponto ate);
    constexpr float kMeioElo = 8.0f;        ///< meio comprimento de um elo
    constexpr float kMeiaLargura = 4.5f;    ///< meia largura do elo de frente
    /// A algema fechada no tornozelo do aluno preso: o aro, visto de cima, e o cadeado pendurado. O
    /// Vitor a desenha por cima do aluno; a corrente presa chega ao tornozelo.
    [[nodiscard]] std::vector<Traco> Algema(Ponto tornozelo);
    [[nodiscard]] Ponto Tornozelo(Ponto aluno);
    constexpr float kNoTornozelo = 24.0f;       ///< do centro do aluno ao tornozelo
    constexpr float kMeiaLarguraDaAlgema = 13.0f;
    constexpr float kMeiaAlturaDaAlgema = 5.0f;
    /// A linha da mira, tracejada, de 'de' ate 'ate'.
    [[nodiscard]] std::vector<Traco> Tracejado(Ponto de, Ponto ate);
    constexpr float kTraco = 10.0f;
    constexpr float kVao = 8.0f;
}
