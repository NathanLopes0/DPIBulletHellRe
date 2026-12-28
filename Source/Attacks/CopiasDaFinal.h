//
// O que as copias de quem joga fazem na Fase Final da prova final do semestre (INF 216).
//

#pragma once

#include <array>
#include <cstddef>
#include <string>
#include <vector>

#include "../Curso/Aprendizados/Caderno.h"
#include "../Motor/Math.h"
#include "../Regras/Variacao.h"
#include "JogosDigitais.h"
#include "MotorDoJogo.h"

/// O Ctrl+C do motor do jogo (TruquesDoMotor.h) leva junto o que quem joga aprendeu no semestre: cada copia fica com um
/// aprendizado do caderno, e na vez dela da um golpe que lembra o que ele fazia. O fork() se divide, o ponteiro
/// persegue, a Promise espera parada e dispara, o return vai e volta, o SELECT varre uma coluna, o guardrails e um
/// escudo, o gerador solta 1, 1, 2, 3, 5 e 8.
/// Tudo tem aviso: a copia falha inteira, o nome do que ela copiou aparece em cima, e o que vai machucar ja se desenha.
/// Quem a apaga antes nao ve o resto.
/// Aqui ficam as contas; quem as poe em campo e o Ferreira (FerreiraCopias.cpp), e o defeito do desenho delas esta em
/// Interface/Defeito.h.
namespace CopiasDaFinal {

    using JogosDigitais::Campo;

    /// Os gatilhos em fases-final.json: a Duvida de quem joga, que volta vermelha, e a estrela.
    constexpr const char* kGatilhoDaDuvida = "duvida";
    constexpr const char* kGatilhoDaEstrela = "estrela";

    // ---- O que cada uma copiou ----

    enum class Golpe {
        Levas,       ///< tres levas de Duvidas, miradas
        Divide,      ///< Duvidas que viram duas, e depois quatro
        Persegue,    ///< Duvidas que fazem a curva atras de quem joga
        Espera,      ///< Duvidas que param em volta dela, e disparam uma a uma
        Volta,       ///< Duvidas que passam por quem joga, freiam e voltam
        Preve,       ///< Duvidas para onde quem joga vai estar
        Gigante,     ///< Duvidas enormes
        Observa,     ///< um olho, que atira cada vez que quem joga muda de direcao
        Gera,        ///< 1, 1, 2, 3, 5 e 8 Duvidas
        Cerca,       ///< Duvidas que aparecem em volta de quem joga, e fecham
        Mira,        ///< uma mira, que o segue, trava e dispara
        Coluna,      ///< a coluna do campo em que ele esta, e outra
        SemTextura,  ///< o pedaco do chao em que ele esta
        Estrela,     ///< uma estrela, que para no ar e estoura noutra, de tiros
        Bote,        ///< ela mesma, por cima dele
        Escudo,      ///< um campo de forca, que come as perguntas e devolve uma parte
        Orbita       ///< Duvidas que giram em volta dela, e depois atacam
    };
    constexpr int kGolpes = 17;
    Golpe GolpeDe(Aprendizados::Id id);

    struct Papel {
        Golpe golpe = Golpe::Levas;
        Aprendizados::Tipo tipo = Aprendizados::Tipo::Tiro;
        std::string nome = "?";   ///< o da grade do canto da luta: "fork()"
        bool operator==(const Papel& o) const { return golpe == o.golpe && tipo == o.tipo && nome == o.nome; }
    };
    /// O de cada uma de 'quantas' copias: os aprendizados do caderno na ordem, do 'desde' em diante, um para cada uma, e
    /// de novo do comeco. Na dupla elas sao uma de cada aluno, alternadas. De quem nao aprendeu nada, so as levas.
    std::vector<Papel> Papeis(const std::vector<const Aprendizados::Caderno*>& cadernos, int quantas, int desde = 0);
    /// A ordem em que elas agem: todas uma vez antes de alguma repetir, e nunca o mesmo golpe duas vezes seguidas, se
    /// houver como.
    std::vector<int> OrdemDasVezes(const std::vector<Papel>& papeis, Variacao::Sorteio& s);

    // ---- A vez de uma copia ----

    /// Ela avisa, trava (o que e mirado deixa de seguir quem joga), e faz. Em segundos desde que a vez dela comecou.
    struct Tempos {
        float trava;
        float faz;     ///< o fim do aviso
        float acaba;
    };
    Tempos TemposDe(Golpe g);
    constexpr float kMenorAviso = 0.45f;
    /// De uma vez a seguinte: na fila; com as que seguem quem joga; e, no laco, as duas mais depressa.
    constexpr float kEntreVezes = 0.62f;
    constexpr float kEntreVezesAtras = 1.55f;
    constexpr float kEntreVezesNoLaco = 0.55f;
    constexpr float kEntreVezesAtrasNoLaco = 1.0f;
    /// So age quem esta longe de quem joga: em cima, nao daria para ver o que vem.
    constexpr float kLongeParaAgir = 150.0f;
    bool PodeAgir(Vector2 onde, const std::vector<Vector2>& alunos);

    // ---- As Duvidas ----

    /// O que uma Duvida faz depois de sair.
    enum class Programa { Reta, Divide, Persegue, Espera, Orbita, Volta };
    struct Duvida {
        Vector2 de;
        Vector2 v;
        Programa faz = Programa::Reta;
        float quando = 0.0f;    ///< em segundos de vida: quando ela se divide, dispara ou para de perseguir; a que volta, freia ate ai
        int vezes = 0;          ///< quantas vezes ainda se divide
        float escala = 1.0f;
        float angulo = 0.0f;    ///< a da orbita: onde ela comeca, em graus
    };
    /// O que o golpe ve quando solta uma leva.
    struct Mirando {
        Vector2 de;             ///< a copia
        Vector2 aluno;
        Vector2 travado;        ///< onde ele estava quando ela travou
        Vector2 anda;           ///< a velocidade dele
    };
    /// Quantas levas o golpe solta, e de quanto em quanto; zero, nenhuma.
    struct Salva {
        int levas = 0;
        float entre = 0.0f;
    };
    Salva SalvaDe(Golpe g);
    std::vector<Duvida> Leva(Golpe g, int leva, const Mirando& m, const Campo& c);
    /// A velocidade, no quadro seguinte, da Duvida 'd' que esta em 'onde' ha 'ha' segundos, andando a 'v'.
    Vector2 Conduzir(const Duvida& d, Vector2 onde, Vector2 v, Vector2 aluno, float ha, float dt);
    bool SeDivide(const Duvida& d, float ha);
    std::array<Duvida, 2> Dividir(const Duvida& d, Vector2 onde, Vector2 v);
    /// Onde esta, em volta de 'centro', a que ainda orbita.
    Vector2 NaOrbita(const Duvida& d, Vector2 centro, float ha);

    constexpr float kVelocidadeDaDuvida = 265.0f;
    constexpr float kVelocidadeDaMira = 600.0f;
    constexpr float kVelocidadeDaQueEsperou = 330.0f;
    constexpr float kVelocidadeDaQuePersegue = 215.0f;
    /// O giro da que persegue, em graus por segundo: mais aberto que o de quem anda, que sempre escapa por dentro.
    constexpr float kGiraPorSegundo = 95.0f;
    constexpr float kEscalaDaGigante = 3.0f;
    constexpr float kRaioDaCerca = 185.0f;
    constexpr float kRaioDaOrbita = 58.0f;
    constexpr float kGiraNaOrbita = 210.0f;

    /// O olho: por kDuraOOlho ele atira cada vez que quem joga muda de direcao, ate kOlhares vezes, nunca mais depressa que
    /// kEntreOlhares.
    constexpr float kDuraOOlho = 3.0f;
    constexpr int kOlhares = 7;
    constexpr float kEntreOlhares = 0.24f;
    /// 'antes' e 'agora': para onde ele anda, ou zero parado.
    bool MudouDeRumo(Vector2 antes, Vector2 agora);

    // ---- O bote ----

    /// De onde ela estava ao travar, por cima de quem joga, ate kPassaDoAlvo px alem dele, ou ate a borda do campo. Dali
    /// ela volta como um contorno, que nao machuca.
    struct Investida {
        Vector2 de;
        Vector2 ate;
    };
    constexpr float kPassaDoAlvo = 150.0f;
    constexpr float kDuraOBote = 0.5f;
    constexpr float kVoltaDoBote = 0.8f;
    constexpr float kRecuo = 16.0f;       ///< antes de sair ela toma impulso
    Investida BoteEm(Vector2 de, Vector2 alvo, const Campo& c);
    /// Onde ela esta 'ha' segundos depois de a vez comecar, com o lugar dela agora em 'casa'.
    Vector2 NoBote(const Investida& b, float ha, Vector2 casa);
    /// Se 'ha' segundos depois encostar nela ainda machuca: na volta, nao.
    bool BoteMachuca(float ha);

    // ---- O escudo ----

    constexpr float kRaioDoEscudo = 80.0f;
    constexpr float kDuraOEscudo = 3.2f;
    /// De quantas em quantas perguntas uma volta para quem perguntou.
    constexpr int kDevolveUmaEm = 4;
    constexpr float kVelocidadeDaVolta = 250.0f;
    /// Quantas voltam das 'chegaram' de agora, com 'antes' ja contadas.
    int Devolve(int antes, int chegaram);

    // ---- O chao ----

    /// Um pedaco do campo que so se marca por 'avisa', e depois machuca por 'dura': o chao sem textura, embaixo de quem
    /// joga, ou as colunas, de alto a baixo.
    struct Zona {
        MotorDoJogo::Caixa caixa;
        float avisa = 0.0f;
        float dura = 0.0f;
        bool coluna = false;
    };
    constexpr float kMeiaTextura = 78.0f;
    constexpr float kMeiaColuna = 28.0f;
    std::vector<Zona> ZonasDe(Golpe g, Vector2 aluno, Variacao::Sorteio& s, const Campo& c);

    // ---- A estrela ----

    /// Ela voa ate um ponto acima de quem joga, um pouco para o lado - no alto do campo, ao lado -, para, treme, e estoura
    /// em kPontasDaEstrela * 3 tiros, que se abrem como outra estrela: os das pontas correm mais.
    constexpr float kVoaAEstrela = 0.75f;
    constexpr float kTremeAEstrela = 0.4f;
    constexpr int kPontasDaEstrela = 5;
    constexpr float kPontaDaEstrela = 215.0f;
    constexpr float kMioloDaEstrela = 112.0f;
    constexpr float kAcimaDeQuemJoga = 190.0f;
    constexpr float kMaisPertoAEstrela = 150.0f;
    Vector2 AlvoDaEstrela(Variacao::Sorteio& s, Vector2 aluno, const Campo& c);
    Vector2 OndeAEstrela(Vector2 de, Vector2 alvo, float ha);
    /// A velocidade de cada tiro, com a estrela girada de 'gira' graus.
    std::vector<Vector2> TirosDaEstrela(float gira);

    // ---- As que seguem quem joga ----

    /// As perguntas tambem as apagam, e o motor cola outra no lugar kColaDeNovo depois, se ela ainda durar kCopiaCabe.
    constexpr float kVidaDaCopia = 14.0f;
    constexpr float kPremioDaCopiaAtras = 0.3f;
    constexpr float kColaDeNovo = 2.5f;
    constexpr float kCopiaCabe = 2.0f;
}
