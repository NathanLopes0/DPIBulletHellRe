//
// Os aprendizados do Modo Semestre: o catalogo, o caderno do aluno, as cartas de cada escolha e as
// regras puras de cada poder.
//

#pragma once

#include <array>
#include <cstddef>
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

    /// Os aprendizados do catalogo, na ordem da secao 5.2: os cinco da INF 220, da INF 213, da INF 250
    /// (passo 8) e da INF 420 (passos 6 e 7), o snapshot da INF 451 e, no fim, os combos (S12, passo
    /// 9), um por classe, na ordem de Tipo.
    enum class Id {
        Select, Indice, Rollback, Distinct, Limit,
        ArvoreDeBusca, FilaCircular, Lista, Heap, Pilha,
        Pipeline, Predicao, Overclock, Ecc, Hlt,
        Turing, Kleene, NaoDeterminismo, Rejeita, EstadoMorto,
        Divisao, Guloso, Amortizada, NRainhas, Particao,
        Css, Promise, Transition, NaoEncontrado, Redirecionado,
        Agentes, Retropropagacao, Gradiente, Guardrails, Alucinacao,
        Snapshot,
        Compilacao, Cache, Redundancia, Interrupcao
    };

    struct Descricao {
        Id id = Id::Overclock;
        std::string chave;     ///< "overclock": o nome na linha de comando (--aprendizados)
        std::string materia;   ///< "INF250": o codigo da materia de onde ele vem; vazio no combo
        std::string nome;      ///< "overclock": o nome na carta
        std::string curto;     ///< "árvore": o nome na grade do canto da luta (S8), que tem pouco lugar
        Tipo tipo = Tipo::Movimento;
        std::string linha;     ///< o que ele faz, numa frase
        std::string conta;     ///< os numeros dele: de quanto em quanto tempo, por quanto, quantos
    };

    /// Todos, na ordem do catalogo: os de cada materia juntos, pela classe - os de tiro, o de
    /// movimento, os de defesa e os de campo -, e os combos no fim.
    const std::vector<Descricao>& Catalogo();
    const Descricao& Da(Id id);
    /// Os aprendizados da materia de codigo 'codigo' ("INF420"), na ordem do catalogo; vazio se ela
    /// ainda nao tem nenhum. O combo nao e de materia nenhuma.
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

    // ---- Os combos (S12, D15): tres da mesma classe dao o combo dela ----

    /// O combo de cada classe e um aprendizado a mais do catalogo, sem materia e sem carta: vem junto
    /// com a carta que fecha a classe, entra no caderno logo depois dela e tem a sua barra na grade.
    namespace Combos {
        /// Quantos da mesma classe dao o combo.
        constexpr int kParaCombo = 3;
        /// Se 'id' e um combo, e nao um aprendizado de materia.
        bool E(Id id);
        /// O combo da classe 'tipo': a compilacao (tiro), o cache (movimento), a redundancia (defesa)
        /// e a interrupcao (campo).
        Id Do(Tipo tipo);
        /// Quantos aprendizados de materia da classe 'tipo' o caderno tem: o combo nao conta.
        int DaClasse(const Caderno& caderno, Tipo tipo);
        /// O combo que vem junto se o aluno aprender 'carta' agora: ela e a kParaCombo-esima da classe
        /// dela. Sem nada se nao fecha - ele ja a tem, a classe fica com menos, ou ja fechou.
        std::optional<Id> Fecha(const Caderno& caderno, Id carta);
        /// O aluno aprende 'carta' e, se ela fecha a classe, o combo logo depois dela. Devolve o combo
        /// que veio junto.
        std::optional<Id> Aprender(Caderno& caderno, Id carta);
        /// A etiqueta da carta na escolha: a classe e quantos dela o aluno ja tem, ate kParaCombo
        /// ("TIRO 2/3").
        std::string Etiqueta(const Caderno& caderno, Tipo tipo);
        /// As classes que o plano de um semestre deixa fechar, pelo que o catalogo ja tem: as que ao
        /// menos kParaCombo das materias com escolha ('codigos', o codigo de cada prova, na ordem; a
        /// ultima nao deixa escolha) oferecem. Na ordem de Tipo. O sorteio das cartas ainda decide se a
        /// carta da classe sai em cada uma.
        std::vector<Tipo> Possiveis(const std::vector<std::string>& codigos);
    }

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

        // ---- As alavancas dos combos (S12), no relogio do poder ----

        /// Agir agora: 't' pulado ate o comeco da proxima vez - Vezes conta mais uma, e ele age. Se ele
        /// ja esta agindo, ou se nao ha proxima vez (periodo zero, depois da primeira), 't' mesmo.
        [[nodiscard]] float Pular(float t) const;
        /// Encher 'fracao' (0 a 1) da espera inteira: 't' adiantado, sem passar do comeco da proxima
        /// vez - cheia, ele age. Agindo, 't' mesmo.
        [[nodiscard]] float Adiantar(float t, float fracao) const;
    };

    /// O relogio de um poder (S12): anda com o da luta valendo, e e nele que as alavancas dos combos
    /// mexem - mais depressa fora da vez (o ritmo mais rapido), mais devagar na vez (a vez mais longa)
    /// e aos pulos (Ritmo::Pular e Ritmo::Adiantar). Sem combo, ele e o relogio da luta.
    struct RelogioDoPoder {
        float t = 0.0f;
        /// Quantas vezes mais depressa ele anda fora da vez.
        float naEspera = 1.0f;
        /// Quantas vezes mais longa fica a vez: nela, ele anda 1/naVez do tempo da luta.
        float naVez = 1.0f;
        /// 'dt' s de luta valendo, com o poder agindo ou nao.
        void Andar(float dt, bool agindo);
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

    // ---- O SELECT (INF 220, o Thiago): a cada oito Duvidas, a proxima e a coluna inteira ----
    namespace Select {
        /// As casas da linha da tabela que enchem embaixo do aluno: uma por Duvida.
        constexpr int kCasas = 8;
        /// Se a Duvida de numero 'n' (0, 1, 2... das que o aluno lancou) e a consulta: a que vem
        /// depois de kCasas cheias.
        bool Consulta(int n);
        /// Quantas casas estao cheias depois de 'n' Duvidas: de 0 a kCasas.
        int Cheias(int n);
        /// A meia largura da coluna (px): a do aluno.
        constexpr float kMeiaColuna = 22.0f;
        /// Se um corpo em 'x', de raio 'raio', esta na coluna do aluno em 'xAluno'.
        bool NaColuna(float xAluno, float x, float raio);
        /// A coluna acende e se apaga de cima para baixo neste tempo (s).
        constexpr float kVidaDaColuna = 0.45f;
    }

    // ---- O indice (INF 220): CREATE INDEX, e o aluno anda mais rapido ----
    namespace Indice {
        /// A cada 10 s, por 3 s.
        constexpr Ritmo kRitmo{6.0f, 10.0f, 3.0f};
        /// Quantas vezes a velocidade de sempre.
        constexpr float kFator = 1.5f;
        /// As folhas da arvore B+ do indice, sob os pes do aluno: uma a cada tanto (px), presas no
        /// campo, e as que se veem de cada lado dele.
        constexpr float kEntreFolhas = 44.0f;
        constexpr int kFolhasDeCadaLado = 3;
        /// Onde fica a folha mais perto de 'x', a esquerda dela (px): as folhas nao andam com o aluno.
        float Folha(float x);
    }

    // ---- O ROLLBACK (INF 220): a transacao em volta do aluno; se a nota cair, ela volta ----
    namespace Rollback {
        /// A cada 20 s, por 5 s.
        constexpr Ritmo kRitmo{8.0f, 20.0f, 5.0f};
        /// Quanto da transacao ainda falta aos 't' s (1 no BEGIN, 0 no fim; 0 fora dela).
        float Resta(float t);
        /// A moldura tracejada: a meia largura (px) e o traco.
        constexpr float kMeiaMoldura = 40.0f;
        constexpr float kTraco = 8.0f;
    }

    // ---- O DISTINCT (INF 220): de cada par de tiros colados, um some ----
    namespace Distinct {
        /// A cada 8 s; a vez e o risco dos repetidos sumindo.
        constexpr Ritmo kRitmo{4.0f, 8.0f, 0.5f};
        /// Mais perto que isto (px), dois tiros sao o mesmo.
        constexpr float kPerto = 28.0f;
        /// Um repetido: o que fica e o que sai, pelos indices em 'tiros'.
        struct Par {
            std::size_t fica = 0;
            std::size_t sai = 0;
        };
        /// Os repetidos de 'tiros', na ordem: cada um fica se nao ha outro que ficou a menos de
        /// kPerto, e sai se ha - fica um de cada grupo.
        std::vector<Par> Repetidos(const std::vector<Vector2>& tiros);
    }

    // ---- O LIMIT (INF 220): o professor nao passa de tantos tiros no campo ----
    namespace Limit {
        /// A cada 12 s, por 3 s.
        constexpr Ritmo kRitmo{9.0f, 12.0f, 3.0f};
        constexpr int kLimite = 16;
        /// Quantos dos 'nascendo' tiros novos passam, com 'jaNoCampo' no campo: ate o limite.
        int Passam(int jaNoCampo, int nascendo);
        /// O X do que nasceu a mais fica este tempo (s).
        constexpr float kVidaDoX = 0.35f;
    }

    // ---- A fila circular (INF 213, o Salles): as bordas do campo se ligam ----
    namespace FilaCircular {
        /// A cada 12 s, por 4 s.
        constexpr Ritmo kRitmo{5.0f, 12.0f, 4.0f};
        /// Encostado na borda e andando para fora (mais rapido que isto, px/s), o aluno sai do outro
        /// lado.
        constexpr float kAndando = 1.0f;
        constexpr float kEncostado = 0.5f;
        /// Para onde vai o aluno em 'x', andando a 'vx', com o campo dele de 'minimo' a 'maximo' (os
        /// limites do Player::PrenderNoCampo): a outra borda, se ele encosta numa andando para fora.
        std::optional<float> Volta(float x, float vx, float minimo, float maximo);
        /// A volta deixa um anel na saida e na chegada por este tempo (s).
        constexpr float kVidaDaVolta = 0.4f;
    }

    // ---- A lista encadeada (INF 213): quatro nos em arco barram tiros ----
    namespace Lista {
        constexpr int kNos = 4;
        /// malloc(): um no novo a cada tanto (s), enquanto falta algum.
        constexpr float kMalloc = 4.0f;
        /// O arco: a distancia do centro do aluno (px), o angulo entre dois nos (rad) e o raio de cada no.
        constexpr float kRaio = 52.0f;
        constexpr float kEntreNos = 0.5f;
        constexpr float kRaioDoNo = 10.0f;
        /// Onde fica o no 'k' de 'n', do centro do aluno: em arco por cima dele, centrado, da esquerda
        /// para a direita.
        Vector2 Lugar(int k, int n);
        /// Se o tiro em 'onde', de raio 'raio', encosta no no em 'no'.
        bool Encosta(Vector2 no, Vector2 onde, float raio);
    }

    // ---- A heap (INF 213): os tiros mais perto viram uma heap, e o mais perto sai primeiro ----
    namespace Heap {
        /// Pronta a cada tanto (s), e a primeira vez cedo; age quando ha tiro no alcance (px).
        constexpr float kRecarga = 9.0f;
        constexpr float kPrimeira = 6.0f;
        constexpr float kAlcance = 160.0f;
        /// Os que entram na heap, os que saem (extractMin) e o tempo entre dois (s).
        constexpr int kNaHeap = 7;
        constexpr int kExtrai = 3;
        constexpr float kEntreExtracoes = 0.25f;
        /// A vez: a heap se forma, e sai um a cada kEntreExtracoes.
        constexpr float kVez = kEntreExtracoes * static_cast<float>(kExtrai);
        /// A heap dos tiros em 'tiros' perto de 'aluno': os indices dos kNaHeap mais perto, no
        /// alcance, do mais perto ao mais longe - um vetor em ordem ja e uma heap de minimo.
        std::vector<std::size_t> Montar(Vector2 aluno, const std::vector<Vector2>& tiros);
        /// O pai do lugar 'k' da heap (o 0 e a raiz).
        int Pai(int k);
    }

    // ---- A pilha (INF 213): a capivara empilha os tiros que encostam nela e devolve ----
    namespace Pilha {
        /// push() ate tantos; pop() a cada tanto (s), ou cheia - um a cada kEntrePops (s).
        constexpr int kMaior = 8;
        constexpr float kPop = 10.0f;
        constexpr float kEntrePops = 0.12f;
        /// A capivara: o alcance da boca (px), a rapidez (px/s) e quanto abaixo do aluno ela anda (px).
        constexpr float kBoca = 30.0f;
        constexpr float kRapidez = 420.0f;
        constexpr float kAbaixo = 34.0f;
        /// Se a pilha devolve: cheia, ou com algum e 'desde' s desde o primeiro push com ela vazia.
        bool Devolve(int pilha, float desde);
    }

    // ---- O pipeline (INF 250, o Ricardo): os cinco estagios enchem, e as Duvidas saem mais rapido ----
    namespace Pipeline {
        constexpr int kEstagios = 5;
        /// "IF", "ID", "EX", "MEM", "WB".
        const char* Estagio(int k);
        /// Cheio, quantas vezes as Duvidas de sempre: uma a mais a cada kCadaQuantas.
        constexpr float kFator = 1.5f;
        constexpr int kCadaQuantas = 2;
        /// Sem Duvida por tanto tempo (s), uma bolha: um estagio esvazia.
        constexpr float kBolha = 0.3f;
        /// Os estagios depois de mais uma Duvida, com 'estagios' cheios.
        int Encher(int estagios);
        /// O pipeline na luta: os estagios cheios, as Duvidas desde que encheu (para a uma a mais a
        /// cada kCadaQuantas) e o tempo sem Duvida (s), para a bolha.
        struct Estado {
            int estagios = 0;
            int cheias = 0;
            float semDuvida = 0.0f;
        };
        /// Mais uma Duvida: enche um estagio. Se ela puxa uma a mais - com o pipeline cheio, uma a
        /// cada kCadaQuantas, e nao a que acabou de encher.
        bool Duvida(Estado& e);
        /// Um quadro de 'dt' s sem Duvida nova: passado kBolha sem nenhuma, a bolha esvazia um estagio,
        /// e a conta das que puxam recomeca.
        void SemDuvida(Estado& e, float dt);
        /// Levar tiro e um hazard: o pipeline esvazia todo (flush). Se havia estagio cheio.
        bool Hazard(Estado& e);
    }

    // ---- A predicao de desvio (INF 250): uma Duvida em cada quatro mira onde o professor vai estar ----
    namespace Predicao {
        /// Se a Duvida de numero 'n' (0, 1, 2...) preve: uma em cada quatro.
        bool Preve(int n);
        /// Onde a Duvida que sai de 'de' a 'rapidez' (px/s) encontra quem esta em 'alvo' andando a
        /// 'velocidade': o encontro, se ha; sem ele (o alvo mais rapido que ela, fugindo), 'alvo'.
        Vector2 Encontro(Vector2 de, Vector2 alvo, Vector2 velocidade, float rapidez);
        /// A velocidade do professor e a media de tantos segundos (s) de passos dele.
        constexpr float kMedia = 0.25f;
        /// Um passo maior que isto (px) num quadro e o professor sumindo e aparecendo, e nao andando.
        constexpr float kSalto = 40.0f;
        /// A media da velocidade (px/s), 'media' ate aqui, depois de mais um 'passo' (px) em 'dt' s: a
        /// de kMedia s de passos. O salto a recomeca do zero; sem tempo, nada muda.
        Vector2 Media(Vector2 media, Vector2 passo, float dt);
        /// O tracejado da predicao fica este tempo (s).
        constexpr float kVidaDaMira = 0.5f;
    }

    // ---- O ECC (INF 250): o codigo de correcao de erro desfaz um acerto ----
    namespace Ecc {
        /// Arma pela primeira vez aos tantos s de luta, e de novo tantos s depois de corrigir.
        constexpr float kPrimeiro = 6.0f;
        constexpr float kRecarga = 15.0f;
        /// Se esta armado aos 't' s, com a ultima correcao aos 'ultima' s (negativo: nenhuma).
        bool Armado(float t, float ultima);
        /// A barra aos 't' s: cheia armado; enchendo ate armar. 'corrigindo': o bit virando de volta.
        Recarga EmT(float t, float ultima);
        /// O bit que vira e e corrigido de volta, neste tempo (s).
        constexpr float kCorrigindo = 0.5f;
        /// A palavra em cima do aluno: os bits e a paridade.
        constexpr int kBits = 8;
    }

    // ---- O HLT (INF 250): o clock para, e o professor e os tiros dele congelam ----
    namespace Hlt {
        /// A cada 18 s, por 1,5 s.
        constexpr Ritmo kRitmo{10.0f, 18.0f, 1.5f};
        /// A onda do clock aparece este tempo (s) antes de parar.
        constexpr float kAntes = 0.6f;
    }

    // ---- A maquina de Turing (INF 331, o Vladimir): a fita embaixo do aluno, e cada 1 lido sai ----
    namespace Turing {
        /// A fita: tantas casas de tanto (px), embaixo do aluno. A cabeca anda uma casa a cada kPasso
        /// (s), de uma ponta a outra e de volta - uma volta sem repetir as pontas.
        constexpr int kCasas = 8;
        constexpr float kCasa = 14.0f;
        constexpr float kPasso = 0.2f;
        constexpr int kPassosPorVolta = 2 * (kCasas - 1);
        /// Quanto acima do centro do aluno fica o meio da fita (px): embaixo nao cabe, que o aluno vive
        /// no fundo do campo.
        constexpr float kAcima = 50.0f;
        /// A casa da cabeca no passo 'passo' (0, 1, 2...): vai e volta na fita.
        int Cabeca(int passo);
        /// Quantos 1 a fita tem na volta 'volta' (0, 1, 2...): o castor ocupado escreve um a mais a cada
        /// volta, e com a fita cheia ela e apagada e o programa recomeca.
        int Uns(int volta);
        /// Se a casa 'casa' e 1 com 'uns' escritos: os 1 se escrevem do meio para as pontas.
        bool Um(int casa, int uns);
        /// O estado da maquina no passo 'passo' (o q do rotulo): a volta, de 0 a kCasas - 1.
        int Estado(int passo);
    }

    // ---- O fecho de Kleene (INF 331): andando para o mesmo lado, a palavra cresce e o aluno arranca ----
    namespace Kleene {
        /// Uma letra a cada tanto (s) andando para o mesmo lado; com kParaArrancar letras, o aluno anda
        /// kFator vezes mais rapido ate virar ou parar. A palavra para de crescer em kMaximo.
        constexpr float kLetra = 0.4f;
        constexpr int kParaArrancar = 4;
        constexpr int kMaximo = 8;
        constexpr float kFator = 1.4f;
        /// Abaixo disto (px/s), o aluno esta parado.
        constexpr float kParado = 20.0f;
        /// Parado ou para outro lado por menos que isto (s), a palavra segue: um toque solto no teclado,
        /// ou a diagonal de passagem, nao a zera.
        constexpr float kTolerancia = 0.12f;
        /// O lado para onde o aluno anda: 0 parado, e de 1 a 8 as oito direcoes, a cada 45 graus.
        int Direcao(Vector2 velocidade);
        /// A palavra lida ate agora: a direcao, as letras, o tempo desde a ultima (s) e ha quanto tempo
        /// o aluno esta fora do lado dela (s).
        struct Palavra {
            int direcao = 0;
            int letras = 0;
            float tempo = 0.0f;
            float fora = 0.0f;
        };
        /// A palavra depois de 'dt' s andando para 'direcao': a mesma soma uma letra a cada kLetra;
        /// outra, ou parado, por kTolerancia zera - e a palavra nova e do lado novo.
        Palavra Ler(Palavra palavra, int direcao, float dt);
        bool Arranca(const Palavra& palavra);
    }

    // ---- O nao-determinismo (INF 331): o aluno em dois estados, ele e o espelho ----
    namespace NaoDeterminismo {
        /// A cada 12 s, por 2 s, o ramo: o espelho anda espelhado do outro lado do campo e atira junto.
        constexpr Ritmo kRitmo{6.0f, 12.0f, 2.0f};
        /// O espelho acerta como o aluno: um circulo deste raio (px).
        constexpr float kRaio = 12.0f;
        /// O espelho de 'aluno' no campo de 'esquerda' a 'direita' (px): do outro lado do meio, na mesma
        /// altura.
        Vector2 Espelho(Vector2 aluno, float esquerda, float direita);
    }

    // ---- O automato rejeita (INF 331): os tiros perto do aluno sao rejeitados e voltam como Duvida ----
    namespace Rejeita {
        /// A cada 10 s; a vez e o diagrama aberto.
        constexpr Ritmo kRitmo{5.0f, 10.0f, 0.6f};
        /// O alcance da leitura (px), e no maximo tantos tiros por vez.
        constexpr float kAlcance = 160.0f;
        constexpr int kMaximo = 8;
        /// Os tiros lidos, pelos indices em 'tiros': os de ate kAlcance de 'aluno', do mais perto ao mais
        /// longe, ate kMaximo.
        std::vector<std::size_t> Lidos(Vector2 aluno, const std::vector<Vector2>& tiros);
    }

    // ---- O estado morto (INF 331): o professor cai no estado de onde nada sai ----
    namespace EstadoMorto {
        /// A cada 14 s, por 1,5 s: nenhum tiro do professor nasce.
        constexpr Ritmo kRitmo{7.0f, 14.0f, 1.5f};
    }

    // ---- A divisao e conquista (INF 332): a Duvida se divide no meio do voo ----
    namespace Divisao {
        /// Uma Duvida em cada tanto se divide: depois de kVoo (s) de voo, em duas, abertas de kAbertura
        /// (rad) para cada lado; cada filha se divide de novo depois do mesmo tempo, ate kNiveis.
        constexpr int kCadaQuantas = 4;
        constexpr float kVoo = 0.15f;
        constexpr float kAbertura = 0.22f;
        constexpr int kNiveis = 2;
        /// A Duvida que some a ate tanto (px) de um derrubavel que sumiu junto o derrubou: ela tambem se
        /// divide, ali, em duas que nao se dividem mais.
        constexpr float kDerrubou = 40.0f;
        /// Se a 'n'-esima Duvida do aluno (0, 1, 2...) se divide.
        bool SeDivide(int n);
        /// Os rumos das duas filhas de quem ia em 'rumo' (unitario).
        std::pair<Vector2, Vector2> Filhas(Vector2 rumo);
    }

    // ---- O algoritmo guloso (INF 332): a Duvida vai sempre no derrubavel mais perto ----
    namespace Guloso {
        /// Uma Duvida em cada tanto e gulosa; ela ve os derrubaveis ate kVista (px).
        constexpr int kCadaQuantas = 3;
        constexpr float kVista = 260.0f;
        bool Gulosa(int n);
        /// O alvo da vez da Duvida em 'duvida': o indice do derrubavel mais perto dela, ate kVista; -1 sem
        /// nenhum a vista (ela vai no professor).
        int Alvo(Vector2 duvida, const std::vector<Vector2>& derrubaveis);
    }

    // ---- O impulso dos poderes de movimento ----
    namespace Impulso {
        /// Se o poder de fator 'meu' pode impulsionar o aluno neste quadro (Player::Impulsionar nao soma
        /// dois impulsos): sem impulso valendo, ou com o impulso valendo sendo o dele - 'dele', ele o
        /// renovou no quadro anterior, e o fator valendo ainda e o seu. Dois poderes podem ter o mesmo
        /// fator (o indice e a analise amortizada, 1,5): por isso o dono, e nao so o fator.
        bool PodeRenovar(bool impulsionado, float fatorValendo, float meu, bool dele);
    }

    // ---- A analise amortizada (INF 332): parado, o aluno junta credito; andando, gasta e corre ----
    namespace Amortizada {
        /// Uma moeda a cada kJuntar (s) parado, ate kMoedas; cada uma paga kPorMoeda (s) de corrida kFator
        /// vezes mais rapida.
        constexpr float kJuntar = 0.5f;
        constexpr int kMoedas = 4;
        constexpr float kPorMoeda = 0.5f;
        constexpr float kFator = 1.5f;
        /// As moedas (o potencial), o tempo juntando a proxima e o que falta da que se gasta (s).
        struct Conta {
            int moedas = 0;
            float juntando = 0.0f;
            float gastando = 0.0f;
        };
        /// A conta depois de 'dt' s: parado, junta; andando, a moeda da vez paga a corrida, e acabada entra
        /// a proxima. Cada um so anda o seu relogio: parar nao perde a moeda que se gasta.
        Conta Passar(Conta c, bool andando, float dt);
        /// Andando, se o aluno corre: ha moeda sendo gasta.
        bool Corre(const Conta& c);
    }

    // ---- As n-rainhas (INF 332): quatro rainhas em volta do aluno apagam os tiros nas linhas delas ----
    namespace NRainhas {
        /// A cada 10 s; a vez e o tabuleiro aceso.
        constexpr Ritmo kRitmo{5.0f, 10.0f, 0.6f};
        /// O tabuleiro: kN por kN casas de kCasa (px), com o aluno no meio.
        constexpr int kN = 4;
        constexpr float kCasa = 40.0f;
        /// A coluna da rainha de cada linha.
        using Tabuleiro = std::array<int, kN>;
        /// As rainhas da vez 'vez' (0, 1, 2...): as duas solucoes das quatro rainhas, alternadas.
        Tabuleiro Solucao(int vez);
        /// Se alguma rainha de 't' ataca outra: na mesma coluna ou na mesma diagonal.
        bool SeAtacam(const Tabuleiro& t);
        /// Se o ponto 'p' (px, do canto de cima a esquerda do tabuleiro) esta dentro dele e a ate 'folga'
        /// px da linha, da coluna ou de uma diagonal de alguma rainha.
        bool NaMira(const Tabuleiro& t, Vector2 p, float folga);
    }

    // ---- A particao (INF 332): o aluno vira o pivo, e os tiros acima dele deslizam para os lados ----
    namespace Particao {
        /// A cada 12 s, por 1,5 s.
        constexpr Ritmo kRitmo{6.0f, 12.0f, 1.5f};
        /// A faixa acima do aluno (px), a meia largura do corredor (px) e a rapidez do deslize (px/s).
        constexpr float kFaixa = 240.0f;
        constexpr float kCorredor = 44.0f;
        constexpr float kDesliza = 480.0f;
        /// O x de um tiro em 'x', 'acima' px acima do pivo em 'pivo', depois de 'dt' s: na faixa e dentro
        /// do corredor, desliza para o seu lado (o do meio, para a esquerda), sem passar da borda.
        float Desliza(float x, float acima, float pivo, float dt);
    }

    // ---- O CSS responsivo (INF 321): o estilo da Duvida muda com o jeito de jogar ----
    namespace Css {
        /// Uma Duvida em cada tanto leva o estilo do momento.
        constexpr int kCadaQuantas = 4;
        bool Estiliza(int n);
        enum class Media { Parado, Andando, Foco };
        /// O @media do momento: o foco vale sobre o resto, e andando sobre parado.
        Media DoMomento(bool andando, bool foco);
        /// A regra que vale, em letra de codigo.
        const char* Regra(Media m);
        /// display: grid - quatro Duvidas em bloco, a tanto (px) do meio para cada lado.
        constexpr float kGrade = 7.0f;
        /// width: 200% - duas Duvidas lado a lado, a tanto (px) do meio.
        constexpr float kLargura = 9.0f;
        /// transform: rotate - a volta em torno do aluno: o raio (px) e o tempo dela (s).
        constexpr float kGiro = 44.0f;
        constexpr float kVolta = 0.45f;
        /// Onde esta a Duvida na volta, 't' s depois de sair, a partir do centro do aluno: sai de cima e
        /// da a volta no sentido do relogio.
        Vector2 NaVolta(float t);
    }

    // ---- A Promise (INF 321): a Duvida para no ar, pendente, e depois resolve ----
    namespace Promise {
        /// Uma Duvida em cada tanto e uma promessa: pendente por kPendente (s), e resolvida sai kFator
        /// vezes mais rapida, no professor.
        constexpr int kCadaQuantas = 4;
        constexpr float kPendente = 0.6f;
        constexpr float kFator = 2.0f;
        /// Antes de parar, ela voa este tanto (s): fica pendente no ar, acima do aluno, e nao colada nele.
        constexpr float kVoo = 0.12f;
        bool Promete(int n);
        enum class Fase { Voando, Pendente, Resolvida };
        /// A fase da promessa 'idade' s (relogio do poder) depois de sair: voa kVoo, fica pendente
        /// kPendente, e resolve.
        Fase EmQue(float idade);
    }

    // ---- A transition (INF 321): virar nao freia, cada meia-volta e um impulso ----
    namespace Transition {
        /// O impulso da meia-volta: o tempo (s) e o fator; no maximo um a cada kEntre (s).
        constexpr float kImpulso = 0.3f;
        constexpr float kFator = 1.6f;
        constexpr float kEntre = 1.0f;
        /// Se ir de 'antes' para 'agora' (as direcoes de Kleene::Direcao, de 1 a 8) e uma meia-volta: 135
        /// graus ou mais. Parado (0) nao vira.
        bool MeiaVolta(int antes, int agora);
    }

    // ---- O 404 (INF 321): por um tempo, os tiros passam pelo aluno sem achar ninguem ----
    namespace NaoEncontrado {
        /// A cada 15 s, por 1,5 s.
        constexpr Ritmo kRitmo{7.5f, 15.0f, 1.5f};
    }

    // ---- O 301 (INF 321): os tiros perto do aluno dao meia-volta e sobem ----
    namespace Redirecionado {
        /// A cada 10 s; a vez e o 301 escrito nos tiros.
        constexpr Ritmo kRitmo{5.0f, 10.0f, 0.5f};
        /// O alcance (px), e a rapidez de quem estava parado e sobe (px/s).
        constexpr float kAlcance = 180.0f;
        constexpr float kParado = 200.0f;
        /// A velocidade depois do 301: a mesma rapidez, para o outro lado e para cima, pelo menos 30 graus
        /// acima do horizonte.
        Vector2 Volta(Vector2 v);
    }

    // ---- Os combos em campo (S12): o efeito proprio de cada um, e as alavancas que ele puxa ----

    // ---- A compilacao (o combo de tiro): os de tiro agem juntos, e sai a Duvida compilada ----
    namespace Compilacao {
        /// A cada 10 s os poderes de tiro agem juntos (Ritmo::Pular), e sai a Duvida compilada; a vez e
        /// o anel dela saindo.
        constexpr Ritmo kRitmo{5.0f, 10.0f, 1.0f};
        /// A Duvida compilada e grande e lenta (px/s), e vale uma Duvida por poder de tiro do caderno -
        /// no minimo kParaCombo: sao tantas Duvidas juntas, uma em cima da outra.
        constexpr float kRapidez = 520.0f;
        /// Grande: o tamanho dela, e o do acerto, e este tanto o de uma Duvida.
        constexpr float kEscala = 2.2f;
        int Vale(const Caderno& caderno);
    }

    // ---- O cache (o combo de movimento): o ritmo mais rapido, e os lugares guardados ----
    namespace Cache {
        /// Os poderes de movimento andam o relogio 30% mais depressa fora da vez.
        constexpr float kNaEspera = 1.3f;
        /// Um lugar guardado a cada tanto (s) sem levar tiro, ate kLugares: sai o mais velho. Levar
        /// tiro invalida o cache inteiro.
        constexpr float kEntreLugares = 0.5f;
        constexpr int kLugares = 8;
        /// O cache hit: armado, o acerto nao conta - o aluno volta ao lugar guardado mais livre, a pelo
        /// menos kLonge px de onde o tiro pegou (mais perto, o mesmo tiro pegaria de novo). Arma aos
        /// kPrimeiro s de luta, e de novo kRecarga s depois de cada hit.
        constexpr float kPrimeiro = 6.0f;
        constexpr float kRecarga = 10.0f;
        constexpr float kLonge = 70.0f;
        /// O lugar mais livre: o que tem menos tiros a menos de kVizinhanca px - no empate, o mais novo.
        constexpr float kVizinhanca = 120.0f;
        /// O indice do lugar mais livre entre 'lugares' (do mais velho ao mais novo), com os tiros do
        /// professor em 'tiros'; -1 sem lugar nenhum.
        int MaisLivre(const std::vector<Vector2>& lugares, const std::vector<Vector2>& tiros);
        /// O lugar do cache hit, com o tiro pegando em 'aqui': o indice, em 'lugares', do mais livre
        /// entre os que ficam a pelo menos kLonge px dali; -1 sem nenhum.
        int Destino(const std::vector<Vector2>& lugares, Vector2 aqui, const std::vector<Vector2>& tiros);
        /// Se esta armado aos 't' s, com o ultimo hit aos 'ultimo' s (negativo: nenhum).
        bool Armado(float t, float ultimo);
        /// A barra aos 't' s: cheia armado; enchendo ate armar.
        Recarga EmT(float t, float ultimo);
    }

    // ---- A redundancia (o combo de defesa): o RAID 1 ----
    namespace Redundancia {
        /// Quando um poder de defesa comeca a agir, os outros enchem esta fracao da recarga.
        constexpr float kEncher = 0.5f;
    }

    // ---- A interrupcao (o combo de campo): o professor para, e os de campo agem juntos ----
    namespace Interrupcao {
        /// A cada 12 s, o professor para por 1 s, e os poderes de campo agem juntos (Ritmo::Pular).
        constexpr Ritmo kRitmo{6.0f, 12.0f, 1.0f};
        /// A vez dos poderes de campo fica 50% mais longa.
        constexpr float kNaVez = 1.5f;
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
