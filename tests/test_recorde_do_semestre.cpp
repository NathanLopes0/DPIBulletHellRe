//
// O recorde do Modo Semestre: o melhor semestre, as mencoes dele e o ranking (S9).
//

#include "doctest.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <set>
#include <string>
#include <vector>

#include "../Source/Aluno/Exportacao.h"
#include "../Source/Aluno/Progresso.h"
#include "../Source/Aluno/Ranking.h"
#include "../Source/Aluno/RecordeDoSemestre.h"
#include "../Source/Aluno/Cosmeticos.h"
#include "../Source/Aluno/HorasDoSemestre.h"
#include "../Source/Curso/Aprendizados/Conexoes.h"
#include "../Source/Curso/Semestre.h"

using RecordeDoSemestre::Marca;
using RecordeDoSemestre::Mencao;

namespace {
    Marca UmSemestre(const int provas, const int aprovadas, const float cr, const std::string& aprendizados = "") {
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
    CHECK(RecordeDoSemestre::Melhor(UmSemestre(4, 3, 60.0f), UmSemestre(6, 2, 95.0f)));
    CHECK_FALSE(RecordeDoSemestre::Melhor(UmSemestre(6, 2, 95.0f), UmSemestre(4, 3, 60.0f)));
    CHECK(RecordeDoSemestre::Melhor(UmSemestre(6, 6, 80.0f), UmSemestre(6, 6, 79.5f)));
    // O empate inteiro nao passa: o recorde de antes fica.
    CHECK_FALSE(RecordeDoSemestre::Melhor(UmSemestre(6, 6, 80.0f), UmSemestre(6, 6, 80.0f)));
    // Quem passou nas seis e perdeu na prova final fica atras de quem concluiu, seja qual for o CR.
    Marca perdeuNaFinal = UmSemestre(6, 6, 95.0f);
    perdeuNaFinal.concluido = false;
    CHECK(RecordeDoSemestre::Melhor(UmSemestre(6, 6, 60.0f), perdeuNaFinal));
    CHECK_FALSE(RecordeDoSemestre::Melhor(perdeuNaFinal, UmSemestre(6, 6, 60.0f)));
    CHECK(RecordeDoSemestre::Melhor(perdeuNaFinal, UmSemestre(6, 5, 100.0f)));
}

TEST_CASE("RecordeDoSemestre: o progresso guarda so o melhor semestre") {
    Progresso p;
    CHECK_FALSE(p.MelhorSemestre().has_value());
    CHECK(p.RegistrarSemestre(UmSemestre(3, 2, 55.0f)));
    CHECK_FALSE(p.RegistrarSemestre(UmSemestre(2, 1, 90.0f)));   // menos aprovadas: fica o de antes
    CHECK_FALSE(p.RegistrarSemestre(UmSemestre(3, 2, 55.0f)));   // empate: fica o de antes
    REQUIRE(p.MelhorSemestre().has_value());
    CHECK(p.MelhorSemestre()->aprovadas == 2);
    CHECK(p.MelhorSemestre()->cr == doctest::Approx(55.0f));
    CHECK(p.RegistrarSemestre(UmSemestre(6, 6, 70.0f)));
    CHECK(p.MelhorSemestre()->concluido);
    // As mencoes, pela chave, uma vez cada.
    CHECK(p.RegistrarMencaoDoSemestre("concluido"));
    CHECK_FALSE(p.RegistrarMencaoDoSemestre("concluido"));
    CHECK(p.MencoesDoSemestre().size() == 1);
}

TEST_CASE("RecordeDoSemestre: entre duas sequencias de provas passa a mais nova, com qualquer nota") {
    const Marca antiga = UmSemestre(6, 6, 95.0f);
    CHECK(antiga.sequencia == 1);
    Marca nova = UmSemestre(3, 2, 55.0f);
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
    Marca pior = UmSemestre(2, 1, 90.0f);
    pior.sequencia = 2;
    CHECK_FALSE(p.RegistrarSemestre(pior));
}

TEST_CASE("RecordeDoSemestre: as mencoes so vem com o semestre concluido") {
    CHECK(RecordeDoSemestre::Ganhas(UmSemestre(5, 4, 95.0f, "arvore")).empty());
    CHECK(RecordeDoSemestre::Ganhas(UmSemestre(6, 6, 70.0f, "arvore,overclock")) == std::vector<Mencao>{Mencao::Concluido});
    CHECK(RecordeDoSemestre::Ganhas(UmSemestre(6, 6, 90.0f, "arvore,overclock")) ==
          std::vector<Mencao>{Mencao::Concluido, Mencao::Distincao});
    // Um aprendizado so, ou nenhum.
    CHECK(RecordeDoSemestre::Ganhas(UmSemestre(6, 6, 70.0f, "arvore")) ==
          std::vector<Mencao>{Mencao::Concluido, Mencao::UmAprendizado});
    CHECK(RecordeDoSemestre::Ganhas(UmSemestre(6, 6, 89.99f, "")) ==
          std::vector<Mencao>{Mencao::Concluido, Mencao::UmAprendizado, Mencao::Autodidata});
    CHECK(RecordeDoSemestre::QuantosAprendizados(UmSemestre(6, 6, 0.0f, "a,b,c")) == 3);
    CHECK(RecordeDoSemestre::QuantosAprendizados(UmSemestre(6, 6, 0.0f, "")) == 0);
}

TEST_CASE("RecordeDoSemestre: as chaves vao e voltam, e a frase do fim diz o que e novo") {
    for (const Mencao m : RecordeDoSemestre::kTodas) {
        CHECK(RecordeDoSemestre::PelaChave(RecordeDoSemestre::Chave(m)) == m);
    }
    CHECK_FALSE(RecordeDoSemestre::PelaChave("bronze").has_value());
    CHECK(RecordeDoSemestre::FraseDoFim(false, {}).empty());
    CHECK(RecordeDoSemestre::FraseDoFim(true, {}) == "Novo recorde de semestre!");
    CHECK(RecordeDoSemestre::FraseDoFim(false, {Mencao::Concluido}) == "Nova menção: Semestre Concluído");
    CHECK(RecordeDoSemestre::FraseDoFim(true, {Mencao::Concluido, Mencao::Distincao}) ==
          "Novo recorde de semestre! Novas menções: Semestre Concluído, Com Distinção");
    // Ate quatro nomes; com mais, tres e a conta.
    CHECK(RecordeDoSemestre::FraseDoFim(false, {Mencao::Concluido, Mencao::Distincao, Mencao::Estilo, Mencao::EmGrupo}) ==
          "Novas menções: Semestre Concluído, Com Distinção, Estilo Acima de Tudo, Trabalho em Grupo");
    CHECK(RecordeDoSemestre::FraseDoFim(false, {Mencao::Concluido, Mencao::Distincao, Mencao::Estilo, Mencao::EmGrupo,
                                                Mencao::Indecise}) ==
          "Novas menções: Semestre Concluído, Com Distinção, Estilo Acima de Tudo e mais 2 (no boletim)");
}

// ---- As mencoes de como o semestre foi jogado, e os broches ----

namespace {
    bool Ganhou(const Marca& m, const RecordeDoSemestre::Jeito& jeito, const Mencao qual) {
        const std::vector<Mencao> ganhas = RecordeDoSemestre::Ganhas(m, jeito);
        return std::find(ganhas.begin(), ganhas.end(), qual) != ganhas.end();
    }
}

TEST_CASE("RecordeDoSemestre: cada mencao tem chave, nome e dica so dela") {
    std::set<std::string> chaves, nomes, dicas;
    for (const Mencao m : RecordeDoSemestre::kTodas) {
        chaves.insert(RecordeDoSemestre::Chave(m));
        nomes.insert(RecordeDoSemestre::Nome(m));
        dicas.insert(RecordeDoSemestre::ComoGanhar(m));
    }
    CHECK(chaves.size() == RecordeDoSemestre::kTodas.size());
    CHECK(nomes.size() == RecordeDoSemestre::kTodas.size());
    CHECK(dicas.size() == RecordeDoSemestre::kTodas.size());
    // A dourada e a cor de outro broche: a ultima, fora da fileira.
    CHECK(RecordeDoSemestre::kTodas[RecordeDoSemestre::kBroches] == Mencao::TurmaDourada);
}

TEST_CASE("RecordeDoSemestre: as mencoes de como o semestre foi jogado") {
    Marca concluiu = UmSemestre(8, 8, 80.0f, "a,b,c");
    concluiu.concluido = true;
    const Marca reprovou = UmSemestre(8, 7, 80.0f, "a,b,c");
    using RecordeDoSemestre::Jeito;

    Jeito raspao;
    raspao.fechou[RecordeDoSemestre::kRaspao] = true;
    CHECK(Ganhou(concluiu, raspao, Mencao::TurmaFechada));
    CHECK(Ganhou(concluiu, raspao, Mencao::PassouRaspando));
    CHECK_FALSE(Ganhou(concluiu, raspao, Mencao::CacaDecimos));
    // O combo vale pelo combo; passar com ele, so concluindo.
    CHECK(Ganhou(reprovou, raspao, Mencao::TurmaFechada));
    CHECK_FALSE(Ganhou(reprovou, raspao, Mencao::PassouRaspando));

    Jeito extra;
    extra.fechou[RecordeDoSemestre::kPontoExtra] = true;
    CHECK(Ganhou(concluiu, extra, Mencao::CacaDecimos));
    CHECK_FALSE(Ganhou(concluiu, extra, Mencao::PassouRaspando));

    Jeito conexoes;
    conexoes.conexoes = 2;
    CHECK_FALSE(Ganhou(concluiu, conexoes, Mencao::TudoSeConecta));
    conexoes.conexoes = 3;
    CHECK(Ganhou(concluiu, conexoes, Mencao::TudoSeConecta));
    CHECK_FALSE(Ganhou(reprovou, conexoes, Mencao::TudoSeConecta));

    Jeito notas;
    notas.notas = {90.0f, 95.0f, 100.0f};
    CHECK(Ganhou(concluiu, notas, Mencao::DosSonhos));
    CHECK_FALSE(Ganhou(concluiu, notas, Mencao::EuRecupero));
    notas.notas = {69.9f, 95.0f, 100.0f};
    CHECK_FALSE(Ganhou(concluiu, notas, Mencao::DosSonhos));
    CHECK(Ganhou(concluiu, notas, Mencao::EuRecupero));
    CHECK_FALSE(Ganhou(reprovou, notas, Mencao::EuRecupero));
    // Refazer a primeira prova tambem e ir mal nela.
    notas.notas = {95.0f, 95.0f, 60.0f};
    CHECK_FALSE(Ganhou(concluiu, notas, Mencao::EuRecupero));
    notas.refezAPrimeira = true;
    CHECK(Ganhou(concluiu, notas, Mencao::EuRecupero));

    Jeito outras;
    CHECK_FALSE(Ganhou(concluiu, outras, Mencao::EmGrupo));
    CHECK_FALSE(Ganhou(concluiu, outras, Mencao::Indecise));
    CHECK_FALSE(Ganhou(concluiu, outras, Mencao::Estilo));
    outras.emDupla = true;
    outras.usouAsTrocas = true;
    outras.cosmeticos = 6;
    outras.naPersonagem = 4;
    CHECK(Ganhou(concluiu, outras, Mencao::EmGrupo));
    CHECK(Ganhou(concluiu, outras, Mencao::Estilo));
    // A moldura e a barra nao completam o look: ele e o que vai na personagem.
    CHECK_FALSE(Ganhou(concluiu, outras, Mencao::LookCompleto));
    outras.naPersonagem = static_cast<int>(std::count_if(Cosmeticos::kLugares.begin(), Cosmeticos::kLugares.end(),
                                                         Cosmeticos::NaPersonagem));
    CHECK(Ganhou(concluiu, outras, Mencao::LookCompleto));
    CHECK_FALSE(Ganhou(reprovou, outras, Mencao::Estilo));
    CHECK_FALSE(Ganhou(reprovou, outras, Mencao::EmGrupo));
    // As trocas acabam na escolha antes da ultima prova: reprovar nela nao tira a mencao.
    CHECK(Ganhou(reprovou, outras, Mencao::Indecise));
    // A dourada e do progresso, que soma os semestres.
    CHECK_FALSE(Ganhou(concluiu, raspao, Mencao::TurmaDourada));
}

TEST_CASE("Progresso: as classes fechadas somam entre semestres, e a sexta da a turma dourada") {
    Progresso p;
    const Marca m = UmSemestre(3, 2, 70.0f, "a,b,c");
    for (std::size_t i = 0; i < RecordeDoSemestre::kClasses.size(); ++i) {
        CAPTURE(i);
        RecordeDoSemestre::Jeito jeito;
        jeito.fechou[i] = true;
        const std::vector<Mencao> novas = p.RegistrarMencoes(m, jeito);
        if (i == 0) CHECK(novas == std::vector<Mencao>{Mencao::TurmaFechada});
        else if (i + 1 < RecordeDoSemestre::kClasses.size()) CHECK(novas.empty());
        else CHECK(novas == std::vector<Mencao>{Mencao::TurmaDourada});
        if (i == 2) {
            CHECK(RecordeDoSemestre::FaltaParaADourada(p.ClassesFechadas()) ==
                  "Para a versão dourada, falta fechar: Campo, Ponto Extra, Foco.");
        }
    }
    CHECK(RecordeDoSemestre::FaltaParaADourada(p.ClassesFechadas()).empty());
}

TEST_CASE("Progresso: o broche ao lado do nome e de uma mencao que ele tem, e escolher de novo o tira") {
    Progresso p;
    CHECK_FALSE(p.AlternarBroche(Mencao::Estilo));
    CHECK(p.Broche().empty());
    p.RegistrarMencaoDoSemestre("estilo");
    p.RegistrarMencaoDoSemestre("emGrupo");
    CHECK(p.AlternarBroche(Mencao::Estilo));
    CHECK(p.Broche() == "estilo");
    CHECK(p.AlternarBroche(Mencao::EmGrupo));
    CHECK(p.Broche() == "emGrupo");
    CHECK(p.AlternarBroche(Mencao::EmGrupo));
    CHECK(p.Broche().empty());
}

TEST_CASE("Semestre: usar todas as trocas pede a de cada escolha e as da Monitoria") {
    const std::vector<Semestre::Prova> provas(3);
    HorasDoSemestre::Efeitos monitoria;
    monitoria.trocas = 1;
    const auto jogar = [&](const std::vector<int>& trocas) {
        Semestre::Andamento a(provas, std::vector<Aprendizados::Caderno>(1), {monitoria});
        for (const int quantas : trocas) {
            a.Registrar(80.0f);
            for (int k = 0; k < quantas; ++k) a.Trocar();
            CHECK_FALSE(a.UsouAsTrocas());   // a escolha ainda esta aberta
            a.PularEscolha();
        }
        return a.UsouAsTrocas();
    };
    CHECK(jogar({1, 2}));
    CHECK(jogar({2, 1}));
    CHECK_FALSE(jogar({1, 1}));   // sobrou a da Monitoria
    CHECK_FALSE(jogar({0, 2}));   // e a da primeira escolha
    CHECK_FALSE(jogar({2}));      // falta uma escolha
}

TEST_CASE("Semestre: o jeito do aluno sai do andamento") {
    using Aprendizados::Id;
    const std::vector<Semestre::Prova> provas(2);
    // Tres de raspao, com o combo; e a predicao (tiro), que se conecta com o orderby.
    Aprendizados::Caderno um;
    for (const Id id : {Id::OrderBy, Id::Predicao, Id::Bolha, Id::Malloc, Id::OffByOne}) um.Aprender(id);
    HorasDoSemestre::Efeitos substitutiva;
    substitutiva.substitutivaAte = 1;
    Semestre::Andamento a(provas, std::vector<Aprendizados::Caderno>{um, {}}, {substitutiva});
    a.Registrar(20.0f);
    a.Registrar(75.0f);
    const RecordeDoSemestre::Jeito j = Semestre::JeitoDe(a, 0, 2, 1);
    CHECK(j.refezAPrimeira);
    CHECK(j.FoiMalNaPrimeira());
    CHECK(j.notas == std::vector<float>{75.0f});
    CHECK(j.emDupla);
    CHECK(j.cosmeticos == 2);
    CHECK(j.naPersonagem == 1);
    CHECK(j.fechou == std::array<bool, 6>{false, true, false, false, false, false});
    CHECK(j.conexoes == static_cast<int>(Aprendizados::Conexoes::Ativas(um).size()));
    CHECK(j.conexoes >= 1);
    CHECK(Semestre::JeitoDe(a, 1, 0, 0).fechou == std::array<bool, 6>{});

    // A nota da prova final nao entra: ela nao e do CR, e reprovar nela nao faz de ninguem uma Fenix.
    Semestre::Andamento comAFinal(provas);
    comAFinal.Registrar(80.0f);
    comAFinal.Registrar(90.0f);
    Semestre::Prova aFinal{0, Dificuldade::Nivel::Dificil};
    aFinal.aFinal = true;
    REQUIRE(comAFinal.AbrirAFinal(aFinal));
    comAFinal.Registrar(12.0f);
    CHECK(Semestre::JeitoDe(comAFinal, 0, 0, 0).notas == std::vector<float>{80.0f, 90.0f});

    // Recusar todas as cartas deixa o caderno vazio: a Autodidata.
    Semestre::Andamento sem(provas);
    sem.Registrar(80.0f);
    sem.PularEscolha();
    sem.Registrar(80.0f);
    CHECK(sem.Concluido());
    CHECK(sem.Caderno().Vazio());
    CHECK_FALSE(Semestre::JeitoDe(sem, 0, 0, 0).emDupla);
}

TEST_CASE("Ranking: os semestres vao do melhor ao pior, o empate repete a posicao e quem nao terminou fica fora") {
    const Marca a = UmSemestre(6, 6, 80.0f), b = UmSemestre(6, 6, 80.0f), c = UmSemestre(4, 3, 70.0f),
                d = UmSemestre(6, 6, 91.0f);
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
    const Marca antiga = UmSemestre(6, 6, 95.0f);
    Marca nova = UmSemestre(6, 5, 71.0f), outra = UmSemestre(3, 2, 55.0f);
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
    Marca aDois = UmSemestre(6, 6, 92.0f);
    aDois.parceiro = "222";
    CHECK(p.RegistrarSemestre(aDois, Progresso::Modo::Dupla));
    CHECK_FALSE(p.MelhorSemestre().has_value());

    // O de solo, pior, nao disputa com o de dupla, e nao toma o lugar dele.
    CHECK(p.RegistrarSemestre(UmSemestre(2, 1, 50.0f)));
    REQUIRE(p.MelhorSemestre(Progresso::Modo::Dupla).has_value());
    CHECK(p.MelhorSemestre(Progresso::Modo::Dupla)->cr == doctest::Approx(92.0f));
    CHECK(p.MelhorSemestre(Progresso::Modo::Dupla)->parceiro == "222");
    CHECK(p.MelhorSemestre()->aprovadas == 1);

    // Entre dois de dupla vale a regra de sempre, com o parceiro do que ficou.
    Marca comOutro = UmSemestre(6, 6, 95.0f);
    comOutro.parceiro = "333";
    CHECK_FALSE(p.RegistrarSemestre(UmSemestre(6, 5, 99.0f), Progresso::Modo::Dupla));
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
    const Marca sozinho = UmSemestre(6, 6, 99.0f);
    const std::vector<Exportacao::FichaDeAluno> fichas = {
        EmDupla("300", "100", UmSemestre(6, 6, 80.0f)),   // a mesma dupla nas duas fichas...
        EmDupla("100", "300", UmSemestre(6, 6, 84.0f)),   // ...e a do 100 e a melhor das duas
        EmDupla("200", "400", UmSemestre(5, 4, 90.0f)),   // o 400 fez um melhor com outro
        EmDupla("400", "500", UmSemestre(6, 6, 84.0f)),
        EmDupla("900", "950", UmSemestre(4, 3, 70.0f)),   // nesta, a melhor e a da primeira ficha
        EmDupla("950", "900", UmSemestre(3, 2, 70.0f)),
        EmDupla("600", "", UmSemestre(6, 6, 100.0f)),     // com um visitante: sem linha
        EmDupla("700", "700", UmSemestre(6, 6, 100.0f)),  // so de uma ficha editada a mao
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
