// O idioma do jogo (Idioma.h), e as traducoes de verdade (Assets/Idiomas).

#include "doctest.h"

#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "../Source/Aluno/Boletim.h"
#include "../Source/Aluno/Mencoes.h"
#include "../Source/Aluno/Progresso.h"
#include "../Source/Curso/Materias.h"
#include "../Source/Interface/Idioma.h"
#include "../Source/Interface/Manual.h"
#include "../Source/Interface/Pausa.h"
#include "../Source/Motor/Configuracao.h"
#include "../Source/Motor/Json.h"
#include "../Source/Regras/Dificuldade.h"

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
