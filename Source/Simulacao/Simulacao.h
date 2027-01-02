//
// O jogo rodando sozinho, para medir e fotografar.
//

#pragma once

#include <cstddef>
#include <limits>
#include <optional>
#include <string>
#include <vector>

#include "../Regras/DatasDoAno.h"
#include "../Regras/Plataforma.h"


/// Semente presa, passo de tempo fixo, um piloto no lugar do aluno, a batalha direto e o relatorio da
/// nota - tudo pela linha de comando, e desligado por padrao: sem nenhum destes parametros, o jogo e o
/// de sempre. Antes isto era remendado numa copia do codigo a cada medicao (build-e-testes.md); morando
/// aqui, o executavel que se mede e o mesmo que se joga, e nenhuma refatoracao derruba a medida. Nao
/// conhece Game nem SDL.
namespace Simulacao {

    /// Quem joga no lugar do aluno. Nenhum: o teclado e o painel, como sempre.
    enum class Piloto {
        Nenhum,
        Segue,    ///< persegue o x do chefe (no TCC, o objetivo e o lugar da etapa)
        Parado,   ///< nao sai do lugar
        VaiVem,   ///< varre a largura de um lado ao outro, sem mirar
        Esquiva,  ///< segue o chefe como o Segue, mas olha adiante e desvia (o perfil das optativas)
        Caca,     ///< desvia como o Esquiva, mas vai para baixo do contorno vermelho mais perto (MiraDaCaca)
    };

    /// Uma tecla do roteiro: o nome dela no SDL ("Space", "B", "Return") e o quadro em que e apertada.
    struct Tecla {
        std::string nome;
        int quadro = 0;
    };

    /// Quantos quadros cada tecla do roteiro fica apertada: tres, para a borda das cenas pegar.
    constexpr int kQuadrosDeTecla = 3;

    struct Configuracao {
        // ---- A batalha direta ----
        std::string batalha;          ///< --batalha: o indice em materias.json ou o codigo ("INF213")
        int jogadores = 1;            ///< --jogadores 1|2
        std::string orientador;       ///< --orientador: o codigo da materia do orientador do TCC
        std::string candidatos;       ///< --candidatos "INF110,INF213": abre a tela que escolhe o orientador,
                                      ///< como se o aluno tivesse passado nessas materias (para fotografa-la),
                                      ///< no nivel de --dificil: o 100 da primeira no Dificil e a medalha do cartao
        std::string cena;             ///< --cena selecao|boletim|atracao|entrada|personagem|comojogar|troca|comeco|dificuldade|melhorias|cosmeticos: com --candidatos, abre essa tela no lugar
        std::string atividades;       ///< --atividades "desafio-mira@INF213,aberta@INF425": com --candidatos, os desafios e o que mais a ficha do aluno ja marca
        bool dificil = false;         ///< --dificil; sem ele, Normal
        bool semestre = false;        ///< --semestre: o Modo Semestre, direto na tela dele (a semente e a --semente)
        std::string aprendizados;     ///< --aprendizados "overclock,agentes": com --semestre, o que o aluno ja sabe
                                      ///< ao comecar (Aprendizados::DaChave); uma chave repetida vale uma vez.
                                      ///< "piloto": o que o piloto teria juntado ate a --etapa (Semestre::CadernoDoPiloto);
                                      ///< "montador": o do piloto que monta build (S12), que tambem escolhe assim.
                                      ///< Na dupla, os de cada um separados por ';'; sem ele, os dois iguais
        std::string melhorias;        ///< --melhorias "monitoria:2,atestado:1" ou "todas": com --semestre ou --candidatos,
                                      ///< o que as horas complementares do aluno ja compraram (HorasDoSemestre::LerChaves).
                                      ///< Na dupla, as de cada um separadas por ';'; sem ele, nenhuma
        std::string cosmeticos;       ///< --cosmeticos "pato,capivara": os que o aluno tem e usa, em qualquer prova
                                      ///< (Cosmeticos::LerChaves); "todos" da tudo, sem por nada. Na dupla, por ';'
        std::string mencoes;          ///< --mencoes "concluido,emGrupo": com --candidatos, as do semestre que o aluno tem
                                      ///< (RecordeDoSemestre::Chave); a primeira vai ao lado do nome
        std::string idioma;           ///< --idioma ingles: os textos nesse idioma, so desta vez; o log diz cada um que
                                      ///< apareceu sem traducao ("IDIOMA: falta: ...")
        int horas = 0;                ///< --horas N: com --semestre ou --candidatos, as que ele tem para gastar
        int etapa = 0;                ///< --etapa K: com --semestre, direto na prova K, com as de antes aprovadas; o
                                      ///< relatorio sai no fim dela (a medida de uma etapa, requisitos-semestre.md S10)
        std::string estado;           ///< --estado: a fase em que o chefe comeca ("StateTwo")
        std::string tutorial;         ///< --tutorial solo|dupla|os-dois: as partes do tutorial (INF 191); sem
                                      ///< ele, em dupla, as duas, e sozinho, a de sempre

        // ---- O sorteio ----
        std::optional<unsigned> semente;    ///< --semente: o sorteador global; sem ela, o relogio
        std::optional<unsigned> variacao;   ///< --variacao: a semente da batalha; sem ela, a --semente

        // ---- O tempo ----
        float passo = 0.0f;           ///< --passo: segundos por quadro, sem esperar o relogio

        // ---- O piloto ----
        Piloto piloto = Piloto::Nenhum;     ///< --piloto segue|parado|vaivem|esquiva|caca
        bool atira = false;           ///< --atira: atira sempre que pode
        bool emFoco = false;          ///< --em-foco: segura o foco; na dupla, de onde o fio aparece
        /// --foco-em-ciclos 1.2,0.8: o piloto segura o foco 1,2 s e solta 0,8 s, sem parar. Zero: o foco
        /// e o do --em-foco.
        float focoSegurado = 0.0f;
        float focoSolto = 0.0f;
        bool poder = false;           ///< --poder: no TCC, o orientador solta o poder quando ele serve

        // ---- O relatorio ----
        bool relatorio = false;       ///< --relatorio: "q..." a cada 60 quadros de luta, e "FIM ..."
        /// --conferir-desenhos: no semestre, acusa o poder que desenha preso ao aluno fora do lugar que reservou
        /// (ConferenciaDosDesenhos.h)
        bool conferirDesenhos = false;
        bool sairNoFim = false;       ///< --sair-no-fim: sai assim que a luta se decide, sem gravar nada
        bool imortal = false;         ///< --imortal: a nota a zero nao encerra a luta
        int ajuste = -1;              ///< --ajuste N: o degrau do ajuste de dificuldade (Ajuste.h), no lugar do da ficha

        // ---- O roteiro e as fotos ----
        std::vector<Tecla> teclas;    ///< --teclas "Space@100,8@200"
        std::vector<int> fotos;       ///< --fotos 380,470: a tela nesses quadros; depois da ultima, sai
        std::string pastaDasFotos = ".";    ///< --fotos-em
        int larguraDaJanela = 0;      ///< --janela 1920x1080: a janela de verdade; o jogo segue em 1200x800
        int alturaDaJanela = 0;
        int fimNoQuadro = -1;         ///< --fim-em: a luta se encerra neste quadro
        bool fimAprovado = false;     ///< --fim-aprovado: e encerra aprovada
        std::optional<float> fimComNota;    ///< --fim-nota: com esta nota
        int pausaNoQuadro = -1;       ///< --pausa-em: a pausa abre neste quadro
        int focoNoQuadro = -1;        ///< --foco-em: a janela perde o foco neste quadro

        // ---- O enfeite ----
        /// --natal / --sem-natal: o enfeite de dezembro (Natal.h) ligado ou desligado em qualquer mes.
        /// Nao conta em Ativa(): da para jogar com ele. Sem nenhum, vale o dia (abaixo), menos na
        /// simulacao.
        std::optional<bool> natal;
        /// --dia 2027-06-23: o jogo se enfeita como nesse dia (DatasDoAno.h), e nao como hoje; vale tambem na
        /// simulacao. So os enfeites: a prova da semana e as fichas seguem o relogio. Nao conta em Ativa().
        std::optional<DatasDoAno::Dia> dia;

        /// Os --aprendizados do aluno 'quem' (0 ou 1): a parte dele, entre os ';'. Quem nao tem parte fica
        /// com a ultima.
        [[nodiscard]] std::string CadernoDe(std::size_t quem) const;
        /// O mesmo, das --melhorias.
        [[nodiscard]] std::string MelhoriasDe(std::size_t quem) const;
        /// O mesmo, dos --cosmeticos.
        [[nodiscard]] std::string CosmeticosDe(std::size_t quem) const;

        /// Algum parametro de simulacao veio? So para o log de quem abriu o jogo.
        [[nodiscard]] bool Ativa() const;

        /// Se o piloto segura o foco no quadro 'quadro': o --em-foco sempre, ou o ciclo do
        /// --foco-em-ciclos.
        [[nodiscard]] bool FocoDoPiloto(int quadro) const;
        /// Se o foco foi pedido na linha de comando (--em-foco, --foco-em-ciclos).
        [[nodiscard]] bool FocoPedido() const { return emFoco || focoSegurado > 0.0f; }
    };

    /// O ciclo do foco: segurado 'segurado' segundos, solto 'solto', sem parar, com 'passo' segundos por
    /// quadro (zero: o relogio de verdade, uns 60 quadros por segundo). Se esta segurado no quadro 'quadro'.
    [[nodiscard]] bool NoCicloDoFoco(int quadro, float passo, float segurado, float solto);

    /// Le a linha de comando. O que nao e daqui e ignorado (Gabinete::Ler le o resto); o que e daqui
    /// e nao se le vai para 'problemas'.
    Configuracao Ler(const std::vector<std::string>& argumentos, std::vector<std::string>* problemas = nullptr);

    /// A lista de --fotos: "380,470".
    std::vector<int> LerQuadros(const std::string& lista, std::vector<std::string>* problemas = nullptr);

    /// O roteiro de --teclas: "Space@100,8@200" - nome e quadro, separados por virgula.
    std::vector<Tecla> LerTeclas(const std::string& roteiro, std::vector<std::string>* problemas = nullptr);

    /// A tecla esta apertada no quadro 'quadro'? Do quadro dela ate kQuadrosDeTecla depois.
    bool Apertada(const Tecla& tecla, int quadro);

    /// Para que lado o piloto anda num eixo, de 'atual' ate 'alvo': -1, 0 ou 1. A menos de 2 px,
    /// chegou.
    int Direcao(float atual, float alvo);

    /// O vai e vem: o sentido em que ele segue, estando em 'x' e indo em 'sentido' (1 ou -1). Vira
    /// nas bordas da faixa jogavel.
    float SentidoDoVaiVem(float x, float sentido);
    constexpr float kVaiVemEsquerda = 140.0f;
    constexpr float kVaiVemDireita = 1060.0f;

    // ---- O piloto que desvia ----

    /// Um tiro que o piloto que desvia ve: onde esta, para onde anda (por segundo) e o raio.
    struct Ameaca {
        float x = 0.0f;
        float y = 0.0f;
        float vx = 0.0f;
        float vy = 0.0f;
        float raio = 8.0f;
    };
    /// Um dos nove rumos: parado (0, 0) ou uma das oito direcoes.
    struct Rumo {
        int dx = 0;
        int dy = 0;
    };
    /// A faixa em que o piloto anda.
    struct Faixa {
        float esquerda = 0.0f;
        float topo = 0.0f;
        float direita = 0.0f;
        float chao = 0.0f;
    };
    /// Uma zona da arena (so no semestre, ZonasEmCampo.h): o pedaco do campo, e daqui a quantos segundos ela
    /// comeca e deixa de machucar.
    struct ZonaVista {
        float esquerda = 0.0f;
        float topo = 0.0f;
        float direita = 0.0f;
        float chao = 0.0f;
        float vale = 0.0f;
        float some = 0.0f;
    };
    /// Um impulso valendo (Player::Impulsionar): quantas vezes mais rapido o aluno anda, e por quantos segundos
    /// ainda. O que se renova a cada quadro nao tem hora de acabar, e e o padrao.
    struct Impulso {
        float fator = 1.0f;
        float resta = std::numeric_limits<float>::max();
    };
    /// O piloto que desvia: dos nove rumos, o de menor custo - o perigo de cada tiro nos proximos
    /// kOlharAdiante segundos (cada tiro anda em linha reta), mais a distancia ate o alvo e a parede.
    /// O rumo de antes ganha um empate apertado, para ele nao tremer. Com 'zonas' a vista, ele tambem nao
    /// entra na que machuca, e troca o alvo pelo de ForaDasZonas, com mais pressa quanto mais perto de valer.
    /// 'rapidez' e a deste instante, ja com o 'impulso': quando ele acaba, o resto do caminho e sem ele.
    Rumo Desviar(float x, float y, float raio, float rapidez, const std::vector<Ameaca>& ameacas, float alvoX,
                 float alvoY, const Faixa& faixa, Rumo anterior, const std::vector<ZonaVista>& zonas = {},
                 const Impulso& impulso = {});
    /// Para onde o piloto em ('x', 'y') vai com as 'zonas' a vista: o alvo dele, se nem ele nem o alvo estao
    /// numa; dentro de uma, o lugar mais perto fora de todas; com o alvo dentro de uma, o lugar de fora mais
    /// perto do alvo. Nunca por dentro de uma que machuca no caminho, se ha outro jeito. A que acaba a tempo de
    /// ele sair da sua depois nao fecha nada: ele espera na beira dela, e entra quando ela abre.
    struct Destino {
        float x = 0.0f;
        float y = 0.0f;
        bool fugindo = false;   ///< ele esta dentro de uma
        float folga = 0.0f;     ///< fugindo: os segundos que sobram depois de chegar
    };
    Destino ForaDasZonas(float x, float y, float alvoX, float alvoY, float rapidez, const std::vector<ZonaVista>& zonas,
                         const Faixa& faixa);
    constexpr float kOlharAdiante = 0.45f;
    /// O tempo que o piloto leva para reagir a uma zona que comecou a avisar (s), e a folga com que ele sai
    /// dela (px).
    constexpr float kReacaoAZona = 0.35f;
    constexpr float kFolgaDaZona = 16.0f;
    /// Ele so larga o que fazia para sair quando sobraria menos que isto (s) depois de chegar.
    constexpr float kSobraNaZona = 0.5f;
    /// Quanto (s) antes de a dele valer a zona do lado precisa acabar para ele contar com ela.
    constexpr float kTrocaDeZona = 0.3f;
    /// Os tiros mais longe que isto nem entram na conta.
    constexpr float kAlcanceDoOlhar = 260.0f;

    // ---- O piloto que caca ----

    /// O que o piloto que caca procura: um projetil de contorno vermelho (o que o tiro desfaz).
    struct Presa {
        float x = 0.0f;
        float y = 0.0f;
    };
    /// O x que o piloto que caca (Piloto::Caca) quer: o da presa mais perto dele entre as que estao
    /// acima (o tiro sobe reto) e a ate kAlcanceDaCaca. Sem presa assim, nenhum - e ele segue o
    /// chefe, como o Esquiva. E o aluno que joga para quebrar o vermelho: a medida de quanto isso
    /// o protege.
    std::optional<float> MiraDaCaca(float x, float y, const std::vector<Presa>& presas);
    constexpr float kAlcanceDaCaca = 450.0f;

    // ---- O Ponto Extra do piloto, no Modo Semestre ----

    /// Se o piloto gasta um Ponto Extra agora, com 'noBolso' de 'cabem', 'perto' ameacas a ate kPertoDemais
    /// px e 'aVista' no alcance do olhar: apertado (kAperto delas perto), ou com o bolso cheio - a proxima
    /// estrela se perderia - e o que limpar (kValeAPena a vista). E o jeito de quem aprendeu a usa-lo, sem
    /// guardar para a prova seguinte.
    bool GastarPontoExtra(int noBolso, int cabem, int perto, int aVista);
    constexpr float kPertoDemais = 140.0f;
    constexpr int kAperto = 4;
    constexpr int kValeAPena = 6;

    // ---- O foco do piloto, no Modo Semestre ----

    /// Com algum aprendizado da classe Foco, o piloto segura o foco por kSeguraOFoco s e o solta por
    /// kSoltaOFoco, sem parar: o bastante para encher o que se enche nele, e um folego para correr. E o jeito de
    /// quem montou a build dele, e nao olha os tiros para decidir.
    constexpr float kSeguraOFoco = 3.2f;
    constexpr float kSoltaOFoco = 0.8f;

    // ---- O piloto que desvia, no jogo de plataforma ----

    /// Um dos seis jeitos de jogar plataforma: andar para um lado ou para o outro ao longo do chao, ou
    /// ficar - pulando (segurando o pulo) ou nao.
    struct Salto {
        int anda = 0;
        bool pula = false;
    };
    /// Onde o aluno pode estar no jogo de plataforma: 'limite' e ate onde ele vai na direcao da
    /// gravidade (o produto escalar com Plataforma::Direcao), e 'de' e 'ate', ao longo do chao (com
    /// Plataforma::AoLongo).
    struct Chao {
        float limite = 0.0f;
        float de = 0.0f;
        float ate = 0.0f;
    };
    /// O piloto que desvia quando o jogo e de plataforma: dos seis jeitos, o de menor custo nos
    /// proximos kOlharAdiante segundos, com a fisica do pulo (Plataforma::Passo) e cada tiro em linha
    /// reta - o mesmo custo de Desviar. 'queda' e a velocidade dele ao longo da gravidade, e 'alvo',
    /// para onde ele quer ir ao longo do chao. O jeito de antes ganha um empate apertado.
    Salto Saltar(Vector2 p, float queda, bool noChao, Plataforma::Lado l, const Chao& chao, float raio, float rapidez,
                 const std::vector<Ameaca>& ameacas, float alvo, Salto anterior);

    // ---- O piloto parceiro (requisitos-coop-2.md, 3) ----

    /// Na dupla, cada piloto fica para o seu lado do x do professor - o aluno 1 a esquerda, o 2 a
    /// direita -, a esta distancia dele: os dois embaixo do professor (as Duvidas sobem retas), cada um
    /// na sua metade do cadeado duplo, e longe o bastante um do outro para nao serem turma
    /// (Juntos::kAlcanceDaTurma) nem estarem ao alcance da explicacao (Branco::kAlcance) sem ir ate la.
    /// Antes, os dois pilotos seguiam o mesmo x e andavam colados: mediam a dupla empilhada.
    constexpr float kLadoNaDupla = 50.0f;
    /// Com --em-foco, os dois seguram o foco e ficam mais longe: ao alcance do fio da explicacao
    /// (Juntos::kAlcanceDoFio), com fio de sobra entre os corpos - a medida do que o fio desfaz.
    constexpr float kLadoNoFio = 110.0f;

    /// O que o piloto da dupla ve neste quadro. Os pontos sao os centros dos colisores.
    struct NaDupla {
        std::size_t eu = 0;                    ///< a posicao dele: 0 o aluno 1, 1 o aluno 2
        Vector2 onde;                          ///< onde ele esta
        Vector2 parceiro;                      ///< onde o parceiro esta
        bool deBranco = false;
        bool parceiroDeBranco = false;
        bool emFoco = false;                   ///< --em-foco: os dois ligados pelo fio (kLadoNoFio)
    };

    /// Para onde o piloto da dupla vai, saindo do lugar de sempre ('alvo': o x do professor e a casa,
    /// em y). Na ordem:
    ///   1. de branco: vai ate o parceiro (que explica, ou os dois se lembram juntos);
    ///   2. com o parceiro de branco: vai ate ele, e explica;
    ///   3. senao, o de sempre - para o seu lado do professor, se 'segueOChefe' (o objetivo do TCC
    ///      e o lugar da etapa sao lugares exatos, e nao se desviam - menos com --em-foco, em que os
    ///      dois ficam um de cada lado deles, ligados pelo fio).
    Vector2 AlvoNaDupla(const NaDupla& d, Vector2 alvo, bool segueOChefe);
}
