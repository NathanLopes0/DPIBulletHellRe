//
// Os aprendizados do Modo Semestre (Aprendizados.h).
//

#include "Aprendizados.h"

#include <algorithm>
#include <cmath>
#include <tuple>
#include <utility>

#include "../Regras/Variacao.h"

namespace Aprendizados {

    const std::vector<Descricao>& Catalogo() {
        static const std::vector<Descricao> catalogo = {
            {Id::Select, "select", "INF220", "SELECT", "SELECT", Tipo::Tiro,
             "A cada oito Dúvidas, a próxima é uma consulta: a sua coluna inteira, de uma vez.",
             "Sem tempo de voo: acerta o professor se ele estiver na sua coluna, e derruba os derrubáveis "
             "do caminho."},
            {Id::Indice, "indice", "INF220", "índice", "índice", Tipo::Movimento,
             "CREATE INDEX: de tempos em tempos, você anda bem mais rápido.",
             "A cada 10 s, por 3 s, 1,5 vez mais rápido."},
            {Id::Rollback, "rollback", "INF220", "ROLLBACK", "ROLLBACK", Tipo::Defesa,
             "BEGIN: uma transação se abre em volta de você; se a nota cair, ela volta.",
             "A cada 20 s, por 5 s. No fim, se a nota caiu, ROLLBACK: ela volta ao que era no BEGIN; se "
             "não, COMMIT."},
            {Id::Distinct, "distinct", "INF220", "DISTINCT", "DISTINCT", Tipo::Campo,
             "SELECT DISTINCT no campo: de cada par de tiros colados, um some.",
             "A cada 8 s. Os tiros do professor a menos de 28 px de outro somem; fica um de cada grupo."},
            {Id::Limit, "limit", "INF220", "LIMIT", "LIMIT", Tipo::Campo,
             "LIMIT 16: por um tempo, o professor não passa de 16 tiros no campo.",
             "A cada 12 s, por 3 s. O tiro que nasceria a mais some ao nascer."},
            {Id::ArvoreDeBusca, "arvore", "INF213", "árvore de busca", "árvore", Tipo::Tiro,
             "Uma Dúvida em cada duas busca o professor como a chave desce na árvore.",
             "Em cada comparação, < ou >, ela vira para o lado dele, cada vez menos."},
            {Id::FilaCircular, "fila", "INF213", "fila circular", "fila", Tipo::Movimento,
             "As bordas do campo se ligam: saindo por um lado, você entra pelo outro.",
             "A cada 12 s, por 4 s. Só pelos lados, como o índice que volta ao começo: (i + 1) % n."},
            {Id::Lista, "lista", "INF213", "lista encadeada", "lista", Tipo::Defesa,
             "Quatro nós em arco em cima de você barram tiros, como um guarda-chuva.",
             "O tiro que encosta num nó some, e o nó também: free(). Um nó novo a cada 4 s: malloc()."},
            {Id::Heap, "heap", "INF213", "heap", "heap", Tipo::Defesa,
             "Os tiros mais perto de você viram uma heap, e o mais perto sai primeiro.",
             "A cada 9 s, quando há tiros a menos de 160 px: extractMin() três vezes, um a cada 0,25 s."},
            {Id::Pilha, "pilha", "INF213", "pilha", "pilha", Tipo::Campo,
             "A capivara anda embaixo de você e empilha os tiros que encostam nela.",
             "push() até oito. A cada 10 s, ou cheia, pop(): ela devolve todos no professor, o último "
             "primeiro."},
            {Id::Pipeline, "pipeline", "INF250", "pipeline", "pipeline", Tipo::Tiro,
             "Atirando sem parar, os cinco estágios enchem, e as Dúvidas saem mais rápido.",
             "IF, ID, EX, MEM e WB, um por Dúvida. Cheio, 1,5 vez mais Dúvidas. Levar tiro é um hazard: "
             "flush."},
            {Id::Predicao, "predicao", "INF250", "predição de desvio", "predição", Tipo::Tiro,
             "Uma Dúvida em cada quatro mira onde o professor vai estar.",
             "Ela vê para onde ele anda e sai no rumo do encontro, e não de onde ele está."},
            {Id::Overclock, "overclock", "INF250", "overclock", "overclock", Tipo::Movimento,
             "O clock sobe sozinho; em 8 GHz, você arranca.",
             "De 1 a 8 GHz em 8 s. No arranque, 1,5 s mais rápido e uma Dúvida a mais em cada borda do clock."},
            {Id::Ecc, "ecc", "INF250", "ECC", "ECC", Tipo::Defesa,
             "O código de correção de erro desfaz um acerto.",
             "A cada 15 s ele arma, e o próximo acerto não tira nota: é um bit corrigido."},
            {Id::Hlt, "hlt", "INF250", "HLT", "HLT", Tipo::Campo,
             "HLT: o clock para, e o professor e os tiros dele congelam.",
             "A cada 18 s, por 1,5 s. Tudo dele para onde está; você continua."},
            {Id::Turing, "turing", "INF331", "máquina de Turing", "Turing", Tipo::Tiro,
             "Uma fita em cima de você: cada 1 que a cabeça lê solta uma Dúvida.",
             "A cabeça anda uma casa a cada 0,2 s, de ponta a ponta. A cada volta, mais um 1; cheia, a fita "
             "é apagada."},
            {Id::Kleene, "kleene", "INF331", "fecho de Kleene", "Kleene", Tipo::Movimento,
             "Andando para o mesmo lado, a palavra cresce: a, aa, aaa... e você arranca.",
             "Uma letra a cada 0,4 s. Com quatro, 1,4 vez mais rápido até virar ou parar."},
            {Id::NaoDeterminismo, "naodeterminismo", "INF331", "não-determinismo", "não-det.", Tipo::Defesa,
             "O ramo: por um tempo você está em dois estados, você e o espelho, que atira junto.",
             "A cada 12 s, por 2 s. Levar tiro rejeita o seu ramo: o acerto não conta, e você segue no "
             "espelho."},
            {Id::Rejeita, "rejeita", "INF331", "o autômato rejeita", "rejeita", Tipo::Campo,
             "O autômato lê os tiros perto de você e rejeita cada um: eles voltam como Dúvida.",
             "A cada 10 s, até oito tiros a menos de 160 px."},
            {Id::EstadoMorto, "estadomorto", "INF331", "estado morto", "morto", Tipo::Campo,
             "O professor cai no estado morto do autômato, de onde nada sai.",
             "A cada 14 s, por 1,5 s. Nenhum tiro dele nasce; os que já estão no campo seguem."},
            {Id::Divisao, "divisao", "INF332", "divisão e conquista", "divisão", Tipo::Tiro,
             "Uma Dúvida em cada quatro se divide no voo: vira duas, que viram quatro.",
             "A que derruba um tiro também se divide, ali, em duas."},
            {Id::Guloso, "guloso", "INF332", "algoritmo guloso", "guloso", Tipo::Tiro,
             "Uma Dúvida em cada três é gulosa: vai sempre no derrubável mais perto dela.",
             "O melhor agora, até 260 px, trocado a cada instante; sem nenhum à vista, vai no professor."},
            {Id::Amortizada, "amortizada", "INF332", "análise amortizada", "amortizada", Tipo::Movimento,
             "Parado, você junta crédito; andando, gasta e corre.",
             "Uma moeda a cada 0,5 s parado, até quatro. Cada uma paga 0,5 s de corrida 1,5 vez mais "
             "rápida."},
            {Id::NRainhas, "nrainhas", "INF332", "n-rainhas", "rainhas", Tipo::Defesa,
             "Quatro rainhas num tabuleiro em volta de você apagam os tiros nas linhas delas.",
             "A cada 10 s. A linha, a coluna e as diagonais de cada uma, dentro do tabuleiro de 4 × 4."},
            {Id::Particao, "particao", "INF332", "partição", "partição", Tipo::Campo,
             "Você vira o pivô do quicksort: os tiros acima de você deslizam para os lados.",
             "A cada 12 s, por 1,5 s: um corredor de 240 px se abre para cima."},
            {Id::Css, "css", "INF321", "CSS responsivo", "CSS", Tipo::Tiro,
             "O estilo da Dúvida muda com o seu jeito de jogar, como uma página responsiva.",
             "Uma em cada quatro: parado, quatro em grade; andando, uma volta em você; no foco, larga."},
            {Id::Promise, "promise", "INF321", "Promise", "Promise", Tipo::Tiro,
             "Uma Dúvida em cada quatro é uma promessa: para no ar, pendente, e depois resolve.",
             "Pendente por 0,6 s, ela já derruba o que encostar; resolvida, sai duas vezes mais rápida "
             "no professor."},
            {Id::Transition, "transition", "INF321", "transition", "transition", Tipo::Movimento,
             "Virar não freia: cada meia-volta vira um impulso.",
             "Por 0,3 s, 1,6 vez mais rápido; no máximo um a cada 1 s."},
            {Id::NaoEncontrado, "404", "INF321", "404", "404", Tipo::Defesa,
             "Por um tempo você é 404 Not Found: os tiros passam sem achar ninguém.",
             "A cada 15 s, por 1,5 s."},
            {Id::Redirecionado, "301", "INF321", "301", "301", Tipo::Campo,
             "Os tiros perto de você recebem um 301 Moved Permanently.",
             "A cada 10 s, os tiros a menos de 180 px dão meia-volta e sobem."},
            {Id::Agentes, "agentes", "INF420", "agentes", "agentes", Tipo::Tiro,
             "Dois agentes voam com você e atiram sozinhos.",
             "A cada 12 s, por 6 s. Cada um mira no professor e lança uma Dúvida a cada 0,4 s."},
            {Id::Retropropagacao, "retropropagacao", "INF420", "retropropagação", "backprop", Tipo::Tiro,
             "Cada acerto que você sofre volta para o professor.",
             "Três Dúvidas saem de você, uma a cada 0,1 s, no professor mais perto. No máximo uma vez a "
             "cada 1,5 s."},
            {Id::Gradiente, "gradiente", "INF420", "gradiente descendente", "gradiente", Tipo::Movimento,
             "Os tiros perto de você viram um relevo, e você escorrega morro abaixo.",
             "A cada 10 s, por 3,5 s. Você desliza sozinho para onde há menos tiros; quanto mais perto "
             "eles estão, mais rápido."},
            {Id::Guardrails, "guardrails", "INF420", "guardrails", "guardrails", Tipo::Defesa,
             "Os guardrails sobem em volta de você e barram tiros.",
             "A cada 15 s, por 5 s. Barram até três tiros; barrados os três, caem antes da hora."},
            {Id::Alucinacao, "alucinacao", "INF420", "alucinação", "alucinação", Tipo::Campo,
             "O professor alucina: um em cada três tiros dele é falso.",
             "A cada 12 s, por 2,5 s. O tiro falso passa por você sem acertar."},
            {Id::Snapshot, "snapshot", "INF451", "snapshot", "snapshot", Tipo::Defesa,
             "A cada 5 s sem levar tiro, a VM guarda onde você está.",
             "O acerto é desfeito: você volta ao snapshot sem perder nota, e o reboot apaga os tiros em "
             "volta. Outro em 8 s."},
            // Os combos (S12): sem materia e sem carta - vem junto com a terceira da classe.
            {Id::Compilacao, "compilacao", "", "compilação", "compilação", Tipo::Tiro,
             "Três de tiro: a cada 10 s eles agem juntos, e sai a Dúvida compilada.",
             "Grande e lenta, ela mira onde o professor vai estar e vale uma Dúvida por poder de tiro do "
             "caderno; no caminho, o -O2 apaga os tiros soltos que ela toca."},
            {Id::Cache, "cache", "", "cache", "cache", Tipo::Movimento,
             "Três de movimento: o ritmo deles fica 30% mais rápido, e você guarda por onde passou.",
             "Um lugar a cada 0,5 s, até oito. Armado (aos 6 s, e 10 s depois de cada hit), o acerto vira "
             "cache hit: não conta, e você volta ao lugar guardado mais livre. Levar tiro sem hit apaga os "
             "lugares."},
            {Id::Redundancia, "redundancia", "", "redundância", "RAID 1", Tipo::Defesa,
             "Três de defesa: quando um age, os outros enchem metade da recarga.",
             "RAID 1, o disco espelhado: o primeiro acerto de cada prova é desfeito."},
            {Id::Interrupcao, "interrupcao", "", "interrupção", "IRQ", Tipo::Campo,
             "Três de campo: a cada 12 s, o professor para por 1 s, e eles agem juntos.",
             "A vez de cada poder de campo fica 50% mais longa."},
        };
        return catalogo;
    }

    const Descricao& Da(const Id id) {
        for (const Descricao& d : Catalogo()) {
            if (d.id == id) return d;
        }
        return Catalogo().front();
    }

    std::vector<Id> DaMateria(const std::string& codigo) {
        std::vector<Id> daMateria;
        for (const Descricao& d : Catalogo()) {
            // O combo nao e de materia nenhuma, e nao sai em carta (S12).
            if (d.materia == codigo && !Combos::E(d.id)) daMateria.push_back(d.id);
        }
        return daMateria;
    }

    std::optional<Id> DaChave(const std::string& chave) {
        for (const Descricao& d : Catalogo()) {
            if (d.chave == chave) return d.id;
        }
        return std::nullopt;
    }

    std::string NomeDoTipo(const Tipo tipo) {
        switch (tipo) {
            case Tipo::Tiro:      return "TIRO";
            case Tipo::Movimento: return "MOVIMENTO";
            case Tipo::Defesa:    return "DEFESA";
            case Tipo::Campo:     return "CAMPO";
        }
        return "";
    }

    // ---- O caderno ----

    bool Caderno::Tem(const Id id) const {
        return std::find(mItens.begin(), mItens.end(), id) != mItens.end();
    }

    bool Caderno::Aprender(const Id id) {
        if (Tem(id)) return false;
        mItens.push_back(id);
        return true;
    }

    std::string Chaves(const Caderno& caderno) {
        std::string chaves;
        for (const Id id : caderno.Itens()) {
            if (!chaves.empty()) chaves += ",";
            chaves += Da(id).chave;
        }
        return chaves;
    }

    Caderno LerChaves(const std::string& chaves, std::vector<std::string>* desconhecidas) {
        Caderno caderno;
        for (size_t de = 0; de < chaves.size();) {
            const size_t ate = std::min(chaves.find(',', de), chaves.size());
            const std::string chave = chaves.substr(de, ate - de);
            if (const auto id = DaChave(chave)) caderno.Aprender(*id);
            else if (!chave.empty() && desconhecidas) desconhecidas->push_back(chave);
            de = ate + 1;
        }
        return caderno;
    }

    // ---- As cartas ----

    std::vector<Id> Cartas(const Caderno& caderno, const std::string& materia, const std::uint32_t semente) {
        std::vector<Id> faltam;
        for (const Id id : DaMateria(materia)) {
            if (!caderno.Tem(id)) faltam.push_back(id);
        }
        if (static_cast<int>(faltam.size()) <= kCartas) return faltam;

        // O sorteio (D14): kCartas das que faltam, embaralhadas pelo Sorteio do jogo - o mesmo em
        // qualquer maquina -, e de volta na ordem do catalogo.
        std::vector<int> quais(faltam.size());
        for (size_t k = 0; k < quais.size(); ++k) quais[k] = static_cast<int>(k);
        Variacao::Sorteio sorteio(semente);
        sorteio.Embaralhar(quais);
        quais.resize(static_cast<size_t>(kCartas));
        std::sort(quais.begin(), quais.end());
        std::vector<Id> cartas;
        for (const int k : quais) cartas.push_back(faltam[static_cast<size_t>(k)]);
        return cartas;
    }

    // ---- Os combos ----

    bool Combos::E(const Id id) {
        return id == Id::Compilacao || id == Id::Cache || id == Id::Redundancia || id == Id::Interrupcao;
    }

    Id Combos::Do(const Tipo tipo) {
        switch (tipo) {
            case Tipo::Tiro:      return Id::Compilacao;
            case Tipo::Movimento: return Id::Cache;
            case Tipo::Defesa:    return Id::Redundancia;
            case Tipo::Campo:     return Id::Interrupcao;
        }
        return Id::Compilacao;
    }

    int Combos::DaClasse(const Caderno& caderno, const Tipo tipo) {
        return static_cast<int>(std::count_if(caderno.Itens().begin(), caderno.Itens().end(), [tipo](const Id id) {
            return !E(id) && Da(id).tipo == tipo;
        }));
    }

    std::optional<Id> Combos::Fecha(const Caderno& caderno, const Id carta) {
        if (E(carta) || caderno.Tem(carta)) return std::nullopt;
        const Tipo tipo = Da(carta).tipo;
        if (DaClasse(caderno, tipo) + 1 != kParaCombo || caderno.Tem(Do(tipo))) return std::nullopt;
        return Do(tipo);
    }

    std::optional<Id> Combos::Aprender(Caderno& caderno, const Id carta) {
        const std::optional<Id> combo = Fecha(caderno, carta);
        caderno.Aprender(carta);
        if (combo) caderno.Aprender(*combo);
        return combo;
    }

    std::string Combos::Etiqueta(const Caderno& caderno, const Tipo tipo) {
        const int tem = std::min(DaClasse(caderno, tipo), kParaCombo);
        return NomeDoTipo(tipo) + " " + std::to_string(tem) + "/" + std::to_string(kParaCombo);
    }

    std::vector<Tipo> Combos::Possiveis(const std::vector<std::string>& codigos) {
        std::vector<Tipo> possiveis;
        for (const Tipo tipo : {Tipo::Tiro, Tipo::Movimento, Tipo::Defesa, Tipo::Campo}) {
            int oferecem = 0;
            // A ultima prova nao deixa escolha.
            for (size_t k = 0; k + 1 < codigos.size(); ++k) {
                const std::vector<Id> daMateria = DaMateria(codigos[k]);
                const bool oferece = std::any_of(daMateria.begin(), daMateria.end(),
                                                 [tipo](const Id id) { return Da(id).tipo == tipo; });
                if (oferece) ++oferecem;
            }
            if (oferecem >= kParaCombo) possiveis.push_back(tipo);
        }
        return possiveis;
    }

    // ---- O ritmo ----

    Recarga Enchendo(const float de, const float ate, const float t) {
        if (ate <= de) return {false, t >= ate ? 1.0f : 0.0f};
        return {false, std::clamp((t - de) / (ate - de), 0.0f, 1.0f)};
    }

    int Ritmo::Vezes(const float t) const {
        if (t < primeiro || periodo <= 0.0f) return t < primeiro ? 0 : 1;
        return 1 + static_cast<int>(std::floor((t - primeiro) / periodo));
    }

    float Ritmo::Comeco(const int n) const {
        return primeiro + periodo * static_cast<float>(std::max(0, n));
    }

    bool Ritmo::Agindo(const float t) const {
        const int n = Vezes(t);
        return n > 0 && t < Comeco(n - 1) + duracao;
    }

    Recarga Ritmo::EmT(const float t) const {
        const int n = Vezes(t);
        if (n == 0) return Enchendo(0.0f, primeiro, t);
        const float comeco = Comeco(n - 1);
        if (t < comeco + duracao) return {true, std::clamp(1.0f - (t - comeco) / duracao, 0.0f, 1.0f)};
        return Enchendo(comeco + duracao, Comeco(n), t);
    }

    float Ritmo::Pular(const float t) const {
        const int n = Vezes(t);
        // Agindo, ou sem proxima vez (de periodo zero, ele age uma vez so): 't' mesmo.
        if (Agindo(t) || (periodo <= 0.0f && n > 0)) return t;
        // O comeco da vez n, em float, pode cair um tiquinho antes da conta de Vezes: o primeiro tempo
        // em que ela ja conta mais uma.
        float alvo = std::max(t, Comeco(n));
        while (Vezes(alvo) <= n) alvo = std::nextafter(alvo, alvo + 1.0f);
        return alvo;
    }

    float Ritmo::Adiantar(const float t, const float fracao) const {
        if (Agindo(t) || fracao <= 0.0f || (periodo <= 0.0f && Vezes(t) > 0)) return t;
        if (fracao >= 1.0f) return Pular(t);
        const int n = Vezes(t);
        // A espera inteira: ate a primeira vez, ou do fim da anterior ate a proxima.
        const float espera = n == 0 ? primeiro : periodo - duracao;
        const float alvo = t + espera * fracao;
        return alvo >= Comeco(n) ? Pular(t) : alvo;
    }

    void RelogioDoPoder::Andar(const float dt, const bool agindo) {
        // Sem alavanca, a mesma soma do relogio da luta (Campo::Andar).
        if (naEspera == 1.0f && naVez == 1.0f) {
            t += dt;
            return;
        }
        t += agindo ? dt / naVez : dt * naEspera;
    }

    // ---- A arvore de busca ----

    float ArvoreDeBusca::Lado(const int k) {
        return kAlcance * std::pow(0.5f, static_cast<float>(std::max(0, k) + 1));
    }

    bool ArvoreDeBusca::Busca(const int n) {
        return n >= 0 && n % 2 == 0;
    }

    int ArvoreDeBusca::Comparar(const float x, const float alvo) {
        const float d = alvo - x;
        if (std::fabs(d) < kAchou) return 0;
        return d < 0.0f ? -1 : 1;
    }

    Vector2 ArvoreDeBusca::Rumo(const int k, const int sinal) {
        Vector2 v(static_cast<float>(sinal) * Lado(k), -kAlturaDoPasso);
        v.Normalize();
        return v;
    }

    // ---- O overclock ----

    float Overclock::Clock(const float t) {
        const Recarga r = kRitmo.EmT(t);
        if (r.agindo) return kClockMaximo;
        return kClockMinimo + (kClockMaximo - kClockMinimo) * r.cheia;
    }

    // ---- Os agentes ----

    Vector2 Agentes::Lugar(const int k, const float t) {
        const float lado = (k % 2 == 0) ? -1.0f : 1.0f;
        const float fase = static_cast<float>(k) * Math::Pi;
        return Vector2(lado * kAoLado + 4.0f * std::sin(t * 2.1f + fase), -14.0f + 6.0f * std::sin(t * 3.3f + fase));
    }

    float Agentes::Tamanho(const float t, const float duracao) {
        const float nascer = std::clamp(t / kNascer, 0.0f, 1.0f);
        const float sair = std::clamp((duracao - t) / kNascer, 0.0f, 1.0f);
        return std::min(nascer, sair);
    }

    int Agentes::Pensando(const float desde) {
        return std::clamp(static_cast<int>(std::floor(desde / kEntreTiros * 4.0f)), 0, 3);
    }

    // ---- A retropropagacao ----

    bool Retropropagacao::Volta(const float t, const float ultimo) {
        return ultimo < 0.0f || t - ultimo >= kRecarga;
    }

    Recarga Retropropagacao::EmT(const float t, const float ultimo) {
        if (ultimo < 0.0f) return {false, 1.0f};
        const float desde = t - ultimo;
        if (desde < kVidaDoFio) return {true, std::clamp(1.0f - desde / kVidaDoFio, 0.0f, 1.0f)};
        return Enchendo(ultimo + kVidaDoFio, ultimo + kRecarga, t);
    }

    // ---- O gradiente descendente ----

    float Gradiente::Relevo(const Vector2 onde, const std::vector<Vector2>& tiros) {
        float relevo = 0.0f;
        for (const Vector2& tiro : tiros) {
            const float d = (onde - tiro).Length();
            if (d >= kAlcance) continue;
            const float u = 1.0f - d / kAlcance;
            relevo += u * u;
        }
        return relevo;
    }

    Vector2 Gradiente::Declive(const Vector2 onde, const std::vector<Vector2>& tiros) {
        // Cada tiro perto empurra para longe dele, com a derivada do morro dele, 2 (1 - d / R) / R -
        // aqui vezes R / 2, para o tamanho ser a inclinacao.
        Vector2 declive(0.0f, 0.0f);
        for (const Vector2& tiro : tiros) {
            const Vector2 longe = onde - tiro;
            const float d = longe.Length();
            if (d >= kAlcance || d < 0.001f) continue;
            declive += longe * ((1.0f - d / kAlcance) / d);
        }
        return declive;
    }

    Vector2 Gradiente::Descida(const Vector2 onde, const std::vector<Vector2>& tiros) {
        Vector2 descida = Declive(onde, tiros);
        // Equilibrados em volta (ou nenhum), nao ha para onde descer.
        if (descida.LengthSq() < 1e-6f) return Vector2(0.0f, 0.0f);
        descida.Normalize();
        return descida;
    }

    float Gradiente::Inclinacao(const Vector2 onde, const std::vector<Vector2>& tiros) {
        return std::min(1.0f, Declive(onde, tiros).Length());
    }

    Vector2 Gradiente::Escorregao(const Vector2 onde, const std::vector<Vector2>& tiros) {
        return Descida(onde, tiros) * (kEscorregao * Inclinacao(onde, tiros));
    }

    // ---- Os guardrails ----

    bool Guardrails::Encosta(const Vector2 centro, const Vector2 onde, const float raio) {
        const float alcance = kRaio + std::max(0.0f, raio);
        return (onde - centro).LengthSq() <= alcance * alcance;
    }

    int Guardrails::Trecho(const Vector2 centro, const Vector2 onde) {
        float a = std::atan2(onde.y - centro.y, onde.x - centro.x);
        if (a < 0.0f) a += Math::TwoPi;
        const int k = static_cast<int>(std::floor(a / (Math::TwoPi / static_cast<float>(kTrechos))));
        return std::clamp(k, 0, kTrechos - 1);
    }

    // ---- A alucinacao ----

    bool Alucinacao::Falso(const int n) {
        return n >= 0 && n % 3 == 0;
    }

    float Alucinacao::Desdobrado(const float t) {
        return std::clamp(t / kDesdobrar, 0.0f, 1.0f);
    }

    // ---- O SELECT ----

    bool Select::Consulta(const int n) {
        return n >= 0 && n % (kCasas + 1) == kCasas;
    }

    int Select::Cheias(const int n) {
        return n <= 0 ? 0 : n % (kCasas + 1);
    }

    bool Select::NaColuna(const float xAluno, const float x, const float raio) {
        return std::fabs(x - xAluno) <= kMeiaColuna + std::max(0.0f, raio);
    }

    // ---- O indice ----

    float Indice::Folha(const float x) {
        return std::floor(x / kEntreFolhas) * kEntreFolhas;
    }

    // ---- O ROLLBACK ----

    float Rollback::Resta(const float t) {
        const Recarga r = kRitmo.EmT(t);
        return r.agindo ? r.cheia : 0.0f;
    }

    // ---- O DISTINCT ----

    std::vector<Distinct::Par> Distinct::Repetidos(const std::vector<Vector2>& tiros) {
        std::vector<Par> repetidos;
        std::vector<std::size_t> ficam;
        for (std::size_t i = 0; i < tiros.size(); ++i) {
            const auto igual = std::find_if(ficam.begin(), ficam.end(), [&](const std::size_t f) {
                return (tiros[f] - tiros[i]).LengthSq() < kPerto * kPerto;
            });
            if (igual == ficam.end()) ficam.push_back(i);
            else repetidos.push_back({*igual, i});
        }
        return repetidos;
    }

    // ---- O LIMIT ----

    int Limit::Passam(const int jaNoCampo, const int nascendo) {
        return std::clamp(kLimite - std::max(0, jaNoCampo), 0, std::max(0, nascendo));
    }

    // ---- A fila circular ----

    std::optional<float> FilaCircular::Volta(const float x, const float vx, const float minimo, const float maximo) {
        if (maximo <= minimo) return std::nullopt;
        if (x <= minimo + kEncostado && vx < -kAndando) return maximo;
        if (x >= maximo - kEncostado && vx > kAndando) return minimo;
        return std::nullopt;
    }

    // ---- A lista encadeada ----

    Vector2 Lista::Lugar(const int k, const int n) {
        const float meio = static_cast<float>(std::max(1, n) - 1) / 2.0f;
        const float a = -Math::Pi / 2.0f + kEntreNos * (static_cast<float>(k) - meio);
        return Vector2(std::cos(a), std::sin(a)) * kRaio;
    }

    bool Lista::Encosta(const Vector2 no, const Vector2 onde, const float raio) {
        const float alcance = kRaioDoNo + std::max(0.0f, raio);
        return (onde - no).LengthSq() <= alcance * alcance;
    }

    // ---- A heap ----

    std::vector<std::size_t> Heap::Montar(const Vector2 aluno, const std::vector<Vector2>& tiros) {
        std::vector<std::pair<float, std::size_t>> perto;
        for (std::size_t i = 0; i < tiros.size(); ++i) {
            const float d = (tiros[i] - aluno).LengthSq();
            if (d <= kAlcance * kAlcance) perto.emplace_back(d, i);
        }
        std::sort(perto.begin(), perto.end());
        if (perto.size() > static_cast<std::size_t>(kNaHeap)) perto.resize(static_cast<std::size_t>(kNaHeap));
        std::vector<std::size_t> heap;
        heap.reserve(perto.size());
        for (const auto& [d, i] : perto) heap.push_back(i);
        return heap;
    }

    int Heap::Pai(const int k) {
        return k <= 0 ? -1 : (k - 1) / 2;
    }

    // ---- A pilha ----

    bool Pilha::Devolve(const int pilha, const float desde) {
        return pilha >= kMaior || (pilha > 0 && desde >= kPop);
    }

    // ---- O pipeline ----

    const char* Pipeline::Estagio(const int k) {
        static const char* const kNomes[kEstagios] = {"IF", "ID", "EX", "MEM", "WB"};
        return (k >= 0 && k < kEstagios) ? kNomes[k] : "";
    }

    int Pipeline::Encher(const int estagios) {
        return std::clamp(estagios + 1, 0, kEstagios);
    }

    bool Pipeline::Duvida(Estado& e) {
        e.semDuvida = 0.0f;
        e.estagios = Encher(e.estagios);
        if (e.estagios < kEstagios) return false;
        return ++e.cheias % kCadaQuantas == 0;
    }

    void Pipeline::SemDuvida(Estado& e, const float dt) {
        if (e.estagios <= 0) return;
        e.semDuvida += dt;
        if (e.semDuvida < kBolha) return;
        --e.estagios;
        e.semDuvida = 0.0f;
        e.cheias = 0;
    }

    bool Pipeline::Hazard(Estado& e) {
        const bool havia = e.estagios > 0;
        e = Estado{};
        return havia;
    }

    // ---- A predicao de desvio ----

    bool Predicao::Preve(const int n) {
        return n >= 0 && n % 4 == 3;
    }

    Vector2 Predicao::Encontro(const Vector2 de, const Vector2 alvo, const Vector2 velocidade, const float rapidez) {
        // |alvo + v t - de| = rapidez t: a t^2 + b t + c = 0, com o menor t positivo.
        const Vector2 r = alvo - de;
        const float a = velocidade.LengthSq() - rapidez * rapidez;
        const float b = 2.0f * Vector2::Dot(r, velocidade);
        const float c = r.LengthSq();
        float t = -1.0f;
        if (std::fabs(a) < 1e-6f) {
            if (std::fabs(b) > 1e-6f) t = -c / b;
        } else {
            const float delta = b * b - 4.0f * a * c;
            if (delta >= 0.0f) {
                const float raiz = std::sqrt(delta);
                const float t1 = (-b - raiz) / (2.0f * a);
                const float t2 = (-b + raiz) / (2.0f * a);
                const float menor = std::min(t1, t2);
                const float maior = std::max(t1, t2);
                t = menor > 0.0f ? menor : maior;
            }
        }
        if (t <= 0.0f) return alvo;
        return alvo + velocidade * t;
    }

    Vector2 Predicao::Media(const Vector2 media, const Vector2 passo, const float dt) {
        if (dt <= 0.0f) return media;
        if (passo.LengthSq() > kSalto * kSalto) return Vector2::Zero;
        const float peso = std::min(1.0f, dt / kMedia);
        return media + (passo * (1.0f / dt) - media) * peso;
    }

    // ---- O ECC ----

    bool Ecc::Armado(const float t, const float ultima) {
        return t >= (ultima < 0.0f ? kPrimeiro : ultima + kRecarga);
    }

    Recarga Ecc::EmT(const float t, const float ultima) {
        if (ultima >= 0.0f && t - ultima < kCorrigindo) return {true, std::clamp(1.0f - (t - ultima) / kCorrigindo, 0.0f, 1.0f)};
        if (Armado(t, ultima)) return {false, 1.0f};
        return ultima < 0.0f ? Enchendo(0.0f, kPrimeiro, t) : Enchendo(ultima + kCorrigindo, ultima + kRecarga, t);
    }

    // ---- A INF 331 ----

    int Turing::Cabeca(const int passo) {
        const int p = ((passo % kPassosPorVolta) + kPassosPorVolta) % kPassosPorVolta;
        return p < kCasas ? p : kPassosPorVolta - p;
    }

    int Turing::Uns(const int volta) {
        return 1 + ((volta % kCasas) + kCasas) % kCasas;
    }

    bool Turing::Um(const int casa, const int uns) {
        if (casa < 0 || casa >= kCasas) return false;
        // Do meio para as pontas, a esquerda antes: a posicao de cada casa nessa ordem.
        const float meio = static_cast<float>(kCasas - 1) / 2.0f;
        const auto anel = static_cast<int>(std::fabs(static_cast<float>(casa) - meio));
        const int ordem = 2 * anel + (static_cast<float>(casa) > meio ? 1 : 0);
        return ordem < uns;
    }

    int Turing::Estado(const int passo) {
        return (std::max(0, passo) / kPassosPorVolta) % kCasas;
    }

    int Kleene::Direcao(const Vector2 velocidade) {
        if (velocidade.LengthSq() < kParado * kParado) return 0;
        const float angulo = std::atan2(velocidade.y, velocidade.x);
        const auto setor = static_cast<int>(std::lround(angulo / (Math::Pi / 4.0f)));
        return ((setor % 8) + 8) % 8 + 1;
    }

    Kleene::Palavra Kleene::Ler(Palavra palavra, const int direcao, const float dt) {
        if (direcao != palavra.direcao) {
            palavra.fora += dt;
            // Sem palavra, ou fora do lado dela por kTolerancia: comeca outra, do lado novo.
            if (palavra.direcao == 0 || palavra.fora >= kTolerancia) return Palavra{direcao, 0, 0.0f, 0.0f};
        } else {
            if (direcao == 0) return palavra;
            palavra.fora = 0.0f;
        }
        palavra.tempo += dt;
        while (palavra.tempo >= kLetra) {
            palavra.tempo -= kLetra;
            palavra.letras = std::min(kMaximo, palavra.letras + 1);
        }
        return palavra;
    }

    bool Kleene::Arranca(const Palavra& palavra) {
        return palavra.letras >= kParaArrancar;
    }

    Vector2 NaoDeterminismo::Espelho(const Vector2 aluno, const float esquerda, const float direita) {
        return Vector2(esquerda + direita - aluno.x, aluno.y);
    }

    std::vector<std::size_t> Rejeita::Lidos(const Vector2 aluno, const std::vector<Vector2>& tiros) {
        std::vector<std::size_t> lidos;
        for (std::size_t k = 0; k < tiros.size(); ++k) {
            if ((tiros[k] - aluno).LengthSq() <= kAlcance * kAlcance) lidos.push_back(k);
        }
        std::stable_sort(lidos.begin(), lidos.end(), [&](const std::size_t a, const std::size_t b) {
            return (tiros[a] - aluno).LengthSq() < (tiros[b] - aluno).LengthSq();
        });
        if (lidos.size() > static_cast<std::size_t>(kMaximo)) lidos.resize(static_cast<std::size_t>(kMaximo));
        return lidos;
    }

    // ---- A INF 332 ----

    bool Divisao::SeDivide(const int n) { return n >= 0 && n % kCadaQuantas == kCadaQuantas - 1; }

    std::pair<Vector2, Vector2> Divisao::Filhas(const Vector2 rumo) {
        const float c = std::cos(kAbertura);
        const float s = std::sin(kAbertura);
        return {Vector2(rumo.x * c - rumo.y * s, rumo.x * s + rumo.y * c),
                Vector2(rumo.x * c + rumo.y * s, -rumo.x * s + rumo.y * c)};
    }

    bool Guloso::Gulosa(const int n) { return n >= 0 && n % kCadaQuantas == kCadaQuantas - 1; }

    int Guloso::Alvo(const Vector2 duvida, const std::vector<Vector2>& derrubaveis) {
        int melhor = -1;
        float perto = kVista * kVista;
        for (std::size_t k = 0; k < derrubaveis.size(); ++k) {
            const float d = (derrubaveis[k] - duvida).LengthSq();
            if (d <= perto) {
                perto = d;
                melhor = static_cast<int>(k);
            }
        }
        return melhor;
    }

    bool Impulso::PodeRenovar(const bool impulsionado, const float fatorValendo, const float meu, const bool dele) {
        return !impulsionado || (dele && fatorValendo == meu);
    }

    Amortizada::Conta Amortizada::Passar(Conta c, const bool andando, const float dt) {
        if (andando) {
            if (c.gastando <= 0.0f && c.moedas > 0) {
                --c.moedas;
                c.gastando = kPorMoeda;
            }
            c.gastando = std::max(0.0f, c.gastando - dt);
            return c;
        }
        c.juntando += dt;
        while (c.juntando >= kJuntar) {
            c.juntando -= kJuntar;
            if (c.moedas < kMoedas) ++c.moedas;
        }
        if (c.moedas >= kMoedas) c.juntando = 0.0f;
        return c;
    }

    bool Amortizada::Corre(const Conta& c) { return c.gastando > 0.0f; }

    NRainhas::Tabuleiro NRainhas::Solucao(const int vez) {
        return vez % 2 == 0 ? Tabuleiro{1, 3, 0, 2} : Tabuleiro{2, 0, 3, 1};
    }

    bool NRainhas::SeAtacam(const Tabuleiro& t) {
        for (int a = 0; a < kN; ++a) {
            for (int b = a + 1; b < kN; ++b) {
                const int ca = t[static_cast<std::size_t>(a)];
                const int cb = t[static_cast<std::size_t>(b)];
                if (ca == cb || std::abs(ca - cb) == b - a) return true;
            }
        }
        return false;
    }

    bool NRainhas::NaMira(const Tabuleiro& t, const Vector2 p, const float folga) {
        const float lado = static_cast<float>(kN) * kCasa;
        if (p.x < 0.0f || p.y < 0.0f || p.x > lado || p.y > lado) return false;
        const float diagonal = folga * 1.41421356f;
        for (int linha = 0; linha < kN; ++linha) {
            const float qx = (static_cast<float>(t[static_cast<std::size_t>(linha)]) + 0.5f) * kCasa;
            const float qy = (static_cast<float>(linha) + 0.5f) * kCasa;
            const float dx = p.x - qx;
            const float dy = p.y - qy;
            if (std::fabs(dx) <= folga || std::fabs(dy) <= folga) return true;
            if (std::fabs(dx - dy) <= diagonal || std::fabs(dx + dy) <= diagonal) return true;
        }
        return false;
    }

    float Particao::Desliza(const float x, const float acima, const float pivo, const float dt) {
        if (acima < 0.0f || acima > kFaixa) return x;
        const float d = x - pivo;
        if (std::fabs(d) >= kCorredor) return x;
        if (d > 0.0f) return std::min(x + kDesliza * dt, pivo + kCorredor);
        return std::max(x - kDesliza * dt, pivo - kCorredor);
    }

    // ---- A INF 321 ----

    bool Css::Estiliza(const int n) { return n >= 0 && n % kCadaQuantas == kCadaQuantas - 1; }

    Css::Media Css::DoMomento(const bool andando, const bool foco) {
        if (foco) return Media::Foco;
        return andando ? Media::Andando : Media::Parado;
    }

    const char* Css::Regra(const Media m) {
        switch (m) {
            case Media::Parado:  return "{ display: grid }";
            case Media::Andando: return "{ transform: rotate }";
            case Media::Foco:    return "{ width: 200% }";
        }
        return "";
    }

    Vector2 Css::NaVolta(const float t) {
        const float u = std::clamp(t / kVolta, 0.0f, 1.0f);
        const float a = -Math::Pi / 2.0f + Math::TwoPi * u;
        return Vector2(std::cos(a), std::sin(a)) * kGiro;
    }

    bool Promise::Promete(const int n) { return n >= 0 && n % kCadaQuantas == kCadaQuantas - 1; }

    Promise::Fase Promise::EmQue(const float idade) {
        if (idade < kVoo) return Fase::Voando;
        return idade < kVoo + kPendente ? Fase::Pendente : Fase::Resolvida;
    }

    bool Transition::MeiaVolta(const int antes, const int agora) {
        if (antes <= 0 || agora <= 0) return false;
        const int d = ((agora - antes) % 8 + 8) % 8;
        return d >= 3 && d <= 5;
    }

    Vector2 Redirecionado::Volta(const Vector2 v) {
        const float rapidez = v.Length();
        if (rapidez < 1.0f) return Vector2(0.0f, -kParado);
        Vector2 rumo(-v.x / rapidez, -std::fabs(v.y) / rapidez);
        // Pelo menos 30 graus para cima: o seno de 30 e 0,5.
        if (rumo.y > -0.5f) {
            const float lado = rumo.x < 0.0f ? -1.0f : 1.0f;
            rumo = Vector2(lado * 0.8660254f, -0.5f);
        }
        return rumo * rapidez;
    }

    // ---- Os combos em campo ----

    int Compilacao::Vale(const Caderno& caderno) {
        return std::max(Combos::kParaCombo, Combos::DaClasse(caderno, Tipo::Tiro));
    }

    int Cache::MaisLivre(const std::vector<Vector2>& lugares, const std::vector<Vector2>& tiros) {
        int melhor = -1;
        int menos = 0;
        for (size_t k = 0; k < lugares.size(); ++k) {
            const int perto = static_cast<int>(std::count_if(tiros.begin(), tiros.end(), [&](const Vector2& p) {
                return (p - lugares[k]).LengthSq() < kVizinhanca * kVizinhanca;
            }));
            // No empate, o mais novo: os lugares vem do mais velho ao mais novo.
            if (melhor < 0 || perto <= menos) {
                melhor = static_cast<int>(k);
                menos = perto;
            }
        }
        return melhor;
    }

    int Cache::Destino(const std::vector<Vector2>& lugares, const Vector2 aqui, const std::vector<Vector2>& tiros) {
        std::vector<Vector2> longe;
        std::vector<int> qual;
        for (size_t k = 0; k < lugares.size(); ++k) {
            if ((lugares[k] - aqui).LengthSq() < kLonge * kLonge) continue;
            longe.push_back(lugares[k]);
            qual.push_back(static_cast<int>(k));
        }
        const int livre = MaisLivre(longe, tiros);
        return livre < 0 ? -1 : qual[static_cast<size_t>(livre)];
    }

    bool Cache::Armado(const float t, const float ultimo) {
        return t >= (ultimo < 0.0f ? kPrimeiro : ultimo + kRecarga);
    }

    Recarga Cache::EmT(const float t, const float ultimo) {
        if (Armado(t, ultimo)) return {false, 1.0f};
        return ultimo < 0.0f ? Enchendo(0.0f, kPrimeiro, t) : Enchendo(ultimo, ultimo + kRecarga, t);
    }

    // ---- A previa ----

    namespace {
        /// Quanto de [a, b] o tempo 't' ja andou, de 0 a 1.
        float Fase(const float t, const float a, const float b) {
            return std::clamp((t - a) / (b - a), 0.0f, 1.0f);
        }

        void Tracar(Quadro& q, const Marca cor, const float x0, const float y0, const float x1, const float y1) {
            q.tracos.push_back({cor, x0, y0, x1, y1});
        }

        void Circulo(Quadro& q, const Marca cor, const float cx, const float cy, const float raio, const int lados = 12) {
            for (int k = 0; k < lados; ++k) {
                const float a0 = Math::TwoPi * static_cast<float>(k) / static_cast<float>(lados);
                const float a1 = Math::TwoPi * static_cast<float>(k + 1) / static_cast<float>(lados);
                Tracar(q, cor, cx + raio * std::cos(a0), cy + raio * std::sin(a0), cx + raio * std::cos(a1),
                       cy + raio * std::sin(a1));
            }
        }

        /// A onda quadrada de 'x0' a 'x1' em volta de 'y': 'ciclos' ciclos, com 'altura' de pico a pico.
        void OndaQuadrada(Quadro& q, const float x0, const float x1, const float y, const float ciclos,
                          const float altura) {
            const int meios = std::max(1, static_cast<int>(std::lround(ciclos * 2.0f)));
            const float passo = (x1 - x0) / static_cast<float>(meios);
            float yAgora = y - altura / 2.0f;
            for (int k = 0; k < meios; ++k) {
                const float xa = x0 + passo * static_cast<float>(k);
                Tracar(q, Marca::Efeito, xa, yAgora, xa + passo, yAgora);
                if (k + 1 < meios) {
                    const float yDepois = (yAgora < y) ? y + altura / 2.0f : y - altura / 2.0f;
                    Tracar(q, Marca::Efeito, xa + passo, yAgora, xa + passo, yDepois);
                    yAgora = yDepois;
                }
            }
        }

        /// O no da arvore: o circulo e o '<' ou '>' dentro dele, em tracos.
        void No(Quadro& q, const float x, const float y, const int sinal) {
            Circulo(q, Marca::Efeito, x, y, 0.022f, 10);
            if (sinal == 0) {
                Tracar(q, Marca::Efeito, x - 0.01f, y - 0.005f, x + 0.01f, y - 0.005f);
                Tracar(q, Marca::Efeito, x - 0.01f, y + 0.005f, x + 0.01f, y + 0.005f);
                return;
            }
            const float s = static_cast<float>(sinal);
            Tracar(q, Marca::Efeito, x - 0.008f * s, y - 0.01f, x + 0.008f * s, y);
            Tracar(q, Marca::Efeito, x + 0.008f * s, y, x - 0.008f * s, y + 0.01f);
        }

        /// O caminho da busca numa previa: os nos (x, y e o lado escolhido), do aluno ao professor.
        struct NoDaBusca {
            float x = 0.0f;
            float y = 0.0f;
            int sinal = 0;
        };
        std::vector<NoDaBusca> CaminhoDaBusca(const float x0, const float y0, const float alvo) {
            // O campo da previa tem 1 de largura; o de verdade, uns 1000 px.
            constexpr float kEscala = 1.0f / 1000.0f;
            std::vector<NoDaBusca> nos;
            float x = x0;
            float y = y0;
            for (int k = 0; k < ArvoreDeBusca::kPassos; ++k) {
                const int sinal = ArvoreDeBusca::Comparar(x / kEscala, alvo / kEscala);
                nos.push_back({x, y, sinal});
                x += static_cast<float>(sinal) * ArvoreDeBusca::Lado(k) * kEscala;
                y -= ArvoreDeBusca::kAlturaDoPasso * kEscala * 1.4f;
            }
            nos.push_back({x, y, 0});
            return nos;
        }

        /// A posicao em 'u' (0 a 1) de um caminho de pontos, pelo comprimento.
        std::pair<float, float> NoCaminho(const std::vector<NoDaBusca>& nos, const float u, size_t& ultimo) {
            float total = 0.0f;
            for (size_t i = 1; i < nos.size(); ++i) total += std::hypot(nos[i].x - nos[i - 1].x, nos[i].y - nos[i - 1].y);
            float falta = std::clamp(u, 0.0f, 1.0f) * total;
            for (size_t i = 1; i < nos.size(); ++i) {
                const float trecho = std::hypot(nos[i].x - nos[i - 1].x, nos[i].y - nos[i - 1].y);
                if (falta <= trecho || i + 1 == nos.size()) {
                    const float f = trecho > 0.0f ? std::min(1.0f, falta / trecho) : 1.0f;
                    ultimo = i - 1;
                    return {nos[i - 1].x + (nos[i].x - nos[i - 1].x) * f, nos[i - 1].y + (nos[i].y - nos[i - 1].y) * f};
                }
                falta -= trecho;
            }
            ultimo = nos.size() - 1;
            return {nos.back().x, nos.back().y};
        }

        Quadro PreviaDaArvore(const float t) {
            Quadro q;
            constexpr float kProfessor = 0.7f;
            q.pontos.push_back({Marca::Professor, kProfessor, 0.14f});
            constexpr float kAlunoX = 0.42f;
            constexpr float kAlunoY = 0.88f;
            q.pontos.push_back({Marca::Aluno, kAlunoX, kAlunoY});

            const std::vector<NoDaBusca> caminho = CaminhoDaBusca(kAlunoX, kAlunoY - 0.04f, kProfessor);
            constexpr float kVoo = 0.75f;   // s do aluno ao professor
            for (int n = 0; n < 4; ++n) {
                const float desde = 0.15f + 0.7f * static_cast<float>(n);
                const float u = (t - desde) / kVoo;
                if (u < 0.0f) continue;
                if (!ArvoreDeBusca::Busca(n)) {
                    // A que nao busca sobe reto, como sempre.
                    const float y = kAlunoY - 0.04f - u * 0.8f;
                    if (y > 0.04f) q.pontos.push_back({Marca::Duvida, kAlunoX, y});
                    continue;
                }
                // O galho fica meio segundo depois que ela chega, e some.
                if (u > 1.0f + ArvoreDeBusca::kVidaDoGalho / kVoo) continue;
                size_t ultimo = 0;
                const auto [x, y] = NoCaminho(caminho, u, ultimo);
                for (size_t i = 0; i <= ultimo && i < caminho.size(); ++i) {
                    No(q, caminho[i].x, caminho[i].y, caminho[i].sinal);
                    const float x1 = (i < ultimo) ? caminho[i + 1].x : x;
                    const float y1 = (i < ultimo) ? caminho[i + 1].y : y;
                    Tracar(q, Marca::Efeito, caminho[i].x, caminho[i].y, x1, y1);
                }
                if (u <= 1.0f) q.pontos.push_back({Marca::Duvida, x, y});
            }
            q.legenda = t < 0.9f ? "a Dúvida compara < ou > e vira" : "uma em cada duas busca o professor";
            return q;
        }

        Quadro PreviaDoOverclock(const float t) {
            Quadro q;
            q.pontos.push_back({Marca::Professor, 0.5f, 0.14f});
            constexpr float kDe = 0.28f;
            constexpr float kAte = 0.74f;
            constexpr float kY = 0.78f;
            // Os 8 s da subida e o 1,5 s do arranque, apertados no ciclo da previa.
            constexpr float kCarga = 1.6f;
            constexpr float kFimDoArranque = 2.4f;

            const float u = Fase(t, kCarga, kFimDoArranque);
            const float x = kDe + (kAte - kDe) * (1.0f - (1.0f - u) * (1.0f - u));
            // Na subida o aluno anda devagar no lugar; no arranque, dispara para o outro lado.
            const float xAgora = t < kCarga ? kDe + 0.02f * std::sin(t * 4.0f) : x;

            // A coluna de tiros cai onde o aluno estava: o arranque sai dela.
            for (int k = 0; k < 3; ++k) {
                const float y = 0.2f + (t - 0.9f - 0.2f * static_cast<float>(k)) * 0.55f;
                if (y > 0.2f && y < 0.98f) q.pontos.push_back({Marca::TiroDoProfessor, kDe, y});
            }

            if (t < kCarga) {
                // A onda quadrada embaixo dele acelera com o clock, e o mostrador diz quanto.
                const float clock = Overclock::kClockMinimo +
                                    (Overclock::kClockMaximo - Overclock::kClockMinimo) * (t / kCarga);
                OndaQuadrada(q, xAgora - 0.1f, xAgora + 0.1f, kY + 0.1f, clock / 2.0f, 0.035f);
                q.rotulos.push_back({std::to_string(static_cast<int>(std::floor(clock))) + " GHz", xAgora + 0.2f, kY + 0.1f});
                q.legenda = "o clock sobe sozinho, até 8 GHz";
            } else if (t < kFimDoArranque) {
                // O arranque: o rastro e a propria onda, e o ar treme em cima dele.
                if (x - kDe > 0.02f) OndaQuadrada(q, kDe, x, kY, (x - kDe) * 18.0f, 0.03f);
                for (int k = -1; k <= 1; ++k) {
                    const float bx = x + 0.025f * static_cast<float>(k);
                    const float onda = 0.006f * std::sin(t * 30.0f + static_cast<float>(k));
                    Tracar(q, Marca::Efeito, bx + onda, kY - 0.05f, bx - onda, kY - 0.09f);
                }
                q.rotulos.push_back({"8 GHz", x, kY + 0.12f});
                q.legenda = "em 8 GHz, arranca e solta Dúvidas";
            } else {
                OndaQuadrada(q, kAte - 0.1f, kAte + 0.1f, kY + 0.1f, 0.5f, 0.035f);
                q.rotulos.push_back({"1 GHz", kAte, kY + 0.17f});
                q.legenda = "e volta a 1 GHz";
            }
            // Uma Duvida em cada borda do arranque: as que ja sairam do rastro sobem.
            for (int b = 1; b <= 5; ++b) {
                const float ub = static_cast<float>(b) / 6.0f;
                const float tb = kCarga + (1.0f - std::sqrt(1.0f - ub)) * (kFimDoArranque - kCarga);
                if (t < tb) continue;
                const float y = kY - (t - tb) * 1.6f;
                if (y > 0.05f) q.pontos.push_back({Marca::Duvida, kDe + (kAte - kDe) * ub, y});
            }
            q.pontos.push_back({Marca::Aluno, xAgora, kY});
            return q;
        }

        Quadro PreviaDosAgentes(const float t) {
            Quadro q;
            constexpr float kProfX = 0.64f;
            constexpr float kProfY = 0.14f;
            q.pontos.push_back({Marca::Professor, kProfX, kProfY});
            constexpr float kAlunoX = 0.44f;
            constexpr float kAlunoY = 0.82f;
            q.pontos.push_back({Marca::Aluno, kAlunoX, kAlunoY});

            // A vez dos agentes, apertada no ciclo: nascem, voam com ele, atiram e somem.
            constexpr float kNascem = 0.35f;
            constexpr float kSomem = 2.85f;
            constexpr float kEntreTiros = 0.36f;
            constexpr float kVoo = 0.5f;
            const float vida = t - kNascem;
            const float tamanho = Agentes::Tamanho(vida, kSomem - kNascem);
            for (int k = 0; k < Agentes::kQuantos; ++k) {
                const float lado = (k == 0) ? -1.0f : 1.0f;
                const float ax = kAlunoX + lado * 0.13f + 0.008f * std::sin(t * 2.1f + static_cast<float>(k) * 3.1f);
                const float ay = kAlunoY - 0.05f + 0.012f * std::sin(t * 3.3f + static_cast<float>(k) * 3.1f);
                if (vida >= 0.0f && t < kSomem) {
                    // O agente: o losango do token, crescendo ao nascer e encolhendo ao sair, e o fio
                    // fino ate o professor.
                    Circulo(q, Marca::Efeito, ax, ay, 0.03f * tamanho, 8);
                    q.pontos.push_back({Marca::Efeito, ax, ay});
                    Tracar(q, Marca::Apagado, ax, ay, kProfX, kProfY + 0.04f);
                    // Pensa (...) e atira.
                    const float desde = std::fmod(vida + 0.13f * static_cast<float>(k), kEntreTiros);
                    const int pontos = std::clamp(static_cast<int>(desde / kEntreTiros * 4.0f), 0, 3);
                    if (pontos > 0) q.rotulos.push_back({std::string(static_cast<size_t>(pontos), '.'), ax, ay - 0.07f});
                }
                // As Duvidas de cada um, voando ate o professor.
                for (int n = 0; n < 8; ++n) {
                    const float sai = kNascem + kEntreTiros * static_cast<float>(n + 1) - 0.13f * static_cast<float>(k);
                    if (sai >= kSomem || t < sai) continue;
                    const float u = (t - sai) / kVoo;
                    if (u >= 1.0f) continue;
                    q.pontos.push_back({Marca::Duvida, ax + (kProfX - ax) * u, ay + (kProfY + 0.04f - ay) * u});
                }
            }
            q.legenda = t < kNascem ? "a cada 12 s, dois agentes nascem"
                        : t < 1.3f  ? "eles voam com você por 6 s"
                        : t < kSomem ? "cada um mira no professor e atira"
                                     : "e voltam daqui a 12 s";
            return q;
        }

        Quadro PreviaDaRetropropagacao(const float t) {
            Quadro q;
            constexpr float kProfX = 0.66f;
            constexpr float kProfY = 0.14f;
            q.pontos.push_back({Marca::Professor, kProfX, kProfY});
            constexpr float kAlunoX = 0.38f;
            constexpr float kAlunoY = 0.8f;

            // O tiro do professor desce ate o aluno, e acerta.
            constexpr float kAcerto = 0.85f;
            const float vindo = Fase(t, 0.15f, kAcerto);
            if (vindo > 0.0f && t < kAcerto) {
                q.pontos.push_back({Marca::TiroDoProfessor, kProfX + (kAlunoX - kProfX) * vindo,
                                    kProfY + 0.06f + (kAlunoY - 0.05f - kProfY - 0.06f) * vindo});
            }

            // O erro volta pelo fio tracejado, que corre para o professor e some (os 0,6 s, esticados).
            const float idade = t - kAcerto;
            const float x0 = kAlunoX;
            const float y0 = kAlunoY - 0.05f;
            const float dx = kProfX - x0;
            const float dy = kProfY + 0.05f - y0;
            constexpr float kFio = 1.2f;
            if (idade >= 0.0f && idade < 0.25f) Circulo(q, Marca::TiroDoProfessor, kAlunoX, kAlunoY, 0.05f + 0.1f * idade, 10);
            if (idade >= 0.0f && idade < kFio) {
                const Marca cor = idade < kFio * 0.65f ? Marca::Efeito : Marca::Apagado;
                constexpr float kTraco = 0.05f;
                constexpr float kVao = 0.035f;
                const float comprimento = std::hypot(dx, dy);
                const float correu = std::fmod(idade * 0.12f, kTraco + kVao);
                for (float s = correu - kTraco; s < comprimento; s += kTraco + kVao) {
                    const float a = std::max(0.0f, s) / comprimento;
                    const float b = std::min(comprimento, s + kTraco) / comprimento;
                    if (b > a) Tracar(q, cor, x0 + dx * a, y0 + dy * a, x0 + dx * b, y0 + dy * b);
                }
                if (idade < 0.8f) q.rotulos.push_back({"backward()", kAlunoX - 0.12f, kAlunoY - 0.17f});
            }
            // As tres Duvidas sobem pelo fio, uma depois da outra, e o professor sente cada uma.
            constexpr float kEntre = 0.18f;
            constexpr float kSubida = 0.55f;
            for (int n = 0; n < Retropropagacao::kDuvidas; ++n) {
                const float u = (idade - kEntre * static_cast<float>(n)) / kSubida;
                if (u >= 0.0f && u < 1.0f) q.pontos.push_back({Marca::Duvida, x0 + dx * u, y0 + dy * u});
                const float chegou = idade - kEntre * static_cast<float>(n) - kSubida;
                if (chegou >= 0.0f && chegou < 0.2f) Circulo(q, Marca::Efeito, kProfX, kProfY, 0.05f + 0.15f * chegou, 10);
            }
            q.pontos.push_back({Marca::Aluno, kAlunoX, kAlunoY});
            q.legenda = t < kAcerto ? "o professor acerta você"
                        : t < 2.3f  ? "o erro volta: três Dúvidas nele"
                                    : "uma vez a cada 1,5 s, no máximo";
            return q;
        }

        Quadro PreviaDoGradiente(const float t) {
            Quadro q;
            q.pontos.push_back({Marca::Professor, 0.5f, 0.14f});
            // A previa e um pedaco do campo de perto: 1 de largura sao 500 px, e a altura vai na
            // proporcao do quadro da carta (kTelaX x kTelaY px de tela).
            constexpr float kTelaX = 244.0f;
            constexpr float kTelaY = 176.0f;
            constexpr float kPxX = 500.0f;
            constexpr float kPxY = kPxX * kTelaY / kTelaX;

            // A vez, apertada no ciclo: o relevo aparece, e o aluno escorrega ate sair dele.
            constexpr float kComeca = 0.35f;
            constexpr float kDesce = 1.1f;
            constexpr float kParou = 2.0f;
            constexpr float kDe = 0.62f;
            constexpr float kAte = 0.38f;
            constexpr float kAlunoY = 0.8f;
            const auto ondeEsta = [&](const float s) {
                const float u = Fase(s, kDesce, kParou);
                return kDe + (kAte - kDe) * (1.0f - (1.0f - u) * (1.0f - u));
            };
            const float ax = ondeEsta(t);

            // Os tiros caem devagar, em cacho, do lado direito do aluno.
            const float cai = 0.025f * t;
            std::vector<Vector2> emPx;
            for (const auto& [x, y] : {std::pair<float, float>{0.70f, 0.70f}, {0.76f, 0.78f}, {0.69f, 0.86f}}) {
                q.pontos.push_back({Marca::TiroDoProfessor, x, y + cai});
                emPx.emplace_back(x * kPxX, (y + cai) * kPxY);
            }

            // 'comprimento' px de tela ao longo de 'd' a partir do aluno, e 'lado' px para o lado.
            const auto ao = [&](const Vector2 d, const float comprimento, const float lado) {
                return std::pair<float, float>{ax + (d.x * comprimento - d.y * lado) / kTelaX,
                                               kAlunoY + (d.y * comprimento + d.x * lado) / kTelaY};
            };
            const Vector2 d = Gradiente::Descida(Vector2(ax * kPxX, kAlunoY * kPxY), emPx);
            if (t >= kComeca && d.LengthSq() > 0.5f) {
                // O nabla na base da seta: o triangulo de ponta para baixo.
                const auto [bx, by] = ao(d, 15.0f, 0.0f);
                const float lx = 5.0f / kTelaX;
                const float ly = 4.5f / kTelaY;
                Tracar(q, Marca::Aluno, bx - lx, by - ly, bx + lx, by - ly);
                Tracar(q, Marca::Aluno, bx + lx, by - ly, bx, by + ly);
                Tracar(q, Marca::Aluno, bx, by + ly, bx - lx, by - ly);
                // A seta da descida.
                const auto [x0, y0] = ao(d, 23.0f, 0.0f);
                const auto [x1, y1] = ao(d, 48.0f, 0.0f);
                const auto [ex, ey] = ao(d, 41.0f, 5.0f);
                const auto [fx, fy] = ao(d, 41.0f, -5.0f);
                Tracar(q, Marca::Efeito, x0, y0, x1, y1);
                Tracar(q, Marca::Efeito, ex, ey, x1, y1);
                Tracar(q, Marca::Efeito, fx, fy, x1, y1);
                // Tres curvas de nivel do lado dos tiros: arcos em volta do morro atras do aluno.
                constexpr float kMorro = 64.0f;
                for (int k = 0; k < 3; ++k) {
                    const float raio = 26.0f + 11.0f * static_cast<float>(k);
                    const float abertura = 0.55f - 0.08f * static_cast<float>(k);
                    std::pair<float, float> antes{};
                    for (int s = 0; s <= 6; ++s) {
                        const float a = -abertura + 2.0f * abertura * static_cast<float>(s) / 6.0f;
                        const Vector2 r(d.x * std::cos(a) - d.y * std::sin(a), d.x * std::sin(a) + d.y * std::cos(a));
                        const std::pair<float, float> p{ax + (r.x * raio - d.x * kMorro) / kTelaX,
                                                        kAlunoY + (r.y * raio - d.y * kMorro) / kTelaY};
                        if (s > 0) Tracar(q, k == 0 ? Marca::Efeito : Marca::Apagado, antes.first, antes.second, p.first, p.second);
                        antes = p;
                    }
                }
            }
            // Escorregando: o rastro de setas pequenas.
            for (int k = 1; k <= 4; ++k) {
                const float tk = t - 0.1f * static_cast<float>(k);
                if (tk < kDesce || tk > 1.78f) continue;
                const float xk = ondeEsta(tk);
                const Marca cor = k <= 2 ? Marca::Efeito : Marca::Apagado;
                Tracar(q, cor, xk + 4.0f / kTelaX, kAlunoY - 4.0f / kTelaY, xk, kAlunoY);
                Tracar(q, cor, xk + 4.0f / kTelaX, kAlunoY + 4.0f / kTelaY, xk, kAlunoY);
            }
            q.pontos.push_back({Marca::Aluno, ax, kAlunoY});
            q.legenda = t < kComeca ? "os tiros perto de você viram um relevo"
                        : t < kDesce ? "a seta aponta a descida: menos tiros"
                        : t < 2.2f   ? "e você escorrega para lá, sozinho"
                                     : "a cada 10 s, por 3,5 s";
            return q;
        }

        Quadro PreviaDosGuardrails(const float t) {
            Quadro q;
            q.pontos.push_back({Marca::Professor, 0.5f, 0.14f});
            constexpr float kAlunoX = 0.5f;
            constexpr float kAlunoY = 0.78f;
            constexpr float kRaio = 0.12f;
            constexpr float kSobe = 0.25f;
            // Os tres tiros chegam na grade nestes tempos, cada um de um lado.
            constexpr float kChegam[Guardrails::kBarreiras] = {0.8f, 1.35f, 1.9f};
            constexpr float kDe[Guardrails::kBarreiras] = {-0.75f, 0.0f, 0.75f};   // o angulo, do alto
            constexpr float kCai = 0.3f;

            int barrados = 0;
            for (int k = 0; k < Guardrails::kBarreiras; ++k) {
                const float a = kDe[k] - Math::Pi / 2.0f;
                const float dx = std::cos(a);
                const float dy = std::sin(a);
                const float bate = kRaio + 0.015f;
                const float falta = kChegam[k] - t;
                if (falta > 0.0f) {
                    // O tiro vindo: do alto, na direcao do aluno.
                    const float d = bate + falta * 0.6f;
                    const float x = kAlunoX + dx * d;
                    const float y = kAlunoY + dy * d;
                    if (y > 0.2f && x > 0.02f && x < 0.98f) q.pontos.push_back({Marca::TiroDoProfessor, x, y});
                    continue;
                }
                ++barrados;
                // O trecho que barra acende, e sai o carimbo.
                if (-falta < 0.3f) {
                    const float a0 = a - 0.3f;
                    const float a1 = a + 0.3f;
                    Tracar(q, Marca::Aluno, kAlunoX + std::cos(a0) * kRaio, kAlunoY + std::sin(a0) * kRaio,
                           kAlunoX + std::cos(a1) * kRaio, kAlunoY + std::sin(a1) * kRaio);
                }
                if (-falta < 0.45f) q.rotulos.push_back({"bloqueado", kAlunoX + dx * 0.2f, kAlunoY + dy * 0.2f - 0.03f});
            }

            // A grade: sobe, e cai depois do terceiro.
            const float caiu = Fase(t, kChegam[Guardrails::kBarreiras - 1], kChegam[Guardrails::kBarreiras - 1] + kCai);
            const float altura = Fase(t, 0.1f, 0.1f + kSobe) * (1.0f - caiu);
            if (altura > 0.0f) {
                const float r = kRaio * (0.7f + 0.3f * altura);
                Circulo(q, Marca::Efeito, kAlunoX, kAlunoY, r, 20);
                Circulo(q, Marca::Efeito, kAlunoX, kAlunoY, r - 0.016f, 20);
                for (int p = 0; p < 10; ++p) {
                    const float a = Math::TwoPi * static_cast<float>(p) / 10.0f;
                    Tracar(q, Marca::Efeito, kAlunoX + std::cos(a) * (r - 0.024f), kAlunoY + std::sin(a) * (r - 0.024f),
                           kAlunoX + std::cos(a) * (r + 0.008f), kAlunoY + std::sin(a) * (r + 0.008f));
                }
                // O contador: tres contas na faixa, no alto da grade, como na luta; cada tiro barrado
                // apaga uma, que fica um traco cinza.
                for (int k = 0; k < Guardrails::kBarreiras; ++k) {
                    const float a = -Math::Pi / 2.0f + 0.35f * static_cast<float>(k - 1);
                    const float x = kAlunoX + std::cos(a) * (r - 0.008f);
                    const float y = kAlunoY + std::sin(a) * (r - 0.008f);
                    if (k < Guardrails::kBarreiras - barrados) {
                        q.pontos.push_back({Marca::Efeito, x, y});
                    } else {
                        Tracar(q, Marca::Apagado, x - 0.014f, y, x + 0.014f, y);
                    }
                }
            }
            q.pontos.push_back({Marca::Aluno, kAlunoX, kAlunoY});
            q.legenda = t < 0.5f   ? "a cada 15 s, os guardrails sobem"
                        : t < 1.95f ? "e barram até três tiros"
                                    : "barrados os três, caem antes da hora";
            return q;
        }

        Quadro PreviaDaAlucinacao(const float t) {
            Quadro q;
            constexpr float kProfX = 0.5f;
            constexpr float kProfY = 0.14f;
            q.pontos.push_back({Marca::Professor, kProfX, kProfY});
            constexpr float kAlunoX = 0.5f;
            constexpr float kAlunoY = 0.82f;
            // A alucinacao, apertada no ciclo.
            constexpr float kComeca = 0.45f;
            constexpr float kAcaba = 2.6f;
            if (t >= kComeca && t < kComeca + 0.6f) q.rotulos.push_back({"alucinação", kProfX, kProfY - 0.08f});

            // Seis tiros em leque; os que vao no aluno sao os falsos: um em cada tres.
            constexpr float kRapidez = 0.5f;
            for (int n = 0; n < 6; ++n) {
                const float sai = 0.15f + 0.3f * static_cast<float>(n);
                if (t < sai) continue;
                const bool falso = Alucinacao::Falso(n) && sai + 0.6f >= kComeca && sai < kAcaba;
                const float rumoX = falso ? (kAlunoX - kProfX) : (n % 3 == 1 ? -0.32f : 0.32f);
                const float rumoY = kAlunoY - kProfY;
                const float norma = std::hypot(rumoX, rumoY);
                const float d = (t - sai) * kRapidez;
                const float x = kProfX + rumoX / norma * d;
                const float y = kProfY + 0.05f + rumoY / norma * d;
                if (y > 0.98f || x < 0.02f || x > 0.98f) continue;
                if (!falso || t < kComeca) {
                    q.pontos.push_back({Marca::TiroDoProfessor, x, y});
                    continue;
                }
                // O falso treme e se desdobra em duas copias fantasmas, com um '?'.
                const float desdobra = 0.03f * Alucinacao::Desdobrado((t - std::max(sai, kComeca)) / 0.6f);
                const float treme = 0.004f * std::sin(t * 60.0f + static_cast<float>(n));
                q.pontos.push_back({Marca::TiroDoProfessor, x + treme, y});
                q.pontos.push_back({Marca::Apagado, x - desdobra, y - 0.01f});
                q.pontos.push_back({Marca::Apagado, x + desdobra, y - 0.01f});
                q.rotulos.push_back({"?", x + 0.04f, y - 0.04f});
            }
            q.pontos.push_back({Marca::Aluno, kAlunoX, kAlunoY});
            if (q.rotulos.size() > static_cast<size_t>(kRotulos)) q.rotulos.resize(static_cast<size_t>(kRotulos));
            q.legenda = t < kComeca ? "a cada 12 s, o professor alucina"
                        : t < 1.6f  ? "um em cada três tiros dele é falso"
                                    : "o falso passa por você sem acertar";
            return q;
        }

        Quadro PreviaDoSnapshot(const float t) {
            Quadro q;
            q.pontos.push_back({Marca::Professor, 0.5f, 0.14f});
            // O aluno anda da esquerda para a direita; o snapshot fica onde ele estava aos 0,35 s.
            const auto andando = [](const float s) {
                const float u = std::clamp(s / 1.3f, 0.0f, 1.0f);
                return std::pair<float, float>{0.25f + 0.45f * u, 0.82f - 0.12f * u};
            };
            constexpr float kTirou = 0.35f;
            constexpr float kAcerto = 1.3f;
            constexpr float kChegou = kAcerto + Snapshot::kRestaurar;
            const auto [sx, sy] = andando(kTirou);

            // O aluno: andando, depois puxado de volta pelo mesmo caminho.
            float ax = 0.0f;
            float ay = 0.0f;
            if (t < kAcerto) {
                std::tie(ax, ay) = andando(t);
            } else {
                const float volta = Fase(t, kAcerto, kChegou);
                std::tie(ax, ay) = andando(kAcerto - volta * (kAcerto - kTirou));
            }

            // O tiro que acertaria: desce ate o aluno e some no acerto.
            if (t < kAcerto) {
                const auto [hx, hy] = andando(kAcerto);
                const float y = hy - (kAcerto - t) * 0.5f;
                if (y > 0.2f) q.pontos.push_back({Marca::TiroDoProfessor, hx, y});
            }
            // Os tiros que chegam perto do snapshot, e o reboot apaga.
            const float reboot = Fase(t, kChegou, kChegou + 0.3f);
            for (const auto& [dx, dy] : {std::pair<float, float>{0.09f, -0.05f}, {-0.08f, -0.07f}}) {
                const float raio = std::hypot(dx, dy);
                if (reboot * 0.13f >= raio) continue;
                const float y = sy + dy + std::max(0.0f, t - 0.8f) * 0.04f;
                if (t > 0.8f) q.pontos.push_back({Marca::TiroDoProfessor, sx + dx, y});
            }
            if (reboot > 0.0f && reboot < 1.0f) Circulo(q, Marca::Efeito, sx, sy, 0.13f * reboot, 16);

            // A janela da VM, com o aluno em contorno dentro, enquanto o snapshot existe. Restaurando,
            // a barra de titulo enche, como a de progresso, e o titulo diz quanto - como na batalha.
            if (t >= kTirou && t < kChegou) {
                const float w = 0.075f;
                const float topo = sy - 0.09f;
                const float baixo = sy + 0.06f;
                Tracar(q, Marca::Efeito, sx - w, topo, sx + w, topo);
                Tracar(q, Marca::Efeito, sx + w, topo, sx + w, baixo);
                Tracar(q, Marca::Efeito, sx + w, baixo, sx - w, baixo);
                Tracar(q, Marca::Efeito, sx - w, baixo, sx - w, topo);
                Tracar(q, Marca::Efeito, sx - w, topo + 0.025f, sx + w, topo + 0.025f);
                q.pontos.push_back({Marca::Apagado, sx, sy});
                if (t >= kAcerto) {
                    const float p = Fase(t, kAcerto, kChegou);
                    for (int k = 1; k <= 3; ++k) {
                        const float y = topo + 0.00625f * static_cast<float>(k);
                        Tracar(q, Marca::Efeito, sx - w, y, sx - w + 2.0f * w * p, y);
                    }
                    q.rotulos.push_back({"restaurando... " + std::to_string(static_cast<int>(p * 100.0f)) + "%", sx, topo - 0.04f});
                } else {
                    q.rotulos.push_back({"snapshot 1", sx, topo - 0.04f});
                }
            } else if (t >= kChegou && t < kChegou + 0.8f) {
                q.rotulos.push_back({"restaurado", sx, sy - 0.14f});
            }
            q.pontos.push_back({Marca::Aluno, ax, ay});

            q.legenda = t < kTirou             ? "5 s sem levar tiro: a VM tira um snapshot"
                        : t < kAcerto          ? "o snapshot fica onde você estava"
                        : t < kChegou          ? "o acerto é desfeito: de volta, sem perder nota"
                        : t < kChegou + 0.8f   ? "reboot: os tiros em volta somem"
                                               : "outro snapshot em 8 s";
            return q;
        }

        // ---- As previas do passo 8: INF 220, INF 213 e INF 250 ----

        /// O campo da previa e uns 1,4 vez mais largo que alto: um quadrado tem 1,4 vez mais de altura,
        /// na conta, que de largura.
        constexpr float kAspecto = 1.4f;

        void Retangulo(Quadro& q, const Marca cor, const float x0, const float y0, const float x1, const float y1) {
            Tracar(q, cor, x0, y0, x1, y0);
            Tracar(q, cor, x1, y0, x1, y1);
            Tracar(q, cor, x1, y1, x0, y1);
            Tracar(q, cor, x0, y1, x0, y0);
        }

        void Xis(Quadro& q, const Marca cor, const float x, const float y, const float r) {
            Tracar(q, cor, x - r, y - r * kAspecto, x + r, y + r * kAspecto);
            Tracar(q, cor, x - r, y + r * kAspecto, x + r, y - r * kAspecto);
        }

        void Seta(Quadro& q, const Marca cor, const float x0, const float y0, const float x1, const float y1) {
            Tracar(q, cor, x0, y0, x1, y1);
            const float dx = x1 - x0;
            const float dy = (y1 - y0) / kAspecto;
            const float n = std::hypot(dx, dy);
            if (n < 1e-4f) return;
            constexpr float kPonta = 0.016f;
            for (const float lado : {-1.0f, 1.0f}) {
                const float c = std::cos(2.6f);
                const float s = std::sin(2.6f) * lado;
                const float wx = (dx * c - dy * s) / n;
                const float wy = (dx * s + dy * c) / n;
                Tracar(q, cor, x1, y1, x1 + wx * kPonta, y1 + wy * kPonta * kAspecto);
            }
        }

        /// O retangulo tracejado de 'x0' a 'x1' e de 'y0' a 'y1': tracos de 'traco' com vaos iguais.
        void Tracejado(Quadro& q, const Marca cor, const float x0, const float y0, const float x1, const float y1,
                       const float traco) {
            const auto lado = [&](const float ax, const float ay, const float bx, const float by) {
                const float comprimento = std::hypot(bx - ax, (by - ay) / kAspecto);
                if (comprimento < 1e-4f) return;
                for (float d = 0.0f; d < comprimento; d += 2.0f * traco) {
                    const float u0 = d / comprimento;
                    const float u1 = std::min(1.0f, (d + traco) / comprimento);
                    Tracar(q, cor, ax + (bx - ax) * u0, ay + (by - ay) * u0, ax + (bx - ax) * u1, ay + (by - ay) * u1);
                }
            };
            lado(x0, y0, x1, y0);
            lado(x1, y0, x1, y1);
            lado(x1, y1, x0, y1);
            lado(x0, y1, x0, y0);
        }

        /// Um ponto da previa so entra se estiver dentro do campo.
        void NoCampo(Quadro& q, const Marca marca, const float x, const float y) {
            if (x > 0.02f && x < 0.98f && y > 0.02f && y < 0.98f) q.pontos.push_back({marca, x, y});
        }

        Quadro PreviaDoSelect(const float t) {
            Quadro q;
            constexpr float kX = 0.5f;
            constexpr float kAlunoY = 0.78f;
            constexpr float kProfY = 0.14f;
            constexpr float kEntre = 0.15f;
            constexpr float kPrimeira = 0.1f;
            constexpr float kConsulta = kPrimeira + kEntre * static_cast<float>(Select::kCasas);
            constexpr float kColuna = 0.8f;
            // O professor passa pela coluna do aluno bem na hora da consulta.
            const float profX = kX + 0.3f * std::sin(Math::TwoPi * (t - kConsulta) / kCicloDaPrevia);
            q.pontos.push_back({Marca::Professor, profX, kProfY});

            // As oito Duvidas de sempre sobem; cada uma enche uma casa da consulta.
            int saiu = 0;
            for (int n = 0; n <= Select::kCasas; ++n) {
                const float sai = kPrimeira + kEntre * static_cast<float>(n);
                if (t < sai) break;
                ++saiu;
                if (Select::Consulta(n)) continue;
                NoCampo(q, Marca::Duvida, kX, kAlunoY - 0.06f - (t - sai) * 1.1f);
            }

            // Os tiros do professor: um na coluna, derrubavel, e um fora dela.
            const float desce = std::max(0.0f, t - 0.3f) * 0.12f;
            if (t < kConsulta) NoCampo(q, Marca::TiroDoProfessor, kX + 0.01f, 0.36f + desce);
            NoCampo(q, Marca::TiroDoProfessor, kX + 0.24f, 0.3f + desce);

            // A consulta: a coluna inteira acende, com a linha do cabecalho, e apaga de cima para baixo.
            const float u = Fase(t, kConsulta, kConsulta + kColuna);
            if (t >= kConsulta && u < 1.0f) {
                constexpr float kMeia = 0.07f;
                constexpr float kBaixo = kAlunoY - 0.06f;
                const float topo = 0.04f + (kBaixo - 0.04f) * u;
                Tracar(q, Marca::Efeito, kX - kMeia, topo, kX - kMeia, kBaixo);
                Tracar(q, Marca::Efeito, kX + kMeia, topo, kX + kMeia, kBaixo);
                for (float y = 0.04f; y <= kBaixo; y += 0.08f) {
                    if (y >= topo) Tracar(q, Marca::Efeito, kX - kMeia, y, kX + kMeia, y);
                }
                if (u < 0.5f) q.rotulos.push_back({"SELECT", kX, 0.04f + 0.035f});
                // O professor, na coluna, leva na hora; o tiro derrubavel do caminho cai.
                if (u < 0.4f) {
                    Circulo(q, Marca::Efeito, profX, kProfY, 0.03f + 0.08f * u, 12);
                    Xis(q, Marca::Efeito, kX + 0.01f, 0.36f + std::max(0.0f, kConsulta - 0.3f) * 0.12f, 0.02f);
                }
            }

            // As casas da consulta embaixo do aluno, e quantas estao cheias.
            const int cheias = Select::Cheias(saiu);
            constexpr float kCasa = 0.028f;
            const float x0 = kX - kCasa * static_cast<float>(Select::kCasas) / 2.0f;
            for (int k = 0; k < Select::kCasas; ++k) {
                const float xa = x0 + kCasa * static_cast<float>(k);
                const Marca cor = k < cheias ? Marca::Efeito : Marca::Apagado;
                Retangulo(q, cor, xa + 0.003f, 0.9f, xa + kCasa - 0.003f, 0.94f);
                if (k < cheias) Tracar(q, cor, xa + 0.008f, 0.92f, xa + kCasa - 0.008f, 0.92f);
            }
            q.rotulos.push_back({std::to_string(cheias) + "/" + std::to_string(Select::kCasas), x0 - 0.07f, 0.92f});

            q.pontos.push_back({Marca::Aluno, kX, kAlunoY});
            q.legenda = t < kConsulta            ? "oito Dúvidas enchem a consulta"
                        : t < kConsulta + kColuna ? "a nona é um SELECT na sua coluna"
                                                  : "acerta na hora, sem tempo de voo";
            return q;
        }

        Quadro PreviaDoIndice(const float t) {
            Quadro q;
            q.pontos.push_back({Marca::Professor, 0.5f, 0.14f});
            constexpr float kY = 0.72f;
            constexpr float kDevagar = 0.14f;
            constexpr float kCria = 0.9f;
            constexpr float kDropa = 2.5f;
            constexpr float kRapido = kDevagar * Indice::kFator;
            const float x = t < kCria    ? 0.2f + kDevagar * t
                            : t < kDropa ? 0.2f + kDevagar * kCria + kRapido * (t - kCria)
                                         : 0.2f + kDevagar * kCria + kRapido * (kDropa - kCria) + kDevagar * (t - kDropa);

            // Os tiros caem atras dele.
            for (int k = 0; k < 3; ++k) {
                const float y = 0.2f + std::fmod(t * 0.3f + 0.27f * static_cast<float>(k), 0.62f);
                NoCampo(q, Marca::TiroDoProfessor, 0.3f + 0.12f * static_cast<float>(k), y);
            }

            // O indice: as folhas da arvore B+ presas no chao, ligadas da esquerda para a direita.
            const bool comIndice = t >= kCria && t < kDropa;
            if (comIndice) {
                constexpr float kEntre = 0.1f;
                const float primeira = std::floor(x / kEntre) * kEntre - 2.0f * kEntre;
                for (int k = 0; k < 5; ++k) {
                    const float lx = primeira + kEntre * static_cast<float>(k);
                    if (lx < 0.01f || lx + 0.08f > 0.99f) continue;
                    Retangulo(q, Marca::Efeito, lx + 0.01f, kY + 0.1f, lx + 0.08f, kY + 0.15f);
                    Tracar(q, Marca::Efeito, lx + 0.045f, kY + 0.1f, lx + 0.045f, kY + 0.15f);
                    if (lx + kEntre + 0.08f <= 0.99f) Seta(q, Marca::Efeito, lx + 0.08f, kY + 0.125f, lx + kEntre + 0.01f, kY + 0.125f);
                }
                // O rastro da corrida.
                for (int k = 0; k < 3; ++k) {
                    const float y = kY - 0.03f + 0.03f * static_cast<float>(k);
                    Tracar(q, Marca::Efeito, x - 0.05f - 0.02f * static_cast<float>(k % 2), y, x - 0.025f, y);
                }
            }
            if (t >= kCria && t < kCria + 0.7f) q.rotulos.push_back({"CREATE INDEX", 0.5f, kY + 0.21f});
            else if (t >= kDropa && t < kDropa + 0.6f) q.rotulos.push_back({"DROP INDEX", 0.5f, kY + 0.21f});
            if (comIndice) q.rotulos.push_back({"1,5x", x, kY - 0.1f});

            q.pontos.push_back({Marca::Aluno, x, kY});
            q.legenda = t < kCria    ? "a cada 10 s, CREATE INDEX"
                        : t < kDropa ? "por 3 s, 1,5 vez mais rápido"
                                     : "DROP INDEX: o passo de sempre";
            return q;
        }

        Quadro PreviaDoRollback(const float t) {
            Quadro q;
            constexpr float kX = 0.5f;
            constexpr float kY = 0.74f;
            q.pontos.push_back({Marca::Professor, kX, 0.14f});
            constexpr float kBegin = 0.3f;
            constexpr float kAcerto = 1.2f;
            constexpr float kFim = 2.3f;

            // O tiro que acerta, dentro da transacao.
            if (t >= 0.4f && t < kAcerto) NoCampo(q, Marca::TiroDoProfessor, kX, 0.2f + (t - 0.4f) / (kAcerto - 0.4f) * (kY - 0.2f));
            if (t >= kAcerto && t < kAcerto + 0.3f) Circulo(q, Marca::TiroDoProfessor, kX, kY, 0.03f + 0.1f * (t - kAcerto), 10);

            // A moldura tracejada da transacao, que encolhe ate o fim.
            if (t >= kBegin && t < kFim) {
                const float resta = 1.0f - Fase(t, kBegin, kFim);
                const float meia = 0.075f + 0.06f * resta;
                Tracejado(q, Marca::Efeito, kX - meia, kY - meia * kAspecto, kX + meia, kY + meia * kAspecto, 0.018f);
            }
            if (t >= kFim && t < kFim + 0.35f) {
                const float u = Fase(t, kFim, kFim + 0.35f);
                Circulo(q, Marca::Efeito, kX, kY, 0.08f + 0.12f * u, 16);
            }

            // A nota cai no acerto e volta no ROLLBACK.
            const bool caiu = t >= kAcerto && t < kFim;
            q.rotulos.push_back({caiu ? "nota 72" : "nota 80", kX + 0.27f, kY});
            if (t >= kBegin && t < kBegin + 0.6f) q.rotulos.push_back({"BEGIN", kX, kY - 0.27f});
            else if (t >= kFim && t < kFim + 0.8f) q.rotulos.push_back({"ROLLBACK", kX, kY - 0.27f});

            q.pontos.push_back({Marca::Aluno, kX, kY});
            q.legenda = t < kAcerto ? "BEGIN: a transação se abre em volta"
                        : t < kFim  ? "o acerto tira nota, dentro dela"
                                    : "no fim, ROLLBACK: a nota volta";
            return q;
        }

        Quadro PreviaDoDistinct(const float t) {
            Quadro q;
            q.pontos.push_back({Marca::Professor, 0.5f, 0.1f});
            constexpr float kDistinct = 1.2f;
            constexpr float kSome = 0.5f;
            // Os tiros: dois pares e um trio colados, e tres sozinhos; descem juntos.
            const std::vector<std::pair<float, float>> tiros = {
                {0.3f, 0.3f}, {0.34f, 0.33f}, {0.62f, 0.36f}, {0.65f, 0.4f}, {0.6f, 0.42f},
                {0.45f, 0.52f}, {0.48f, 0.55f}, {0.2f, 0.5f}, {0.75f, 0.55f}, {0.5f, 0.22f}};
            const float desce = t * 0.07f;
            // A conta e a da luta, em px: o campo da previa tem uns 244 por 176.
            std::vector<Vector2> emPx;
            for (const auto& [x, y] : tiros) emPx.emplace_back(x * 244.0f, y * 176.0f);
            const std::vector<Distinct::Par> repetidos = Distinct::Repetidos(emPx);
            std::vector<bool> sai(tiros.size(), false);
            for (const Distinct::Par& p : repetidos) sai[p.sai] = true;

            int ficam = 0;
            for (size_t i = 0; i < tiros.size(); ++i) {
                const float x = tiros[i].first;
                const float y = tiros[i].second + desce;
                if (sai[i] && t >= kDistinct + kSome) continue;
                ++ficam;
                q.pontos.push_back({Marca::TiroDoProfessor, x, y});
                if (sai[i] && t >= kDistinct) Xis(q, Marca::Efeito, x, y, 0.018f);
            }
            if (t >= kDistinct && t < kDistinct + kSome) {
                for (const Distinct::Par& p : repetidos) {
                    Tracar(q, Marca::Efeito, tiros[p.fica].first, tiros[p.fica].second + desce, tiros[p.sai].first,
                           tiros[p.sai].second + desce);
                }
            }
            if (t >= kDistinct && t < kDistinct + 0.9f) q.rotulos.push_back({"DISTINCT", 0.5f, 0.2f});
            q.rotulos.push_back({std::to_string(ficam) + " tiros", 0.84f, 0.1f});

            q.pontos.push_back({Marca::Aluno, 0.5f, 0.88f});
            q.legenda = t < kDistinct          ? "tiros colados, em pares e grupos"
                        : t < kDistinct + 0.9f ? "DISTINCT: de cada grupo, fica um"
                                               : "e de novo a cada 8 s";
            return q;
        }

        Quadro PreviaDoLimit(const float t) {
            Quadro q;
            constexpr float kProfX = 0.5f;
            constexpr float kProfY = 0.12f;
            q.pontos.push_back({Marca::Professor, kProfX, kProfY});
            constexpr float kComeca = 1.2f;
            constexpr float kAcaba = 2.6f;
            constexpr float kEntre = 0.075f;
            constexpr float kRapidez = 0.2f;
            constexpr int kTiros = 42;
            const auto onde = [&](const int n, const float s) {
                const float a = Math::Pi / 2.0f + 1.0f * std::sin(static_cast<float>(n) * 1.7f);
                const float d = (s - kEntre * static_cast<float>(n)) * kRapidez;
                return std::pair<float, float>{kProfX + std::cos(a) * d, kProfY + 0.04f + std::sin(a) * d * kAspecto};
            };
            const auto dentro = [](const std::pair<float, float>& p) {
                return p.first > 0.02f && p.first < 0.98f && p.second > 0.02f && p.second < 0.98f;
            };
            // Quem nasce na vez do LIMIT com o campo cheio some ao nascer.
            std::vector<bool> sumiu(kTiros, false);
            for (int n = 0; n < kTiros; ++n) {
                const float nasce = kEntre * static_cast<float>(n);
                if (nasce < kComeca || nasce >= kAcaba) continue;
                int noCampo = 0;
                for (int m = 0; m < n; ++m) {
                    if (!sumiu[static_cast<size_t>(m)] && dentro(onde(m, nasce))) ++noCampo;
                }
                sumiu[static_cast<size_t>(n)] = Limit::Passam(noCampo, 1) == 0;
            }
            int noCampo = 0;
            for (int n = 0; n < kTiros; ++n) {
                const float nasce = kEntre * static_cast<float>(n);
                if (t < nasce) break;
                if (sumiu[static_cast<size_t>(n)]) {
                    if (t - nasce < 0.3f) Xis(q, Marca::Efeito, kProfX, kProfY + 0.07f, 0.02f);
                    continue;
                }
                const auto p = onde(n, t);
                if (!dentro(p)) continue;
                ++noCampo;
                q.pontos.push_back({Marca::TiroDoProfessor, p.first, p.second});
            }
            const bool agindo = t >= kComeca && t < kAcaba;
            if (agindo) q.rotulos.push_back({"LIMIT 16", 0.18f, 0.08f});
            q.rotulos.push_back({std::to_string(noCampo) + " tiros", 0.82f, 0.08f});

            q.pontos.push_back({Marca::Aluno, 0.5f + 0.25f * std::sin(Math::TwoPi * t / kCicloDaPrevia), 0.9f});
            q.legenda = t < kComeca ? "o professor enche o campo de tiros"
                        : agindo    ? "LIMIT 16: o tiro a mais some ao nascer"
                                    : "por 3 s, a cada 12 s";
            return q;
        }

        Quadro PreviaDaFila(const float t) {
            Quadro q;
            q.pontos.push_back({Marca::Professor, 0.5f, 0.14f});
            constexpr float kY = 0.78f;
            constexpr float kRapidez = 0.3f;
            constexpr float kComeco = 0.32f;
            constexpr float kMinimo = 0.04f;
            constexpr float kMaximo = 0.96f;
            constexpr float kVolta = (kComeco - kMinimo) / kRapidez;
            constexpr float kLigou = 0.4f;
            const float x = t < kVolta ? kComeco - kRapidez * t : kMaximo - kRapidez * (t - kVolta);

            // Os tiros caem na esquerda: ele sai por ali e entra pela direita.
            for (int k = 0; k < 3; ++k) {
                NoCampo(q, Marca::TiroDoProfessor, 0.1f + 0.1f * static_cast<float>(k),
                        0.25f + std::fmod(t * 0.25f + 0.2f * static_cast<float>(k), 0.7f));
            }

            // As bordas ligadas: tracejadas, de alto a baixo.
            if (t >= kLigou) {
                for (const float bx : {0.02f, 0.98f}) {
                    for (float y = 0.06f; y < 0.94f; y += 0.08f) Tracar(q, Marca::Efeito, bx, y, bx, y + 0.04f);
                }
            }
            // A volta: um anel onde ele sai e outro onde ele entra.
            const float anel = Fase(t, kVolta, kVolta + 0.6f);
            if (t >= kVolta && anel < 1.0f) {
                Circulo(q, Marca::Efeito, kMinimo, kY, 0.02f + 0.06f * anel, 10);
                Circulo(q, Marca::Efeito, kMaximo, kY, 0.08f - 0.06f * anel, 10);
            }
            if (t >= kVolta && t < kVolta + 0.9f) q.rotulos.push_back({"(i + 1) % n", 0.78f, kY - 0.12f});

            q.pontos.push_back({Marca::Aluno, x, kY});
            q.legenda = t < kLigou          ? "a cada 12 s, as bordas se ligam"
                        : t < kVolta + 0.9f ? "saindo de um lado, entra do outro"
                                            : "por 4 s, só pelos lados";
            return q;
        }

        Quadro PreviaDaLista(const float t) {
            Quadro q;
            q.pontos.push_back({Marca::Professor, 0.5f, 0.12f});
            constexpr float kX = 0.5f;
            constexpr float kY = 0.84f;
            constexpr float kFree = 1.0f;
            constexpr float kMalloc = 2.1f;
            constexpr float kAnda = 0.3f;
            // O lugar de cada no na previa: o da luta, em px, no campo de 244 por 176.
            const auto lugar = [&](const int k, const int n) {
                const Vector2 l = Lista::Lugar(k, n);
                return std::pair<float, float>{kX + l.x / 244.0f, kY + l.y / 176.0f};
            };
            // Os nos: quatro; o do meio-direita (o 2) cai no free(); um novo chega no malloc().
            std::vector<std::pair<float, float>> nos;
            if (t < kFree) {
                for (int k = 0; k < Lista::kNos; ++k) nos.push_back(lugar(k, Lista::kNos));
            } else if (t < kMalloc) {
                const float u = Fase(t, kFree + 0.15f, kFree + 0.15f + kAnda);
                const int de[3] = {0, 1, 3};
                for (int k = 0; k < 3; ++k) {
                    const auto a = lugar(de[k], Lista::kNos);
                    const auto b = lugar(k, 3);
                    nos.emplace_back(a.first + (b.first - a.first) * u, a.second + (b.second - a.second) * u);
                }
            } else {
                const float u = Fase(t, kMalloc, kMalloc + kAnda);
                for (int k = 0; k < 3; ++k) {
                    const auto a = lugar(k, 3);
                    const auto b = lugar(k, Lista::kNos);
                    nos.emplace_back(a.first + (b.first - a.first) * u, a.second + (b.second - a.second) * u);
                }
                nos.push_back(lugar(3, Lista::kNos));
            }
            const float raio = 0.028f;
            for (size_t k = 0; k < nos.size(); ++k) {
                const bool novo = t >= kMalloc && k + 1 == nos.size();
                const float r = novo ? raio * Fase(t, kMalloc, kMalloc + 0.25f) : raio;
                if (r > 0.002f) Circulo(q, Marca::Efeito, nos[k].first, nos[k].second, r, 10);
                if (k + 1 < nos.size()) {
                    const float dx = nos[k + 1].first - nos[k].first;
                    const float dy = nos[k + 1].second - nos[k].second;
                    const float d = std::hypot(dx, dy / kAspecto);
                    if (d > 2.0f * raio) {
                        const float f = raio / d;
                        Seta(q, Marca::Efeito, nos[k].first + dx * f, nos[k].second + dy * f, nos[k + 1].first - dx * f,
                             nos[k + 1].second - dy * f);
                    }
                }
            }
            // O tiro que encosta no no 2, e o no que ele leva junto.
            const auto alvo = lugar(2, Lista::kNos);
            if (t < kFree) NoCampo(q, Marca::TiroDoProfessor, alvo.first, 0.18f + (alvo.second - 0.18f) * (t / kFree));
            if (t >= kFree && t < kFree + 0.35f) Xis(q, Marca::Efeito, alvo.first, alvo.second, 0.022f);
            // Os outros tiros passam longe.
            NoCampo(q, Marca::TiroDoProfessor, 0.15f, 0.3f + t * 0.15f);
            NoCampo(q, Marca::TiroDoProfessor, 0.86f, 0.45f + t * 0.12f);

            if (t >= kFree && t < kFree + 0.8f) q.rotulos.push_back({"free()", alvo.first + 0.13f, alvo.second - 0.08f});
            if (t >= kMalloc && t < kMalloc + 0.8f) q.rotulos.push_back({"malloc()", nos.back().first + 0.13f, nos.back().second - 0.08f});

            q.pontos.push_back({Marca::Aluno, kX, kY});
            q.legenda = t < kFree     ? "quatro nós em arco barram os tiros"
                        : t < kMalloc ? "o tiro que encosta num nó some: free()"
                                      : "um nó novo a cada 4 s: malloc()";
            return q;
        }

        Quadro PreviaDaHeap(const float t) {
            Quadro q;
            q.pontos.push_back({Marca::Professor, 0.5f, 0.1f});
            constexpr float kX = 0.5f;
            constexpr float kY = 0.84f;
            constexpr float kForma = 0.5f;
            constexpr float kExtracoes[Heap::kExtrai] = {1.1f, 1.5f, 1.9f};
            const std::vector<std::pair<float, float>> de = {
                {0.38f, 0.6f}, {0.64f, 0.58f}, {0.5f, 0.5f}, {0.3f, 0.72f}, {0.72f, 0.74f},
                {0.42f, 0.42f}, {0.62f, 0.4f}, {0.18f, 0.5f}, {0.84f, 0.48f}};
            // Os tiros chegam devagar; os extraidos, um por vez, o mais perto primeiro.
            std::vector<std::pair<float, float>> tiros;
            for (const auto& [x, y] : de) {
                tiros.emplace_back(x + (kX - x) * 0.05f * t, y + (kY - y) * 0.05f * t);
            }
            std::vector<bool> fora(tiros.size(), false);
            std::size_t ultimo = tiros.size();
            float desdeUltimo = -1.0f;
            const auto montar = [&]() {
                std::vector<Vector2> emPx;
                std::vector<std::size_t> qual;
                for (std::size_t i = 0; i < tiros.size(); ++i) {
                    if (fora[i]) continue;
                    emPx.emplace_back(tiros[i].first * 244.0f, tiros[i].second * 176.0f);
                    qual.push_back(i);
                }
                std::vector<std::size_t> heap;
                for (const std::size_t k : Heap::Montar(Vector2(kX * 244.0f, kY * 176.0f), emPx)) heap.push_back(qual[k]);
                return heap;
            };
            for (const float e : kExtracoes) {
                if (t < e) break;
                const std::vector<std::size_t> heap = montar();
                if (heap.empty()) break;
                fora[heap.front()] = true;
                ultimo = heap.front();
                desdeUltimo = t - e;
            }
            for (std::size_t i = 0; i < tiros.size(); ++i) {
                if (!fora[i]) q.pontos.push_back({Marca::TiroDoProfessor, tiros[i].first, tiros[i].second});
            }
            if (t >= kForma) {
                const std::vector<std::size_t> heap = montar();
                for (std::size_t k = 1; k < heap.size(); ++k) {
                    const std::size_t pai = heap[static_cast<std::size_t>(Heap::Pai(static_cast<int>(k)))];
                    Tracar(q, Marca::Apagado, tiros[heap[k]].first, tiros[heap[k]].second, tiros[pai].first, tiros[pai].second);
                }
                if (!heap.empty()) {
                    Circulo(q, Marca::Efeito, tiros[heap.front()].first, tiros[heap.front()].second, 0.03f, 10);
                    if (t < kExtracoes[0]) q.rotulos.push_back({"min", tiros[heap.front()].first + 0.07f, tiros[heap.front()].second});
                }
            }
            if (ultimo < tiros.size() && desdeUltimo >= 0.0f && desdeUltimo < 0.3f) {
                Xis(q, Marca::Efeito, tiros[ultimo].first, tiros[ultimo].second, 0.02f);
                q.rotulos.push_back({"extractMin()", 0.5f, 0.24f});
            }

            q.pontos.push_back({Marca::Aluno, kX, kY});
            q.legenda = t < kExtracoes[0] ? "os tiros mais perto viram uma heap"
                        : t < 2.3f        ? "extractMin(): o mais perto sai antes"
                                          : "três de cada vez, a cada 9 s";
            return q;
        }

        Quadro PreviaDaPilha(const float t) {
            Quadro q;
            constexpr float kProfX = 0.5f;
            constexpr float kProfY = 0.12f;
            q.pontos.push_back({Marca::Professor, kProfX, kProfY});
            constexpr float kY = 0.68f;
            constexpr float kChegam[5] = {0.35f, 0.65f, 0.95f, 1.25f, 1.55f};
            constexpr float kPop = 1.95f;
            constexpr float kEntrePops = 0.18f;
            constexpr float kVoo = 0.45f;
            const float x = 0.5f + 0.1f * std::sin(Math::TwoPi * t / kCicloDaPrevia);
            // A capivara, embaixo dele: o corpo, a cabeca e as patas.
            const float cx = x;
            const float cy = kY + 0.17f;
            Retangulo(q, Marca::Efeito, cx - 0.06f, cy - 0.035f, cx + 0.05f, cy + 0.03f);
            Retangulo(q, Marca::Efeito, cx + 0.05f, cy - 0.05f, cx + 0.085f, cy);
            for (const float px : {-0.04f, 0.03f}) Tracar(q, Marca::Efeito, cx + px, cy + 0.03f, cx + px, cy + 0.06f);

            // Os tiros encostam nela e viram a pilha, nas costas dela.
            int naPilha = 0;
            for (int n = 0; n < 5; ++n) {
                if (t < kChegam[n]) {
                    const float y = cy - 0.05f - (kChegam[n] - t) * 0.7f;
                    NoCampo(q, Marca::TiroDoProfessor, cx - 0.035f + 0.02f * static_cast<float>(n % 2), y);
                    continue;
                }
                ++naPilha;
            }
            int saiu = 0;
            for (int n = 0; n < naPilha; ++n) {
                const float sai = kPop + kEntrePops * static_cast<float>(n);
                if (t >= sai) ++saiu;
                // O pop(): o de cima primeiro, em Duvida, no professor.
                if (t >= sai && t < sai + kVoo) {
                    const float u = (t - sai) / kVoo;
                    const int k = naPilha - 1 - n;
                    const float y0 = cy - 0.06f - 0.045f * static_cast<float>(k);
                    q.pontos.push_back({Marca::Duvida, cx - 0.01f + (kProfX - cx) * u, y0 + (kProfY + 0.04f - y0) * u});
                }
            }
            for (int k = 0; k < naPilha - saiu; ++k) {
                const float y = cy - 0.04f - 0.045f * static_cast<float>(k);
                Retangulo(q, Marca::Efeito, cx - 0.045f, y - 0.035f, cx + 0.025f, y);
            }
            if (naPilha > saiu && t < kPop) q.rotulos.push_back({"push()", cx - 0.17f, cy - 0.04f - 0.045f * static_cast<float>(naPilha - 1)});
            if (t >= kPop && saiu < naPilha + 2) q.rotulos.push_back({"pop()", cx - 0.17f, cy - 0.06f});

            q.pontos.push_back({Marca::Aluno, x, kY});
            q.legenda = t < kPop ? "a capivara empilha os tiros: push()"
                                 : "pop(): no professor, o último primeiro";
            return q;
        }

        Quadro PreviaDoPipeline(const float t) {
            Quadro q;
            q.pontos.push_back({Marca::Professor, 0.45f, 0.12f});
            constexpr float kX = 0.45f;
            constexpr float kY = 0.82f;
            constexpr float kEntre = 0.24f;
            constexpr float kHazard = 2.3f;
            // As Duvidas de sempre, uma a cada tanto; cada uma enche um estagio, e o tiro esvazia.
            int estagios = 0;
            bool cheio = false;
            for (int n = 0; n < 14; ++n) {
                const float sai = 0.1f + kEntre * static_cast<float>(n);
                if (t < sai) break;
                if (sai >= kHazard && estagios > 0 && sai - kEntre < kHazard) estagios = 0;
                cheio = estagios >= Pipeline::kEstagios;
                const float y = kY - 0.06f - (t - sai) * 1.1f;
                NoCampo(q, Marca::Duvida, kX, y);
                // Cheio: uma a mais a cada duas, logo depois.
                if (cheio && n % Pipeline::kCadaQuantas == 0 && t >= sai + 0.08f) {
                    NoCampo(q, Marca::Duvida, kX, kY - 0.06f - (t - sai - 0.08f) * 1.1f);
                }
                estagios = Pipeline::Encher(estagios);
            }
            if (t >= kHazard) {
                // O hazard: o tiro que acertou, e o flush.
                if (t < kHazard + 0.3f) Circulo(q, Marca::TiroDoProfessor, kX, kY, 0.03f + 0.1f * (t - kHazard), 10);
            } else if (t >= kHazard - 0.6f) {
                NoCampo(q, Marca::TiroDoProfessor, kX, kY - (kHazard - t) * 1.0f);
            }
            int aceso = estagios;
            if (t >= kHazard) {
                aceso = 0;
                for (int n = 0; n < 14; ++n) {
                    const float sai = 0.1f + kEntre * static_cast<float>(n);
                    if (sai >= kHazard && sai <= t) aceso = Pipeline::Encher(aceso);
                }
            }
            // Os cinco estagios, empilhados do lado dele.
            for (int k = 0; k < Pipeline::kEstagios; ++k) {
                const float y = kY - 0.2f + 0.065f * static_cast<float>(k);
                const Marca cor = k < aceso ? Marca::Efeito : Marca::Apagado;
                Retangulo(q, cor, kX + 0.08f, y, kX + 0.16f, y + 0.05f);
                if (k < aceso) Tracar(q, cor, kX + 0.09f, y + 0.025f, kX + 0.15f, y + 0.025f);
            }
            if (t >= kHazard && t < kHazard + 0.6f) q.rotulos.push_back({"flush", kX + 0.28f, kY - 0.24f});
            else if (aceso >= Pipeline::kEstagios) q.rotulos.push_back({"cheio: 1,5x", kX + 0.3f, kY - 0.24f});
            else if (aceso > 0) q.rotulos.push_back({Pipeline::Estagio(aceso - 1), kX + 0.22f, kY - 0.2f + 0.065f * static_cast<float>(aceso - 1) + 0.025f});

            q.pontos.push_back({Marca::Aluno, kX, kY});
            q.legenda = t < 1.1f     ? "cada Dúvida enche um estágio"
                        : t < kHazard ? "cheio: 1,5 vez mais Dúvidas"
                                      : "levar tiro é um hazard: flush";
            return q;
        }

        Quadro PreviaDaPredicao(const float t) {
            Quadro q;
            constexpr float kProfY = 0.12f;
            constexpr float kRapidezDoProf = 0.2f;
            const auto profX = [kRapidezDoProf](const float s) { return 0.18f + kRapidezDoProf * s; };
            q.pontos.push_back({Marca::Professor, profX(t), kProfY});
            constexpr float kAlunoX = 0.32f;
            constexpr float kAlunoY = 0.84f;
            constexpr float kRapidez = 0.85f;
            for (int n = 0; n < 5; ++n) {
                const float sai = 0.15f + 0.5f * static_cast<float>(n);
                if (t < sai) break;
                const Vector2 de(kAlunoX, kAlunoY - 0.05f);
                const Vector2 agora(profX(sai), kProfY);
                const bool preve = Predicao::Preve(n);
                const Vector2 alvo = preve ? Predicao::Encontro(de, agora, Vector2(kRapidezDoProf, 0.0f), kRapidez) : agora;
                Vector2 rumo = alvo - de;
                const float distancia = rumo.Length();
                if (distancia < 1e-4f) continue;
                rumo = rumo * (1.0f / distancia);
                const float voo = (t - sai) * kRapidez;
                if (preve && voo >= distancia) {
                    if (voo < distancia + 0.25f) Circulo(q, Marca::Efeito, alvo.x, alvo.y, 0.03f + 0.3f * (voo - distancia), 10);
                    continue;
                }
                const Vector2 p = de + rumo * voo;
                NoCampo(q, Marca::Duvida, p.x, p.y);
                if (preve) {
                    // A previsao: o rumo tracejado e a mira onde ele vai estar.
                    for (float d = voo; d < distancia; d += 0.06f) {
                        const Vector2 a = de + rumo * d;
                        const Vector2 b = de + rumo * std::min(distancia, d + 0.03f);
                        Tracar(q, Marca::Efeito, a.x, a.y, b.x, b.y);
                    }
                    Circulo(q, Marca::Efeito, alvo.x, alvo.y, 0.025f, 10);
                    Tracar(q, Marca::Efeito, alvo.x - 0.04f, alvo.y, alvo.x + 0.04f, alvo.y);
                    Tracar(q, Marca::Efeito, alvo.x, alvo.y - 0.05f, alvo.x, alvo.y + 0.05f);
                    q.rotulos.push_back({"previsto", alvo.x, alvo.y + 0.1f});
                }
            }
            q.pontos.push_back({Marca::Aluno, kAlunoX, kAlunoY});
            q.legenda = t < 1.65f ? "a Dúvida reta chega onde ele estava"
                        : t < 2.6f ? "uma em quatro mira onde ele vai estar"
                                   : "e chega junto com ele";
            return q;
        }

        Quadro PreviaDoEcc(const float t) {
            Quadro q;
            constexpr float kX = 0.5f;
            constexpr float kY = 0.82f;
            q.pontos.push_back({Marca::Professor, kX, 0.12f});
            constexpr float kAcerto = 1.2f;
            constexpr float kCorrige = 0.6f;
            constexpr float kVolta = 2.0f;
            if (t >= 0.5f && t < kAcerto) NoCampo(q, Marca::TiroDoProfessor, kX, 0.2f + (t - 0.5f) / (kAcerto - 0.5f) * (kY - 0.2f));
            if (t >= kAcerto && t < kAcerto + 0.3f) Circulo(q, Marca::TiroDoProfessor, kX, kY, 0.03f + 0.1f * (t - kAcerto), 10);

            // O byte em cima dele, e o bit de paridade: o acerto vira um bit, e o ECC desvira.
            constexpr int kValor[Ecc::kBits] = {1, 0, 1, 1, 0, 0, 1, 0};
            constexpr int kVira = 3;
            constexpr float kCasa = 0.036f;
            const float x0 = kX - kCasa * (static_cast<float>(Ecc::kBits) + 1.5f) / 2.0f;
            constexpr float kTopo = kY - 0.2f;
            const bool armado = t < kAcerto;
            const bool virado = t >= kAcerto && t < kAcerto + kCorrige;
            for (int k = 0; k <= Ecc::kBits; ++k) {
                const bool paridade = k == Ecc::kBits;
                const float xa = x0 + kCasa * (static_cast<float>(k) + (paridade ? 0.5f : 0.0f));
                Marca cor = armado || t < kVolta ? Marca::Efeito : Marca::Apagado;
                int bit = paridade ? 0 : kValor[k];
                if (k == kVira && virado) {
                    cor = Marca::TiroDoProfessor;
                    bit = 1 - bit;
                }
                Retangulo(q, cor, xa + 0.004f, kTopo, xa + kCasa - 0.004f, kTopo + 0.06f);
                const float mx = xa + kCasa / 2.0f;
                if (bit == 1) Tracar(q, cor, mx, kTopo + 0.012f, mx, kTopo + 0.048f);
                else Circulo(q, cor, mx, kTopo + 0.03f, 0.007f, 6);
            }
            // Usado, ele enche de novo: a barra embaixo dos bits.
            if (t >= kVolta) {
                const float cheia = Fase(t, kVolta, kCicloDaPrevia + 0.6f);
                const float xFim = x0 + kCasa * (static_cast<float>(Ecc::kBits) + 1.5f);
                Tracar(q, Marca::Apagado, x0, kTopo + 0.085f, xFim, kTopo + 0.085f);
                Tracar(q, Marca::Efeito, x0, kTopo + 0.085f, x0 + (xFim - x0) * cheia, kTopo + 0.085f);
            }
            if (t >= kAcerto && t < kVolta) q.rotulos.push_back({virado ? "bit virado" : "ECC: corrigido", kX, kTopo - 0.07f});
            q.rotulos.push_back({"nota 80", kX + 0.3f, kY});

            q.pontos.push_back({Marca::Aluno, kX, kY});
            q.legenda = t < kAcerto ? "armado, o ECC guarda o próximo acerto"
                        : t < kVolta ? "o acerto vira um bit, e o ECC desvira"
                                     : "sem perder nota; arma de novo em 15 s";
            return q;
        }

        Quadro PreviaDoHlt(const float t) {
            Quadro q;
            constexpr float kParou = 1.0f;
            constexpr float kVoltou = 2.3f;
            // O relogio do professor para no HLT; o do aluno, nao.
            const float relogio = t < kParou ? t : (t < kVoltou ? kParou : t - (kVoltou - kParou));
            const auto profX = [](const float s) { return 0.5f + 0.15f * std::sin(s * 2.0f); };
            constexpr float kProfY = 0.16f;
            q.pontos.push_back({Marca::Professor, profX(relogio), kProfY});
            const bool parado = t >= kParou && t < kVoltou;

            // O clock em cima dele: a onda, que fica reta no HLT.
            if (parado) {
                Tracar(q, Marca::Efeito, 0.3f, 0.05f, 0.7f, 0.05f);
                q.rotulos.push_back({"HLT", 0.82f, 0.05f});
                Retangulo(q, Marca::Apagado, 0.01f, 0.01f, 0.99f, 0.99f);
            } else {
                OndaQuadrada(q, 0.3f, 0.7f, 0.05f, 4.0f, 0.04f);
            }

            // Os tiros em leque, no relogio dele: param onde estao.
            for (int n = 0; n < 16; ++n) {
                const float nasce = 0.12f * static_cast<float>(n);
                if (relogio < nasce) break;
                const float a = Math::Pi / 2.0f + 0.8f * std::sin(static_cast<float>(n) * 2.3f);
                const float d = (relogio - nasce) * 0.3f;
                NoCampo(q, Marca::TiroDoProfessor, profX(nasce) + std::cos(a) * d, kProfY + 0.05f + std::sin(a) * d * kAspecto);
            }

            q.pontos.push_back({Marca::Aluno, 0.5f + 0.22f * std::sin(Math::TwoPi * t / kCicloDaPrevia), 0.84f});
            q.legenda = t < kParou ? "a cada 18 s, HLT: o clock para"
                        : parado   ? "ele e os tiros dele congelam; você não"
                                   : "por 1,5 s, e o clock volta";
            return q;
        }

        Quadro PreviaDaTuring(const float t) {
            Quadro q;
            q.pontos.push_back({Marca::Professor, 0.5f, 0.12f});
            constexpr float kX = 0.5f;
            constexpr float kY = 0.88f;
            constexpr float kFitaY = 0.76f;
            constexpr float kCasaL = 0.07f;
            constexpr float kPassoP = 0.08f;
            constexpr float kSobe = 0.55f;
            const float x0 = kX - kCasaL * static_cast<float>(Turing::kCasas) / 2.0f;
            const auto centro = [&](const int casa) { return x0 + kCasaL * (static_cast<float>(casa) + 0.5f); };
            const int passo = static_cast<int>(t / kPassoP);
            // As Duvidas que ja sairam: cada 1 lido, subindo da casa.
            for (int n = 0; n <= passo; ++n) {
                const int casa = Turing::Cabeca(n);
                if (!Turing::Um(casa, Turing::Uns(n / Turing::kPassosPorVolta))) continue;
                NoCampo(q, Marca::Duvida, centro(casa), kFitaY - 0.04f - kSobe * (t - kPassoP * static_cast<float>(n)));
            }
            // A fita: as casas, os 1 cheios, a cabeca em cima da casa lida e o estado no fim da fita.
            const int uns = Turing::Uns(passo / Turing::kPassosPorVolta);
            for (int casa = 0; casa < Turing::kCasas; ++casa) {
                const float c = centro(casa);
                Retangulo(q, Marca::Efeito, c - kCasaL * 0.42f, kFitaY - 0.025f, c + kCasaL * 0.42f, kFitaY + 0.025f);
                if (Turing::Um(casa, uns)) q.pontos.push_back({Marca::Efeito, c, kFitaY});
            }
            const float cabeca = centro(Turing::Cabeca(passo));
            Tracar(q, Marca::Efeito, cabeca - 0.02f, kFitaY - 0.06f, cabeca + 0.02f, kFitaY - 0.06f);
            Tracar(q, Marca::Efeito, cabeca - 0.02f, kFitaY - 0.06f, cabeca, kFitaY - 0.035f);
            Tracar(q, Marca::Efeito, cabeca + 0.02f, kFitaY - 0.06f, cabeca, kFitaY - 0.035f);
            q.rotulos.push_back({"q" + std::to_string(Turing::Estado(passo)), centro(Turing::kCasas) + 0.03f, kFitaY});
            q.pontos.push_back({Marca::Aluno, kX, kY});
            q.legenda = t < 1.1f ? "a cabeça anda na fita, de ponta a ponta"
                        : t < 2.2f ? "cada 1 lido solta uma Dúvida"
                                   : "a cada volta, mais um 1 na fita";
            return q;
        }

        Quadro PreviaDoKleene(const float t) {
            Quadro q;
            q.pontos.push_back({Marca::Professor, 0.5f, 0.12f});
            constexpr float kY = 0.84f;
            constexpr float kRapidez = 0.2f;
            constexpr float kVira = 2.3f;
            const float arranque = Kleene::kLetra * static_cast<float>(Kleene::kParaArrancar);
            const float rapida = kRapidez * Kleene::kFator;
            const auto xEm = [&](const float s) {
                if (s < arranque) return 0.12f + kRapidez * s;
                if (s < kVira) return 0.12f + kRapidez * arranque + rapida * (s - arranque);
                return 0.12f + kRapidez * arranque + rapida * (kVira - arranque) - kRapidez * (s - kVira);
            };
            const float x = xEm(t);
            // A palavra: uma letra a cada kLetra andando para o mesmo lado; virar zera.
            const float desde = t < kVira ? 0.0f : kVira;
            const int letras = std::min(Kleene::kMaximo, static_cast<int>((t - desde) / Kleene::kLetra));
            for (int k = 1; k <= letras; ++k) {
                q.pontos.push_back({Marca::Efeito, xEm(desde + Kleene::kLetra * static_cast<float>(k)), kY + 0.06f});
            }
            q.rotulos.push_back({letras == 0 ? "ε" : std::string(static_cast<std::size_t>(std::min(letras, 5)), 'a'), x, kY - 0.1f});
            const bool arrancou = t < kVira && letras >= Kleene::kParaArrancar;
            if (arrancou) {
                q.rotulos.push_back({"a*", x, kY - 0.18f});
                Tracar(q, Marca::Efeito, x - 0.09f, kY - 0.02f, x - 0.04f, kY - 0.02f);
                Tracar(q, Marca::Efeito, x - 0.09f, kY + 0.02f, x - 0.04f, kY + 0.02f);
            }
            q.pontos.push_back({Marca::Aluno, x, kY});
            q.legenda = t < arranque ? "andando para o mesmo lado, a palavra cresce"
                        : t < kVira  ? "com quatro letras, a*: você arranca"
                                     : "virar ou parar zera a palavra";
            return q;
        }

        Quadro PreviaDoNaoDeterminismo(const float t) {
            Quadro q;
            q.pontos.push_back({Marca::Professor, 0.5f, 0.12f});
            constexpr float kY = 0.84f;
            constexpr float kAbre = 0.7f;
            constexpr float kAcerto = 2.0f;
            const float x = 0.3f + 0.08f * std::sin(Math::TwoPi * t / kCicloDaPrevia);
            const Vector2 espelho = NaoDeterminismo::Espelho(Vector2(x, kY), 0.0f, 1.0f);
            const bool ramo = t >= kAbre && t < kAcerto;
            // O tiro do professor que vem no aluno.
            const float tiroY = 0.2f + (kY - 0.2f) * Fase(t, kAcerto - 1.0f, kAcerto);
            if (t >= kAcerto - 1.0f && t < kAcerto) q.pontos.push_back({Marca::TiroDoProfessor, x, tiroY});
            // As Duvidas: do aluno sempre, e do espelho junto no ramo.
            for (int n = 0; n < 12; ++n) {
                const float sai = 0.25f * static_cast<float>(n);
                if (t < sai) break;
                const float y = kY - 0.06f - 0.7f * (t - sai);
                const float de = sai < kAcerto ? x : espelho.x;
                NoCampo(q, Marca::Duvida, de, y);
                if (sai >= kAbre && sai < kAcerto) NoCampo(q, Marca::Duvida, espelho.x, y);
            }
            if (ramo) {
                q.pontos.push_back({Marca::Apagado, espelho.x, kY});
                Tracejado(q, Marca::Efeito, x + 0.04f, kY, espelho.x - 0.04f, kY, 0.02f);
                q.rotulos.push_back({"ε", 0.5f, kY - 0.05f});
            }
            const bool depois = t >= kAcerto;
            if (depois && t < kAcerto + 0.5f) {
                Xis(q, Marca::Efeito, x, kY, 0.03f);
                Circulo(q, Marca::Efeito, espelho.x, kY, 0.05f);
                Circulo(q, Marca::Efeito, espelho.x, kY, 0.065f);
            }
            q.pontos.push_back({Marca::Aluno, depois ? espelho.x : x, kY});
            q.legenda = t < kAbre ? "a cada 12 s, o ramo: você em dois estados"
                        : ramo    ? "o espelho anda espelhado e atira junto"
                                  : "o acerto rejeita o seu ramo: você segue no outro";
            return q;
        }

        Quadro PreviaDoRejeita(const float t) {
            Quadro q;
            constexpr float kProfX = 0.5f;
            constexpr float kProfY = 0.12f;
            q.pontos.push_back({Marca::Professor, kProfX, kProfY});
            constexpr float kX = 0.5f;
            constexpr float kY = 0.84f;
            constexpr float kLe = 1.4f;
            constexpr float kVolta = 1.8f;
            // Seis tiros caindo em volta do aluno; na leitura, os perto viram X e voltam como Duvida.
            const float xs[6] = {0.3f, 0.42f, 0.55f, 0.66f, 0.2f, 0.8f};
            const float caem[6] = {0.0f, 0.15f, 0.3f, 0.1f, 0.25f, 0.05f};
            for (int k = 0; k < 6; ++k) {
                const float y = 0.2f + 0.28f * std::min(t, kLe) - caem[k] + 0.3f;
                const bool perto = std::fabs(xs[k] - kX) < 0.2f;
                if (!perto || t < kLe) {
                    NoCampo(q, Marca::TiroDoProfessor, xs[k], y);
                    continue;
                }
                if (t < kVolta) {
                    Tracar(q, Marca::Efeito, kX, kY - 0.05f, xs[k], y);
                    Xis(q, Marca::Efeito, xs[k], y, 0.018f);
                    continue;
                }
                const float u = Fase(t, kVolta, kVolta + 0.8f);
                NoCampo(q, Marca::Duvida, xs[k] + (kProfX - xs[k]) * u, y + (kProfY + 0.05f - y) * u);
            }
            if (t >= kLe - 0.2f && t < kVolta + 0.4f) {
                // O diagrama: tres estados em volta do aluno e as transicoes.
                for (int k = 0; k < 3; ++k) {
                    const float a = Math::Pi * (1.15f + 0.35f * static_cast<float>(k));
                    Circulo(q, Marca::Efeito, kX + 0.13f * std::cos(a), kY + 0.13f * std::sin(a), 0.022f, 8);
                }
                q.rotulos.push_back({"rejeita", kX, kY - 0.22f});
            }
            q.pontos.push_back({Marca::Aluno, kX, kY});
            q.legenda = t < kLe ? "a cada 10 s, o autômato lê os tiros perto"
                        : t < kVolta ? "cada um é rejeitado"
                                     : "e volta como Dúvida no professor";
            return q;
        }

        Quadro PreviaDoEstadoMorto(const float t) {
            Quadro q;
            constexpr float kProfX = 0.5f;
            constexpr float kProfY = 0.12f;
            q.pontos.push_back({Marca::Professor, kProfX, kProfY});
            constexpr float kComeca = 1.1f;
            constexpr float kAcaba = 2.6f;
            constexpr float kEntre = 0.1f;
            const bool morto = t >= kComeca && t < kAcaba;
            for (int n = 0; n < 32; ++n) {
                const float nasce = kEntre * static_cast<float>(n);
                if (t < nasce) break;
                const bool naoNasceu = nasce >= kComeca && nasce < kAcaba;
                if (naoNasceu) {
                    if (t - nasce < 0.25f) Xis(q, Marca::Efeito, kProfX, kProfY + 0.08f, 0.018f);
                    continue;
                }
                const float a = Math::Pi / 2.0f + 0.9f * std::sin(static_cast<float>(n) * 1.9f);
                const float d = (t - nasce) * 0.32f;
                NoCampo(q, Marca::TiroDoProfessor, kProfX + std::cos(a) * d, kProfY + 0.06f + std::sin(a) * d * kAspecto);
            }
            if (morto) {
                // O estado em volta dele, com a volta em si mesmo.
                Circulo(q, Marca::Efeito, kProfX, kProfY, 0.1f, 16);
                Circulo(q, Marca::Efeito, kProfX + 0.1f, kProfY - 0.07f, 0.035f, 10);
                q.rotulos.push_back({"morto", kProfX - 0.18f, kProfY});
                q.rotulos.push_back({"Σ", kProfX + 0.17f, kProfY - 0.1f});
            }
            q.pontos.push_back({Marca::Aluno, 0.5f + 0.22f * std::sin(Math::TwoPi * t / kCicloDaPrevia), 0.86f});
            q.legenda = t < kComeca ? "o professor atira"
                        : morto     ? "estado morto: nenhum tiro dele nasce"
                                    : "por 1,5 s, a cada 14 s";
            return q;
        }

        Quadro PreviaDaDivisao(const float t) {
            Quadro q;
            q.pontos.push_back({Marca::Professor, 0.5f, 0.12f});
            constexpr float kX = 0.5f;
            constexpr float kY = 0.86f;
            constexpr float kSai = 0.2f;
            constexpr float kSobe = 0.32f;
            constexpr float kPrimeira = 0.9f;
            constexpr float kSegunda = 1.7f;
            constexpr float kAbre = 0.16f;
            const auto altura = [&](const float s) { return kY - 0.06f - kSobe * (s - kSai); };
            if (t >= kSai && t < kPrimeira) NoCampo(q, Marca::Duvida, kX, altura(t));
            if (t >= kPrimeira) {
                // A primeira divisao: o traco da recursao ate as filhas, e cada filha se divide de novo.
                const float y1 = altura(kPrimeira);
                q.rotulos.push_back({"÷", kX, y1 + 0.05f});
                for (const float lado : {-1.0f, 1.0f}) {
                    const float ate = std::min(t, kSegunda);
                    const float x1 = kX + lado * kAbre * (ate - kPrimeira);
                    Tracar(q, Marca::Efeito, kX, y1, x1, altura(ate));
                    if (t < kSegunda) {
                        NoCampo(q, Marca::Duvida, x1, altura(t));
                        continue;
                    }
                    for (const float lado2 : {-1.0f, 1.0f}) {
                        const float x2 = x1 + lado2 * kAbre * 0.6f * (t - kSegunda);
                        Tracar(q, Marca::Efeito, x1, altura(kSegunda), x2, altura(t));
                        NoCampo(q, Marca::Duvida, x2, altura(t));
                    }
                }
                if (t >= kSegunda) q.rotulos.push_back({"n/4", kX, altura(kSegunda) + 0.05f});
            }
            q.pontos.push_back({Marca::Aluno, kX, kY});
            q.legenda = t < kPrimeira  ? "uma Dúvida em cada quatro se divide"
                        : t < kSegunda ? "no meio do voo, vira duas"
                                       : "que viram quatro";
            return q;
        }

        Quadro PreviaDoGuloso(const float t) {
            Quadro q;
            constexpr float kProfX = 0.5f;
            constexpr float kProfY = 0.12f;
            q.pontos.push_back({Marca::Professor, kProfX, kProfY});
            constexpr float kX = 0.5f;
            constexpr float kY = 0.86f;
            // Tres derrubaveis; a gulosa vai sempre no mais perto dela: o A, o C, o B e o professor.
            const float alvos[4][2] = {{0.3f, 0.5f}, {0.42f, 0.24f}, {0.66f, 0.36f}, {kProfX, kProfY + 0.05f}};
            constexpr float kPerna = 0.6f;
            constexpr float kSai = 0.3f;
            const int perna = std::clamp(static_cast<int>((t - kSai) / kPerna), 0, 3);
            for (int k = 0; k < 3; ++k) {
                if (t < kSai + kPerna * static_cast<float>(k + 1)) {
                    q.pontos.push_back({Marca::TiroDoProfessor, alvos[k][0], alvos[k][1]});
                }
            }
            if (t >= kSai) {
                const float u = std::min(1.0f, (t - kSai - kPerna * static_cast<float>(perna)) / kPerna);
                const float x0 = perna == 0 ? kX : alvos[perna - 1][0];
                const float y0 = perna == 0 ? kY - 0.06f : alvos[perna - 1][1];
                const float x = x0 + (alvos[perna][0] - x0) * u;
                const float y = y0 + (alvos[perna][1] - y0) * u;
                if (u < 1.0f || perna < 3) {
                    NoCampo(q, Marca::Duvida, x, y);
                    Tracejado(q, Marca::Efeito, x, y, alvos[perna][0], alvos[perna][1], 0.015f);
                    q.rotulos.push_back({"min", x + 0.07f, y});
                }
            }
            q.pontos.push_back({Marca::Aluno, kX, kY});
            q.legenda = t < kSai + kPerna     ? "uma Dúvida em cada três é gulosa"
                        : t < kSai + 3 * kPerna ? "vai sempre no derrubável mais perto"
                                                : "sem nenhum à vista, vai no professor";
            return q;
        }

        Quadro PreviaDaAmortizada(const float t) {
            Quadro q;
            q.pontos.push_back({Marca::Professor, 0.5f, 0.12f});
            constexpr float kY = 0.84f;
            constexpr float kParado = 1.6f;
            constexpr float kMoeda = 0.36f;
            constexpr float kRapidez = 0.28f;
            const float x = t < kParado ? 0.15f : 0.15f + kRapidez * Amortizada::kFator * (t - kParado);
            // Parado, uma moeda a cada kMoeda; andando, cada uma paga kMoeda de corrida.
            const int juntas = std::min(Amortizada::kMoedas, static_cast<int>(std::min(t, kParado) / kMoeda));
            const int gastas = t < kParado ? 0 : std::min(juntas, 1 + static_cast<int>((t - kParado) / kMoeda));
            const int moedas = juntas - gastas;
            for (int k = 0; k < moedas; ++k) {
                Circulo(q, Marca::Efeito, x - 0.07f, kY + 0.05f - 0.035f * static_cast<float>(k), 0.014f, 8);
            }
            if (t >= kParado) {
                // A que se gasta sobe e some; atras, o rastro da corrida.
                const float u = std::fmod(t - kParado, kMoeda) / kMoeda;
                q.pontos.push_back({Marca::Efeito, x - 0.07f, kY - 0.02f - 0.1f * u});
                Tracar(q, Marca::Efeito, std::max(0.03f, x - 0.18f), kY + 0.02f, x - 0.04f, kY + 0.02f);
            }
            q.rotulos.push_back({"Φ = " + std::to_string(moedas), x - 0.07f, kY - 0.16f});
            q.pontos.push_back({Marca::Aluno, x, kY});
            q.legenda = t < kParado ? "parado, você junta crédito: Φ"
                                    : "andando, cada moeda paga a corrida";
            return q;
        }

        Quadro PreviaDasRainhas(const float t) {
            Quadro q;
            q.pontos.push_back({Marca::Professor, 0.5f, 0.1f});
            constexpr float kX = 0.5f;
            constexpr float kY = 0.68f;
            constexpr float kCasaP = 0.09f;
            constexpr float kAgem = 1.3f;
            constexpr float kApaga = 0.7f;
            const float lado = kCasaP * static_cast<float>(NRainhas::kN);
            const float x0 = kX - lado / 2.0f;
            const float y0 = kY - lado / 2.0f;
            const NRainhas::Tabuleiro rainhas = NRainhas::Solucao(0);
            const bool agindo = t >= kAgem;
            // Os tiros caindo; com as rainhas, os que estao nas linhas delas viram x.
            const float xs[7] = {0.33f, 0.41f, 0.47f, 0.56f, 0.62f, 0.68f, 0.38f};
            for (int k = 0; k < 7; ++k) {
                const float y = 0.22f + 0.1f * static_cast<float>(k % 4) + 0.15f * std::min(t, kAgem);
                const Vector2 noTabuleiro((xs[k] - x0) / kCasaP * NRainhas::kCasa, (y - y0) / kCasaP * NRainhas::kCasa);
                const bool naMira = NRainhas::NaMira(rainhas, noTabuleiro, 0.22f * NRainhas::kCasa);
                if (agindo && naMira) {
                    if (t < kAgem + kApaga) Xis(q, Marca::Efeito, xs[k], y, 0.014f);
                    continue;
                }
                NoCampo(q, Marca::TiroDoProfessor, xs[k], y);
            }
            if (agindo) {
                // O tabuleiro em pontilhado, as rainhas e, por um instante, as linhas delas.
                for (int k = 0; k <= NRainhas::kN; ++k) {
                    const float a = static_cast<float>(k) * kCasaP;
                    Tracejado(q, Marca::Efeito, x0 + a, y0, x0 + a, y0 + lado, 0.012f);
                    Tracejado(q, Marca::Efeito, x0, y0 + a, x0 + lado, y0 + a, 0.012f);
                }
                for (int linha = 0; linha < NRainhas::kN; ++linha) {
                    const float cx = x0 + (static_cast<float>(rainhas[static_cast<std::size_t>(linha)]) + 0.5f) * kCasaP;
                    const float cy = y0 + (static_cast<float>(linha) + 0.5f) * kCasaP;
                    // A coroa: tres pontas.
                    Tracar(q, Marca::Aluno, cx - 0.02f, cy + 0.02f, cx + 0.02f, cy + 0.02f);
                    Tracar(q, Marca::Aluno, cx - 0.02f, cy + 0.02f, cx - 0.02f, cy - 0.02f);
                    Tracar(q, Marca::Aluno, cx + 0.02f, cy + 0.02f, cx + 0.02f, cy - 0.02f);
                    Tracar(q, Marca::Aluno, cx - 0.02f, cy - 0.02f, cx, cy);
                    Tracar(q, Marca::Aluno, cx + 0.02f, cy - 0.02f, cx, cy);
                    if (t < kAgem + kApaga) Tracar(q, Marca::Efeito, x0, cy, x0 + lado, cy);
                }
            }
            q.pontos.push_back({Marca::Aluno, kX, kY + 0.01f});
            q.legenda = t < kAgem             ? "os tiros caem em volta de você"
                        : t < kAgem + kApaga ? "quatro rainhas, sem se atacar"
                                             : "apagam os tiros nas linhas delas";
            return q;
        }

        Quadro PreviaDaParticao(const float t) {
            Quadro q;
            constexpr float kProfX = 0.5f;
            constexpr float kProfY = 0.1f;
            q.pontos.push_back({Marca::Professor, kProfX, kProfY});
            constexpr float kX = 0.5f;
            constexpr float kY = 0.86f;
            constexpr float kAge = 1.1f;
            constexpr float kCorredorP = 0.1f;
            const bool agindo = t >= kAge;
            const float xs[8] = {0.42f, 0.47f, 0.52f, 0.57f, 0.36f, 0.64f, 0.5f, 0.45f};
            for (int k = 0; k < 8; ++k) {
                const float y = 0.35f + 0.06f * static_cast<float>(k);
                float x = xs[k];
                if (agindo && std::fabs(x - kX) < kCorredorP) {
                    const float lado = x > kX ? 1.0f : -1.0f;
                    x = lado > 0.0f ? std::min(x + 0.4f * (t - kAge), kX + kCorredorP)
                                    : std::max(x - 0.4f * (t - kAge), kX - kCorredorP);
                }
                NoCampo(q, Marca::TiroDoProfessor, x, y);
            }
            if (agindo) {
                // A linha do pivo sobe do aluno, e as bordas do corredor.
                const float topo = kY - (kY - 0.3f) * Fase(t, kAge, kAge + 0.3f);
                Tracar(q, Marca::Aluno, kX, kY - 0.04f, kX, topo);
                Tracejado(q, Marca::Efeito, kX - kCorredorP, kY - 0.04f, kX - kCorredorP, 0.3f, 0.015f);
                Tracejado(q, Marca::Efeito, kX + kCorredorP, kY - 0.04f, kX + kCorredorP, 0.3f, 0.015f);
                q.rotulos.push_back({"pivô", kX, 0.26f});
            }
            for (int n = 0; agindo && n < 6; ++n) {
                const float sai = kAge + 0.35f + 0.25f * static_cast<float>(n);
                if (t >= sai) NoCampo(q, Marca::Duvida, kX, kY - 0.06f - 0.7f * (t - sai));
            }
            q.pontos.push_back({Marca::Aluno, kX, kY});
            q.legenda = t < kAge          ? "os tiros acima de você"
                        : t < kAge + 0.8f ? "você vira o pivô: eles deslizam para os lados"
                                          : "e abre um corredor até o professor";
            return q;
        }

        Quadro PreviaDoCss(const float t) {
            Quadro q;
            q.pontos.push_back({Marca::Professor, 0.5f, 0.12f});
            constexpr float kY = 0.84f;
            const float terco = kCicloDaPrevia / 3.0f;
            const auto media = static_cast<Css::Media>(std::min(2, static_cast<int>(t / terco)));
            const float desde = t - terco * static_cast<float>(static_cast<int>(media));
            const float x = media == Css::Media::Andando ? 0.3f + 0.35f * desde / terco : 0.5f;
            for (int n = 0; n < 4; ++n) {
                const float sai = 0.25f * static_cast<float>(n);
                if (desde < sai) break;
                const float y = kY - 0.06f - 0.55f * (desde - sai);
                if (media == Css::Media::Parado) {
                    // display: grid - quatro em bloco.
                    for (const float dx : {-0.012f, 0.012f}) {
                        for (const float dy : {-0.012f, 0.012f}) NoCampo(q, Marca::Duvida, x + dx, y + dy);
                    }
                } else if (media == Css::Media::Foco) {
                    // width: 200% - largas.
                    NoCampo(q, Marca::Duvida, x - 0.015f, y);
                    NoCampo(q, Marca::Duvida, x + 0.015f, y);
                } else if (desde - sai < 0.45f) {
                    // transform: rotate - uma volta em torno do aluno.
                    const float a = -Math::Pi / 2.0f + Math::TwoPi * (desde - sai) / 0.45f;
                    NoCampo(q, Marca::Duvida, x + 0.07f * std::cos(a), kY + 0.07f * kAspecto * std::sin(a));
                } else {
                    NoCampo(q, Marca::Duvida, x, kY - 0.1f - 0.55f * (desde - sai - 0.45f));
                }
            }
            q.rotulos.push_back({Css::Regra(media), x, kY - 0.13f});
            q.pontos.push_back({Marca::Aluno, x, kY});
            q.legenda = media == Css::Media::Parado    ? "@media (parado)"
                        : media == Css::Media::Andando ? "@media (andando)"
                                                       : "@media (foco)";
            return q;
        }

        Quadro PreviaDaPromise(const float t) {
            Quadro q;
            constexpr float kProfX = 0.6f;
            constexpr float kProfY = 0.12f;
            q.pontos.push_back({Marca::Professor, kProfX, kProfY});
            constexpr float kX = 0.4f;
            constexpr float kY = 0.86f;
            constexpr float kPara = 0.6f;
            constexpr float kResolve = 1.9f;
            constexpr float kParadaY = 0.5f;
            if (t < kPara) {
                NoCampo(q, Marca::Duvida, kX, kY - 0.06f - (kY - 0.06f - kParadaY) * t / kPara);
            } else if (t < kResolve) {
                q.pontos.push_back({Marca::Duvida, kX, kParadaY});
                q.rotulos.push_back({"pending", kX + 0.12f, kParadaY});
            } else {
                const float u = std::min(1.0f, (t - kResolve) / 0.35f);
                if (u < 1.0f) q.pontos.push_back({Marca::Duvida, kX + (kProfX - kX) * u, kParadaY + (kProfY + 0.05f - kParadaY) * u});
                if (t < kResolve + 0.8f) q.rotulos.push_back({".then()", kX, kParadaY - 0.08f});
            }
            // O derrubavel que encosta na pendente cai.
            constexpr float kEncosta = 1.3f;
            const float dx = 0.25f * (1.0f - Fase(t, 0.3f, kEncosta));
            if (t < kEncosta) q.pontos.push_back({Marca::TiroDoProfessor, kX + dx, kParadaY});
            else if (t < kEncosta + 0.35f) Xis(q, Marca::Efeito, kX + 0.02f, kParadaY, 0.016f);
            q.pontos.push_back({Marca::Aluno, kX, kY});
            q.legenda = t < kPara      ? "uma Dúvida em cada quatro é uma promessa"
                        : t < kResolve ? "pendente, ela já derruba o que encostar"
                                       : "resolvida, sai duas vezes mais rápida";
            return q;
        }

        Quadro PreviaDaTransition(const float t) {
            Quadro q;
            q.pontos.push_back({Marca::Professor, 0.5f, 0.12f});
            constexpr float kY = 0.8f;
            constexpr float kVira = 1.2f;
            constexpr float kImpulsoP = 0.3f;
            constexpr float kRapidez = 0.3f;
            // Vai para a direita, vira; a meia-volta e um impulso que acaba em ease-out.
            float x = 0.2f + kRapidez * std::min(t, kVira);
            if (t > kVira) {
                const float s = t - kVira;
                const float rapido = std::min(s, kImpulsoP);
                x -= kRapidez * Transition::kFator * rapido + kRapidez * std::max(0.0f, s - kImpulsoP);
                x = std::max(0.08f, x);
            }
            if (t >= kVira && t < kVira + 0.7f) {
                // A curva do ease-out atras do aluno.
                const float x0 = 0.2f + kRapidez * kVira;
                for (int k = 0; k < 6; ++k) {
                    const float a = static_cast<float>(k) / 6.0f;
                    const float b = static_cast<float>(k + 1) / 6.0f;
                    const auto ease = [](const float u) { return 1.0f - (1.0f - u) * (1.0f - u); };
                    Tracar(q, Marca::Efeito, x0 + 0.04f - 0.12f * a, kY + 0.08f - 0.08f * ease(a), x0 + 0.04f - 0.12f * b,
                           kY + 0.08f - 0.08f * ease(b));
                }
                q.rotulos.push_back({"transition", x0, kY - 0.12f});
            }
            q.pontos.push_back({Marca::Aluno, x, kY});
            q.legenda = t < kVira               ? "andando para um lado"
                        : t < kVira + kImpulsoP ? "a meia-volta não freia: é impulso"
                                                : "no máximo uma a cada 1 s";
            return q;
        }

        Quadro PreviaDo404(const float t) {
            Quadro q;
            constexpr float kProfX = 0.5f;
            constexpr float kProfY = 0.12f;
            q.pontos.push_back({Marca::Professor, kProfX, kProfY});
            constexpr float kX = 0.5f;
            constexpr float kY = 0.8f;
            constexpr float kComeca = 0.9f;
            constexpr float kAcaba = 2.4f;
            const bool fora = t >= kComeca && t < kAcaba;
            // Os tiros vem no aluno; no 404, passam por ele.
            for (int n = 0; n < 8; ++n) {
                const float sai = 0.35f * static_cast<float>(n) - 0.6f;
                const float y = kProfY + 0.05f + 0.55f * (t - sai);
                const bool chegou = y >= kY - 0.03f;
                if (chegou && !(sai + (kY - kProfY - 0.08f) / 0.55f >= kComeca && sai + (kY - kProfY - 0.08f) / 0.55f < kAcaba)) continue;
                NoCampo(q, Marca::TiroDoProfessor, kX + 0.01f * static_cast<float>(n % 3 - 1), y);
            }
            if (fora) {
                Circulo(q, Marca::Efeito, kX, kY, 0.05f, 10);
                q.rotulos.push_back({"404", kX, kY - 0.12f});
                q.rotulos.push_back({"?", kX + 0.07f, kY + 0.06f});
            }
            q.pontos.push_back({fora ? Marca::Apagado : Marca::Aluno, kX, kY});
            if (fora) q.pontos.push_back({Marca::Aluno, kX, kY + 0.002f});
            q.legenda = t < kComeca ? "os tiros vêm em você"
                        : fora      ? "404 Not Found: eles passam sem achar ninguém"
                                    : "a cada 15 s, por 1,5 s";
            return q;
        }

        Quadro PreviaDo301(const float t) {
            Quadro q;
            constexpr float kProfX = 0.5f;
            constexpr float kProfY = 0.12f;
            q.pontos.push_back({Marca::Professor, kProfX, kProfY});
            constexpr float kX = 0.5f;
            constexpr float kY = 0.86f;
            constexpr float kRedireciona = 1.3f;
            const float xs[5] = {0.36f, 0.45f, 0.55f, 0.63f, 0.2f};
            for (int k = 0; k < 5; ++k) {
                const float desce = 0.3f + 0.3f * std::min(t, kRedireciona) + 0.05f * static_cast<float>(k % 2);
                const bool perto = std::fabs(xs[k] - kX) < 0.16f;
                if (t < kRedireciona || !perto) {
                    NoCampo(q, Marca::TiroDoProfessor, xs[k], desce);
                    continue;
                }
                // Meia-volta: para o outro lado e para cima.
                const float s = t - kRedireciona;
                const float lado = xs[k] < kX ? -1.0f : 1.0f;
                const float x = xs[k] + lado * 0.15f * s;
                const float y = desce - 0.4f * s;
                NoCampo(q, Marca::TiroDoProfessor, x, y);
                if (s < 0.5f) Tracar(q, Marca::Efeito, xs[k], desce, x, y);
            }
            if (t >= kRedireciona && t < kRedireciona + 0.9f) q.rotulos.push_back({"301", kX, kY - 0.2f});
            q.pontos.push_back({Marca::Aluno, kX, kY});
            q.legenda = t < kRedireciona          ? "os tiros vêm perto de você"
                        : t < kRedireciona + 0.6f ? "301 Moved Permanently"
                                                  : "eles dão meia-volta e sobem";
            return q;
        }
    }

    Quadro Previa(const Id id, const float tempo) {
        const float t = std::fmod(std::max(0.0f, tempo), kCicloDaPrevia);
        switch (id) {
            case Id::ArvoreDeBusca: return PreviaDaArvore(t);
            case Id::Overclock:     return PreviaDoOverclock(t);
            case Id::Agentes:       return PreviaDosAgentes(t);
            case Id::Retropropagacao: return PreviaDaRetropropagacao(t);
            case Id::Gradiente:     return PreviaDoGradiente(t);
            case Id::Guardrails:    return PreviaDosGuardrails(t);
            case Id::Alucinacao:    return PreviaDaAlucinacao(t);
            case Id::Snapshot:      return PreviaDoSnapshot(t);
            case Id::Select:        return PreviaDoSelect(t);
            case Id::Indice:        return PreviaDoIndice(t);
            case Id::Rollback:      return PreviaDoRollback(t);
            case Id::Distinct:      return PreviaDoDistinct(t);
            case Id::Limit:         return PreviaDoLimit(t);
            case Id::FilaCircular:  return PreviaDaFila(t);
            case Id::Lista:         return PreviaDaLista(t);
            case Id::Heap:          return PreviaDaHeap(t);
            case Id::Pilha:         return PreviaDaPilha(t);
            case Id::Pipeline:      return PreviaDoPipeline(t);
            case Id::Predicao:      return PreviaDaPredicao(t);
            case Id::Ecc:           return PreviaDoEcc(t);
            case Id::Hlt:           return PreviaDoHlt(t);
            case Id::Turing:        return PreviaDaTuring(t);
            case Id::Kleene:        return PreviaDoKleene(t);
            case Id::NaoDeterminismo: return PreviaDoNaoDeterminismo(t);
            case Id::Rejeita:       return PreviaDoRejeita(t);
            case Id::EstadoMorto:   return PreviaDoEstadoMorto(t);
            case Id::Divisao:       return PreviaDaDivisao(t);
            case Id::Guloso:        return PreviaDoGuloso(t);
            case Id::Amortizada:    return PreviaDaAmortizada(t);
            case Id::NRainhas:      return PreviaDasRainhas(t);
            case Id::Particao:      return PreviaDaParticao(t);
            case Id::Css:           return PreviaDoCss(t);
            case Id::Promise:       return PreviaDaPromise(t);
            case Id::Transition:    return PreviaDaTransition(t);
            case Id::NaoEncontrado: return PreviaDo404(t);
            case Id::Redirecionado: return PreviaDo301(t);
            // O combo nao tem carta: vem junto com a terceira da classe (S12).
            case Id::Compilacao:
            case Id::Cache:
            case Id::Redundancia:
            case Id::Interrupcao:   return {};
        }
        return {};
    }
}
