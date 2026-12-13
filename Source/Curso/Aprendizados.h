//
// Os aprendizados do Modo Semestre: o catalogo, o caderno do aluno, as cartas de cada escolha e as
// regras puras de cada poder.
//

#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "../Motor/Math.h"

/// O que o aluno leva de cada materia aprovada no semestre (Documentacao/requisitos-semestre.md,
/// secao 5): um poder passivo com um conceito dela, que age sozinho e tem a sua cara. Cada materia
/// tem cinco - um de tiro, um de movimento, um de defesa, um de campo e um quinto de qualquer classe
/// (D14) -, e o aluno escolhe um entre tres sorteados deles (D8); cada um se aprende uma vez so (D9).
/// Aqui mora o que e regra - quais existem, o que o aluno ja tem, as cartas de cada escolha e as
/// contas de cada poder -; quem joga e o AprendizadosEmCampo, na batalha, e quem mostra as cartas e a
/// EscolhaDoAprendizado. Nao conhece Game, Scene nem SDL.
namespace Aprendizados {

    /// O que o poder mexe no jogo: a etiqueta da carta.
    enum class Tipo { Tiro, Movimento, Defesa, Campo };

    /// Os aprendizados do catalogo, na ordem da secao 5.2. Por enquanto, os tres do passo 3 e os cinco
    /// da INF 420 (passos 6 e 7).
    enum class Id { ArvoreDeBusca, Overclock, Agentes, Retropropagacao, Gradiente, Guardrails, Alucinacao, Snapshot };

    struct Descricao {
        Id id = Id::Overclock;
        std::string chave;     ///< "overclock": o nome na linha de comando (--aprendizados)
        std::string materia;   ///< "INF250": o codigo da materia de onde ele vem
        std::string nome;      ///< "overclock": o nome na carta
        std::string curto;     ///< "árvore": o nome na grade do canto da luta (S8), que tem pouco lugar
        Tipo tipo = Tipo::Movimento;
        std::string linha;     ///< o que ele faz, numa frase
        std::string conta;     ///< os numeros dele: de quanto em quanto tempo, por quanto, quantos
    };

    /// Todos, na ordem do catalogo: os de cada materia juntos, pela classe - os de tiro, o de
    /// movimento, os de defesa e os de campo.
    const std::vector<Descricao>& Catalogo();
    const Descricao& Da(Id id);
    /// Os aprendizados da materia de codigo 'codigo' ("INF420"), na ordem do catalogo; vazio se ela
    /// ainda nao tem nenhum.
    std::vector<Id> DaMateria(const std::string& codigo);
    /// O aprendizado de chave 'chave' ("overclock"), se existe.
    std::optional<Id> DaChave(const std::string& chave);
    /// "TIRO", "MOVIMENTO", "DEFESA", "CAMPO": a etiqueta da carta.
    std::string NomeDoTipo(Tipo tipo);

    /// O caderno do aluno: o que ele aprendeu no semestre, na ordem. Cada um uma vez so (D9).
    class Caderno {
    public:
        [[nodiscard]] bool Tem(Id id) const;
        /// Aprende 'id'. Quem ja o tem nao muda. Devolve se aprendeu agora.
        bool Aprender(Id id);
        [[nodiscard]] const std::vector<Id>& Itens() const { return mItens; }
        [[nodiscard]] bool Vazio() const { return mItens.empty(); }

    private:
        std::vector<Id> mItens;
    };

    /// O caderno escrito como na linha de comando (--aprendizados): a chave de cada um, na ordem em
    /// que foi aprendido ("arvore,overclock"); vazio sem nenhum.
    std::string Chaves(const Caderno& caderno);
    /// O contrario de Chaves. As chaves repetidas contam uma vez; as que nao existem ficam de fora, e
    /// vao para 'desconhecidas' quando ele vem.
    Caderno LerChaves(const std::string& chaves, std::vector<std::string>* desconhecidas = nullptr);

    /// As cartas da escolha depois de aprovar a materia 'materia' (o codigo), para quem tem 'caderno'
    /// (D8, D14, S4): kCartas sorteadas com 'semente' entre os aprendizados dela que ele ainda nao tem,
    /// e na ordem do catalogo. Com kCartas ou menos, saem todos, e a semente nao muda nada; sem
    /// nenhum, vazio, e a escolha e pulada. A mesma semente da sempre as mesmas cartas.
    std::vector<Id> Cartas(const Caderno& caderno, const std::string& materia, std::uint32_t semente);
    constexpr int kCartas = 3;

    // ---- O ritmo: os poderes que agem sozinhos de tempos em tempos ----

    /// O que a grade do canto da luta mostra de cada poder (S8, V6): se ele esta agindo, e quanto da
    /// barra esta cheia - agindo, o que falta da vez, de 1 a 0; esperando, quanto ja encheu, de 0 a 1.
    struct Recarga {
        bool agindo = false;
        float cheia = 0.0f;
    };

    /// A barra enchendo de 'de' a 'ate' (s de luta), aos 't' s: vazia antes, cheia depois.
    Recarga Enchendo(float de, float ate, float t);

    /// O ritmo de um poder que age sozinho: a primeira vez aos 'primeiro' s de luta, e depois a cada
    /// 'periodo' s, por 'duracao' s cada vez. O relogio e o da luta valendo (Battle::EmCombate).
    struct Ritmo {
        float primeiro = 0.0f;
        float periodo = 1.0f;
        float duracao = 0.0f;
        /// Quantas vezes ja comecou ate 't' (0 antes da primeira).
        [[nodiscard]] int Vezes(float t) const;
        /// Quando comeca a vez 'n' (0, 1, 2...).
        [[nodiscard]] float Comeco(int n) const;
        /// Se esta agindo aos 't' s.
        [[nodiscard]] bool Agindo(float t) const;
        /// A barra aos 't' s: enche da primeira vez (ou do fim da anterior) ate a proxima, e esvazia
        /// enquanto ele age.
        [[nodiscard]] Recarga EmT(float t) const;
    };

    // ---- A arvore de busca (INF 213, o Salles): a Duvida desce ate o professor comparando ----
    namespace ArvoreDeBusca {
        /// A subida entre duas comparacoes (px).
        constexpr float kAlturaDoPasso = 70.0f;
        /// O alcance da busca para o lado (px): o primeiro passo vai a metade, e cada um a metade do
        /// anterior - a busca binaria, no espaco.
        constexpr float kAlcance = 480.0f;
        /// Depois de tantas comparacoes a Duvida ja chegou: segue reto.
        constexpr int kPassos = 7;
        /// A rapidez da Duvida que busca (px/s): mais lenta que a de sempre, para o galho se ver.
        constexpr float kRapidez = 1050.0f;
        /// Quanto a Duvida vai para o lado no passo 'k' (0, 1, 2...): a metade do anterior.
        float Lado(int k);
        /// Se a Duvida de numero 'n' (0, 1, 2... na luta) busca: uma em cada duas.
        bool Busca(int n);
        /// A comparacao da Duvida em 'x' com o professor em 'alvo': -1 ('<', ele a esquerda), +1 ('>'),
        /// e 0 quando ele ja esta na frente (achou).
        int Comparar(float x, float alvo);
        /// Mais perto que isto (px), a comparacao acha.
        constexpr float kAchou = 6.0f;
        /// O rumo (unitario, para cima) do passo 'k' para o lado 'sinal' (-1, 0 ou +1).
        Vector2 Rumo(int k, int sinal);
        /// Quanto o galho fica na tela (s).
        constexpr float kVidaDoGalho = 0.5f;
    }

    // ---- O overclock (INF 250, o Ricardo): o clock sobe sozinho e, em 8 GHz, arranca ----
    namespace Overclock {
        constexpr float kClockMinimo = 1.0f;
        constexpr float kClockMaximo = 8.0f;
        /// O clock leva 8 s para ir de 1 a 8 GHz; em 8 GHz arranca por 1,5 s, e volta a 1 GHz. O ciclo
        /// e um ritmo: a vez e o arranque.
        constexpr float kSubida = 8.0f;
        constexpr float kArranque = 1.5f;
        constexpr Ritmo kRitmo{kSubida, kSubida + kArranque, kArranque};
        /// No arranque, quantas vezes a velocidade de sempre.
        constexpr float kFator = 1.6f;
        /// No arranque, uma Duvida a mais em cada borda do clock: o tempo entre duas (s).
        constexpr float kEntreBordas = 0.125f;
        /// O clock aos 't' s de luta: sobe de 1 a 8 GHz, e fica em 8 no arranque.
        float Clock(float t);
    }

    // ---- Os agentes (INF 420, o Julio): dois agentes voam com o aluno e atiram sozinhos ----
    namespace Agentes {
        /// A cada 12 s, por 6 s; a primeira vez cedo, para o aluno ver o que escolheu.
        constexpr Ritmo kRitmo{3.0f, 12.0f, 6.0f};
        constexpr int kQuantos = 2;
        /// Cada um mira no professor e lanca uma Duvida a cada 0,4 s.
        constexpr float kEntreTiros = 0.4f;
        /// Dos lados do aluno (px).
        constexpr float kAoLado = 56.0f;
        /// Onde o agente 'k' (0 a esquerda, 1 a direita) voa, do centro do aluno, 't' s depois de
        /// nascer: do lado dele, um pouco acima, balancando - cada um no seu tempo.
        Vector2 Lugar(int k, float t);
        /// O tamanho do agente 't' s depois de nascer, numa vez de 'duracao' s: cresce ao nascer e
        /// encolhe ao sair (0 a 1).
        float Tamanho(float t, float duracao);
        constexpr float kNascer = 0.2f;
        /// O '…' de quem esta pensando: quantos pontos (0 a 3), 'desde' s depois do ultimo tiro.
        int Pensando(float desde);
    }

    // ---- A retropropagacao (INF 420): o acerto sofrido volta para o professor ----
    namespace Retropropagacao {
        /// Quantas Duvidas voltam a cada acerto, e o tempo entre duas (s).
        constexpr int kDuvidas = 3;
        constexpr float kEntreDuvidas = 0.1f;
        /// No maximo uma vez a cada tanto (s), contado de um acerto que voltou.
        constexpr float kRecarga = 1.5f;
        /// O fio tracejado do aluno ate o professor some neste tempo (s): a vez, na grade do canto.
        constexpr float kVidaDoFio = 0.6f;
        /// O fio: o traco e o vao (px), andando para o professor a esta rapidez (px/s).
        constexpr float kTraco = 10.0f;
        constexpr float kVao = 7.0f;
        constexpr float kCorrer = 140.0f;
        /// Se o acerto aos 't' s volta, com o ultimo que voltou aos 'ultimo' s (negativo: nenhum).
        bool Volta(float t, float ultimo);
        /// A barra aos 't' s: cheia esperando o acerto; acesa, esvaziando com o fio; e enchendo ate a
        /// recarga acabar.
        Recarga EmT(float t, float ultimo);
    }

    // ---- O gradiente descendente (INF 420): os tiros viram relevo, e o aluno escorrega morro abaixo ----
    namespace Gradiente {
        /// A cada 10 s, por 3,5 s.
        constexpr Ritmo kRitmo{4.0f, 10.0f, 3.5f};
        /// O alcance do relevo (px): os tiros mais longe do aluno nao contam.
        constexpr float kAlcance = 150.0f;
        /// A maior rapidez do escorregao (px/s): a metade da do aluno andando, para ele ainda mandar.
        constexpr float kEscorregao = 150.0f;
        /// O relevo em 'onde' com os tiros em 'tiros': cada tiro perto soma (1 - d / kAlcance)^2 - um
        /// morro em cada um, mais alto quanto mais perto.
        float Relevo(Vector2 onde, const std::vector<Vector2>& tiros);
        /// O contrario do gradiente do Relevo em 'onde', vezes kAlcance / 2: aponta para onde ele cai
        /// mais rapido, e cada tiro perto soma 1 - d / kAlcance ao tamanho (1 com o tiro em cima).
        /// Zero sem tiro perto.
        Vector2 Declive(Vector2 onde, const std::vector<Vector2>& tiros);
        /// A descida em 'onde': o Declive unitario, ou zero sem tiro perto (ou com eles equilibrados
        /// em volta).
        Vector2 Descida(Vector2 onde, const std::vector<Vector2>& tiros);
        /// Quao ingreme (0 a 1): o tamanho do Declive, ate 1 - com um tiro so a 'd' px, 1 - d / kAlcance.
        float Inclinacao(Vector2 onde, const std::vector<Vector2>& tiros);
        /// O escorregao do aluno em 'onde' (px/s): na descida, kEscorregao vezes a Inclinacao.
        Vector2 Escorregao(Vector2 onde, const std::vector<Vector2>& tiros);
        /// O rastro do escorregao: uma seta pequena a cada tanto (s), que dura isto (s), enquanto ele
        /// escorrega mais rapido que kRastroDesde (px/s).
        constexpr float kPassoDoRastro = 0.08f;
        constexpr float kVidaDoRastro = 0.4f;
        constexpr float kRastroDesde = 25.0f;
    }

    // ---- Os guardrails (INF 420): a grade em volta do aluno barra tres tiros ----
    namespace Guardrails {
        /// A cada 15 s, por 5 s.
        constexpr Ritmo kRitmo{5.0f, 15.0f, 5.0f};
        /// Quantos tiros barram por vez: barrados todos, caem antes da hora.
        constexpr int kBarreiras = 3;
        /// O raio da grade, do centro do aluno (px), e os trechos dela (um poste entre dois).
        constexpr float kRaio = 46.0f;
        constexpr int kTrechos = 10;
        /// A grade sobe neste tempo (s), e o trecho que barra fica aceso este (s).
        constexpr float kSubida = 0.2f;
        constexpr float kAceso = 0.3f;
        /// Se o tiro em 'onde', de raio 'raio', encosta na grade em volta de 'centro' - de fora ou de
        /// dentro: o que esta dentro quando ela sobe tambem e barrado.
        bool Encosta(Vector2 centro, Vector2 onde, float raio);
        /// O trecho (0 a kTrechos - 1) da grade em volta de 'centro' do lado de 'onde'.
        int Trecho(Vector2 centro, Vector2 onde);
    }

    // ---- A alucinacao (INF 420): o professor alucina, e um em cada tres tiros e falso ----
    namespace Alucinacao {
        /// A cada 12 s, por 2,5 s.
        constexpr Ritmo kRitmo{6.0f, 12.0f, 2.5f};
        /// Se o tiro de numero 'n' (0, 1, 2... dos que a alucinacao viu) e falso: um em cada tres.
        bool Falso(int n);
        /// O falso treme e se desdobra em duas copias, a esta distancia dele (px)...
        constexpr float kDesdobra = 9.0f;
        /// ...depois de 't' s de falso: o desdobrar (0 a 1).
        float Desdobrado(float t);
        constexpr float kDesdobrar = 0.25f;
    }

    // ---- O snapshot (INF 451, o Goulart): a VM guarda um ponto; o acerto restaura ----
    namespace Snapshot {
        /// A VM tira um snapshot depois de 5 s sem o aluno levar tiro.
        constexpr float kIntervalo = 5.0f;
        /// Depois de restaurar, a VM leva 8 s para tirar outro.
        constexpr float kEspera = 8.0f;
        /// A volta pelo rastro ate o snapshot (s).
        constexpr float kRestaurar = 0.35f;
        /// Depois de chegar, um pouco sem levar tiro (s): o snapshot era seguro, o campo agora talvez nao.
        constexpr float kGraca = 0.5f;
        /// Ao chegar, o reboot apaga os tiros a esta distancia do snapshot (px).
        constexpr float kRaioDoReboot = 90.0f;
        /// De quanto em quanto tempo o rastro guarda um ponto (s), e quantos no maximo.
        constexpr float kPassoDoRastro = 0.05f;
        constexpr int kPontosDoRastro = 240;
    }

    // ---- A previa das cartas ----

    /// O poder em miniatura, para a carta da escolha: um campo de 1 x 1 (o professor em cima, o
    /// aluno embaixo) em pontos, tracos e rotulos curtos, com a legenda do passo - como a previa dos
    /// poderes de orientador (Poder::Previa). Volta ao comeco a cada kCicloDaPrevia.
    enum class Marca { Aluno, Professor, TiroDoProfessor, Duvida, Efeito, Apagado };
    struct Ponto {
        Marca marca = Marca::Duvida;
        float x = 0.0f;
        float y = 0.0f;
    };
    struct Traco {
        Marca cor = Marca::Efeito;
        float x0 = 0.0f;
        float y0 = 0.0f;
        float x1 = 0.0f;
        float y1 = 0.0f;
    };
    struct Rotulo {
        std::string texto;
        float x = 0.0f;
        float y = 0.0f;
    };
    struct Quadro {
        std::vector<Ponto> pontos;
        std::vector<Traco> tracos;
        /// No maximo kRotulos, para a carta guardar o texto de cada um.
        std::vector<Rotulo> rotulos;
        std::string legenda;
    };
    constexpr float kCicloDaPrevia = 3.2f;
    constexpr int kRotulos = 2;
    /// O quadro do aprendizado 'id', 'tempo' segundos depois do comeco.
    Quadro Previa(Id id, float tempo);
}
