//
// As horas complementares do Modo Semestre: o que rendem, o que compram e o que cada melhoria muda (S14).
//

#include "doctest.h"

#include <algorithm>
#include <set>
#include <string>
#include <vector>

#include "../Source/Aluno/HorasDoSemestre.h"
#include "../Source/Curso/Aprendizados/Catalogo.h"
#include "../Source/Curso/Semestre.h"
#include "../Source/Interface/QuadroDasMelhorias.h"
#include "../Source/Interface/QuadroDoSemestre.h"

using HorasDoSemestre::Carteira;
using HorasDoSemestre::Efeitos;
using HorasDoSemestre::Melhoria;
using HorasDoSemestre::Niveis;
using HorasDoSemestre::Tabela;

namespace {

    Materias::Lista Curso() {
        return Materias::LerMaterias(R"({ "materias": [
            { "codigo": "A", "nome": "INF 1", "nomeCompleto": "Contas", "professor": "Ana", "chefe": "ana", "coluna": 0,
              "desbloqueio": { "tipo": "sempre" } },
            { "codigo": "B", "nome": "INF 2", "professor": "Bia", "chefe": "bia", "coluna": 1,
              "desbloqueio": { "tipo": "sempre" } },
            { "codigo": "C", "nome": "INF 3", "professor": "Caio", "chefe": "caio", "coluna": 1,
              "desbloqueio": { "tipo": "sempre" } }
        ] })");
    }

    constexpr const char* kHoras = R"({ "porProva": [2, 3, 5], "reprovada": 1 })";
    constexpr const char* kMelhorias = R"({
        "monitoria":    [ { "preco": 5, "trocas": 1 }, { "preco": 10, "trocas": 2 }, { "preco": 20, "trocas": 3 } ],
        "substitutiva": [ { "preco": 10, "ateAProva": 1 }, { "preco": 20, "ateAProva": 2 }, { "preco": 40, "ateAProva": 3 } ],
        "bolsa":        [ { "preco": 6, "porCento": 4 }, { "preco": 12, "porCento": 8 }, { "preco": 24, "porCento": 12 } ],
        "atestado":     [ { "preco": 6, "acertos": 1 }, { "preco": 12, "acertos": 2 }, { "preco": 24, "acertos": 3 } ],
        "veterano":     [ { "preco": 8, "poderes": 1, "cartas": 2 }, { "preco": 16, "poderes": 1, "cartas": 3 },
                          { "preco": 32, "poderes": 2, "cartas": 3 } ]
    })";

    /// As regras de tres provas, com estes dois blocos; o vazio fica de fora do arquivo.
    Semestre::Regras Regras(const std::string& horas, const std::string& melhorias) {
        return Semestre::LerRegras(R"({ "grupos": { "todas": ["A", "B", "C"] },
                                        "etapas": [ { "grupo": "todas" }, { "grupo": "todas" }, { "grupo": "todas" } ])" +
                                       (horas.empty() ? "" : ", \"horas\": " + horas) +
                                       (melhorias.empty() ? "" : ", \"melhorias\": " + melhorias) + " }",
                                   Curso());
    }

    Tabela ATabela() { return Regras(kHoras, kMelhorias).horas; }

    /// 'texto' com a primeira aparicao de 'de' trocada por 'para'.
    std::string Trocando(std::string texto, const std::string& de, const std::string& para) {
        const std::size_t onde = texto.find(de);
        REQUIRE(onde != std::string::npos);
        return texto.replace(onde, de.size(), para);
    }

    bool Menciona(const std::vector<std::string>& problemas, const std::string& trecho) {
        return std::any_of(problemas.begin(), problemas.end(),
                           [&](const std::string& p) { return p.find(trecho) != std::string::npos; });
    }

    /// Os niveis escritos como na ficha.
    Niveis Com(const std::string& chaves) {
        std::vector<std::string> desconhecidas;
        const Niveis n = HorasDoSemestre::LerChaves(chaves, &desconhecidas);
        REQUIRE(desconhecidas.empty());
        return n;
    }

    /// O semestre de tres provas de alunos com estas melhorias.
    Semestre::Andamento Andamento(const std::vector<std::string>& melhorias) {
        std::vector<Efeitos> efeitos;
        for (const std::string& dele : melhorias) efeitos.push_back(HorasDoSemestre::EfeitosDe(ATabela(), Com(dele)));
        return Semestre::Andamento({{0, Dificuldade::Nivel::Normal}, {1, Dificuldade::Nivel::Normal},
                                    {2, Dificuldade::Nivel::Normal}},
                                   std::vector<Aprendizados::Caderno>(melhorias.size()), efeitos);
    }
}

// ---- O arquivo ----

TEST_CASE("Horas do semestre: sem os dois blocos o semestre nao rende nada, e com um so e problema") {
    const Semestre::Regras sem = Regras("", "");
    CHECK(sem.problemas.empty());
    CHECK(sem.horas.Vazia());
    CHECK(HorasDoSemestre::DoSemestre(sem.horas, {80.0f, 95.0f, 100.0f}) == 0);
    CHECK(HorasDoSemestre::Preco(sem.horas, Niveis{}, Melhoria::Bolsa) == 0);
    CHECK_FALSE(HorasDoSemestre::PodeComprarAlguma(sem.horas, Carteira{999, {}}));

    CHECK(Menciona(Regras(kHoras, "").problemas, "andam juntas"));
    CHECK(Menciona(Regras("", kMelhorias).problemas, "andam juntas"));

    const Semestre::Regras com = Regras(kHoras, kMelhorias);
    CHECK(com.problemas.empty());
    CHECK(com.horas.porProva == std::vector<int>{2, 3, 5});
    CHECK(com.horas.reprovada == 1);
    CHECK(com.horas.De(Melhoria::Veterano, 3).valor == 2);
    CHECK(com.horas.De(Melhoria::Veterano, 3).cartas == 3);
}

TEST_CASE("Horas do semestre: cada prova diz quantas horas rende, e a reprovada rende menos que todas") {
    const auto com = [](const std::string& porProva) {
        return Regras(Trocando(kHoras, "[2, 3, 5]", porProva), kMelhorias).problemas;
    };
    for (const char* errada : {"[]", "[2, 3]", "[2, 3, 5, 5]", "[2, 0, 5]", "[2, \"tres\", 5]", "5"}) {
        CAPTURE(errada);
        CHECK(Menciona(com(errada), "com as horas de cada uma das 3 provas"));
    }
    CHECK(Menciona(Regras(Trocando(kHoras, "\"reprovada\": 1", "\"reprovada\": 2"), kMelhorias).problemas,
                   "o \"reprovada\" e um inteiro de 0 a 1"));
    CHECK(Menciona(Regras(Trocando(kHoras, ", \"reprovada\": 1", ""), kMelhorias).problemas, "o \"reprovada\" e um inteiro"));
}

TEST_CASE("Horas do semestre: cada melhoria tem tres niveis, e nenhum da menos que o de antes") {
    const auto com = [](const std::string& de, const std::string& para) {
        return Regras(kHoras, Trocando(kMelhorias, de, para)).problemas;
    };
    CHECK(Menciona(com("\"atestado\"", "\"atestados\""), "a melhoria \"atestado\" deveria ser uma lista de 3"));
    CHECK(Menciona(com("\"atestado\"", "\"atestados\""), "nao ha melhoria \"atestados\""));
    CHECK(Menciona(com(", { \"preco\": 20, \"trocas\": 3 }", ""), "a melhoria \"monitoria\" deveria ser uma lista de 3"));
    CHECK(Menciona(com("\"porCento\": 12", "\"porCento\": 5"), "\"bolsa\", nivel 3 da menos que o de antes"));
    CHECK(Menciona(com("\"preco\": 5,", "\"preco\": 0,"), "\"monitoria\", nivel 1: o \"preco\" e um inteiro de 1"));
    // A substitutiva nao passa da ultima prova, e o Veterano nao mostra mais cartas que a mesa.
    CHECK(Menciona(com("\"ateAProva\": 3", "\"ateAProva\": 4"), "o \"ateAProva\" e um inteiro de 1 a 3"));
    CHECK(Menciona(com("\"cartas\": 2", "\"cartas\": 4"), "o \"cartas\" e um inteiro de 1 a 3"));
}

// ---- Ganhar e gastar ----

TEST_CASE("Horas do semestre: a aprovada rende as da vez dela, a reprovada rende pouco, e a zerada, nada") {
    const Tabela t = ATabela();
    CHECK(HorasDoSemestre::DaProva(t, 0, 60.0f) == 2);
    CHECK(HorasDoSemestre::DaProva(t, 0, 100.0f) == 2);
    CHECK(HorasDoSemestre::DaProva(t, 2, 60.0f) == 5);
    CHECK(HorasDoSemestre::DaProva(t, 0, 59.99f) == 1);
    CHECK(HorasDoSemestre::DaProva(t, 2, 0.5f) == 1);
    // Zerar e o unico jeito de a prova acabar antes do tempo: perder de proposito nao rende.
    CHECK(HorasDoSemestre::DaProva(t, 0, 0.0f) == 0);
    CHECK(HorasDoSemestre::DaProva(t, 2, 0.0f) == 0);
    CHECK(HorasDoSemestre::DaProva(t, 3, 100.0f) == 0);
    CHECK(HorasDoSemestre::DaProva(t, -1, 100.0f) == 0);

    // Chegar mais longe rende mais.
    CHECK(HorasDoSemestre::DoSemestre(t, {}) == 0);
    CHECK(HorasDoSemestre::DoSemestre(t, {0.0f}) == 0);
    CHECK(HorasDoSemestre::DoSemestre(t, {30.0f}) == 1);
    CHECK(HorasDoSemestre::DoSemestre(t, {70.0f, 95.0f, 0.0f}) == 5);
    CHECK(HorasDoSemestre::DoSemestre(t, {70.0f, 95.0f, 30.0f}) == 6);
    CHECK(HorasDoSemestre::DoSemestre(t, {70.0f, 95.0f, 60.0f}) == 10);
}

TEST_CASE("Horas do semestre: a nota da aprovada muda quanto ela rende, e nunca abaixo da reprovada") {
    const std::string comFaixas =
        Trocando(kHoras, "\"reprovada\"",
                 R"("porNota": [ { "de": 60, "horas": -1 }, { "de": 70, "horas": 0 }, { "de": 90, "horas": 1 } ], "reprovada")");
    const Semestre::Regras r = Regras(comFaixas, kMelhorias);
    REQUIRE(r.problemas.empty());
    const Tabela& t = r.horas;
    CHECK(HorasDoSemestre::DaProva(t, 1, 60.0f) == 2);
    CHECK(HorasDoSemestre::DaProva(t, 1, 69.9f) == 2);
    CHECK(HorasDoSemestre::DaProva(t, 1, 70.0f) == 3);
    CHECK(HorasDoSemestre::DaProva(t, 1, 89.9f) == 3);
    CHECK(HorasDoSemestre::DaProva(t, 1, 90.0f) == 4);
    CHECK(HorasDoSemestre::DaProva(t, 1, 100.0f) == 4);
    // A primeira valeria 1 h raspando, o mesmo que reprovar: fica em 2.
    CHECK(HorasDoSemestre::DaProva(t, 0, 60.0f) == 2);
    CHECK(HorasDoSemestre::DaProva(t, 0, 90.0f) == 3);
    CHECK(HorasDoSemestre::DaProva(t, 1, 59.0f) == 1);
    CHECK(HorasDoSemestre::DaProva(t, 1, 0.0f) == 0);

    const auto errada = [](const std::string& faixas) {
        return Regras(Trocando(kHoras, "\"reprovada\"", "\"porNota\": " + faixas + ", \"reprovada\""), kMelhorias).problemas;
    };
    CHECK(Menciona(errada("3"), "deveria ser uma lista de faixas"));
    CHECK(Menciona(errada(R"([ { "de": 50, "horas": 0 } ])"), "o \"de\" e um inteiro de 60 a 100"));
    CHECK(Menciona(errada(R"([ { "de": 70, "horas": 0 }, { "de": 60, "horas": 1 } ])"), "da menor nota para a maior"));
    CHECK(Menciona(errada(R"([ { "de": 60, "horas": 1 }, { "de": 70, "horas": 0 } ])"), "nenhuma rende menos"));
}

TEST_CASE("Horas do semestre: a compra cobra o preco do proximo nivel, e para no ultimo") {
    const Tabela t = ATabela();
    Carteira c;
    c.horas = 34;
    CHECK(HorasDoSemestre::Comprar(t, c, Melhoria::Monitoria) == 5);
    CHECK(HorasDoSemestre::Comprar(t, c, Melhoria::Monitoria) == 10);
    CHECK(c.horas == 19);
    CHECK(c.niveis.De(Melhoria::Monitoria) == 2);

    // Falta uma hora para o terceiro: nada muda.
    CHECK_FALSE(HorasDoSemestre::PodeComprar(t, c, Melhoria::Monitoria));
    CHECK(HorasDoSemestre::Comprar(t, c, Melhoria::Monitoria) == 0);
    CHECK(c.horas == 19);
    CHECK(c.niveis.De(Melhoria::Monitoria) == 2);

    c.horas = 20;
    CHECK(HorasDoSemestre::Comprar(t, c, Melhoria::Monitoria) == 20);
    CHECK(c.horas == 0);
    // No ultimo nivel nao ha o que comprar, com quantas horas for.
    c.horas = 999;
    CHECK(HorasDoSemestre::Preco(t, c.niveis, Melhoria::Monitoria) == 0);
    CHECK(HorasDoSemestre::Comprar(t, c, Melhoria::Monitoria) == 0);
    CHECK(c.horas == 999);
    CHECK(c.niveis.Soma() == 3);

    CHECK(HorasDoSemestre::PodeComprarAlguma(t, Carteira{5, {}}));
    CHECK_FALSE(HorasDoSemestre::PodeComprarAlguma(t, Carteira{4, {}}));
    CHECK_FALSE(HorasDoSemestre::PodeComprarAlguma(t, Carteira{999, Com("todas")}));
    CHECK(HorasDoSemestre::TemTodas(Com("todas")));
    CHECK_FALSE(HorasDoSemestre::TemTodas(Com("todas,bolsa:2")));
}

TEST_CASE("Horas do semestre: os niveis vao e voltam como texto, e o que nao se entende nao entra") {
    CHECK(HorasDoSemestre::Chaves(Niveis{}).empty());
    CHECK(HorasDoSemestre::Chaves(Com("atestado:1,monitoria:2")) == "monitoria:2,atestado:1");
    CHECK(HorasDoSemestre::Chaves(Com("todas")) == "monitoria:3,substitutiva:3,bolsa:3,atestado:3,veterano:3");
    CHECK(Com("veterano").De(Melhoria::Veterano) == 1);

    std::vector<std::string> desconhecidas;
    const Niveis n = HorasDoSemestre::LerChaves("bolsa:4,estagio:1,atestado:x,veterano:2", &desconhecidas);
    CHECK(HorasDoSemestre::Chaves(n) == "veterano:2");
    CHECK(desconhecidas == std::vector<std::string>{"bolsa:4", "estagio:1", "atestado:x"});
}

// ---- O que elas fazem ----

TEST_CASE("Horas do semestre: sem melhoria, o semestre de sempre; com ela, o que o nivel comprado da") {
    const Tabela t = ATabela();
    const Efeitos nenhum = HorasDoSemestre::EfeitosDe(t, Niveis{});
    CHECK(nenhum.trocas == 0);
    CHECK(nenhum.substitutivaAte == 0);
    CHECK(nenhum.poderes == 0);
    CHECK(nenhum.Ganho() == 1.0f);
    CHECK_FALSE(nenhum.NaLuta());

    const Efeitos e = HorasDoSemestre::EfeitosDe(t, Com("monitoria:2,substitutiva:1,bolsa:3,atestado:2,veterano:1"));
    CHECK(e.trocas == 2);
    CHECK(e.substitutivaAte == 1);
    CHECK(e.bolsa == 12);
    CHECK(e.Ganho() == doctest::Approx(1.12f));
    CHECK(e.perdoados == 2);
    CHECK(e.poderes == 1);
    CHECK(e.cartas == 2);
    CHECK(e.NaLuta());
    // As que so mudam o que ha entre as provas nao mexem na luta.
    CHECK_FALSE(HorasDoSemestre::EfeitosDe(t, Com("monitoria:3,substitutiva:3,veterano:3")).NaLuta());
}

TEST_CASE("Horas do semestre: a Prova Substitutiva refaz a prova reprovada, uma vez, ate onde o nivel alcanca") {
    // No nivel 2, ate a segunda prova.
    Semestre::Andamento a = Andamento({"substitutiva:2"});
    CHECK(a.TemSubstitutiva());
    CHECK_FALSE(a.NaSubstitutiva());

    // Aprovar nao a gasta.
    CHECK(a.Registrar(80.0f));
    CHECK(a.TemSubstitutiva());

    // Reprovar na segunda: a nota nao entra, o semestre segue e a prova da vez e a mesma.
    CHECK_FALSE(a.Registrar(30.0f));
    CHECK_FALSE(a.Acabou());
    CHECK(a.Feitas() == 1);
    CHECK(a.CR() == doctest::Approx(80.0f));
    REQUIRE(a.Atual() != nullptr);
    CHECK(a.Atual()->materia == 1);
    CHECK(a.NaSubstitutiva());
    CHECK_FALSE(a.TemSubstitutiva());

    // Refeita, vale a nota nova; e a proxima ja nao tem a rede.
    CHECK(a.Registrar(70.0f));
    CHECK_FALSE(a.NaSubstitutiva());
    CHECK(a.GastouASubstitutiva());
    CHECK(a.Notas() == std::vector<float>{80.0f, 70.0f});
    CHECK(a.Registrar(50.0f));
    CHECK(a.Acabou());
    CHECK_FALSE(a.Concluido());
}

TEST_CASE("Horas do semestre: reprovar de novo na substitutiva, ou alem de onde ela alcanca, encerra") {
    Semestre::Andamento deNovo = Andamento({"substitutiva:3"});
    CHECK_FALSE(deNovo.Registrar(10.0f));
    CHECK(deNovo.NaSubstitutiva());
    CHECK(deNovo.Registrar(20.0f));
    CHECK(deNovo.Acabou());
    CHECK(deNovo.Notas() == std::vector<float>{20.0f});

    Semestre::Andamento longe = Andamento({"substitutiva:1"});
    CHECK(longe.Registrar(90.0f));
    CHECK_FALSE(longe.TemSubstitutiva());
    CHECK(longe.Registrar(59.0f));
    CHECK(longe.Acabou());

    // Em dupla basta a de um dos dois, e as dos dois sao uma so.
    Semestre::Andamento dupla = Andamento({"", "substitutiva:3"});
    CHECK_FALSE(dupla.Registrar(10.0f));
    CHECK(dupla.Registrar(80.0f));
    CHECK_FALSE(dupla.TemSubstitutiva());
    Semestre::Andamento osDois = Andamento({"substitutiva:3", "substitutiva:3"});
    CHECK_FALSE(osDois.Registrar(10.0f));
    CHECK(osDois.Registrar(10.0f));
    CHECK(osDois.Acabou());
}

TEST_CASE("Horas do semestre: a substitutiva e outra luta, e a prova de sempre nao muda de semente") {
    CHECK(Semestre::SementeDaProva(7, 2, false) == Semestre::SementeDaProva(7, 2));
    CHECK(Semestre::SementeDaProva(7, 2, true) != Semestre::SementeDaProva(7, 2));
    CHECK(Semestre::SementeDaProva(7, 2, true) != Semestre::SementeDaProva(7, 3));
}

TEST_CASE("Horas do semestre: as trocas da Monitoria sao do semestre inteiro, e gastam depois da de cada escolha") {
    Semestre::Andamento a = Andamento({"monitoria:2", ""});
    a.Registrar(80.0f);
    CHECK(a.Trocas(0) == Semestre::kTrocas + 2);
    CHECK(a.Trocas(1) == Semestre::kTrocas);

    // Na primeira escolha: a dela, e uma da Monitoria.
    a.Trocar(0);
    CHECK(a.TrocasDaMonitoria(0) == 2);
    a.Trocar(0);
    CHECK(a.TrocasDaMonitoria(0) == 1);
    CHECK(a.Trocas(0) == 1);
    a.PularEscolha(0);
    a.PularEscolha(1);

    // Na seguinte a da escolha volta; a da Monitoria gasta, nao.
    a.Registrar(80.0f);
    CHECK(a.Trocas(0) == Semestre::kTrocas + 1);
    a.Trocar(0);
    a.Trocar(0);
    CHECK(a.Trocas(0) == 0);
    a.Trocar(0);
    CHECK(a.TrocasDaMonitoria(0) == 0);
}

TEST_CASE("Horas do semestre: o Veterano escolhe antes da primeira prova, e so ele") {
    Semestre::Andamento a = Andamento({"veterano:3", ""});
    CHECK(a.EscolhaPendente());
    CHECK(a.EscolhaDoVeterano(0));
    CHECK_FALSE(a.EscolhaPendente(1));
    CHECK(a.ProvaDaEscolha() == nullptr);
    CHECK(a.PoderesDoVeterano(0) == 0);

    // Dois poderes, um de cada vez; os dois vao para o caderno.
    a.Escolher(Aprendizados::Id::Overclock, 0);
    CHECK(a.EscolhaDoVeterano(0));
    CHECK(a.PoderesDoVeterano(0) == 1);
    a.PularEscolha(0);
    CHECK_FALSE(a.EscolhaPendente());
    CHECK(a.Caderno(0).Itens() == std::vector<Aprendizados::Id>{Aprendizados::Id::Overclock});
    CHECK(a.Caderno(1).Vazio());

    // Eles nao tomam o lugar da escolha de cada aprovacao.
    a.Registrar(80.0f);
    CHECK(a.EscolhaPendente(0));
    CHECK(a.EscolhaPendente(1));
    CHECK_FALSE(a.EscolhaDoVeterano(0));
    REQUIRE(a.ProvaDaEscolha() != nullptr);
    CHECK(a.ProvaDaEscolha()->materia == 0);

    // Quem nao escolheu antes da primeira prova nao escolhe depois dela.
    Semestre::Andamento largou = Andamento({"veterano:1"});
    largou.Registrar(80.0f);
    largou.PularEscolha();
    CHECK_FALSE(largou.EscolhaPendente());
}

TEST_CASE("Horas do semestre: a compra vale neste semestre ate a primeira prova, e dela em diante so no proximo") {
    const auto comprou = [](const std::string& dele) {
        return std::vector<Efeitos>{HorasDoSemestre::EfeitosDe(ATabela(), Com(dele))};
    };
    Semestre::Andamento a = Andamento({"monitoria:1,veterano:1"});
    // Gasta a troca da escolha e a da Monitoria, e escolhe o poder do Veterano.
    a.Trocar();
    a.Trocar();
    a.Escolher(Aprendizados::Id::Overclock);
    CHECK_FALSE(a.EscolhaPendente());

    // A troca gasta continua gasta, e o Veterano no ultimo nivel da mais um poder, e nao dois.
    CHECK(a.AntesDaPrimeiraProva());
    a.PorMelhorias(comprou("monitoria:2,bolsa:1,veterano:3"));
    CHECK(a.Melhorias().bolsa == 4);
    CHECK(a.TrocasDaMonitoria() == 1);
    CHECK(a.EscolhaDoVeterano(0));
    a.PularEscolha();
    CHECK_FALSE(a.EscolhaPendente());
    // De novo com as mesmas, nada muda.
    a.PorMelhorias(comprou("monitoria:2,bolsa:1,veterano:3"));
    CHECK(a.TrocasDaMonitoria() == 1);
    CHECK_FALSE(a.EscolhaPendente());

    a.Registrar(80.0f);
    CHECK_FALSE(a.AntesDaPrimeiraProva());
    a.PorMelhorias(comprou("monitoria:3,bolsa:3,substitutiva:3"));
    CHECK(a.Melhorias().bolsa == 4);
    CHECK(a.TrocasDaMonitoria() == 1);
    CHECK_FALSE(a.TemSubstitutiva());

    // Reprovar na primeira, com a substitutiva por fazer, tambem e ter comecado.
    Semestre::Andamento refaz = Andamento({"substitutiva:1"});
    refaz.Registrar(10.0f);
    CHECK_FALSE(refaz.AntesDaPrimeiraProva());
    refaz.PorMelhorias(comprou("substitutiva:1,bolsa:2"));
    CHECK(refaz.Melhorias().bolsa == 0);
}

TEST_CASE("Horas do semestre: dos efeitos se volta aos niveis") {
    const Tabela t = ATabela();
    for (const char* chaves : {"", "todas", "monitoria:1,substitutiva:2,bolsa:3", "atestado:2,veterano:1", "veterano:2"}) {
        const Niveis n = Com(chaves);
        CHECK(HorasDoSemestre::Chaves(HorasDoSemestre::NiveisDe(t, HorasDoSemestre::EfeitosDe(t, n))) ==
              HorasDoSemestre::Chaves(n));
    }
}

TEST_CASE("Horas do semestre: o poder do Veterano sai de uma materia que nao cai no semestre") {
    const std::vector<std::string> plano{"INF220", "INF213", "INF332"};
    const std::vector<std::string> cursadas = Semestre::MateriasDoVeterano(plano, 7, 0);
    REQUIRE(cursadas.size() >= 2);
    for (const std::string& codigo : cursadas) {
        CHECK(std::find(plano.begin(), plano.end(), codigo) == plano.end());
        CHECK_FALSE(Aprendizados::DaMateria(codigo).empty());
    }
    CHECK(std::set<std::string>(cursadas.begin(), cursadas.end()).size() == cursadas.size());
    // Preso na semente e no aluno.
    CHECK(Semestre::MateriasDoVeterano(plano, 7, 0) == cursadas);
    CHECK(Semestre::MateriasDoVeterano(plano, 8, 0) != cursadas);
    CHECK(Semestre::MateriasDoVeterano(plano, 7, 1) != cursadas);
    CHECK(Semestre::SementeDoVeterano(7, 0, 0) != Semestre::SementeDoVeterano(7, 1, 0));
    CHECK(Semestre::SementeDoVeterano(7, 0, 0) != Semestre::SementeDoVeterano(7, 0, 1));
}

// ---- A tela ----

TEST_CASE("Horas do semestre: cada melhoria diz o que o proximo nivel faz") {
    const Tabela t = ATabela();
    const auto diz = [&](const Melhoria m, const int nivel) { return HorasDoSemestre::OQueFaz(t, m, nivel); };
    CHECK(diz(Melhoria::Monitoria, 1) == "Mais 1 troca de carta por semestre.");
    CHECK(diz(Melhoria::Monitoria, 3) == "Mais 3 trocas de carta por semestre.");
    CHECK(diz(Melhoria::Substitutiva, 1) == "Uma vez por semestre, refaz a prova em que reprovar, até a 1ª.");
    CHECK(diz(Melhoria::Substitutiva, 3) == "Uma vez por semestre, refaz a prova em que reprovar, qualquer uma.");
    CHECK(diz(Melhoria::Bolsa, 2) == "Cada Dúvida respondida vale 8% a mais.");
    CHECK(diz(Melhoria::Atestado, 1) == "O primeiro acerto sofrido em cada prova não tira nota.");
    CHECK(diz(Melhoria::Atestado, 2) == "Os 2 primeiros acertos sofridos em cada prova não tiram nota.");
    CHECK(diz(Melhoria::Veterano, 1) == "Começa o semestre com um poder, escolhido entre 2 cartas.");
    CHECK(diz(Melhoria::Veterano, 3) == "Começa o semestre com 2 poderes, cada um escolhido entre 3 cartas.");
}

TEST_CASE("Horas do semestre: quanto cada nivel da, para o como e hoje e o como fica") {
    const Tabela t = ATabela();
    const auto quanto = [&](const Melhoria m, const int nivel) { return HorasDoSemestre::Quanto(t, m, nivel); };
    CHECK(quanto(Melhoria::Monitoria, 0) == "nenhuma");
    CHECK(quanto(Melhoria::Monitoria, 3) == "3");
    CHECK(quanto(Melhoria::Substitutiva, 0) == "nenhuma");
    CHECK(quanto(Melhoria::Substitutiva, 3) == "qualquer uma");
    CHECK(quanto(Melhoria::Bolsa, 0) == "normal");
    CHECK(quanto(Melhoria::Bolsa, 2) == "+8%");
    CHECK(quanto(Melhoria::Atestado, 0) == "nenhum");
    CHECK(quanto(Melhoria::Atestado, 2) == "2");
    CHECK(quanto(Melhoria::Veterano, 0) == "nenhum");
    CHECK(quanto(Melhoria::Veterano, 3) == "2 (entre 3 cartas)");
}

TEST_CASE("Horas do semestre: a lista mostra o nivel, o preco e se da para comprar") {
    using QuadroDasMelhorias::Estado;
    const Tabela t = ATabela();
    const Carteira c{8, Com("monitoria:1,atestado:3")};
    const std::vector<QuadroDasMelhorias::Linha> linhas = QuadroDasMelhorias::Linhas(t, c);
    REQUIRE(linhas.size() == HorasDoSemestre::kTodas.size());

    CHECK(linhas[0].nome == "Monitoria");
    CHECK(linhas[0].nivel == 1);
    CHECK(linhas[0].preco == "10 h");
    CHECK(linhas[0].estado == Estado::FaltamHoras);
    CHECK(linhas[0].oQueMuda == "Trocas de carta a mais por semestre");
    CHECK(linhas[0].antesEDepois == "1 → 2");
    CHECK(linhas[1].antesEDepois == "nenhuma → até a 1ª");
    CHECK(linhas[2].antesEDepois == "normal → +4%");
    CHECK(linhas[2].preco == "6 h");
    CHECK(linhas[2].estado == Estado::Compravel);
    CHECK(linhas[3].estado == Estado::Completa);
    CHECK(linhas[3].preco == "completa");
    CHECK(linhas[3].antesEDepois == "3");   // na completa nao ha depois
    CHECK(linhas[4].antesEDepois == "nenhum → 1 (entre 2 cartas)");
    CHECK(linhas[4].estado == Estado::Compravel);   // as 8 h pagam exatamente

    CHECK(QuadroDasMelhorias::Recado(t, c, Melhoria::Monitoria) ==
          "Faltam 2 h para o nível 2. Mais 2 trocas de carta por semestre.");
    CHECK(QuadroDasMelhorias::Recado(t, c, Melhoria::Substitutiva) ==
          "Faltam 2 h para o nível 1. Uma vez por semestre, refaz a prova em que reprovar, até a 1ª.");
    CHECK(QuadroDasMelhorias::Recado(t, Carteira{9, {}}, Melhoria::Substitutiva) ==
          "Falta 1 h para o nível 1. Uma vez por semestre, refaz a prova em que reprovar, até a 1ª.");
    CHECK(QuadroDasMelhorias::Recado(t, c, Melhoria::Bolsa) == "Cada Dúvida respondida vale 4% a mais.");
    CHECK(QuadroDasMelhorias::Recado(t, c, Melhoria::Atestado) == "No último nível: não há mais o que comprar aqui.");
    CHECK(QuadroDasMelhorias::Comprou(Melhoria::Bolsa, 1) == "Bolsa de Pesquisa no nível 1!");

    CHECK(QuadroDasMelhorias::Mover(0, 1) == 1);
    CHECK(QuadroDasMelhorias::Mover(0, -1) == QuadroDasMelhorias::kNaVitrine);
    CHECK(QuadroDasMelhorias::Mover(4, 1) == QuadroDasMelhorias::kNaVitrine);
    CHECK(QuadroDasMelhorias::Mover(QuadroDasMelhorias::kNaVitrine, 1) == 0);
}

TEST_CASE("Horas do semestre: o saldo no botao, na prova e no fim do semestre") {
    CHECK(QuadroDasMelhorias::Saldo(20) == "20 h para gastar");
    CHECK(QuadroDasMelhorias::Botao({20}) == "HORAS COMPLEMENTARES: 20 h");
    CHECK(QuadroDasMelhorias::Botao({20, 5}) == "HORAS COMPLEMENTARES: J1 20 h, J2 5 h");
    CHECK(QuadroDasMelhorias::DaProva(0).empty());
    CHECK(QuadroDasMelhorias::DaProva(1) == "+1 h complementar.");
    CHECK(QuadroDasMelhorias::DaProva(3) == "+3 h complementares.");
    // Na prova final, perder tira.
    CHECK(QuadroDasMelhorias::DaProva(-12) == "-12 h complementares: metade das que o semestre rendeu.");
    CHECK(QuadroDasMelhorias::Substitutiva(false) == "Prova Substitutiva: você faz esta prova de novo.");
    CHECK(QuadroDasMelhorias::Substitutiva(true) == "Prova Substitutiva: vocês fazem esta prova de novo.");
    CHECK(QuadroDasMelhorias::DoSemestre(0, {20}).empty());
    CHECK(QuadroDasMelhorias::DoSemestre(12, {20}) == "O semestre rendeu 12 h complementares: agora você tem 20 h.");
    CHECK(QuadroDasMelhorias::DoSemestre(1, {1}) == "O semestre rendeu 1 h complementar: agora você tem 1 h.");
    CHECK(QuadroDasMelhorias::DoSemestre(12, {20, 12}) ==
          "O semestre rendeu 12 h complementares para cada pessoa: agora, J1 20 h, J2 12 h.");
    CHECK(QuadroDasMelhorias::DoSemestre(13, {20}, 12) ==
          "A derrota levou 12 h, e o semestre rendeu só 13 h complementares: agora você tem 20 h.");
}

TEST_CASE("Horas do semestre: a tela entre as provas conta com a substitutiva") {
    const Materias::Lista c = Curso();
    Semestre::Andamento a = Andamento({"substitutiva:3"});
    // Com ela na manga, a tela nao diz que reprovar encerra o semestre.
    CHECK(QuadroDoSemestre::Regra(a).empty());
    CHECK(QuadroDoSemestre::Regra(Andamento({"", "substitutiva:1"})).empty());
    CHECK(QuadroDoSemestre::Regra(Andamento({""})) == "Reprovar numa matéria encerra o semestre.");

    a.Registrar(10.0f);
    CHECK(QuadroDoSemestre::Subtitulo(a, c) == "INF 1 - Contas");
    CHECK(QuadroDoSemestre::FimDoCartao(a, 0) == "DE NOVO");
    CHECK(QuadroDoSemestre::Regra(a) == "É a Prova Substitutiva: reprovar de novo encerra o semestre.");
    a.Registrar(75.0f);
    CHECK(QuadroDoSemestre::Subtitulo(a, c) == "INF 2");
    CHECK(QuadroDoSemestre::FimDoCartao(a, 1) == "PRÓXIMA");
    CHECK(QuadroDoSemestre::Regra(a) == "Reprovar numa matéria encerra o semestre.");
}

TEST_CASE("Horas do semestre: a escolha diz de onde vem a carta, e quantas trocas restam") {
    const Materias::Lista c = Curso();
    Semestre::Andamento so = Andamento({"veterano:1"});
    CHECK(QuadroDoSemestre::DaEscolha(so, c, {"A"}) == "Veterane: você já cursou INF 1 (Contas). O que lembra dela?");
    so.PularEscolha();
    so.Registrar(80.0f);
    CHECK(QuadroDoSemestre::DaEscolha(so, c, {""}) == "Aprovade em INF 1 (Contas): o que você leva para as próximas provas?");

    // Na dupla, com um dos dois, os dois, e o segundo poder de um deles.
    Semestre::Andamento dupla = Andamento({"veterano:1", "veterano:3"});
    CHECK(QuadroDoSemestre::DaEscolha(dupla, c, {"A", "B"}) == "Veterane: o que cada pessoa lembra de uma matéria que já cursou?");
    dupla.PularEscolha(0);
    dupla.PularEscolha(1);
    CHECK(QuadroDoSemestre::DaEscolha(dupla, c, {"", "C"}) == "Veterane (2 de 2): J2 já cursou INF 3. O que lembra dela?");
    dupla.PularEscolha(1);
    dupla.Registrar(80.0f);
    CHECK(QuadroDoSemestre::DaEscolha(dupla, c, {"", ""}) ==
          "Aprovades em INF 1 (Contas): o que cada pessoa leva para as próximas provas?");

    CHECK(QuadroDoSemestre::Trocas(1, 0) == "Resta 1 troca.");
    CHECK(QuadroDoSemestre::Trocas(1, 1) == "Resta 1 troca, da Monitoria.");
    CHECK(QuadroDoSemestre::Trocas(3, 2) == "Restam 3 trocas, 2 delas da Monitoria.");
    CHECK(QuadroDoSemestre::Trocas(2, 2) == "Restam 2 trocas, da Monitoria.");
}
