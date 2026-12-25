// As materias do curso.

#include "doctest.h"
#include "../Source/Regras/Dificuldade.h"

#include <string>

#include "../Source/Curso/Materias.h"
#include "../Source/Aluno/Progresso.h"

namespace {

    bool Menciona(const std::vector<std::string>& problemas, const std::string& trecho) {
        for (const auto& p : problemas) {
            if (p.find(trecho) != std::string::npos) return true;
        }
        return false;
    }

    /// Um curso pequeno com as tres formas de desbloqueio.
    const char* kCurso = R"({
      "materias": [
        { "codigo": "A", "nome": "Materia A", "coluna": 0, "chefe": "salles",
          "desbloqueio": { "tipo": "sempre" } },
        { "codigo": "B", "nome": "Materia B", "coluna": 1,
          "desbloqueio": { "tipo": "aprovadoEm", "materias": ["A"] } },
        { "codigo": "C", "nome": "Materia C", "coluna": 1,
          "desbloqueio": { "tipo": "aprovadoEm", "materias": ["A"] } },
        { "codigo": "D", "nome": "Materia D", "coluna": 2,
          "desbloqueio": { "tipo": "aprovadasNaColuna", "quantas": 2, "coluna": 1 } }
      ]
    })";

    Progresso ComAprovacoes(const Materias::Lista& l, const std::vector<std::string>& codigos) {
        Progresso p;
        for (const auto& c : codigos) p.RegistrarNota(l.IndiceDe(c), 80.0f, Dificuldade::Nivel::Normal);
        return p;
    }
}

// Leitura.

TEST_CASE("Materias: le a lista inteira") {
    const auto l = Materias::LerMaterias(kCurso);
    CHECK(l.problemas.empty());
    REQUIRE(l.Quantas() == 4);
    CHECK(l.materias[0].codigo == "A");
    CHECK(l.materias[0].nome == "Materia A");
    CHECK(l.materias[0].chefe == "salles");
    CHECK(l.materias[1].chefe.empty());   // materia sem chefe e normal
}

TEST_CASE("Materias: o nome pode ser qualquer coisa, o codigo nao") {
    // O nome e so o que aparece no botao; o codigo e a chave que vai para o save.
    CHECK(Materias::CodigoServe("INF213"));
    CHECK(Materias::CodigoServe("TCC"));
    CHECK(Materias::CodigoServe("A1"));
    CHECK_FALSE(Materias::CodigoServe("INF 213"));   // espaco
    CHECK_FALSE(Materias::CodigoServe("INF-213"));   // hifen
    CHECK_FALSE(Materias::CodigoServe(""));
}

TEST_CASE("Materias: indice e codigo se convertem nos dois sentidos") {
    const auto l = Materias::LerMaterias(kCurso);
    for (int i = 0; i < l.Quantas(); ++i) {
        CAPTURE(i);
        CHECK(l.IndiceDe(l.CodigoDe(i)) == i);
    }
    CHECK(l.IndiceDe("NAOEXISTE") == -1);
    CHECK(l.CodigoDe(99).empty());
    CHECK(l.Por(99) == nullptr);
}

TEST_CASE("Materias: a coluna agrupa, e e declarada uma vez so") {
    const auto l = Materias::LerMaterias(kCurso);
    CHECK(l.DaColuna(0).size() == 1);
    CHECK(l.DaColuna(1).size() == 2);
    CHECK(l.DaColuna(2).size() == 1);
    CHECK(l.DaColuna(7).empty());
    CHECK(l.QuantasColunas() == 3);
}

// Desbloqueio.

TEST_CASE("Materias: 'sempre' abre com progresso zerado") {
    const auto l = Materias::LerMaterias(kCurso);
    const Progresso vazio;
    CHECK(l.Desbloqueada(l.IndiceDe("A"), vazio));
    CHECK_FALSE(l.Desbloqueada(l.IndiceDe("B"), vazio));
    CHECK_FALSE(l.Desbloqueada(l.IndiceDe("D"), vazio));
}

TEST_CASE("Materias: 'aprovadoEm' exige a nota, nao a tentativa") {
    const auto l = Materias::LerMaterias(kCurso);

    Progresso reprovado;
    reprovado.RegistrarNota(l.IndiceDe("A"), 55.0f, Dificuldade::Nivel::Normal);   // jogou e nao passou
    CHECK_FALSE(l.Desbloqueada(l.IndiceDe("B"), reprovado));

    const auto aprovado = ComAprovacoes(l, {"A"});
    CHECK(l.Desbloqueada(l.IndiceDe("B"), aprovado));
    CHECK(l.Desbloqueada(l.IndiceDe("C"), aprovado));
}

TEST_CASE("Materias: 'aprovadasNaColuna' conta quantas, nao quais") {
    const auto l = Materias::LerMaterias(kCurso);

    CHECK_FALSE(l.Desbloqueada(l.IndiceDe("D"), ComAprovacoes(l, {"A"})));
    CHECK_FALSE(l.Desbloqueada(l.IndiceDe("D"), ComAprovacoes(l, {"A", "B"})));
    CHECK(l.Desbloqueada(l.IndiceDe("D"), ComAprovacoes(l, {"A", "B", "C"})));
}

TEST_CASE("Materias: uma reprovacao depois de aprovar nao re-tranca") {
    // O desbloqueio le o recorde, nao a ultima nota.
    const auto l = Materias::LerMaterias(kCurso);
    Progresso p;
    p.RegistrarNota(l.IndiceDe("A"), 80.0f, Dificuldade::Nivel::Normal);
    p.RegistrarNota(l.IndiceDe("A"), 30.0f, Dificuldade::Nivel::Normal);
    CHECK(l.Desbloqueada(l.IndiceDe("B"), p));
}

TEST_CASE("Materias: exigencia mutua nao causa laco infinito") {
    // "A exige B" e "B exige A" olham a nota um do outro, nao o desbloqueio.
    const auto l = Materias::LerMaterias(R"({
      "materias": [
        { "codigo": "X", "coluna": 0, "desbloqueio": { "tipo": "sempre" } },
        { "codigo": "A", "coluna": 1, "desbloqueio": { "tipo": "aprovadoEm", "materias": ["B"] } },
        { "codigo": "B", "coluna": 1, "desbloqueio": { "tipo": "aprovadoEm", "materias": ["A"] } }
      ]
    })");
    const Progresso vazio;
    CHECK_FALSE(l.Desbloqueada(l.IndiceDe("A"), vazio));
    CHECK_FALSE(l.Desbloqueada(l.IndiceDe("B"), vazio));
}

TEST_CASE("Materias: indice fora da lista nunca esta desbloqueado") {
    const auto l = Materias::LerMaterias(kCurso);
    CHECK_FALSE(l.Desbloqueada(-1, Progresso()));
    CHECK_FALSE(l.Desbloqueada(99, Progresso()));
}

// As conferencias que so dao para fazer com a lista inteira.

TEST_CASE("Materias: regra que cita codigo inexistente e relatada") {
    // Em jogo isso nao daria erro: a materia so ficaria fechada para sempre.
    const auto l = Materias::LerMaterias(R"({
      "materias": [
        { "codigo": "A", "coluna": 0, "desbloqueio": { "tipo": "sempre" } },
        { "codigo": "B", "coluna": 1,
          "desbloqueio": { "tipo": "aprovadoEm", "materias": ["NAOEXISTE"] } }
      ]
    })");
    CHECK(Menciona(l.problemas, "NAOEXISTE"));
    CHECK(Menciona(l.problemas, "nunca vai abrir"));
}

TEST_CASE("Materias: a musica da batalha - a da prova do semestre, a da materia ou a de sempre, nesta ordem") {
    Materias::Materia semMusica, comMusica;
    comMusica.musica = "dela.ogg";
    CHECK(Materias::MusicaDaBatalha(&semMusica, {}).arquivo == Materias::kMusicaPadrao);
    CHECK(Materias::MusicaDaBatalha(nullptr, {}).arquivo == Materias::kMusicaPadrao);
    CHECK(Materias::MusicaDaBatalha(&comMusica, {}).arquivo == "dela.ogg");
    CHECK(Materias::MusicaDaBatalha(&semMusica, {"da-prova.ogg", false}).arquivo == "da-prova.ogg");
    CHECK(Materias::MusicaDaBatalha(&comMusica, {"da-prova.ogg", false}).arquivo == "da-prova.ogg");
}

TEST_CASE("Materias: so acompanha a luta a musica composta para as fases dela - a da materia, e a da prova que o diz") {
    Materias::Materia semMusica, comMusica;
    comMusica.musica = "dela.ogg";
    CHECK(Materias::MusicaDaBatalha(&comMusica, {}).porFase);
    CHECK_FALSE(Materias::MusicaDaBatalha(&semMusica, {}).porFase);
    CHECK_FALSE(Materias::MusicaDaBatalha(nullptr, {}).porFase);
    // A da prova diz por si, seja qual for a materia sorteada.
    CHECK(Materias::MusicaDaBatalha(&semMusica, {"da-prova.ogg", true}).porFase);
    CHECK_FALSE(Materias::MusicaDaBatalha(&comMusica, {"da-prova.ogg", false}).porFase);
}

TEST_CASE("Materias: o atalho do codigo secreto - so na secreta, e de uma materia que existe") {
    const auto l = Materias::LerMaterias(R"({
      "materias": [
        { "codigo": "A", "coluna": 0, "desbloqueio": { "tipo": "sempre" } },
        { "codigo": "B", "coluna": 1, "atalho": "A", "desbloqueio": { "tipo": "sempre" } },
        { "codigo": "C", "coluna": 2, "secreta": true, "atalho": "SUMIU", "desbloqueio": { "tipo": "sempre" } },
        { "codigo": "D", "coluna": 2, "secreta": true, "atalho": "A",
          "desbloqueio": { "tipo": "aprovadoEm", "materias": ["C"] } }
      ]
    })");
    CHECK(Menciona(l.problemas, "so na secreta"));
    CHECK(Menciona(l.problemas, "SUMIU"));
    CHECK(l.Por(l.IndiceDe("B"))->atalho.empty());
    // A D abre pela regra, ou pelo atalho: com ele na ficha, basta passar na A.
    const int d = l.IndiceDe("D");
    Progresso p;
    p.RegistrarNota(l.IndiceDe("A"), 100.0f, Dificuldade::Nivel::Normal);
    CHECK_FALSE(l.Desbloqueada(d, p));
    p.RegistrarAtividade(Materias::ChaveDoAtalho("D"));
    CHECK(l.Desbloqueada(d, p));
}

TEST_CASE("Materias: regra IMPOSSIVEL e relatada") {
    // Duas aprovacoes numa coluna de uma materia so: aquela materia nunca abre.
    const auto l = Materias::LerMaterias(R"({
      "materias": [
        { "codigo": "A", "coluna": 0, "desbloqueio": { "tipo": "sempre" } },
        { "codigo": "B", "coluna": 1,
          "desbloqueio": { "tipo": "aprovadasNaColuna", "quantas": 2, "coluna": 0 } }
      ]
    })");
    CHECK(Menciona(l.problemas, "nunca vai abrir"));
    CHECK(Menciona(l.problemas, "so tem 1"));
}

TEST_CASE("Materias: curso sem nenhuma porta de entrada e relatado") {
    const auto l = Materias::LerMaterias(R"({
      "materias": [
        { "codigo": "A", "coluna": 0, "desbloqueio": { "tipo": "aprovadoEm", "materias": ["A"] } }
      ]
    })");
    CHECK(Menciona(l.problemas, "sempre"));
}

TEST_CASE("Materias: codigo repetido fica com a primeira") {
    // Duas materias com o mesmo codigo dividiriam a mesma nota no save.
    const auto l = Materias::LerMaterias(R"({
      "materias": [
        { "codigo": "A", "nome": "primeira", "coluna": 0, "desbloqueio": { "tipo": "sempre" } },
        { "codigo": "A", "nome": "segunda", "coluna": 1, "desbloqueio": { "tipo": "sempre" } }
      ]
    })");
    CHECK(Menciona(l.problemas, "repetido"));
    REQUIRE(l.Quantas() == 1);
    CHECK(l.materias[0].nome == "primeira");
}

TEST_CASE("Materias: uma materia ruim nao leva as boas") {
    const auto l = Materias::LerMaterias(R"({
      "materias": [
        { "codigo": "A", "coluna": 0, "desbloqueio": { "tipo": "sempre" } },
        { "codigo": "B", "coluna": 1 },
        { "codigo": "C", "coluna": 1, "desbloqueio": { "tipo": "sempre" } }
      ]
    })");
    CHECK(Menciona(l.problemas, "desbloqueio"));
    CHECK(l.Quantas() == 2);
    CHECK(l.IndiceDe("B") == -1);
}

TEST_CASE("Materias: tipo de desbloqueio desconhecido e recusado") {
    const auto l = Materias::LerMaterias(R"({
      "materias": [
        { "codigo": "A", "coluna": 0, "desbloqueio": { "tipo": "quandoEuQuiser" } }
      ]
    })");
    CHECK(Menciona(l.problemas, "quandoEuQuiser"));
}

TEST_CASE("Materias: coluna negativa e avisada, e vale a dos pre-requisitos") {
    const auto l = Materias::LerMaterias(R"({
      "materias": [ { "codigo": "A", "coluna": -2, "desbloqueio": { "tipo": "sempre" } } ]
    })");
    CHECK(Menciona(l.problemas, "coluna"));
    REQUIRE(l.Quantas() == 1);
    CHECK(l.materias[0].coluna == 0);
}

TEST_CASE("Materias: texto que nao e JSON e relatado, nao lancado") {
    CHECK_FALSE(Materias::LerMaterias("{ nao fecha").problemas.empty());
    CHECK(Materias::LerMaterias("{ nao fecha").Quantas() == 0);
    CHECK(Materias::LerMaterias("{}").Quantas() == 0);
    CHECK(Materias::LerMaterias("").Quantas() == 0);
}

// A propriedade que motiva o arquivo inteiro.

TEST_CASE("Materias: reordenar a lista NAO muda os codigos") {
    // Aqui a mesma materia tem o mesmo codigo em qualquer ordem.
    const auto antes = Materias::LerMaterias(R"({
      "materias": [
        { "codigo": "A", "coluna": 0, "desbloqueio": { "tipo": "sempre" } },
        { "codigo": "B", "coluna": 1, "desbloqueio": { "tipo": "sempre" } }
      ]
    })");
    const auto depois = Materias::LerMaterias(R"({
      "materias": [
        { "codigo": "Z", "coluna": 0, "desbloqueio": { "tipo": "sempre" } },
        { "codigo": "A", "coluna": 0, "desbloqueio": { "tipo": "sempre" } },
        { "codigo": "B", "coluna": 1, "desbloqueio": { "tipo": "sempre" } }
      ]
    })");

    // O indice de A mudou...
    CHECK(antes.IndiceDe("A") == 0);
    CHECK(depois.IndiceDe("A") == 1);

    // ...mas o codigo, que e o que vai para o disco, continua "A".
    CHECK(antes.CodigoDe(antes.IndiceDe("A")) == depois.CodigoDe(depois.IndiceDe("A")));
}

// A frase que explica por que a materia esta fechada.

TEST_CASE("Materias: materia que abre sempre nao tem o que explicar") {
    const auto l = Materias::LerMaterias(R"({
      "materias": [
        { "codigo": "A", "nome": "INF 110", "coluna": 0, "desbloqueio": { "tipo": "sempre" } }
      ]
    })");
    CHECK(l.ExigenciaDe(l.IndiceDe("A")).empty());
}

TEST_CASE("Materias: a exigencia cita o NOME em tela, nao o codigo") {
    // O botao ao lado diz "INF 213"; o codigo gravado e "INF213".
    const auto l = Materias::LerMaterias(R"({
      "materias": [
        { "codigo": "INF213", "nome": "INF 213", "coluna": 0, "desbloqueio": { "tipo": "sempre" } },
        { "codigo": "INF250", "nome": "INF 250", "coluna": 1,
          "desbloqueio": { "tipo": "aprovadoEm", "materias": ["INF213"] } }
      ]
    })");
    CHECK(l.ExigenciaDe(l.IndiceDe("INF250")) == "Precisa passar em INF 213");
}

TEST_CASE("Materias: a exigencia lista varias materias com virgula e 'e'") {
    const auto l = Materias::LerMaterias(R"({
      "materias": [
        { "codigo": "A", "nome": "INF 110", "coluna": 0, "desbloqueio": { "tipo": "sempre" } },
        { "codigo": "B", "nome": "INF 213", "coluna": 0, "desbloqueio": { "tipo": "sempre" } },
        { "codigo": "C", "nome": "INF 250", "coluna": 0, "desbloqueio": { "tipo": "sempre" } },
        { "codigo": "D", "nome": "TCC", "coluna": 1,
          "desbloqueio": { "tipo": "aprovadoEm", "materias": ["A", "B", "C"] } }
      ]
    })");
    CHECK(l.ExigenciaDe(l.IndiceDe("D")) == "Precisa passar em INF 110, INF 213 e INF 250");
}

TEST_CASE("Materias: aprovacoes na coluna de tras sao 'a coluna anterior'") {
    const auto l = Materias::LerMaterias(R"({
      "materias": [
        { "codigo": "A", "nome": "A", "coluna": 0, "desbloqueio": { "tipo": "sempre" } },
        { "codigo": "B", "nome": "B", "coluna": 0, "desbloqueio": { "tipo": "sempre" } },
        { "codigo": "C", "nome": "C", "coluna": 1,
          "desbloqueio": { "tipo": "aprovadasNaColuna", "quantas": 2, "coluna": 0 } }
      ]
    })");
    CHECK(l.ExigenciaDe(l.IndiceDe("C")) == "Precisa de 2 aprovações na coluna anterior");
}

TEST_CASE("Materias: coluna que NAO e a anterior aparece numerada a partir de 1") {
    // Nada no formato obriga a regra a olhar para a coluna de tras.
    const auto l = Materias::LerMaterias(R"({
      "materias": [
        { "codigo": "A", "nome": "A", "coluna": 0, "desbloqueio": { "tipo": "sempre" } },
        { "codigo": "B", "nome": "B", "coluna": 0, "desbloqueio": { "tipo": "sempre" } },
        { "codigo": "C", "nome": "C", "coluna": 3,
          "desbloqueio": { "tipo": "aprovadasNaColuna", "quantas": 2, "coluna": 0 } }
      ]
    })");
    CHECK(l.ExigenciaDe(l.IndiceDe("C")) == "Precisa de 2 aprovações na coluna 1");
}

TEST_CASE("Materias: uma aprovacao so e dita no singular") {
    const auto l = Materias::LerMaterias(R"({
      "materias": [
        { "codigo": "A", "nome": "A", "coluna": 0, "desbloqueio": { "tipo": "sempre" } },
        { "codigo": "C", "nome": "C", "coluna": 1,
          "desbloqueio": { "tipo": "aprovadasNaColuna", "quantas": 1, "coluna": 0 } }
      ]
    })");
    CHECK(l.ExigenciaDe(l.IndiceDe("C")) == "Precisa de 1 aprovação na coluna anterior");
}

TEST_CASE("Materias: indice fora da lista nao tem exigencia nem quebra") {
    const auto l = Materias::LerMaterias(R"({
      "materias": [
        { "codigo": "A", "nome": "A", "coluna": 0, "desbloqueio": { "tipo": "sempre" } }
      ]
    })");
    CHECK(l.ExigenciaDe(-1).empty());
    CHECK(l.ExigenciaDe(99).empty());
}

TEST_CASE("Materias: a exigencia concorda com a regra que fecha a materia") {
    // A propriedade que importa.
    const auto l = Materias::LerMaterias(R"({
      "materias": [
        { "codigo": "INF110", "nome": "INF 110", "coluna": 0, "desbloqueio": { "tipo": "sempre" } },
        { "codigo": "INF213", "nome": "INF 213", "coluna": 1,
          "desbloqueio": { "tipo": "aprovadoEm", "materias": ["INF110"] } }
      ]
    })");
    const int fechada = l.IndiceDe("INF213");
    const std::string frase = l.ExigenciaDe(fechada);

    Progresso vazio;
    CHECK_FALSE(l.Desbloqueada(fechada, vazio));
    CHECK(frase.find(l.Por(l.IndiceDe("INF110"))->nome) != std::string::npos);

    Progresso passou;
    passou.RegistrarNota(l.IndiceDe("INF110"), 70.0f, Dificuldade::Nivel::Normal);
    CHECK(l.Desbloqueada(fechada, passou));
}

// O nome da disciplina e o professor. Sao campos de apresentacao: nao vao para o disco, nao entram
// em regra de desbloqueio e nao escolhem chefe.

TEST_CASE("Materias: le o nome da disciplina e o professor") {
    const auto l = Materias::LerMaterias(R"({
      "materias": [
        { "codigo": "INF220", "nome": "INF 220",
          "nomeCompleto": "Banco de Dados", "professor": "Thiago",
          "coluna": 0, "chefe": "thiago", "desbloqueio": { "tipo": "sempre" } }
      ]
    })");
    const Materias::Materia* m = l.Por(l.IndiceDe("INF220"));
    REQUIRE(m != nullptr);
    CHECK(m->nomeCompleto == "Banco de Dados");
    CHECK(m->professor == "Thiago");
}

TEST_CASE("Materias: sem os campos novos a materia continua valendo, com eles vazios") {
    // Toda materia anterior a estes campos cai aqui.
    const auto l = Materias::LerMaterias(R"({
      "materias": [
        { "codigo": "A", "nome": "A", "coluna": 0, "desbloqueio": { "tipo": "sempre" } }
      ]
    })");
    CHECK(l.problemas.empty());
    const Materias::Materia* m = l.Por(l.IndiceDe("A"));
    REQUIRE(m != nullptr);
    CHECK(m->nomeCompleto.empty());
    CHECK(m->professor.empty());
}

TEST_CASE("Materias: ter professor NAO e ter batalha") {
    // O TCC de verdade: professor conhecido, chefe ainda nao feito.
    const auto l = Materias::LerMaterias(R"({
      "materias": [
        { "codigo": "TCC", "nome": "TCC",
          "nomeCompleto": "Trabalho de Conclusao de Curso", "professor": "Hugo",
          "coluna": 0, "desbloqueio": { "tipo": "sempre" } }
      ]
    })");
    const Materias::Materia* m = l.Por(l.IndiceDe("TCC"));
    REQUIRE(m != nullptr);
    CHECK(m->professor == "Hugo");
    CHECK(m->chefe.empty());
}

// A grade sai dos pre-requisitos: ninguem escreve a coluna.

namespace {
    int ColunaDe(const Materias::Lista& l, const std::string& codigo) {
        const Materias::Materia* m = l.Por(l.IndiceDe(codigo));
        return m ? m->coluna : -99;
    }
}

TEST_CASE("Materias: sem coluna no arquivo, ela fica uma depois da mais adiantada das que pede") {
    const auto l = Materias::LerMaterias(R"({ "materias": [
        { "codigo": "A", "desbloqueio": { "tipo": "sempre" } },
        { "codigo": "B", "desbloqueio": { "tipo": "aprovadoEm", "materias": ["A"] } },
        { "codigo": "C", "desbloqueio": { "tipo": "aprovadoEm", "materias": ["A", "B"] } },
        { "codigo": "D", "desbloqueio": { "tipo": "aprovadasNaColuna", "quantas": 1, "colunaDe": "C" } }
    ] })");
    CHECK(l.problemas.empty());
    CHECK(ColunaDe(l, "A") == 0);
    CHECK(ColunaDe(l, "B") == 1);
    CHECK(ColunaDe(l, "C") == 2);
    CHECK(ColunaDe(l, "D") == 3);
}

TEST_CASE("Materias: a ordem do arquivo nao importa para a coluna") {
    const auto l = Materias::LerMaterias(R"({ "materias": [
        { "codigo": "C", "desbloqueio": { "tipo": "aprovadoEm", "materias": ["B"] } },
        { "codigo": "B", "desbloqueio": { "tipo": "aprovadoEm", "materias": ["A"] } },
        { "codigo": "A", "desbloqueio": { "tipo": "sempre" } }
    ] })");
    CHECK(l.problemas.empty());
    CHECK(ColunaDe(l, "C") == 2);
    CHECK(ColunaDe(l, "B") == 1);
    CHECK(ColunaDe(l, "A") == 0);
}

TEST_CASE("Materias: uma materia nova no meio empurra as seguintes, e a regra da coluna vai junto") {
    // A N entra entre a A e a B; a D conta aprovacoes na coluna da B, que passou de 1 para 2.
    const auto l = Materias::LerMaterias(R"({ "materias": [
        { "codigo": "A", "nome": "A", "desbloqueio": { "tipo": "sempre" } },
        { "codigo": "B", "nome": "B", "desbloqueio": { "tipo": "aprovadoEm", "materias": ["N"] } },
        { "codigo": "C", "nome": "C", "desbloqueio": { "tipo": "aprovadoEm", "materias": ["N"] } },
        { "codigo": "D", "nome": "D", "desbloqueio": { "tipo": "aprovadasNaColuna", "quantas": 2, "colunaDe": "B" } },
        { "codigo": "N", "nome": "N", "desbloqueio": { "tipo": "aprovadoEm", "materias": ["A"] } }
    ] })");
    CHECK(l.problemas.empty());
    CHECK(ColunaDe(l, "B") == 2);
    CHECK(ColunaDe(l, "D") == 3);
    CHECK(l.Por(l.IndiceDe("D"))->desbloqueio.coluna == 2);
    Progresso p;
    p.RegistrarNota(l.IndiceDe("B"), 70.0f, Dificuldade::Nivel::Normal);
    CHECK_FALSE(l.Desbloqueada(l.IndiceDe("D"), p));
    p.RegistrarNota(l.IndiceDe("C"), 70.0f, Dificuldade::Nivel::Normal);
    CHECK(l.Desbloqueada(l.IndiceDe("D"), p));
}

TEST_CASE("Materias: quem escreve a coluna a fixa, e quem pede essa materia vem depois") {
    // O periodo de uma materia sem pre-requisito, no meio do curso.
    const auto l = Materias::LerMaterias(R"({ "materias": [
        { "codigo": "A", "desbloqueio": { "tipo": "sempre" } },
        { "codigo": "P", "coluna": 3, "desbloqueio": { "tipo": "sempre" } },
        { "codigo": "Q", "desbloqueio": { "tipo": "aprovadoEm", "materias": ["A", "P"] } }
    ] })");
    CHECK(l.problemas.empty());
    CHECK(ColunaDe(l, "P") == 3);
    CHECK(ColunaDe(l, "Q") == 4);
}

TEST_CASE("Materias: as optativas vao para depois das obrigatorias, com a secreta no fim") {
    const auto l = Materias::LerMaterias(R"({ "materias": [
        { "codigo": "S", "optativa": true, "secreta": true, "desbloqueio": { "tipo": "sempre" } },
        { "codigo": "O2", "optativa": true, "desbloqueio": { "tipo": "aprovadoEm", "materias": ["O1"] } },
        { "codigo": "O1", "optativa": true, "desbloqueio": { "tipo": "aprovadoEm", "materias": ["A"] } },
        { "codigo": "A", "desbloqueio": { "tipo": "sempre" } },
        { "codigo": "B", "desbloqueio": { "tipo": "aprovadoEm", "materias": ["A"] } }
    ] })");
    CHECK(l.problemas.empty());
    CHECK(l.QuantasColunasObrigatorias() == 2);
    CHECK(ColunaDe(l, "O1") == 2);
    CHECK(ColunaDe(l, "O2") == 3);   // pede a O1: vem depois dela
    CHECK(ColunaDe(l, "S") == 4);
}

TEST_CASE("Materias: a quinta optativa vai para a linha de baixo, e a decima terceira para a outra pagina") {
    std::string texto = R"({ "materias": [ { "codigo": "A", "desbloqueio": { "tipo": "sempre" } })";
    for (int i = 0; i < 13; ++i) {
        texto += R"(, { "codigo": "O)" + std::to_string(i) + R"(", "optativa": true, "desbloqueio": { "tipo": "sempre" } })";
    }
    const auto l = Materias::LerMaterias(texto + "] }");
    CHECK(l.problemas.empty());
    CHECK(ColunaDe(l, "O3") == 4);
    CHECK(ColunaDe(l, "O4") == 1);
    CHECK(ColunaDe(l, "O11") == 4);
    CHECK(ColunaDe(l, "O12") == 5);
}

TEST_CASE("Materias: a secreta tem uma coluna so dela, mesmo com lugar nas linhas das optativas") {
    std::string texto = R"({ "materias": [ { "codigo": "A", "desbloqueio": { "tipo": "sempre" } },
        { "codigo": "S", "optativa": true, "secreta": true, "desbloqueio": { "tipo": "sempre" } })";
    for (int i = 0; i < 5; ++i) {
        texto += R"(, { "codigo": "O)" + std::to_string(i) + R"(", "optativa": true, "desbloqueio": { "tipo": "sempre" } })";
    }
    const auto l = Materias::LerMaterias(texto + "] }");
    CHECK(l.problemas.empty());
    CHECK(ColunaDe(l, "O4") == 1);
    CHECK(ColunaDe(l, "S") == 5);
}

TEST_CASE("Materias: pre-requisito que da a volta e avisado, e nao trava a leitura") {
    const auto l = Materias::LerMaterias(R"({ "materias": [
        { "codigo": "X", "desbloqueio": { "tipo": "sempre" } },
        { "codigo": "A", "desbloqueio": { "tipo": "aprovadoEm", "materias": ["B"] } },
        { "codigo": "B", "desbloqueio": { "tipo": "aprovadoEm", "materias": ["A"] } }
    ] })");
    CHECK(l.Quantas() == 3);
    CHECK(l.problemas.size() == 2);
    CHECK(Menciona(l.problemas, "materia A: os pre-requisitos dela nunca se cumprem"));
    CHECK(Menciona(l.problemas, "materia B: os pre-requisitos dela nunca se cumprem"));
}

TEST_CASE("Materias: optativas que pedem uma a outra tambem sao avisadas") {
    const auto l = Materias::LerMaterias(R"({ "materias": [
        { "codigo": "X", "desbloqueio": { "tipo": "sempre" } },
        { "codigo": "O1", "optativa": true, "desbloqueio": { "tipo": "aprovadoEm", "materias": ["O2"] } },
        { "codigo": "O2", "optativa": true, "desbloqueio": { "tipo": "aprovadoEm", "materias": ["O1"] } }
    ] })");
    CHECK(l.Quantas() == 3);
    CHECK(l.problemas.size() == 2);
}

TEST_CASE("Materias: colunaDe de uma materia que nao existe e avisado, e a regra nunca abre") {
    const auto l = Materias::LerMaterias(R"({ "materias": [
        { "codigo": "A", "desbloqueio": { "tipo": "sempre" } },
        { "codigo": "B", "desbloqueio": { "tipo": "aprovadasNaColuna", "quantas": 1, "colunaDe": "SUMIU" } }
    ] })");
    CHECK(l.problemas.size() == 1);
    CHECK(Menciona(l.problemas, "SUMIU"));
    Progresso p;
    p.RegistrarNota(0, 100.0f, Dificuldade::Nivel::Normal);
    CHECK_FALSE(l.Desbloqueada(1, p));
}

TEST_CASE("Materias: uma obrigatoria que pede uma optativa e avisada") {
    const auto l = Materias::LerMaterias(R"({ "materias": [
        { "codigo": "A", "desbloqueio": { "tipo": "sempre" } },
        { "codigo": "OPT", "optativa": true, "desbloqueio": { "tipo": "sempre" } },
        { "codigo": "B", "desbloqueio": { "tipo": "aprovadoEm", "materias": ["OPT"] } }
    ] })");
    CHECK(Menciona(l.problemas, "OPT"));
}

// As linhas entre duas colunas: a tela liga so quem pede a quem e pedido.

TEST_CASE("Materias: uma pede a outra pela aprovacao nela, ou por contar a coluna dela") {
    const auto l = Materias::LerMaterias(R"({ "materias": [
        { "codigo": "A", "desbloqueio": { "tipo": "sempre" } },
        { "codigo": "B", "desbloqueio": { "tipo": "aprovadoEm", "materias": ["A"] } },
        { "codigo": "C", "desbloqueio": { "tipo": "aprovadoEm", "materias": ["A"] } },
        { "codigo": "D", "desbloqueio": { "tipo": "aprovadasNaColuna", "quantas": 1, "colunaDe": "B" } },
        { "codigo": "E", "coluna": 2, "desbloqueio": { "tipo": "sempre" } }
    ] })");
    const auto pede = [&](const char* quem, const char* qual) { return l.Pede(l.IndiceDe(quem), l.IndiceDe(qual)); };
    CHECK(pede("B", "A"));
    CHECK_FALSE(pede("A", "B"));
    CHECK_FALSE(pede("B", "C"));
    CHECK(pede("D", "B"));
    CHECK(pede("D", "C"));        // a coluna inteira conta
    CHECK_FALSE(pede("D", "A"));  // pula uma coluna: sem linha
    CHECK_FALSE(pede("E", "B"));  // ao lado, mas nao pede nada
    CHECK_FALSE(l.Pede(0, 99));
    CHECK_FALSE(l.Pede(-1, 0));
}

// ---- As optativas: a regra e os requisitos, sem nada a pagar ----

namespace {
    /// A1 e B1 abrem sempre; a optativa O1 pede A1 e um ouro; a O2, duas aprovacoes e uma no Dificil.
    Materias::Lista ComOptativas() {
        return Materias::LerMaterias(R"({ "materias": [
            { "codigo": "A1", "nome": "INF 1", "professor": "Ana", "chefe": "ana", "coluna": 0,
              "desbloqueio": { "tipo": "sempre" } },
            { "codigo": "B1", "nome": "INF 2", "professor": "Bia", "chefe": "bia", "coluna": 0,
              "desbloqueio": { "tipo": "sempre" } },
            { "codigo": "O1", "nome": "INF 9", "professor": "Oto", "chefe": "oto", "coluna": 1, "optativa": true,
              "desbloqueio": { "tipo": "aprovadoEm", "materias": ["A1"],
                               "requisitos": [ { "tipo": "mencao", "mencao": "ouro" } ] } },
            { "codigo": "O2", "nome": "INF 8", "professor": "Rui", "chefe": "rui", "coluna": 1, "optativa": true,
              "desbloqueio": { "tipo": "sempre",
                               "requisitos": [ { "tipo": "aprovadas", "quantas": 2 }, { "tipo": "mencao", "mencao": "dificil" },
                                               { "tipo": "mencao", "mencao": "platina" }, { "tipo": "horas", "quantas": 6 } ] } }
        ] })");
    }
}

TEST_CASE("Materias: a optativa abre com a regra e os requisitos, sem pagar nada") {
    const Materias::Lista c = ComOptativas();
    // A mencao que nao existe e o requisito de horas, que saiu do curso, ficam de fora, avisados.
    CHECK(c.problemas.size() == 2u);
    const int a1 = c.IndiceDe("A1"), b1 = c.IndiceDe("B1"), o1 = c.IndiceDe("O1"), o2 = c.IndiceDe("O2");
    CHECK(c.Por(o2)->desbloqueio.requisitos.size() == 2u);

    // A frase diz tudo o que falta: a regra e os requisitos.
    const std::string frase = c.ExigenciaDe(o1);
    CHECK(frase.find("INF 1") != std::string::npos);
    CHECK(frase.find("pelo menos 1 menção de ouro") != std::string::npos);
    CHECK(c.ExigenciaDe(o2).rfind("Precisa de 2 aprova", 0) == 0);

    Progresso p;
    p.RegistrarNota(a1, 80.0f, Dificuldade::Nivel::Normal);
    CHECK_FALSE(c.Desbloqueada(o1, p));                   // passou, mas sem ouro
    p.RegistrarNota(a1, 92.0f, Dificuldade::Nivel::Normal);
    CHECK(c.Desbloqueada(o1, p));                         // o ouro veio, e ela abre sozinha

    // A outra pede duas aprovacoes (a optativa nao conta) e uma no Dificil.
    CHECK_FALSE(c.Desbloqueada(o2, p));
    p.RegistrarNota(b1, 70.0f, Dificuldade::Nivel::Dificil);
    CHECK(c.Desbloqueada(o2, p));
}

TEST_CASE("Materias: a optativa comprada quando custava horas continua aberta; a chave so vale nela") {
    const Materias::Lista c = ComOptativas();
    Progresso p;
    p.RegistrarAtividade(Materias::ChaveDaCompra("O1"));
    CHECK_FALSE(c.RegraCumprida(c.IndiceDe("O1"), p));
    CHECK(c.Desbloqueada(c.IndiceDe("O1"), p));
    CHECK_FALSE(c.Desbloqueada(c.IndiceDe("O2"), p));
    // Uma obrigatoria nunca se comprou: a chave dela nao abre nada.
    const Materias::Lista obrigatoria = Materias::LerMaterias(R"({ "materias": [
        { "codigo": "A1", "nome": "INF 1", "chefe": "ana", "coluna": 0, "desbloqueio": { "tipo": "sempre" } },
        { "codigo": "P1", "nome": "INF 2", "chefe": "pia", "coluna": 1,
          "desbloqueio": { "tipo": "aprovadoEm", "materias": ["A1"] } } ] })");
    p.RegistrarAtividade(Materias::ChaveDaCompra("P1"));
    CHECK_FALSE(obrigatoria.Desbloqueada(obrigatoria.IndiceDe("P1"), p));
}

TEST_CASE("Materias: a lista da optativa diz item por item o que ja foi cumprido e o que falta") {
    const Materias::Lista c = ComOptativas();
    const int o1 = c.IndiceDe("O1");
    Progresso p;
    p.RegistrarNota(c.IndiceDe("A1"), 80.0f, Dificuldade::Nivel::Normal);
    auto itens = c.Itens(o1, p);
    REQUIRE(itens.size() == 2u);
    CHECK(itens[0].texto == "Passar em INF 1");
    CHECK(itens[0].cumprido);
    CHECK(itens[1].texto.rfind("1 men", 0) == 0);
    CHECK(itens[1].texto.find("tem 0") != std::string::npos);
    CHECK_FALSE(itens[1].cumprido);
    p.RegistrarNota(c.IndiceDe("B1"), 95.0f, Dificuldade::Nivel::Normal);
    itens = c.Itens(o1, p);
    for (const auto& i : itens) CHECK(i.cumprido);
    CHECK(itens[1].texto.find("tem 1") != std::string::npos);
    CHECK(c.Itens(c.IndiceDe("A1"), p).empty());   // a que abre sempre nao pede nada
}

TEST_CASE("Materias: quanto falta conta as aprovacoes da regra, e na dupla vale o mais atrasado") {
    const Materias::Lista l = Materias::LerMaterias(R"({ "materias": [
        { "codigo": "A", "nome": "A", "chefe": "ana", "desbloqueio": { "tipo": "sempre" } },
        { "codigo": "B", "nome": "B", "chefe": "bia", "desbloqueio": { "tipo": "sempre" } },
        { "codigo": "C", "nome": "C", "chefe": "cid", "desbloqueio": { "tipo": "aprovadoEm", "materias": ["A", "B"] } },
        { "codigo": "D", "nome": "D", "chefe": "dora",
          "desbloqueio": { "tipo": "aprovadasNaColuna", "quantas": 1, "coluna": 0 } } ] })");
    const int c = l.IndiceDe("C"), d = l.IndiceDe("D");
    Progresso adiantado, atrasado;
    CHECK(l.AndamentoDe(c, {&adiantado}).tem == 0);
    CHECK(l.AndamentoDe(c, {&adiantado}).precisa == 2);
    adiantado.RegistrarNota(l.IndiceDe("A"), 70.0f, Dificuldade::Nivel::Normal);
    atrasado.RegistrarNota(l.IndiceDe("A"), 59.0f, Dificuldade::Nivel::Normal);
    CHECK(l.AndamentoDe(c, {&adiantado}).tem == 1);
    CHECK(l.AndamentoDe(c, {&adiantado, &atrasado}).tem == 0);
    CHECK(l.AndamentoDe(d, {&adiantado}).tem == 1);
    // Nunca passa do que ela pede: "1 de 1", e nao "2 de 1".
    adiantado.RegistrarNota(l.IndiceDe("B"), 70.0f, Dificuldade::Nivel::Normal);
    CHECK(l.AndamentoDe(d, {&adiantado}).tem == 1);
    // A que abre sempre nao pede nada, e sem aluno ninguem tem nada.
    CHECK(l.AndamentoDe(l.IndiceDe("A"), {&adiantado}).precisa == 0);
    CHECK(l.AndamentoDe(c, {}).tem == 0);
    CHECK(l.AndamentoDe(99, {&adiantado}).precisa == 0);
}
