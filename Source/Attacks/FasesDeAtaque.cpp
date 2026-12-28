//
// Fases de ataque de um chefe, lidas de texto JSON.
//

#include "FasesDeAtaque.h"

#include <optional>

#include <algorithm>
#include <cstdio>
#include <limits>

#include "../Regras/Tabela.h"

#include "../Motor/JsonDeDados.h"

namespace {

    using LeituraDeJson::Contem;
    using LeituraDeJson::Numero;
    using LeituraDeJson::Texto;

    const std::vector<std::string> kEstrategias = {
        "CircleSpreadAttack", "WaveAttack", "ConsultaAttack",
        "CaixaAttack",
        "PontosAttack", "TokenAttack", "PalavraAttack"
    };
    const std::vector<std::string> kMovimentos = {
        "RandomWander", "HoverAbovePlayer", "GoToCenter",
        // As tres do "o movimento e o ataque" - ver MovementStrategies.h.
        "Orbitar", "Varredura", "Mergulho",
        // A escada da cascata - ver Escada.h.
        "Escada",
        // O registrador de deslocamento e o clock do Ricardo - ver Logica.h
        // e Relogio.h.
        "Deslocamento", "OndaQuadrada",
        // O professor que diz para onde vai (Boss::AlvoDoMovimento).
        "Conduzido"
    };

    /// Os nomes aceitos, para a mensagem de erro: "A, B ou C".
    std::string Aceitos(const std::vector<std::string>& nomes) {
        std::string s;
        for (size_t i = 0; i < nomes.size(); ++i) {
            if (i > 0) s += (i + 1 == nomes.size()) ? " ou " : ", ";
            s += nomes[i];
        }
        return s;
    }
    const std::vector<std::string> kEixosDeConsulta = {"Linha", "Coluna"};
    const std::vector<std::string> kGatilhos = {"notificacao", "consulta", "agir", "nuvens", "portas",
                                                "contador", "estagios", "buscar", "lw", "sw", "add", "addi",
                                                "acender", "estados", "diagrama", "ler_a", "ler_b",
                                                "aceita", "rejeita", "metade", "triplo",
                                                "parou", "escrever", "apagar", "reescrever", "reler", "pare", "cursor", "tarefa", "questao", "rascunho", "alvo", "capivara", "push", "estourar", "baldes",
                                                "chave", "percorrer", "nulo", "no", "visitar", "folha_nula",
                                                "achado", "aresta", "elemento", "trocar", "assentar",
                                                "cabecalho", "registro", "marcar", "selecionar",
                                                "projetar", "celula", "selo", "caco",
                                                "placa", "pedido", "bug", "rotulo", "balao", "confete",
                                                "indice", "subir", "core", "cartao", "valor", "leque",
                                                "trofeu", "resposta", "atribuicao",
                                                // O Mauro: as balas de caramelo, o Simplex, a rede, a
                                                // poda e a descida.
                                                "caramelo", "restricao", "pivo", "pacote", "poda", "bolinha",
                                                "anel", "erro",
                                                "celula", "volta", "contradicao", "excecao", "destroco", "finally",
                                                "instrucao", "corrente", "produzir", "fork", "trabalhador", "descarte",
                                                "garfo", "garfada", "espera", "envelope", "processar", "encontro",
                                                "token", "bala", "estilhaco",
                                                "lexema", "arvore", "reduzir", "emitir", "store",
                                                // O Arroyo: as Torres de Hanoi, a tecnica sorteada, as
                                                // rainhas e o caixeiro viajante (os outros nomes dele sao
                                                // de outros professores tambem).
                                                "moeda", "chuva", "casou", "rainha", "ataque", "solucao",
                                                "cidade", "caixeiro", "visita", "rota",
                                                // O Goulart: o escalonador, a paginacao, o disco e a
                                                // nuvem.
                                                "processo", "instrucao", "moldura", "entrada", "acesso",
                                                "vitima", "pagina", "requisicao", "leitura", "vm", "kernel",
                                                "trap", "emulacao",
                                                // A Maria Lucia refeita: a cascata, o Scrum, o Observer, o
                                                // Decorator e o lobisomem.
                                                "queda", "custo", "estouro", "historia", "titulo", "entrega", "trabalho",
                                                "daily", "inscrever", "componente", "dividida", "lobisomem",
                                                "uivo",
                                                // O Daniel: a coleta, as k-medias e o overfitting.
                                                "fonte", "amostra", "centroide", "convergiu", "outlier",
                                                "nucleo", "previsao", "esfera", "classificar", "vazou", "barra", "caixa",
                                                // O Michel: a camera escura, a convolucao, a rede e o
                                                // MaVIlab.
                                                "objeto", "imagem", "enfeite", "fluxo", "ativacao", "vetor",
                                                "neuronio", "sinal", "saida", "pixel", "colega", "cerco",
                                                "ruido",
                                                // A Sabrina: a dupla helice, o codigo, a proteina e o
                                                // sequenciamento.
                                                "fita", "base", "onda", "rna", "codon", "cadeia", "capsula",
                                                "letra", "maquina", "residuo", "solto", "atomo", "agua", "sitio",
                                                "inibidor", "aminoacido", "copia", "primer", "read", "contig",
                                                "genoma", "tesoura",
                                                // O Lucas Ferreira: a barra e a camera, a fisica, o
                                                // fogo amigo (e a cobrinha), o FPS, o save, os poderes
                                                // e os creditos.
                                                "tiro", "espinho", "lanca", "bloco", "fagulha", "retorno",
                                                "disquete", "vermelho", "azul", "cobra", "drone",
                                                // E o motor do jogo, na prova final do semestre.
                                                "alca", "quadro", "foton", "lixo", "professor", "cubo", "nave",
                                                "duvida", "estrela",
                                                // O professor generico do tutorial: o tiro mirado e a
                                                // chuva cheia (a chuva e o anel ja existiam); e, no da
                                                // dupla, a garoa e a chuva vermelha do fio.
                                                "mirado", "cheia", "garoa", "fio",
                                                // O Lucas: a <div> (a peca que machuca), a regra de
                                                // CSS ou de JavaScript, o leque de tags, o anel do
                                                // setInterval, a explosao do setTimeout, o revide do
                                                // onclick; a sala do Elixir (a gosma, o item - a chave,
                                                // o bau, o Elixir -, a furia e o anel dela); e o
                                                // Phoenix (a fenix, as cinzas, a pena, o socket e o
                                                // renascimento).
                                                "peca", "regra", "tag", "transbordo", "setinterval", "foreach", "mouseover", "explosao", "revide", "tocha",
                                                "gosma", "item", "furia", "anel_furia",
                                                "fenix", "cinzas", "pena", "socket", "renascer"};
    /// Os nomes que a maquina de estados procura por texto. Nao sao livres. Os professores tem tres
    /// fases e a prova final; o Lucas Ferreira, sete (Boss::UltimaFaseRegular), e doze na prova final do
    /// semestre.
    const std::vector<std::string> kNomesDeFase = {
        "StateOne", "StateTwo", "StateThree", "StateFour", "StateFive", "StateSix", "StateSeven",
        "StateEight", "StateNine", "StateTen", "StateEleven", "StateTwelve", "StateFinal"
    };

    /// Le um numero opcional. Ausente devolve nullopt, e nao um padrao inventado: e o que garante
    /// que a ponte nao sobrescreva o padrao do AttackParams.
    std::optional<float> Opcional(const nlohmann::json& j, const char* nome) {
        if (j.contains(nome) && j[nome].is_number()) return j[nome].get<float>();
        return std::nullopt;
    }

    DescricaoDeMovimento LerMovimento(const nlohmann::json& j, const std::string& onde,
                                      std::vector<std::string>& problemas) {
        DescricaoDeMovimento m;
        if (!j.is_object()) {
            problemas.emplace_back(onde + "\"movimento\" deveria ser um objeto");
            return m;
        }
        m.tipo = Texto(j, "tipo", "GoToCenter");
        if (!MovimentoExiste(m.tipo)) {
            problemas.emplace_back(onde + "movimento \"" + m.tipo +
                                   "\" nao existe (use " + Aceitos(kMovimentos) + ")");
            m.tipo = "GoToCenter";
        }
        m.a = Numero(j, "a", 0.0f);
        m.b = Numero(j, "b", 0.0f);

        // O bloco "dificil": so "a" e "b", numeros. O que ele tem de errado fica de fora, com aviso.
        if (j.contains("dificil")) {
            const auto& d = j["dificil"];
            if (!d.is_object()) {
                problemas.emplace_back(onde + "\"movimento.dificil\" deveria ser um objeto; ignorado");
                return m;
            }
            for (auto it = d.begin(); it != d.end(); ++it) {
                const std::string& chave = it.key();
                if ((chave != "a" && chave != "b") || !it->is_number()) {
                    problemas.emplace_back(onde + "\"movimento.dificil\" so aceita \"a\" e \"b\", numeros; \"" +
                                           chave + "\" ignorado");
                    continue;
                }
                (chave == "a" ? m.aNoDificil : m.bNoDificil) = it->get<float>();
            }
        }
        return m;
    }

    std::optional<bool> OpcionalBool(const nlohmann::json& j, const char* nome) {
        if (j.contains(nome) && j[nome].is_boolean()) return j[nome].get<bool>();
        return std::nullopt;
    }

    /// Inteiro de verdade, nao "numero que por acaso e inteiro": 2.5 linhas nao
    /// significa nada, e aceitar silenciosamente truncaria para 2.
    std::optional<int> OpcionalInteiro(const nlohmann::json& j, const char* nome) {
        if (j.contains(nome) && j[nome].is_number_integer()) return j[nome].get<int>();
        return std::nullopt;
    }

    /// Le o bloco de consulta. Devolve false quando ele e inaproveitavel.
    bool LerConsulta(const nlohmann::json& j, const std::string& onde,
                     std::vector<std::string>& problemas, DescricaoDeConsulta& saida) {

        if (!j.is_object()) {
            problemas.emplace_back(onde + "\"consulta\" deveria ser um objeto");
            return false;
        }

        saida.eixo = Texto(j, "eixo");
        if (!EixoDeConsultaExiste(saida.eixo)) {
            problemas.emplace_back(onde + "\"consulta\" precisa de \"eixo\": Linha ou Coluna");
            return false;
        }

        saida.indice    = OpcionalInteiro(j, "indice");
        saida.linhas    = OpcionalInteiro(j, "linhas");
        saida.colunas   = OpcionalInteiro(j, "colunas");
        saida.aviso     = Opcional(j, "aviso");
        saida.invertido = OpcionalBool(j, "invertido");

        // Recusar aqui troca um ataque que nao dispara por uma frase que diz o arquivo e a linha.
        if (saida.linhas && *saida.linhas <= 0) {
            problemas.emplace_back(onde + "\"linhas\" precisa ser pelo menos 1");
            return false;
        }
        if (saida.colunas && *saida.colunas <= 0) {
            problemas.emplace_back(onde + "\"colunas\" precisa ser pelo menos 1");
            return false;
        }

        // Aviso negativo nao e so um numero estranho: e a varredura disparando antes de aparecer.
        if (saida.aviso && *saida.aviso < 0.0f) {
            problemas.emplace_back(onde + "\"aviso\" nao pode ser negativo: e o tempo em que o "
                                          "jogador ve a faixa escolhida antes de ela disparar");
            return false;
        }

        if (saida.indice && *saida.indice < 0) {
            problemas.emplace_back(onde + "\"indice\" nao pode ser negativo; omita o campo para "
                                          "deixar o chefe escolher a faixa");
            return false;
        }

        // Um indice fora da tabela e recusado, e nao limitado em silencio.
        const Tabela::Forma padrao{};
        const int quantas = (saida.eixo == "Coluna")
                                ? saida.colunas.value_or(padrao.colunas)
                                : saida.linhas.value_or(padrao.linhas);

        if (saida.indice && *saida.indice >= quantas) {
            problemas.emplace_back(onde + "\"indice\" " + std::to_string(*saida.indice) +
                                   " nao existe numa tabela de " + std::to_string(quantas) +
                                   " faixa(s) nesse eixo: a varredura cairia na ultima e este "
                                   "ataque varreria uma faixa diferente da que esta escrita aqui");
            return false;
        }

        return true;
    }

    /// Procura, entre as regras em linha de um ataque, o ritmo da investida. Devolve nullopt quando
    /// nenhuma regra tem MiraPeriodica.
    std::optional<RitmoDeCiclos> RitmoDaInvestida(const std::vector<Regra>& regras) {
        for (const Regra& r : regras) {
            if (r.temMotion && r.motion.tipo == "MiraPeriodica") return r.motion.ritmo;
        }
        return std::nullopt;
    }

    /// Le o cooldown nas duas formas: numero, ou derivado do ritmo da investida.
    bool LerCooldown(const nlohmann::json& j, const std::string& onde,
                     DescricaoDeAtaque& saida, std::vector<std::string>& problemas) {

        if (j.contains("cooldown") && j["cooldown"].is_object()) {

            const auto& c = j["cooldown"];
            const std::string base = Texto(c, "doRitmo");
            if (base != "total" && base != "ciclo") {
                problemas.emplace_back(onde + "\"cooldown\" como objeto precisa de "
                                              "\"doRitmo\": \"total\" ou \"ciclo\"");
                return false;
            }

            const auto ritmo = RitmoDaInvestida(saida.regras);
            if (!ritmo) {
                problemas.emplace_back(onde + "\"cooldown\" pede o ritmo, mas este ataque nao tem "
                                              "uma \"investidaRepetida\" nas regras EM LINHA. "
                                              "Escreva as regras aqui mesmo, ou use um numero.");
                return false;
            }

            const float valorBase = (base == "total") ? ritmo->DuracaoTotal() : ritmo->Ciclo();
            const float divisor = Numero(c, "dividirPor", 1.0f);
            if (divisor <= 0.0f) {
                problemas.emplace_back(onde + "\"dividirPor\" precisa ser maior que zero");
                return false;
            }
            saida.cooldown = valorBase / divisor + Numero(c, "mais", 0.0f);
        }
        else {
            saida.cooldown = Numero(j, "cooldown", 1.0f);
        }

        if (saida.cooldown <= 0.0f) {
            // Cooldown zero dispararia uma rajada por quadro e encheria o pool
            // em menos de um segundo.
            problemas.emplace_back(onde + "\"cooldown\" precisa ser maior que zero");
            return false;
        }
        return true;
    }

    /// A estrategia, o projetil, o gatilho e as regras de um ataque.
    bool LerIdentidadeDoAtaque(const nlohmann::json& j, const std::string& onde,
                               std::vector<std::string>& problemas, DescricaoDeAtaque& saida) {

        saida.estrategia = Texto(j, "estrategia");
        if (saida.estrategia.empty()) {
            problemas.emplace_back(onde + "falta \"estrategia\"");
            return false;
        }
        if (!EstrategiaExiste(saida.estrategia)) {
            problemas.emplace_back(onde + "estrategia \"" + saida.estrategia +
                                   "\" nao existe (use " + Aceitos(kEstrategias) + ")");
            return false;
        }

        saida.projetil = Texto(j, "projetil");
        if (saida.projetil.empty()) {
            problemas.emplace_back(onde + "falta \"projetil\", o nome da fabrica de projeteis "
                                          "deste chefe");
            return false;
        }

        if (j.contains("projeteis")) {
            if (!j["projeteis"].is_number_integer()) {
                problemas.emplace_back(onde + "\"projeteis\" precisa ser um inteiro");
                return false;
            }
            const int n = j["projeteis"].get<int>();
            if (n < 1) {
                problemas.emplace_back(onde + "\"projeteis\" precisa ser 1 ou mais");
                return false;
            }
            saida.projeteis = n;
        }

        if (j.contains("etapa") && !j["etapa"].is_string()) {
            problemas.emplace_back(onde + "\"etapa\" deveria ser o nome de uma etapa da fase");
            return false;
        }
        saida.etapa = Texto(j, "etapa");

        // O gatilho: um ataque que dispara quando o chefe puxa, e nao pelo relogio.
        if (j.contains("gatilho")) {
            if (!j["gatilho"].is_string() || !GatilhoExiste(j["gatilho"].get<std::string>())) {
                problemas.emplace_back(onde + "\"gatilho\" precisa ser o nome de um gatilho que existe");
                return false;
            }
            saida.gatilho = j["gatilho"].get<std::string>();
        }

        // O barulho do disparo: true (o padrao) ou false.
        if (j.contains("som")) {
            if (!j["som"].is_boolean()) {
                problemas.emplace_back(onde + "\"som\" precisa ser true ou false");
                return false;
            }
            saida.som = j["som"].get<bool>();
        }

        // O fio da dupla: true (todo projetil do ataque), false, ou N (um em cada N).
        if (j.contains("fio")) {
            const auto& f = j["fio"];
            if (f.is_boolean()) {
                saida.fio = f.get<bool>() ? 1 : 0;
            } else if (f.is_number_integer() && f.get<int>() >= 1) {
                saida.fio = f.get<int>();
            } else {
                problemas.emplace_back(onde + "\"fio\" precisa ser true, false ou um inteiro, 1 ou "
                                              "mais (um em cada quantos projeteis)");
                return false;
            }
        }

        saida.velocidade    = Opcional(j, "velocidade");
        saida.angulo        = Opcional(j, "angulo");
        saida.anguloCentral = Opcional(j, "anguloCentral");
        saida.intervalo     = Opcional(j, "intervalo");

        if (j.contains("regras")) {
            if (j["regras"].is_string()) {
                saida.regrasNome = j["regras"].get<std::string>();
            }
            else if (j["regras"].is_array()) {
                // Reaproveita o parser de regras em vez de duplica-lo.
                saida.regras = LerListaDeRegras(j["regras"].dump(), onde, problemas);
                saida.temRegrasEmLinha = true;
            }
            else {
                problemas.emplace_back(onde + "\"regras\" deveria ser um nome ou uma lista");
                return false;
            }
        }
        return true;
    }

    /// O degrau do Dificil: projeteis, velocidade e cooldown proprios.
    bool LerDificilDoAtaque(const nlohmann::json& j, const std::string& onde,
                            std::vector<std::string>& problemas, DescricaoDeAtaque& saida) {
        if (j.contains("dificil")) {
            const auto& d = j["dificil"];
            if (!d.is_object()) {
                problemas.emplace_back(onde + "\"dificil\" deveria ser um objeto");
                return false;
            }
            DescricaoDoDificil dif;
            for (auto it = d.begin(); it != d.end(); ++it) {
                const std::string& chave = it.key();
                if (chave == "projeteis") {
                    if (!it->is_number_integer() || it->get<int>() < 1) {
                        problemas.emplace_back(onde + "\"dificil.projeteis\" precisa ser um inteiro, 1 ou mais");
                        return false;
                    }
                    dif.projeteis = it->get<int>();
                } else if (chave == "velocidade" || chave == "cooldown") {
                    if (!it->is_number() || it->get<float>() <= 0.0f) {
                        problemas.emplace_back(onde + "\"dificil." + chave + "\" precisa ser um numero maior que zero");
                        return false;
                    }
                    (chave == "velocidade" ? dif.velocidade : dif.cooldown) = it->get<float>();
                } else {
                    // Uma chave que ninguem le seria um degrau que nao existe, calado - a armadilha 9 do retomar.
                    problemas.emplace_back(onde + "\"dificil\" nao conhece \"" + chave +
                                           "\" (so projeteis, velocidade e cooldown)");
                    return false;
                }
            }
            saida.dificil = dif;
        }
        return true;
    }

    /// O bloco "consulta", obrigatorio na ConsultaAttack.
    bool LerBlocoDeConsulta(const nlohmann::json& j, const std::string& onde,
                            std::vector<std::string>& problemas, DescricaoDeAtaque& saida) {
        const bool ehConsulta = (saida.estrategia == "ConsultaAttack");
        if (j.contains("consulta")) {
            if (!ehConsulta) {
                problemas.emplace_back(onde + "so a ConsultaAttack usa \"consulta\"; o bloco foi ignorado");
            }
            else {
                DescricaoDeConsulta c;
                if (!LerConsulta(j["consulta"], onde, problemas, c)) return false;
                saida.consulta = c;
            }
        }
        else if (ehConsulta) {
            problemas.emplace_back(onde + "um ataque ConsultaAttack precisa do bloco \"consulta\": "
                                          "sem ele a estrategia nao sabe que faixa varrer e nao "
                                          "dispara nada");
            return false;
        }
        return true;
    }

    /// O bloco "caixa" da CaixaAttack.
    bool LerBlocoDeCaixa(const nlohmann::json& j, const std::string& onde,
                         std::vector<std::string>& problemas, DescricaoDeAtaque& saida) {
        if (j.contains("caixa")) {
            if (saida.estrategia != "CaixaAttack") {
                problemas.emplace_back(onde + "so a CaixaAttack usa \"caixa\"; o bloco foi ignorado");
            }
            else if (!j["caixa"].is_object()) {
                problemas.emplace_back(onde + "\"caixa\" deveria ser um objeto");
                return false;
            }
            else {
                DescricaoDeCaixa c;
                c.proporcao         = Opcional(j["caixa"], "proporcao");
                c.meiaAlturaInicial = Opcional(j["caixa"], "meiaAlturaInicial");

                // Zero ou negativo nao e "uma caixa estranha": e caixa nenhuma.
                if ((c.proporcao && *c.proporcao <= 0.0f)
                    || (c.meiaAlturaInicial && *c.meiaAlturaInicial <= 0.0f)) {
                    problemas.emplace_back(onde + "\"proporcao\" e \"meiaAlturaInicial\" da "
                                                  "caixa precisam ser maiores que zero");
                    return false;
                }
                saida.caixa = c;
            }
        }
        return true;
    }

    /// O bloco "tokens" da TokenAttack.
    bool LerBlocoDeTokens(const nlohmann::json& j, const std::string& onde,
                          std::vector<std::string>& problemas, DescricaoDeAtaque& saida) {
        if (j.contains("tokens")) {
            if (saida.estrategia != "TokenAttack") {
                problemas.emplace_back(onde + "so a TokenAttack usa \"tokens\"; o bloco foi ignorado");
            }
            else if (!j["tokens"].is_object()) {
                problemas.emplace_back(onde + "\"tokens\" deveria ser um objeto");
                return false;
            }
            else {
                const auto& tj = j["tokens"];
                DescricaoDeTokens tk;
                tk.temperatura = Opcional(tj, "temperatura");
                tk.abertura = Opcional(tj, "abertura");
                if (tj.contains("candidatos")) {
                    if (!tj["candidatos"].is_number_integer() || tj["candidatos"].get<int>() < 1) {
                        problemas.emplace_back(onde + "\"tokens\": \"candidatos\" precisa ser um inteiro "
                                                      "de 1 para cima");
                        return false;
                    }
                    tk.candidatos = tj["candidatos"].get<int>();
                }
                if (tj.contains("frase")) {
                    if (!tj["frase"].is_array()) {
                        problemas.emplace_back(onde + "\"tokens\": \"frase\" precisa ser uma lista de nomes");
                        return false;
                    }
                    for (const auto& palavra : tj["frase"]) {
                        if (!palavra.is_string()) {
                            problemas.emplace_back(onde + "\"tokens\": todo item de \"frase\" e o nome de "
                                                          "uma animacao");
                            return false;
                        }
                        tk.frase.push_back(palavra.get<std::string>());
                    }
                }

                // Temperatura negativa nao e "mais fria que zero": e um sinal digitado errado.
                if ((tk.temperatura && *tk.temperatura < 0.0f) || (tk.abertura && *tk.abertura < 0.0f)) {
                    problemas.emplace_back(onde + "\"tokens\": \"temperatura\" e \"abertura\" nao podem "
                                                  "ser negativas");
                    return false;
                }
                saida.tokens = tk;
            }
        }
        return true;
    }

    /// O bloco "palavra" da PalavraAttack.
    bool LerBlocoDePalavra(const nlohmann::json& j, const std::string& onde,
                           std::vector<std::string>& problemas, DescricaoDeAtaque& saida) {
        if (j.contains("palavra")) {
            if (saida.estrategia != "PalavraAttack") {
                problemas.emplace_back(onde + "so a PalavraAttack usa \"palavra\"; o bloco foi ignorado");
            }
            else if (!j["palavra"].is_object()) {
                problemas.emplace_back(onde + "\"palavra\" deveria ser um objeto");
                return false;
            }
            else {
                const auto& pj = j["palavra"];
                DescricaoDePalavra pl;
                pl.altura = Opcional(pj, "altura");
                pl.zero = Texto(pj, "zero");
                pl.um = Texto(pj, "um");

                // Quem se atravessa: o zero sempre; "todos" e a fileira de portas, que nao machuca ninguem.
                const std::string atravessa = Texto(pj, "atravessa", "zeros");
                if (atravessa != "zeros" && atravessa != "todos") {
                    problemas.emplace_back(onde + "\"palavra\": \"atravessa\" e \"zeros\" ou \"todos\"");
                    return false;
                }
                pl.todosAtravessam = (atravessa == "todos");

                // O valor, escrito como se le: 0 e 1, com espacos para agrupar.
                if (pj.contains("valor")) {
                    if (!pj["valor"].is_string()) {
                        problemas.emplace_back(onde + "\"palavra\": \"valor\" se escreve com 0 e 1, entre aspas");
                        return false;
                    }
                    std::uint32_t v = 0;
                    int digitos = 0;
                    for (const char c : pj["valor"].get<std::string>()) {
                        if (c == ' ') continue;
                        if (c != '0' && c != '1') {
                            problemas.emplace_back(onde + "\"palavra\": \"valor\" so tem 0, 1 e espacos");
                            return false;
                        }
                        v = (v << 1) | (c == '1' ? 1u : 0u);
                        ++digitos;
                    }
                    if (digitos > 31 || (saida.projeteis && digitos != *saida.projeteis)) {
                        problemas.emplace_back(onde + "\"palavra\": \"valor\" precisa de um digito por bit "
                                                      "(\"projeteis\")");
                        return false;
                    }
                    pl.valor = v;
                }
                saida.palavra = pl;
            }
        }
        return true;
    }

    /// O bloco "pontos", obrigatorio na PontosAttack.
    bool LerBlocoDePontos(const nlohmann::json& j, const std::string& onde,
                          std::vector<std::string>& problemas, DescricaoDeAtaque& saida) {
        const bool ehPontos = (saida.estrategia == "PontosAttack");
        if (j.contains("pontos") && !ehPontos) {
            problemas.emplace_back(onde + "so a PontosAttack usa \"pontos\"; o bloco foi ignorado");
        }
        if (ehPontos) {
            if (!j.contains("pontos") || !j["pontos"].is_object()) {
                problemas.emplace_back(onde + "a PontosAttack precisa do bloco \"pontos\", com o \"posto\" "
                                              "de onde atira");
                return false;
            }
            DescricaoDePontos pt;
            pt.posto = Texto(j["pontos"], "posto");
            pt.mirar = OpcionalBool(j["pontos"], "mirar").value_or(false);
            pt.prever = OpcionalBool(j["pontos"], "prever").value_or(false);

            // Um posto que ninguem ocupa nao dispara nada, e calado.
            if (!PostoExiste(pt.posto)) {
                problemas.emplace_back(onde + "\"pontos\": o posto \"" + pt.posto + "\" nao existe");
                return false;
            }
            saida.pontos = pt;
        }
        return true;
    }

    /// O maior desvio que "variar" aceita numa fracao (abertura, velocidade, cadencia): 90%.
    constexpr float kMaiorFracaoDaVariacao = 0.9f;
    constexpr float kMaiorGiro = 180.0f;
    constexpr int kMaisProjeteis = 10;

    /// O bloco "variar": o quanto cada disparo muda (Variacao::DoDisparo). O que ele tem de errado fica
    /// de fora, com aviso: o ataque continua, so sem aquela variacao.
    bool LerBlocoDeVariacao(const nlohmann::json& j, const std::string& onde,
                            std::vector<std::string>& problemas, DescricaoDeAtaque& saida) {
        if (!j.contains("variar")) return true;
        const auto& v = j["variar"];
        if (!v.is_object()) {
            problemas.emplace_back(onde + "\"variar\" deveria ser um objeto, como { \"giro\": 10 }; ignorado");
            return true;
        }
        Variacao::DoDisparo d;
        const auto numero = [&](const char* nome, const float maior, float& destino) {
            if (!v.contains(nome)) return;
            if (!v[nome].is_number() || v[nome].get<float>() < 0.0f || v[nome].get<float>() > maior) {
                char faixa[48];
                std::snprintf(faixa, sizeof(faixa), "de 0 a %g", static_cast<double>(maior));
                problemas.emplace_back(onde + "\"variar." + nome + "\" precisa ser um numero " + faixa + "; ignorado");
                return;
            }
            destino = v[nome].get<float>();
        };
        numero("giro", kMaiorGiro, d.giro);
        numero("abertura", kMaiorFracaoDaVariacao, d.abertura);
        numero("velocidade", kMaiorFracaoDaVariacao, d.velocidade);
        numero("cadencia", kMaiorFracaoDaVariacao, d.cadencia);
        if (v.contains("projeteis")) {
            if (!v["projeteis"].is_number_integer() || v["projeteis"].get<int>() < 0 ||
                v["projeteis"].get<int>() > kMaisProjeteis) {
                problemas.emplace_back(onde + "\"variar.projeteis\" precisa ser um inteiro de 0 a " +
                                       std::to_string(kMaisProjeteis) + "; ignorado");
            } else {
                d.projeteis = v["projeteis"].get<int>();
            }
        }
        for (auto it = v.begin(); it != v.end(); ++it) {
            const std::string& k = it.key();
            if (k != "giro" && k != "abertura" && k != "velocidade" && k != "projeteis" && k != "cadencia") {
                problemas.emplace_back(onde + "\"variar." + k + "\" nao existe (giro, abertura, velocidade, "
                                              "projeteis, cadencia); ignorado");
            }
        }
        // O ataque de gatilho sai quando o chefe puxa: nao tem espera para variar.
        if (d.cadencia > 0.0f && !saida.gatilho.empty()) {
            problemas.emplace_back(onde + "\"variar.cadencia\" so vale nos ataques do relogio, e este tem "
                                          "\"gatilho\"; ignorado");
            d.cadencia = 0.0f;
        }
        saida.variar = d;
        return true;
    }

    /// Le um ataque. Devolve false quando a descricao e inaproveitavel.
    bool LerAtaque(const nlohmann::json& j, const std::string& onde,
                   std::vector<std::string>& problemas, DescricaoDeAtaque& saida) {
        if (!j.is_object()) {
            problemas.emplace_back(onde + "deveria ser um objeto");
            return false;
        }
        return LerIdentidadeDoAtaque(j, onde, problemas, saida)
            && LerCooldown(j, onde, saida, problemas)
            && LerDificilDoAtaque(j, onde, problemas, saida)
            && LerBlocoDeConsulta(j, onde, problemas, saida)
            && LerBlocoDeCaixa(j, onde, problemas, saida)
            && LerBlocoDeTokens(j, onde, problemas, saida)
            && LerBlocoDePalavra(j, onde, problemas, saida)
            && LerBlocoDePontos(j, onde, problemas, saida)
            && LerBlocoDeVariacao(j, onde, problemas, saida);
    }

}

bool EstrategiaExiste(const std::string& nome)   { return Contem(kEstrategias, nome); }
bool MovimentoExiste(const std::string& nome)    { return Contem(kMovimentos, nome); }
bool NomeDeFaseExiste(const std::string& nome)   { return Contem(kNomesDeFase, nome); }
bool EixoDeConsultaExiste(const std::string& nome) { return Contem(kEixosDeConsulta, nome); }
bool GatilhoExiste(const std::string& nome)        { return Contem(kGatilhos, nome); }
const std::vector<std::string>& NomesDosGatilhos() { return kGatilhos; }

namespace {

    /// O "intercambio": de quanto em quanto tempo os alunos trocam de lugar.
    bool LerIntercambioDaFase(const nlohmann::json& corpoFase, const std::string& onde,
                              std::vector<std::string>& problemas, DescricaoDeFase& f) {
        // "intercambio": os alunos trocam de lugar a cada "aCada" segundos.
        if (corpoFase.contains("intercambio")) {
            const auto& ic = corpoFase["intercambio"];
            if (!ic.is_object() || !ic.contains("aCada") || !ic["aCada"].is_number() || !ic.contains("aviso") ||
                !ic["aviso"].is_number()) {
                problemas.emplace_back(onde + "\"intercambio\" precisa ser um objeto "
                                              "com \"aCada\" e \"aviso\", em segundos");
                return false;
            }
            DescricaoDeIntercambio d;
            d.aCada = ic["aCada"].get<float>();
            d.aviso = ic["aviso"].get<float>();
            if (d.aCada <= 0.0f || d.aviso < 0.0f || d.aviso >= d.aCada) {
                problemas.emplace_back(onde + "\"intercambio\" precisa de \"aCada\" "
                                              "maior que zero e \"aviso\" entre zero e "
                                              "\"aCada\" - um aviso do tamanho do periodo "
                                              "ficaria aceso para sempre");
                return false;
            }
            f.intercambio = d;
        }
        return true;
    }

    /// As "etapas": a fase em trechos com nome, que somados cabem nela.
    bool LerEtapasDaFase(const nlohmann::json& corpoFase, const std::string& onde, std::vector<std::string>& problemas,
                         DescricaoDeFase& f) {
        // "etapas": a fase em trechos com nome, em ordem.
        if (corpoFase.contains("etapas")) {
            const auto& lista = corpoFase["etapas"];
            bool boas = lista.is_array() && !lista.empty();
            float soma = 0.0f;
            for (size_t k = 0; boas && k < lista.size(); ++k) {
                const auto& e = lista[k];
                if (!e.is_object() || !e.contains("nome") || !e["nome"].is_string() || !e.contains("duracao") ||
                    !e["duracao"].is_number() || (e.contains("anuncio") && !e["anuncio"].is_string()) ||
                    (e.contains("zonas") && !e["zonas"].is_boolean())) {
                    boas = false;
                    break;
                }
                DescricaoDeEtapa etapa;
                etapa.nome = e["nome"].get<std::string>();
                etapa.duracao = e["duracao"].get<float>();
                etapa.anuncio = Texto(e, "anuncio");
                etapa.zonas = e.value("zonas", true);
                if (etapa.nome.empty() || etapa.duracao <= 0.0f) {
                    boas = false;
                    break;
                }
                for (const auto& outra : f.etapas)
                    if (outra.nome == etapa.nome) boas = false;
                soma += etapa.duracao;
                f.etapas.push_back(std::move(etapa));
            }
            if (!boas) {
                problemas.emplace_back(onde + "\"etapas\" precisa ser uma lista de objetos "
                                              "com \"nome\" (sem repetir), \"duracao\" maior "
                                              "que zero e, se quiser, \"anuncio\" (um texto) e "
                                              "\"zonas\" (true ou false)");
                return false;
            }
            // A ultima etapa tem de caber na fase.
            if (soma > f.duracao + 0.001f) {
                problemas.emplace_back(onde + "as \"etapas\" somam mais que a \"duracao\" "
                                              "da fase");
                return false;
            }
        }
        return true;
    }

    /// O "clone": de qual fase o segundo corpo tira os ataques.
    bool LerCloneDaFase(const nlohmann::json& corpoFase, const std::string& onde, std::vector<std::string>& problemas,
                        DescricaoDeFase& f) {
        if (corpoFase.contains("clone")) {
            const auto& c = corpoFase["clone"];
            if (!c.is_object()) {
                problemas.emplace_back(onde + "\"clone\" deveria ser um objeto");
                return false;
            }
            f.clone.ataquesDe = Texto(c, "ataquesDe");
            if (f.clone.ataquesDe.empty()) {
                problemas.emplace_back(onde + "\"clone\" precisa de \"ataquesDe\" "
                                              "dizendo de qual fase o segundo corpo tira os "
                                              "ataques");
                return false;
            }
            f.clone.existe = true;
        }
        return true;
    }

    /// A lista de "ataques"; os que pedem uma etapa que nao existe saem.
    bool LerAtaquesDaFase(const nlohmann::json& corpoFase, const std::string& onde, std::vector<std::string>& problemas,
                          DescricaoDeFase& f) {
        const auto& lista = corpoFase["ataques"];
        for (size_t k = 0; k < lista.size(); ++k) {
            DescricaoDeAtaque a;
            const std::string ondeAtaque = onde + "ataque " + std::to_string(k + 1) + ": ";
            if (LerAtaque(lista[k], ondeAtaque, problemas, a)) {
                f.ataques.push_back(std::move(a));
            }
        }

        if (f.ataques.empty()) {
            // Uma fase sem ataque nenhum e um chefe parado a fase inteira.
            problemas.emplace_back(onde + "nenhum ataque valido, a fase foi descartada");
            return false;
        }

        // Um ataque que pede uma etapa que a fase nao tem nunca dispararia.
        for (auto it = f.ataques.begin(); it != f.ataques.end();) {
            float de = 0.0f, ate = 0.0f;
            if (!it->etapa.empty() && !JanelaDaEtapa(f.etapas, it->etapa, de, ate)) {
                problemas.emplace_back(onde + "um ataque pede a etapa \"" + it->etapa + "\", que a fase nao tem");
                it = f.ataques.erase(it);
            }
            else {
                ++it;
            }
        }
        if (f.ataques.empty()) {
            problemas.emplace_back(onde + "nenhum ataque valido, a fase foi descartada");
            return false;
        }
        return true;
    }

    /// Uma fase inteira; vazio quando ela foi descartada.
    std::optional<DescricaoDeFase> LerFase(const std::string& nomeFase, const nlohmann::json& corpoFase,
                                           std::vector<std::string>& problemas) {
        const std::string onde = "fase \"" + nomeFase + "\": ";

        if (!corpoFase.is_object()) {
            problemas.emplace_back(onde + "deveria ser um objeto");
            return std::nullopt;
        }
        if (!NomeDeFaseExiste(nomeFase)) {
            problemas.emplace_back(onde + "nome de fase invalido. Use StateOne, "
                                          "StateTwo, StateThree (ate StateTwelve) ou StateFinal");
            return std::nullopt;
        }

        DescricaoDeFase f;
        f.nome = nomeFase;
        f.duracao = Numero(corpoFase, "duracao", Fase::kDuracao);
        f.proximo = Texto(corpoFase, "proximo");

        if (f.duracao <= 0.0f) {
            problemas.emplace_back(onde + "\"duracao\" precisa ser maior que zero");
            return std::nullopt;
        }

        // "anuncio": o texto do placar nesta fase.
        if (corpoFase.contains("anuncio") && !corpoFase["anuncio"].is_string()) {
            problemas.emplace_back(onde + "\"anuncio\" deveria ser um texto");
            return std::nullopt;
        }
        f.anuncio = Texto(corpoFase, "anuncio");

        // "zonas": se as zonas da arena do semestre entram nesta fase.
        if (corpoFase.contains("zonas") && !corpoFase["zonas"].is_boolean()) {
            problemas.emplace_back(onde + "\"zonas\" deveria ser true ou false");
            return std::nullopt;
        }
        f.zonas = corpoFase.value("zonas", true);

        if (!LerIntercambioDaFase(corpoFase, onde, problemas, f)) return std::nullopt;

        if (!LerEtapasDaFase(corpoFase, onde, problemas, f)) return std::nullopt;

        if (corpoFase.contains("movimento")) {
            f.movimento = LerMovimento(corpoFase["movimento"], onde, problemas);
        }

        // "ataquesDe": esta fase usa os ataques de outra.
        f.ataquesDe = Texto(corpoFase, "ataquesDe");

        if (!LerCloneDaFase(corpoFase, onde, problemas, f)) return std::nullopt;

        // Uma fase nao pode ter as duas coisas.
        const bool temLista = corpoFase.contains("ataques") && corpoFase["ataques"].is_array();

        if (temLista && !f.ataquesDe.empty()) {
            problemas.emplace_back(onde + "tem \"ataques\" E \"ataquesDe\". Escolha "
                                          "um: ou a fase declara os ataques dela, ou usa os "
                                          "de outra");
            return std::nullopt;
        }

        // Com "ataquesDe", a lista vem depois, quando todas as fases estiverem lidas.
        if (!f.ataquesDe.empty()) return f;

        if (!temLista) {
            problemas.emplace_back(onde + "falta \"ataques\", que deveria ser uma lista");
            return std::nullopt;
        }

        if (!LerAtaquesDaFase(corpoFase, onde, problemas, f)) return std::nullopt;
        return f;
    }
} // namespace

FasesLidas LerFases(const std::string& textoJson) {

    FasesLidas saida;

    nlohmann::json raiz;
    try {
        raiz = LerJsonDeDados(textoJson);
    }
    catch (const std::exception& e) {
        saida.problemas.emplace_back(std::string("o arquivo nao e um JSON valido: ") + e.what());
        return saida;
    }
    if (!raiz.is_object()) {
        saida.problemas.emplace_back("o arquivo deveria ser um objeto com uma fase por chave");
        return saida;
    }

    for (auto itFase = raiz.begin(); itFase != raiz.end(); ++itFase) {
        if (auto fase = LerFase(itFase.key(), itFase.value(), saida.problemas)) saida.fases.push_back(std::move(*fase));
    }

    return saida;
}

std::vector<std::string> ValidarTransicoes(const std::vector<DescricaoDeFase>& fases,
                                           const std::string& nomeDoConjunto) {

    std::vector<std::string> problemas;
    const std::string onde = "conjunto \"" + nomeDoConjunto + "\": ";

    if (fases.empty()) {
        problemas.emplace_back(onde + "nenhuma fase valida");
        return problemas;
    }

    bool temStateOne = false, temStateFinal = false;
    for (const auto& f : fases) {
        if (f.nome == "StateOne")   temStateOne = true;
        if (f.nome == "StateFinal") temStateFinal = true;
    }

    if (!temStateOne) {
        problemas.emplace_back(onde + "falta StateOne, que e por onde a luta comeca");
    }
    if (!temStateFinal) {
        // A armadilha que ja custou depuracao.
        problemas.emplace_back(onde + "falta StateFinal. Ele e obrigatorio mesmo num chefe de "
                                     "tres fases: se a nota ficar entre 40 e 59 ao fim da "
                                     "terceira, a FSM vai para StateFinal e o chefe congela "
                                     "sem ele");
    }

    // "ataquesDe" e o "clone" apontam para outra fase, e um nome errado neles falharia em silencio.
    auto existe = [&fases](const std::string& nome) {
        for (const auto& f : fases) if (f.nome == nome) return true;
        return false;
    };

    for (const auto& f : fases) {
        for (const auto& [campo, alvo] : {std::pair<const char*, std::string>{"ataquesDe", f.ataquesDe},
                                          {"clone.ataquesDe", f.clone.existe ? f.clone.ataquesDe : std::string{}}}) {
            if (alvo.empty()) continue;

            if (alvo == f.nome) {
                // Uma fase que tira os ataques de si mesma e uma fase sem ataques.
                problemas.emplace_back(onde + "a fase \"" + f.nome + "\" usa \"" + campo +
                                       "\" apontando para ela mesma");
                continue;
            }
            if (!existe(alvo)) {
                problemas.emplace_back(onde + "a fase \"" + f.nome + "\" tem \"" + campo +
                                       "\": \"" + alvo + "\", que nao existe neste conjunto");
                continue;
            }

            // Sem corrente: a fase apontada tem de declarar os ataques dela.
            for (const auto& origem : fases) {
                if (origem.nome != alvo) continue;
                if (!origem.ataquesDe.empty()) {
                    problemas.emplace_back(onde + "a fase \"" + f.nome + "\" aponta para \"" +
                                           alvo + "\", que por sua vez usa os ataques de outra. "
                                           "Aponte direto para a fase que declara os ataques");
                }
            }
        }
    }

    for (const auto& f : fases) {
        if (f.proximo.empty()) continue;   // fim de linha, legitimo
        bool achou = false;
        for (const auto& outra : fases) {
            if (outra.nome == f.proximo) { achou = true; break; }
        }
        if (!achou) {
            problemas.emplace_back(onde + "a fase \"" + f.nome + "\" aponta para \"" + f.proximo +
                                   "\", que nao existe neste conjunto");
        }
    }

    return problemas;
}

bool JanelaDaEtapa(const std::vector<DescricaoDeEtapa>& etapas, const std::string& nome,
                   float& de, float& ate) {
    float t = 0.0f;
    for (const auto& e : etapas) {
        if (e.nome == nome) { de = t; ate = t + e.duracao; return true; }
        t += e.duracao;
    }
    return false;
}

std::vector<std::pair<float, float>> DescansosDasZonas(const DescricaoDeFase& f) {
    if (!f.zonas || f.nome == "StateFinal") return {{0.0f, std::numeric_limits<float>::max()}};
    std::vector<std::pair<float, float>> descansos;
    float t = 0.0f;
    for (const auto& e : f.etapas) {
        if (!e.zonas) descansos.emplace_back(t, t + e.duracao);
        t += e.duracao;
    }
    return descansos;
}

int EtapaNoTempo(const std::vector<DescricaoDeEtapa>& etapas, const float t) {
    float fim = 0.0f;
    for (size_t i = 0; i < etapas.size(); ++i) {
        fim += etapas[i].duracao;
        if (t < fim) return static_cast<int>(i);
    }
    return -1;
}

float PrimeiroDisparoNaJanela(const float de) {
    // A janela que abre no zero nunca esteve fechada.
    if (de <= 0.0f) return kPrimeiroDisparoDaFase;
    return de + std::min(kPrimeiroDisparoDaFase, kPrimeiroDisparoDaJanela);
}

DescricaoDeAtaque NoNivel(const DescricaoDeAtaque& a, const Dificuldade::Nivel n) {
    DescricaoDeAtaque saida = a;
    if (n != Dificuldade::Nivel::Dificil || !a.dificil) return saida;
    if (a.dificil->projeteis) saida.projeteis = a.dificil->projeteis;
    if (a.dificil->velocidade) saida.velocidade = a.dificil->velocidade;
    if (a.dificil->cooldown) saida.cooldown = *a.dificil->cooldown;
    return saida;
}

DescricaoDeMovimento NoNivel(const DescricaoDeMovimento& m, const Dificuldade::Nivel n) {
    DescricaoDeMovimento saida = m;
    if (n != Dificuldade::Nivel::Dificil) return saida;
    if (m.aNoDificil) saida.a = *m.aNoDificil;
    if (m.bNoDificil) saida.b = *m.bNoDificil;
    return saida;
}
