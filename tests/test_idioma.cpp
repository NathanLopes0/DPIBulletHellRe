// O idioma do jogo (Idioma.h), e as traducoes de verdade (Assets/Idiomas).

#include "doctest.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "../Source/Aluno/Boletim.h"
#include "../Source/Aluno/Cosmeticos.h"
#include "../Source/Aluno/HorasDoSemestre.h"
#include "../Source/Aluno/Mencoes.h"
#include "../Source/Aluno/Progresso.h"
#include "../Source/Aluno/RecordeDoSemestre.h"
#include "../Source/Attacks/JogosDigitais.h"
#include "../Source/Attacks/Objetivo.h"
#include "../Source/Attacks/Paradigmas.h"
#include "../Source/Attacks/Tcc.h"
#include "../Source/Attacks/Termina.h"
#include "../Source/Curso/Aprendizados/Aprendizados.h"
#include "../Source/Curso/Materias.h"
#include "../Source/Curso/Semestre.h"
#include "../Source/Interface/Enfeites.h"
#include "../Source/Interface/Idioma.h"
#include "../Source/Interface/Manual.h"
#include "../Source/Interface/Pausa.h"
#include "../Source/Interface/QuadroDasMelhorias.h"
#include "../Source/Interface/QuadroDoSemestre.h"
#include "../Source/Motor/Configuracao.h"
#include "../Source/Motor/Json.h"
#include "../Source/Regras/Dificuldade.h"
#include "../Source/Regras/Poder.h"

namespace {
    Idioma::Dicionario De(const std::string& json) {
        Idioma::Dicionario d;
        std::vector<std::string> problemas;
        d.Juntar(json, "teste", problemas);
        CHECK(problemas.empty());
        return d;
    }

    /// A traducao, ou "?" quando nao ha.
    std::string Em(const Idioma::Dicionario& d, const std::string& texto) {
        std::string saida;
        return d.Traduzir(texto, saida) ? saida : "?";
    }

    std::string Ler(const std::filesystem::path& caminho) {
        std::ifstream arquivo(caminho, std::ios::binary);
        REQUIRE(arquivo.is_open());
        std::ostringstream tudo;
        tudo << arquivo.rdbuf();
        return tudo.str();
    }

    std::filesystem::path Asset(const std::string& relativo) { return std::filesystem::path(DPI_ASSETS_DIR) / relativo; }

    /// As traducoes do jogo.
    const Idioma::Dicionario& Ingles() {
        static const Idioma::Dicionario d = [] {
            Idioma::Dicionario lido;
            std::vector<std::string> problemas;
            for (const auto& item : std::filesystem::directory_iterator(Asset("Idiomas/ingles"))) {
                if (item.path().extension() == ".json") {
                    lido.Juntar(Ler(item.path()), item.path().filename().string(), problemas);
                }
            }
            for (const std::string& p : problemas) FAIL_CHECK(p);
            return lido;
        }();
        return d;
    }

    const std::vector<Golpe::Materia> kTodasAsMaterias = [] {
        std::vector<Golpe::Materia> v(Tcc::kMaterias.begin(), Tcc::kMaterias.end());
        for (const auto m : {Golpe::Materia::Daniel, Golpe::Materia::Michel, Golpe::Materia::Sabrina,
                             Golpe::Materia::Ferreira, Golpe::Materia::Mauro}) v.push_back(m);
        return v;
    }();

    bool SoAscii(const std::string& texto) {
        return std::all_of(texto.begin(), texto.end(), [](const char c) { return static_cast<unsigned char>(c) < 0x80; });
    }

    void Traduzido(const std::string& texto) {
        CAPTURE(texto);
        std::string saida;
        std::vector<std::string> faltas;
        CHECK(Ingles().Traduzir(texto, saida, &faltas));
        // Nenhum pedaco em portugues no meio (o codigo da materia nao se traduz).
        for (const std::string& f : faltas) {
            CAPTURE(f);
            CHECK(f.rfind("INF ", 0) == 0);
        }
    }
}

TEST_CASE("Idioma: a frase inteira vale antes de tudo, e a que falta nao se traduz") {
    const auto d = De(R"({"Menu": {"Jogar": "Play", "{t} agora": "{1} now", "Jogar agora": "Start"}})");
    CHECK(Em(d, "Jogar") == "Play");
    CHECK(Em(d, "Jogar agora") == "Start");
    CHECK(Em(d, "Sair") == "?");
    CHECK(Em(d, "  Jogar ") == "  Play ");
    CHECK(Em(d, "42") == "?");
}

TEST_CASE("Idioma: os moldes levam cada pedaco para o lugar dele") {
    const auto d = De(R"({"Nota": {
        "{n} de {n}": "{1} of {2}",
        "Passou {v} com {n}": "{2} beats {1}",
        "Cor: {t}": "Color: {1}",
        "azul": "blue",
        "Precisa de {l}": "Needs {1}"
    }})");
    CHECK(Em(d, "3 de 18") == "3 of 18");
    CHECK(Em(d, "12,5 de 20") == "12.5 of 20");       // a virgula decimal vira ponto
    CHECK(Em(d, "Banco de Dados") == "?");            // {n} so aceita numero
    CHECK(Em(d, "Passou A com B com 90") == "90 beats A com B");
    CHECK(Em(d, "Cor: azul") == "Color: blue");
    CHECK(Em(d, "Cor: verde") == "Color: verde");
    CHECK(Em(d, "Precisa de azul, verde, 3 de 4") == "Needs blue, verde, 3 of 4");
}

TEST_CASE("Idioma: entre moldes, vale o de mais letra fixa") {
    const auto d = De(R"({"A": {"Precisa de {v}": "Needs {1}", "Precisa de {n} aprovações": "Pass {1}"}})");
    CHECK(Em(d, "Precisa de 2 aprovações") == "Pass 2");
}

TEST_CASE("Idioma: a linha composta se traduz aos pedacos") {
    const auto d = De(R"j({"A": {"solo": "alone", "{n} menções de {t}": "{1} {2} honors", "ouro": "gold", "(tem {n})": "(have {1})"}})j");
    CHECK(Em(d, "Ana · solo") == "Ana · alone");
    CHECK(Em(d, "solo\nsolo") == "alone\nalone");
    CHECK(Em(d, "5 menções de ouro  (tem 2)") == "5 gold honors  (have 2)");
}

TEST_CASE("Idioma: o pedaco que ficou em portugues e anotado, e {p} so leva uma palavra") {
    const auto d = De(R"({"A": {"solo": "alone", "Cor: {t}": "Color: {1}", "{p} e {p}": "{1} and {2}"}})");
    std::string saida;
    std::vector<std::string> faltas;
    CHECK(d.Traduzir("solo · dupla", saida, &faltas));
    CHECK(d.Traduzir("Cor: verde", saida, &faltas));
    CHECK(faltas == std::vector<std::string>{"dupla", "verde"});
    CHECK(Em(d, "**12 e **34") == "**12 and **34");
    CHECK(Em(d, "Linguagens Formais e Autômatos") == "?");
}

TEST_CASE("Idioma: o molde sem letra fixa fica de fora") {
    Idioma::Dicionario d;
    std::vector<std::string> problemas;
    d.Juntar(R"({"A": {"{t}": "{1}"}})", "x.json", problemas);
    CHECK(problemas.size() == 1);
    CHECK(Em(d, "qualquer") == "?");
}

TEST_CASE("Idioma: a traducao que perde ou inventa um pedaco fica de fora, e o log diz") {
    Idioma::Dicionario d;
    std::vector<std::string> problemas;
    d.Juntar(R"({"A": {"{n} de {n}": "{1}", "Nota {n}": "Grade {2}", "Sim": "Yes"}, "B": 3})", "x.json", problemas);
    CHECK(problemas.size() == 3);
    CHECK(Em(d, "1 de 2") == "?");
    CHECK(Em(d, "Sim") == "Yes");
    problemas.clear();
    d.Juntar("{", "y.json", problemas);
    CHECK(problemas.size() == 1);
}

TEST_CASE("Idioma: em portugues o texto passa como esta; a troca muda a versao e anota as faltas") {
    CHECK(Idioma::Atual() == Idioma::Lingua::Portugues);
    CHECK(Idioma::NaTela("Jogar") == "Jogar");

    const int antes = Idioma::Versao();
    Idioma::Definir(Idioma::Lingua::Ingles, De(R"({"A": {"Jogar": "Play"}})"));
    Idioma::AnotarFaltas(true);
    CHECK(Idioma::Versao() != antes);
    CHECK(Idioma::NaTela("Jogar") == "Play");
    CHECK(Idioma::NaTela("Sair") == "Sair");
    CHECK(Idioma::NaTela("Sair") == "Sair");
    CHECK(Idioma::RetirarFaltas() == std::vector<std::string>{"Sair"});
    CHECK(Idioma::RetirarFaltas().empty());

    Idioma::AnotarFaltas(false);
    Idioma::Definir(Idioma::Lingua::Portugues, {});
    CHECK(Idioma::NaTela("Jogar") == "Jogar");
}

TEST_CASE("Idioma: a opcao guarda o idioma, e o arquivo antigo fica em portugues") {
    Configuracao::Dados dados;
    CHECK(dados.idioma == Idioma::Lingua::Portugues);
    dados.idioma = Idioma::Lingua::Ingles;
    const auto lida = Configuracao::Ler(Configuracao::Serializar(dados));
    CHECK(lida.problemas.empty());
    CHECK(lida.dados.idioma == Idioma::Lingua::Ingles);
    CHECK(Configuracao::Ler("volume_musica=3\n").dados.idioma == Idioma::Lingua::Portugues);
    CHECK(Configuracao::Ler("idioma=klingon\n").problemas.size() == 1);
    CHECK(Idioma::Mover(Idioma::Lingua::Portugues, -1) == Idioma::Lingua::Ingles);
    CHECK(Idioma::Mover(Idioma::Lingua::Ingles, 1) == Idioma::Lingua::Portugues);
}

TEST_CASE("Ingles: o manual inteiro tem traducao") {
    const auto manual = Manual::LerManual(Ler(Asset("como-jogar.json")));
    REQUIRE(!manual.paginas.empty());
    for (const auto& p : manual.paginas) {
        Traduzido(p.titulo);
        for (const auto& t : p.topicos) {
            Traduzido(t.titulo);
            Traduzido(t.texto);
        }
    }
}

TEST_CASE("Ingles: as materias, o que abre cada uma e as situacoes do boletim") {
    const auto lista = Materias::LerMaterias(Ler(Asset("materias.json")));
    REQUIRE(lista.Quantas() > 0);
    for (int i = 0; i < lista.Quantas(); ++i) {
        Traduzido(lista.Por(i)->nomeCompleto);
        if (const std::string exige = lista.ExigenciaDe(i); !exige.empty()) {
            Traduzido(exige);
            Traduzido("J2 precisa" + exige.substr(7));
            // Nada do portugues sobra no meio da frase.
            for (const char* sobra : {" de ", "menç", "aprova", "pelo menos"}) {
                CAPTURE(Em(Ingles(), exige));
                CHECK(Em(Ingles(), exige).find(sobra) == std::string::npos);
            }
        }
    }
    for (const auto s : {Boletim::Situacao::Aprovade, Boletim::Situacao::Reprovade, Boletim::Situacao::ACursar,
                         Boletim::Situacao::Fechada}) {
        Traduzido(Boletim::NomeDa(s));
    }
    CHECK(Em(Ingles(), "Precisa passar em INF 213, pelo menos 5 menções de ouro, pelo menos 1 menção no Difícil") ==
          "Requires INF 213, at least 5 gold honors, at least 1 honor on Hard");
}

TEST_CASE("Ingles: as mencoes, as dificuldades e a pausa") {
    for (const Mencoes::Mencao m : Mencoes::kTodas) {
        Traduzido(Mencoes::Nome(m));
        Traduzido(Mencoes::ComoGanhar(m));
    }
    for (const auto n : {Dificuldade::Nivel::Normal, Dificuldade::Nivel::Dificil}) {
        Traduzido(Dificuldade::Nome(n));
        Traduzido(Dificuldade::Descricao(n));
    }
    for (const auto o : {Pausa::Opcao::Continuar, Pausa::Opcao::Opcoes, Pausa::Opcao::Recomecar, Pausa::Opcao::Sair}) {
        Traduzido(Pausa::Texto(o));
    }
}

TEST_CASE("Ingles: cada peca e cada cor da personagem") {
    const auto raiz = nlohmann::json::parse(Ler(Asset("personagens.json")), nullptr, true, true);
    const auto olhar = [](const auto& eu, const nlohmann::json& j) -> void {
        if (j.is_object() && j.contains("nome") && j["nome"].is_string()) Traduzido(j["nome"].get<std::string>());
        if (j.is_structured()) for (const auto& filho : j) eu(eu, filho);
    };
    olhar(olhar, raiz);
}

TEST_CASE("Ingles: as linhas compostas das telas") {
    CHECK(Em(Ingles(), "Rival: ****12 (3º) · faltam 4.50") == "Rival: ****12 (#3) · 4.50 to go");
    CHECK(Em(Ingles(), "CR: 92.00     Aprovadas: 3 de 18     Menções: 9 de 197") ==
          "GPA: 92.00     Passed: 3 of 18     Honors: 9 of 197");
    CHECK(Em(Ingles(), "Nota final: 100.00  +37.5  ·  prova da semana: 3º de 10") ==
          "Final grade: 100.00  +37.5  ·  exam of the week: #3 of 10");
    CHECK(Em(Ingles(), "INF 220 - Banco de Dados") == "INF 220 - Databases");
    CHECK(Em(Ingles(), "Calça: Comprida  (5 de 10)") == "Bottoms: Pants  (5 of 10)");
    CHECK(Em(Ingles(), "Depois de um acerto, 1,2 s piscando.") == "After a hit, you blink for 1.2 s.");
    CHECK(Em(Ingles(), "3 acertos, 1 cobertura, 2 sofridos") == "3 hits, 1 cover, 2 taken");
}

TEST_CASE("Ingles: o letreiro de cada fase das materias, no jogo de sempre e no semestre") {
    int vistas = 0;
    for (const auto& chefe : std::filesystem::directory_iterator(Asset("Attacks"))) {
        for (const char* arquivo : {"fases.json", "fases-semestre.json", "fases-final.json"}) {
            const auto caminho = chefe.path() / arquivo;
            if (!std::filesystem::exists(caminho)) continue;
            CAPTURE(caminho.string());
            // O leitor ja caiu de pe em outro teste: aqui so interessam os textos.
            const std::string texto = Ler(caminho);
            const std::string campo = "\"anuncio\"";
            for (std::size_t i = texto.find(campo); i != std::string::npos; i = texto.find(campo, i + 1)) {
                const std::size_t abre = texto.find('"', texto.find(':', i));
                const std::size_t fecha = texto.find('"', abre + 1);
                const std::string anuncio = texto.substr(abre + 1, fecha - abre - 1);
                Traduzido(anuncio);
                ++vistas;
            }
        }
    }
    CHECK(vistas > 220);
}

TEST_CASE("Ingles: o poder de cada orientador e a legenda da previa") {
    for (const Golpe::Materia m : kTodasAsMaterias) {
        const Poder::Descricao d = Poder::Da(m);
        if (d.tipo == Poder::Tipo::Nenhum) continue;
        for (const std::string& texto : {std::string(d.nome), std::string(d.efeito)}) {
            CAPTURE(texto);
            std::string saida;
            // Nome que ja e codigo ("HLT", "P(s)") fica como esta: o que nao pode e sobrar acento.
            if (!Ingles().Traduzir(texto, saida)) CHECK(SoAscii(texto));
        }
        for (float t = 0.0f; t < Poder::kCicloDaPrevia; t += 0.1f) {
            const std::string legenda = Poder::Previa(d.tipo, t).legenda;
            CAPTURE(legenda);
            std::string saida;
            if (!Ingles().Traduzir(legenda, saida)) CHECK(legenda.find("tiro") == std::string::npos);
        }
    }
}

TEST_CASE("Ingles: o TCC, do tema as correcoes") {
    for (const Golpe::Materia m : kTodasAsMaterias) {
        Traduzido("TCC em " + Tcc::Area(m));
        Traduzido(Tcc::Pergunta(m));
    }
    for (const auto etapa : {Objetivo::Etapa::Proposta, Objetivo::Etapa::Desenvolvimento, Objetivo::Etapa::Defesa,
                             Objetivo::Etapa::Correcoes}) {
        for (int n = 1; n <= 3; ++n) Traduzido(Objetivo::Falta(etapa, n));
    }
    for (const auto tipo : {Objetivo::Tipo::Reuniao, Objetivo::Tipo::Referencias, Objetivo::Tipo::Arguicao, Objetivo::Tipo::Entrega}) {
        for (int n = 0; n <= 2; ++n) Traduzido(Objetivo::Pede(tipo, n));
    }
    CHECK(Em(Ingles(), "TCC em Banco de Dados\norientador: Prof. Thiago") == "Thesis in Databases\nadvisor: Prof. Thiago");
}

TEST_CASE("Ingles: as palavras da tabela da programacao dinamica tambem cabem nela") {
    for (const auto& par : Paradigmas::Pares()) {
        const std::string a = Em(Ingles(), par.a), b = Em(Ingles(), par.b);
        CAPTURE(a);
        CAPTURE(b);
        CHECK(a.size() >= 5u);
        CHECK(a.size() <= 9u);
        CHECK(b.size() <= 9u);
        CHECK(Paradigmas::Subsequencia(a, b).size() >= 3u);
    }
}

TEST_CASE("Ingles: cada letra dos creditos tem desenho na folha, e a linha cabe") {
    std::size_t maior = 0;
    for (const char* linha : Lancamento::kCreditos) maior = std::max(maior, Lancamento::Letras(linha).size());
    std::vector<std::string> linhas(Lancamento::kCreditos.begin(), Lancamento::kCreditos.end());
    linhas.emplace_back(Lancamento::kSemBugs);
    linhas.emplace_back(Lancamento::kComUmBug);
    for (const std::string& linha : linhas) {
        const auto letras = Lancamento::Letras(Em(Ingles(), linha));
        CAPTURE(linha);
        CHECK(letras.size() > 5u);
        CHECK(letras.size() <= maior);
        for (const char32_t c : letras) {
            if (Lancamento::LetraSolida(c)) CHECK_FALSE(Lancamento::CaraDaLetra(c, false).empty());
        }
    }
}

TEST_CASE("Ingles: os placares montados de pedacos") {
    const Idioma::Dicionario& d = Ingles();
    CHECK(Em(d, "T3: UPDATE SET nota = 60 WHERE mat = 12") == "T3: UPDATE SET grade = 60 WHERE id = 12");
    CHECK(Em(d, "SELECT nome WHERE curso = 'INF'") == "SELECT name WHERE major = 'CS'");
    CHECK(Em(d, "while n > 0 do n := n - 1;\nTermina(P, 5) = SIM") == "while n > 0 do n := n - 1;\nHalts(P, 5) = YES");
    CHECK(Em(d, Termina::PlacarDoParadoxo(std::nullopt, true)) == "Halts cannot exist.\ncontradiction!");
    CHECK(Em(d, "jantar · comendo: Platão, Kant") == "dinner · eating: Plato, Kant");
    CHECK(Em(d, "Round Robin, q = 1,2 s  ·  CPU: ociosa  ·  prontos: P1 P2  ·  E/S: -") ==
          "Round Robin, q = 1.2 s  ·  CPU: idle  ·  ready: P1 P2  ·  I/O: -");
    CHECK(Em(d, "A: YES!  Problema B: for aninhado") == "A: YES!  Problem B: nested for");
    CHECK(Em(d, "G chama F: atira(x);\ndinâmico: x = 4, de quem chamou") == "G calls F: shoot(x);\ndynamic: x = 4, from the caller");
    CHECK(Em(d, "δ(q₀, a) = (pare, a, →)\nparou: 6 passos, Σ(4) = 4") == "δ(q₀, a) = (halt, a, →)\nhalted: 6 steps, Σ(4) = 4");
    CHECK(Em(d, "Mudança no Projeto: custo ×5") == "Change in Design: cost ×5");
}

// ---- O Modo Semestre ----

TEST_CASE("Ingles: cada carta do semestre, com o nome, a frase e os numeros") {
    for (const Aprendizados::Descricao& d : Aprendizados::Catalogo()) {
        Traduzido(d.nome);
        Traduzido(d.curto);
        Traduzido(d.linha);
        CHECK(Em(Ingles(), d.linha).size() <= static_cast<std::size_t>(Aprendizados::kLetrasDaFrase));
        for (const Aprendizados::Numero& n : d.numeros) Traduzido(n.texto);
    }
    for (const Aprendizados::Tipo t : Aprendizados::kTipos) {
        const std::string nome = Aprendizados::NomeDoTipo(t);
        Traduzido(nome);
        Traduzido(nome + " 2/3");
        Traduzido("COMBO DE " + nome + " 2/3");
        Traduzido("FECHA O COMBO DE " + nome);
    }
}

TEST_CASE("Ingles: cada conexao, com a frase, a conta e o carimbo") {
    for (const Aprendizados::Conexoes::Descricao& d : Aprendizados::Conexoes::Lista()) {
        for (const std::string& texto : {d.nome, d.linha, d.conta}) Traduzido(texto);
        if (!d.regra.carimbo.empty()) Traduzido(d.regra.carimbo);
        for (const auto& r : QuadroDoSemestre::RecadosDasConexoes(d.a, {d.id}, {d.id}, 1)) {
            Traduzido(r.linha);
            Traduzido(r.lembrete);
        }
        Traduzido(QuadroDoSemestre::Convite(d.a, {d.id}, 1));
        Traduzido(QuadroDoSemestre::EtiquetaDasConexoes({d.id}, {}, 1));
        Traduzido(QuadroDoSemestre::EtiquetaDasConexoes({}, {d.id}, 1));
    }
    const auto& lista = Aprendizados::Conexoes::Lista();
    const std::vector<Aprendizados::Conexao> tres{lista[0].id, lista[1].id, lista[2].id};
    Traduzido(QuadroDoSemestre::Convite(lista[0].a, tres, 1));
    Traduzido(QuadroDoSemestre::EtiquetaDasConexoes(tres, {}, 1));
    Traduzido(QuadroDoSemestre::EtiquetaDasConexoes(tres, tres, 1));
    Traduzido(QuadroDoSemestre::EtiquetaDasConexoes({}, tres, 1));
}

TEST_CASE("Ingles: a carta aprendida, com tudo o que ela pode trazer junto") {
    const Idioma::Dicionario& d = Ingles();
    CHECK(Em(d, "Você aprendeu pilha.") == "You learned stack.");
    CHECK(Em(d, "Você aprendeu pilha e fechou o combo overflow.") == "You learned stack and completed the overflow combo.");
    CHECK(Em(d, "Você aprendeu pilha, fechou o combo overflow e ativou as conexões pop guloso e índice.") ==
          "You learned stack, completed the overflow combo and activated connections: greedy pop and index.");
    CHECK(Em(d, "Você aprendeu pilha e ativou a conexão pop guloso e conectou com J2: índice, sudo e await.") ==
          "You learned stack and activated a connection: greedy pop and connected with P2: index, sudo and await.");
    CHECK(Em(d, "1/2  pop guloso: O que a capivara devolve vai primeiro no que dá para derrubar.") ==
          "1/2  greedy pop: What the capybara returns goes first for whatever can be shot down.");
}

TEST_CASE("Ingles: as horas complementares, das melhorias ao saldo") {
    const Semestre::Regras regras = Semestre::LerRegras(Ler(Asset("semestre.json")), Materias::LerMaterias(Ler(Asset("materias.json"))));
    const HorasDoSemestre::Tabela& tabela = regras.horas;
    REQUIRE_FALSE(tabela.Vazia());
    for (const HorasDoSemestre::Melhoria m : HorasDoSemestre::kTodas) {
        Traduzido(HorasDoSemestre::Nome(m));
        Traduzido(HorasDoSemestre::OQueMuda(m));
        for (int nivel = 0; nivel <= HorasDoSemestre::kNiveis; ++nivel) {
            if (nivel > 0) {
                Traduzido(HorasDoSemestre::OQueFaz(tabela, m, nivel));
                Traduzido(QuadroDasMelhorias::Comprou(m, nivel));
            }
            HorasDoSemestre::Carteira carteira;
            carteira.niveis.Por(m, nivel);
            Traduzido(QuadroDasMelhorias::Recado(tabela, carteira, m));
            for (const auto& l : QuadroDasMelhorias::Linhas(tabela, carteira)) {
                // O valor em numeros ("+10% → +20%") ja esta pronto nos dois idiomas.
                if (l.antesEDepois.find_first_of("abcdefghijklmnopqrstuvwxyz") != std::string::npos) Traduzido(l.antesEDepois);
                Traduzido(l.preco);
            }
        }
    }
    for (const std::string& texto :
         {QuadroDasMelhorias::Saldo(12), QuadroDasMelhorias::Botao({12}), QuadroDasMelhorias::Botao({12, 3}), QuadroDasMelhorias::DaProva(1),
          QuadroDasMelhorias::DaProva(12), QuadroDasMelhorias::DaProva(-1), QuadroDasMelhorias::DaProva(-12),
          QuadroDasMelhorias::Substitutiva(false), QuadroDasMelhorias::Substitutiva(true), QuadroDasMelhorias::DoSemestre(1, {1}, 0),
          QuadroDasMelhorias::DoSemestre(9, {12}, 0), QuadroDasMelhorias::DoSemestre(9, {12}, 8),
          QuadroDasMelhorias::DoSemestre(9, {12, 30}, 0), QuadroDasMelhorias::DoSemestre(9, {12, 30}, 8)}) Traduzido(texto);
    CHECK(Em(Ingles(), QuadroDasMelhorias::DoSemestre(9, {12, 30}, 0)) ==
          "The semester earned 9 credit hours for each of you: now P1 12 h, P2 30 h.");
}

TEST_CASE("Ingles: os broches do semestre, e a frase de quem os ganha") {
    for (const RecordeDoSemestre::Mencao m : RecordeDoSemestre::kTodas) {
        Traduzido(RecordeDoSemestre::Nome(m));
        Traduzido(RecordeDoSemestre::ComoGanhar(m));
        Traduzido(RecordeDoSemestre::FraseDoFim(true, {m}));
    }
    Traduzido(RecordeDoSemestre::FraseDoFim(true, {}));
    Traduzido(RecordeDoSemestre::FraseDoFim(true, {RecordeDoSemestre::kTodas.begin(), RecordeDoSemestre::kTodas.end()}));
    Traduzido("Ainda falta ganhar. " + RecordeDoSemestre::FaltaParaADourada({}));
}

TEST_CASE("Ingles: cada cosmetico, com a piada e as falas") {
    const Cosmeticos::Catalogo catalogo = Cosmeticos::LerCatalogo(Ler(Asset("cosmeticos.json")));
    REQUIRE(catalogo.itens.size() > 90);
    for (const Cosmeticos::Item& item : catalogo.itens) {
        Traduzido(item.nome);
        Traduzido(Cosmeticos::PiadaEm(item, 2030));
        for (const std::string& frase : item.frases) Traduzido(Enfeites::SepararOEmote(frase).texto);
    }
    for (const Cosmeticos::Lugar l : Cosmeticos::kLugares) Traduzido(Cosmeticos::Nome(l));
}

TEST_CASE("Ingles: o rotulo da previa de cada carta") {
    for (const Aprendizados::Descricao& d : Aprendizados::Catalogo()) {
        for (float t = 0.0f; t < Aprendizados::kCicloDaPrevia; t += 0.1f) {
            for (const auto& r : Aprendizados::Previa(d.id, t).rotulos) {
                CAPTURE(r.texto);
                std::string saida;
                // O codigo ("push()", "SELECT") e o sinal ("3σ") ficam como estao; o que nao pode e sobrar acento.
                if (!Ingles().Traduzir(r.texto, saida) && r.texto.size() > 3) CHECK(SoAscii(r.texto));
            }
        }
    }
}

TEST_CASE("Ingles: as linhas compostas das telas do semestre") {
    for (const int quantas : {1, 2, 3}) {
        for (int daMonitoria = 0; daMonitoria <= quantas; ++daMonitoria) {
            const std::string trocas = QuadroDoSemestre::Trocas(quantas, daMonitoria);
            Traduzido(trocas);
            Traduzido("Trocar esta carta por outra da mesma matéria. " + trocas);
        }
    }
    for (const int prova : {0, 3}) Traduzido(QuadroDoSemestre::DaFaixa(prova, 8));
    Traduzido(QuadroDoSemestre::DaFaixa(9, 8, true));
    Traduzido(QuadroDoSemestre::DaFaixa(3, 8, false, true));
    Traduzido(QuadroDoSemestre::TempoDaEscolha(3.0f));

    const Idioma::Dicionario& d = Ingles();
    CHECK(Em(d, "8 de 8, com CR 91.20, e 64.00 na prova final.") == "8 out of 8, with a 91.20 GPA, and 64.00 on the final exam.");
    CHECK(Em(d, "INF 332 ficou abaixo de 60, na prova 3: 2 aprovações, CR 71.00.") ==
          "Below 60 in INF 332, on exam 3: 2 exams passed, 71.00 GPA.");
    CHECK(Em(d, "Veterane (1 de 2): J2 já cursou INF 220 (Banco de Dados). O que lembra dela?") ==
          "Seniority (1 of 2): P2 already took INF 220 (Databases). What do you remember?");
    CHECK(Em(d, "Ativa a conexão pop guloso, com pilha de J2.") == "Activates the greedy pop connection, with P2's stack.");
    CHECK(Em(d, "Fecha o combo de raspão: off-by-one.") == "Completes the graze combo: off-by-one.");
    CHECK(Em(d, "pop guloso, com pilha (INF 213)") == "greedy pop, with stack (INF 213)");
    CHECK(Em(d, "pilha (J2) + algoritmo guloso (J1)") == "stack (P2) + greedy algorithm (P1)");
    CHECK(Em(d, "Faltam 2 poderes de Ponto Extra para fechar.") == "2 Extra Credit powers to go.");
    CHECK(Em(d, "Você leva pilha. Conexão pop guloso, com algoritmo guloso. Falta J2.") ==
          "You take stack. greedy pop connection, with greedy algorithm. Waiting for P2.");
    CHECK(Em(d, "Você leva pilha. Falta J2.") == "You take stack. Waiting for P2.");
}

TEST_CASE("Ingles: os carimbos dos poderes na luta") {
    const Idioma::Dicionario& d = Ingles();
    CHECK(Em(d, "r = 0,98") == "r = 0.98");
    CHECK(Em(d, "R² = 0,99") == "R² = 0.99");
    CHECK(Em(d, "você · snapshot 2") == "you · snapshot 2");
    CHECK(Em(d, "atestado 1/2") == "doctor's note 1/2");
    CHECK(Em(d, "conexão com J2: pop guloso") == "connection with P2: greedy pop");
    for (const char* texto : {"amostra", "pago", "bloqueado", "previsto", "teste quebrou", "testes passando", "aceita", "rejeitada",
                              "espelho", "disparou!", "entregue!", "build quebrou", "restaurado", "‖ linha 42", "+2 treino", "+4 casas",
                              "anda(): é pato!", "n + 1: falhou!", "estrelas: 3"}) {
        Traduzido(texto);
    }
}
