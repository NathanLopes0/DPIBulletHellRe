//
// O recorde do Modo Semestre: o melhor semestre, as mencoes dele e o ranking (S9).
//

#include "doctest.h"

#include <string>
#include <vector>

#include "../Source/Aluno/Exportacao.h"
#include "../Source/Aluno/Progresso.h"
#include "../Source/Aluno/Ranking.h"
#include "../Source/Aluno/RecordeDoSemestre.h"

using RecordeDoSemestre::Marca;
using RecordeDoSemestre::Mencao;

namespace {
    Marca Semestre(const int provas, const int aprovadas, const float cr, const std::string& aprendizados = "") {
        Marca m;
        m.provas = provas;
        m.aprovadas = aprovadas;
        m.cr = cr;
        m.concluido = provas == 6 && aprovadas == 6;
        m.aprendizados = aprendizados;
        return m;
    }

    Exportacao::FichaDeAluno Aluno(const std::string& matricula, const Marca* m) {
        Exportacao::FichaDeAluno f;
        f.matricula = matricula;
        if (m) f.progresso.RegistrarSemestre(*m);
        return f;
    }
}

TEST_CASE("RecordeDoSemestre: o melhor passa em mais provas e, no empate, tem o CR maior") {
    CHECK(RecordeDoSemestre::Melhor(Semestre(4, 3, 60.0f), Semestre(6, 2, 95.0f)));
    CHECK_FALSE(RecordeDoSemestre::Melhor(Semestre(6, 2, 95.0f), Semestre(4, 3, 60.0f)));
    CHECK(RecordeDoSemestre::Melhor(Semestre(6, 6, 80.0f), Semestre(6, 6, 79.5f)));
    // O empate inteiro nao passa: o recorde de antes fica.
    CHECK_FALSE(RecordeDoSemestre::Melhor(Semestre(6, 6, 80.0f), Semestre(6, 6, 80.0f)));
}

TEST_CASE("RecordeDoSemestre: o progresso guarda so o melhor semestre") {
    Progresso p;
    CHECK_FALSE(p.MelhorSemestre().has_value());
    CHECK(p.RegistrarSemestre(Semestre(3, 2, 55.0f)));
    CHECK_FALSE(p.RegistrarSemestre(Semestre(2, 1, 90.0f)));   // menos aprovadas: fica o de antes
    CHECK_FALSE(p.RegistrarSemestre(Semestre(3, 2, 55.0f)));   // empate: fica o de antes
    REQUIRE(p.MelhorSemestre().has_value());
    CHECK(p.MelhorSemestre()->aprovadas == 2);
    CHECK(p.MelhorSemestre()->cr == doctest::Approx(55.0f));
    CHECK(p.RegistrarSemestre(Semestre(6, 6, 70.0f)));
    CHECK(p.MelhorSemestre()->concluido);
    // As mencoes, pela chave, uma vez cada.
    CHECK(p.RegistrarMencaoDoSemestre("concluido"));
    CHECK_FALSE(p.RegistrarMencaoDoSemestre("concluido"));
    CHECK(p.MencoesDoSemestre().size() == 1);
}

TEST_CASE("RecordeDoSemestre: entre duas sequencias de provas passa a mais nova, com qualquer nota") {
    const Marca antiga = Semestre(6, 6, 95.0f);
    CHECK(antiga.sequencia == 1);
    Marca nova = Semestre(3, 2, 55.0f);
    nova.sequencia = 2;
    CHECK(RecordeDoSemestre::Melhor(nova, antiga));
    CHECK_FALSE(RecordeDoSemestre::Melhor(antiga, nova));

    // No progresso, a primeira da sequencia nova toma o lugar; dai em diante, so a nota decide.
    Progresso p;
    CHECK(p.RegistrarSemestre(antiga));
    CHECK(p.RegistrarSemestre(nova));
    REQUIRE(p.MelhorSemestre().has_value());
    CHECK(p.MelhorSemestre()->sequencia == 2);
    CHECK(p.MelhorSemestre()->aprovadas == 2);
    Marca pior = Semestre(2, 1, 90.0f);
    pior.sequencia = 2;
    CHECK_FALSE(p.RegistrarSemestre(pior));
}

TEST_CASE("RecordeDoSemestre: as mencoes so vem com o semestre concluido") {
    CHECK(RecordeDoSemestre::Ganhas(Semestre(5, 4, 95.0f, "arvore")).empty());
    CHECK(RecordeDoSemestre::Ganhas(Semestre(6, 6, 70.0f, "arvore,overclock")) == std::vector<Mencao>{Mencao::Concluido});
    CHECK(RecordeDoSemestre::Ganhas(Semestre(6, 6, 90.0f, "arvore,overclock")) ==
          std::vector<Mencao>{Mencao::Concluido, Mencao::Distincao});
    // Um aprendizado so, ou nenhum.
    CHECK(RecordeDoSemestre::Ganhas(Semestre(6, 6, 70.0f, "arvore")) ==
          std::vector<Mencao>{Mencao::Concluido, Mencao::UmAprendizado});
    CHECK(RecordeDoSemestre::Ganhas(Semestre(6, 6, 89.99f, "")) ==
          std::vector<Mencao>{Mencao::Concluido, Mencao::UmAprendizado});
    CHECK(RecordeDoSemestre::QuantosAprendizados(Semestre(6, 6, 0.0f, "a,b,c")) == 3);
    CHECK(RecordeDoSemestre::QuantosAprendizados(Semestre(6, 6, 0.0f, "")) == 0);
}

TEST_CASE("RecordeDoSemestre: as chaves vao e voltam, e a frase do fim diz o que e novo") {
    for (const Mencao m : RecordeDoSemestre::kTodas) {
        CHECK(RecordeDoSemestre::PelaChave(RecordeDoSemestre::Chave(m)) == m);
    }
    CHECK_FALSE(RecordeDoSemestre::PelaChave("bronze").has_value());
    CHECK(RecordeDoSemestre::FraseDoFim(false, {}).empty());
    CHECK(RecordeDoSemestre::FraseDoFim(true, {}) == "Novo recorde de semestre!");
    CHECK(RecordeDoSemestre::FraseDoFim(false, {Mencao::Concluido}) == "Nova menção: semestre concluído");
    CHECK(RecordeDoSemestre::FraseDoFim(true, {Mencao::Concluido, Mencao::Distincao}) ==
          "Novo recorde de semestre! Novas menções: semestre concluído, com distinção");
}

TEST_CASE("RecordeDoSemestre: o ranking marca o semestre feito com melhorias, e so ele") {
    Marca m = Semestre(6, 6, 91.0f);
    CHECK(std::string(RecordeDoSemestre::Asterisco(m)).empty());
    m.melhorias.Por(HorasDoSemestre::Melhoria::Atestado, 1);
    CHECK(std::string(RecordeDoSemestre::Asterisco(m)) == " *");
    CHECK(RecordeDoSemestre::kLegendaDoAsterisco[0] == '*');
    // A marca so avisa: quem passou em mais e tirou mais continua na frente.
    CHECK(RecordeDoSemestre::Melhor(m, Semestre(6, 6, 90.0f)));
    CHECK_FALSE(RecordeDoSemestre::Melhor(m, Semestre(6, 6, 91.0f)));
}

TEST_CASE("Ranking: os semestres vao do melhor ao pior, o empate repete a posicao e quem nao terminou fica fora") {
    const Marca a = Semestre(6, 6, 80.0f), b = Semestre(6, 6, 80.0f), c = Semestre(4, 3, 70.0f),
                d = Semestre(6, 6, 91.0f);
    const std::vector<Exportacao::FichaDeAluno> fichas = {Aluno("300", &a), Aluno("100", &c), Aluno("200", &b),
                                                          Aluno("400", nullptr), Aluno("500", &d)};
    const auto linhas = Ranking::DeSemestres(fichas);
    REQUIRE(linhas.size() == 4);
    CHECK(linhas[0].matricula == "500");
    CHECK(linhas[0].posicao == 1);
    // O empate: a mesma posicao, e a ordem pela matricula.
    CHECK(linhas[1].matricula == "200");
    CHECK(linhas[2].matricula == "300");
    CHECK(linhas[1].posicao == 2);
    CHECK(linhas[2].posicao == 2);
    CHECK(linhas[3].matricula == "100");
    CHECK(linhas[3].posicao == 4);
    CHECK(Ranking::DeSemestres(fichas, 2).size() == 2);
    CHECK(Ranking::PosicaoNosSemestres(fichas, "300") == 2);
    CHECK(Ranking::PosicaoNosSemestres(fichas, "400") == 0);
}

TEST_CASE("Ranking: so a sequencia de provas mais nova entra no ranking de semestres") {
    const Marca antiga = Semestre(6, 6, 95.0f);
    Marca nova = Semestre(6, 5, 71.0f), outra = Semestre(3, 2, 55.0f);
    nova.sequencia = outra.sequencia = 2;
    const std::vector<Exportacao::FichaDeAluno> fichas = {Aluno("100", &antiga), Aluno("200", &outra),
                                                          Aluno("300", &nova)};
    const auto linhas = Ranking::DeSemestres(fichas);
    REQUIRE(linhas.size() == 2);
    CHECK(linhas[0].matricula == "300");
    CHECK(linhas[1].matricula == "200");
    CHECK(Ranking::PosicaoNosSemestres(fichas, "100") == 0);

    // Enquanto ninguem jogou a nova, a antiga continua la.
    CHECK(Ranking::DeSemestres({Aluno("100", &antiga)}).size() == 1);
}

// ---- A dupla (S11): recorde e ranking a parte ----

TEST_CASE("RecordeDoSemestre: sozinho e em dupla sao dois recordes") {
    Progresso p;
    Marca aDois = Semestre(6, 6, 92.0f);
    aDois.parceiro = "222";
    CHECK(p.RegistrarSemestre(aDois, Progresso::Modo::Dupla));
    CHECK_FALSE(p.MelhorSemestre().has_value());

    // O de solo, pior, nao disputa com o de dupla, e nao toma o lugar dele.
    CHECK(p.RegistrarSemestre(Semestre(2, 1, 50.0f)));
    REQUIRE(p.MelhorSemestre(Progresso::Modo::Dupla).has_value());
    CHECK(p.MelhorSemestre(Progresso::Modo::Dupla)->cr == doctest::Approx(92.0f));
    CHECK(p.MelhorSemestre(Progresso::Modo::Dupla)->parceiro == "222");
    CHECK(p.MelhorSemestre()->aprovadas == 1);

    // Entre dois de dupla vale a regra de sempre, com o parceiro do que ficou.
    Marca comOutro = Semestre(6, 6, 95.0f);
    comOutro.parceiro = "333";
    CHECK_FALSE(p.RegistrarSemestre(Semestre(6, 5, 99.0f), Progresso::Modo::Dupla));
    CHECK(p.RegistrarSemestre(comOutro, Progresso::Modo::Dupla));
    CHECK(p.MelhorSemestre(Progresso::Modo::Dupla)->parceiro == "333");
}

namespace {
    /// Uma ficha com o melhor semestre em dupla, com 'parceiro'.
    Exportacao::FichaDeAluno EmDupla(const std::string& matricula, const std::string& parceiro, Marca m) {
        Exportacao::FichaDeAluno f;
        f.matricula = matricula;
        m.parceiro = parceiro;
        f.progresso.RegistrarSemestre(m, Progresso::Modo::Dupla);
        return f;
    }
}

TEST_CASE("Ranking: cada dupla aparece uma vez no ranking de semestres, a parte do de solo") {
    const Marca sozinho = Semestre(6, 6, 99.0f);
    const std::vector<Exportacao::FichaDeAluno> fichas = {
        EmDupla("300", "100", Semestre(6, 6, 80.0f)),   // a mesma dupla nas duas fichas...
        EmDupla("100", "300", Semestre(6, 6, 84.0f)),   // ...e a do 100 e a melhor das duas
        EmDupla("200", "400", Semestre(5, 4, 90.0f)),   // o 400 fez um melhor com outro
        EmDupla("400", "500", Semestre(6, 6, 84.0f)),
        EmDupla("900", "950", Semestre(4, 3, 70.0f)),   // nesta, a melhor e a da primeira ficha
        EmDupla("950", "900", Semestre(3, 2, 70.0f)),
        EmDupla("600", "", Semestre(6, 6, 100.0f)),     // com um visitante: sem linha
        EmDupla("700", "700", Semestre(6, 6, 100.0f)),  // so de uma ficha editada a mao
        Aluno("800", &sozinho)};
    const auto linhas = Ranking::DuplasNosSemestres(fichas);
    REQUIRE(linhas.size() == 4);
    CHECK(linhas[0].um == "100");
    CHECK(linhas[0].dois == "300");
    CHECK(linhas[0].marca.cr == doctest::Approx(84.0f));
    CHECK(linhas[0].posicao == 1);
    // O empate: a mesma posicao, na ordem das matriculas.
    CHECK(linhas[1].um == "400");
    CHECK(linhas[1].dois == "500");
    CHECK(linhas[1].posicao == 1);
    CHECK(linhas[2].um == "200");
    CHECK(linhas[2].dois == "400");
    CHECK(linhas[2].posicao == 3);
    CHECK(linhas[3].um == "900");
    CHECK(linhas[3].marca.aprovadas == 3);
    CHECK(Ranking::DuplasNosSemestres(fichas, 1).size() == 1);

    // A posicao nao depende da ordem em que se pergunta, e so vale para quem terminou um junto.
    CHECK(Ranking::PosicaoDaDuplaNosSemestres(fichas, "400", "200") == 3);
    CHECK(Ranking::PosicaoDaDuplaNosSemestres(fichas, "200", "400") == 3);
    CHECK(Ranking::PosicaoDaDuplaNosSemestres(fichas, "100", "200") == 0);
    CHECK(Ranking::PosicaoDaDuplaNosSemestres(fichas, "600", "") == 0);

    // E o de solo so tem quem jogou sozinho.
    REQUIRE(Ranking::DeSemestres(fichas).size() == 1);
    CHECK(Ranking::DeSemestres(fichas).front().matricula == "800");
}
