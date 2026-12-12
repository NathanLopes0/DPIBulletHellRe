//
// Os aprendizados do Modo Semestre: o catalogo, o caderno, as cartas e as contas de cada poder.
//

#include "doctest.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <set>
#include <string>
#include <vector>

#include "../Source/Curso/Aprendizados.h"
#include "../Source/Curso/Semestre.h"
#include "../Source/Interface/QuadroDoSemestre.h"

using Aprendizados::Id;

TEST_CASE("Aprendizados: o catalogo tem nome, materia, frase e os tres niveis de cada um") {
    std::set<std::string> chaves;
    std::set<std::string> materias;
    for (const Aprendizados::Descricao& d : Aprendizados::Catalogo()) {
        CAPTURE(d.chave);
        CHECK(chaves.insert(d.chave).second);
        CHECK(materias.insert(d.materia).second);
        CHECK(!d.nome.empty());
        // O nome curto cabe na celula da grade do canto da luta (GradeDoSemestre): ate 10 bytes.
        CHECK(!d.curto.empty());
        CHECK(d.curto.size() <= 10u);
        CHECK(!d.linha.empty());
        for (const std::string& n : d.niveis) CHECK(!n.empty());
        CHECK(Aprendizados::Da(d.id).chave == d.chave);
        CHECK(Aprendizados::DaChave(d.chave) == d.id);
        CHECK(Aprendizados::DaMateria(d.materia) == d.id);
        CHECK(!Aprendizados::NomeDoTipo(d.tipo).empty());
    }
    // Os tres primeiros do catalogo, um de cada tipo (requisitos-semestre.md, passo 3).
    CHECK(Aprendizados::Da(Id::Overclock).tipo == Aprendizados::Tipo::Movimento);
    CHECK(Aprendizados::Da(Id::ArvoreDeBusca).tipo == Aprendizados::Tipo::Tiro);
    CHECK(Aprendizados::Da(Id::Snapshot).tipo == Aprendizados::Tipo::Defesa);
    CHECK(!Aprendizados::DaMateria("INF110").has_value());
    CHECK(!Aprendizados::DaChave("nada").has_value());
}

TEST_CASE("Aprendizados: o caderno aprende, sobe de nivel ate o tres e guarda a ordem") {
    Aprendizados::Caderno c;
    CHECK(c.Vazio());
    CHECK(c.Nivel(Id::Snapshot) == 0);
    CHECK(c.Aprender(Id::Snapshot) == 1);
    CHECK(c.Aprender(Id::Overclock) == 1);
    CHECK(c.Aprender(Id::Snapshot) == 2);
    CHECK(c.Aprender(Id::Snapshot) == 3);
    CHECK(c.Aprender(Id::Snapshot) == 3);
    CHECK(c.NoMaximo(Id::Snapshot));
    CHECK_FALSE(c.NoMaximo(Id::Overclock));
    REQUIRE(c.Itens().size() == 2);
    CHECK(c.Itens()[0].first == Id::Snapshot);
    CHECK(c.Itens()[1].first == Id::Overclock);
}

TEST_CASE("Aprendizados: a carta da materia aprovada vem primeiro, e as outras variam de tipo") {
    const Aprendizados::Caderno vazio;
    for (std::uint32_t semente = 0; semente < 50; ++semente) {
        CAPTURE(semente);
        const auto cartas = Aprendizados::Sortear(vazio, "INF250", semente);
        REQUIRE(cartas.size() == 3);
        CHECK(cartas[0].id == Id::Overclock);
        CHECK(cartas[0].daMateria);
        CHECK_FALSE(cartas[1].daMateria);
        CHECK_FALSE(cartas[2].daMateria);
        std::set<Aprendizados::Tipo> tipos;
        for (const auto& c : cartas) {
            CHECK(c.nivel == 1);
            tipos.insert(Aprendizados::Da(c.id).tipo);
        }
        CHECK(tipos.size() == 3);
        // A mesma semente, as mesmas cartas.
        const auto deNovo = Aprendizados::Sortear(vazio, "INF250", semente);
        for (size_t k = 0; k < cartas.size(); ++k) CHECK(deNovo[k].id == cartas[k].id);
    }
    // Sem aprendizado da materia, nenhuma carta e dela.
    for (const auto& c : Aprendizados::Sortear(vazio, "INF110", 3)) CHECK_FALSE(c.daMateria);
}

TEST_CASE("Aprendizados: a carta mostra o nivel que o aluno vai ter, e a do maximo nao sai") {
    Aprendizados::Caderno c;
    c.Aprender(Id::Overclock);
    c.Aprender(Id::Snapshot);
    c.Aprender(Id::Snapshot);
    c.Aprender(Id::Snapshot);
    for (std::uint32_t semente = 0; semente < 30; ++semente) {
        const auto cartas = Aprendizados::Sortear(c, "INF451", semente);
        REQUIRE(cartas.size() == 2);
        for (const auto& carta : cartas) {
            CHECK(carta.id != Id::Snapshot);
            CHECK_FALSE(carta.daMateria);
            CHECK(carta.nivel == c.Nivel(carta.id) + 1);
        }
    }
    // Tudo no maximo: nao ha carta.
    for (const auto& d : Aprendizados::Catalogo()) {
        while (!c.NoMaximo(d.id)) c.Aprender(d.id);
    }
    CHECK(Aprendizados::Sortear(c, "INF250", 1).empty());
}

TEST_CASE("Aprendizados: o overclock sobe de 1 a 8 GHz, e quanto mais clock, mais arranque") {
    using namespace Aprendizados::Overclock;
    CHECK(Clock(0.0f) == doctest::Approx(1.0f));
    CHECK(Clock(kCargaCheia) == doctest::Approx(8.0f));
    CHECK(Clock(kCargaCheia * 3.0f) == doctest::Approx(8.0f));
    float antes = 0.0f;
    for (float c = kClockMinimo; c <= kClockMaximo; c += 0.5f) {
        const Arranque a = DoClock(c);
        CHECK(a.segundos > 0.0f);
        CHECK(a.fator > 1.0f);
        CHECK(a.segundos * a.fator > antes);
        antes = a.segundos * a.fator;
        CHECK(EntreBordas(c) > 0.0f);
    }
    // A borda fica mais curta com mais clock: mais Duvidas no arranque.
    CHECK(EntreBordas(8.0f) < EntreBordas(2.0f));
}

TEST_CASE("Aprendizados: a arvore de busca compara, vira e anda a metade a cada passo") {
    using namespace Aprendizados::ArvoreDeBusca;
    CHECK(Lado(0) == doctest::Approx(kAlcance / 2.0f));
    for (int k = 1; k < kPassos; ++k) CHECK(Lado(k) == doctest::Approx(Lado(k - 1) / 2.0f));
    CHECK(Comparar(100.0f, 300.0f) == 1);
    CHECK(Comparar(300.0f, 100.0f) == -1);
    CHECK(Comparar(100.0f, 100.0f + kAchou / 2.0f) == 0);
    // No nivel 1, uma em cada tres; depois, todas.
    CHECK(Busca(1, 0));
    CHECK_FALSE(Busca(1, 1));
    CHECK_FALSE(Busca(1, 2));
    CHECK(Busca(1, 3));
    for (int n = 0; n < 6; ++n) {
        CHECK(Busca(2, n));
        CHECK(Busca(3, n));
        CHECK_FALSE(Busca(0, n));
    }
    // O rumo sobe sempre, e vira para o lado da comparacao, cada vez menos.
    for (int k = 0; k < kPassos; ++k) {
        const Vector2 r = Rumo(k, 1);
        CHECK(r.y < 0.0f);
        CHECK(r.x > 0.0f);
        CHECK(r.Length() == doctest::Approx(1.0f));
        if (k > 0) CHECK(r.x < Rumo(k - 1, 1).x);
    }
    CHECK(Rumo(2, -1).x < 0.0f);
    CHECK(Rumo(2, 0).x == doctest::Approx(0.0f));

    // A busca binaria no espaco: partindo de qualquer lado no alcance, chega perto do professor.
    for (const float alvo : {-400.0f, -120.0f, 0.0f, 33.0f, 250.0f, 470.0f}) {
        CAPTURE(alvo);
        float x = 0.0f;
        for (int k = 0; k < kPassos; ++k) x += static_cast<float>(Comparar(x, alvo)) * Lado(k);
        CHECK(std::fabs(x - alvo) <= Lado(kPassos - 1) * 2.0f + kAchou);
    }
}

TEST_CASE("Aprendizados: o snapshot espera 12 s depois de restaurar, e 8 do nivel 2 em diante") {
    using namespace Aprendizados::Snapshot;
    CHECK(Espera(1) == doctest::Approx(12.0f));
    CHECK(Espera(2) == doctest::Approx(8.0f));
    CHECK(Espera(3) == doctest::Approx(8.0f));
    CHECK(kIntervalo < Espera(2));
}

TEST_CASE("Aprendizados: a previa de cada um tem desenho e legenda o ciclo inteiro, dentro do campo") {
    for (const Aprendizados::Descricao& d : Aprendizados::Catalogo()) {
        for (int nivel = 1; nivel <= Aprendizados::kNivelMaximo; ++nivel) {
            for (float t = 0.0f; t < Aprendizados::kCicloDaPrevia; t += 0.05f) {
                CAPTURE(d.chave);
                CAPTURE(nivel);
                CAPTURE(t);
                const Aprendizados::Quadro q = Aprendizados::Previa(d.id, nivel, t);
                CHECK(!q.legenda.empty());
                CHECK(q.pontos.size() >= 2);
                CHECK(static_cast<int>(q.rotulos.size()) <= Aprendizados::kRotulos);
                const bool temAluno = std::any_of(q.pontos.begin(), q.pontos.end(), [](const auto& p) {
                    return p.marca == Aprendizados::Marca::Aluno;
                });
                CHECK(temAluno);
                for (const auto& p : q.pontos) {
                    CHECK(p.x >= -0.05f);
                    CHECK(p.x <= 1.05f);
                    CHECK(p.y >= -0.05f);
                    CHECK(p.y <= 1.05f);
                }
            }
        }
    }
    // O nivel se ve: em algum momento, o desenho do nivel 3 tem mais que o do 1 (V6).
    for (const Aprendizados::Descricao& d : Aprendizados::Catalogo()) {
        CAPTURE(d.chave);
        bool mais = false;
        for (float t = 0.0f; t < Aprendizados::kCicloDaPrevia && !mais; t += 0.05f) {
            const auto um = Aprendizados::Previa(d.id, 1, t);
            const auto tres = Aprendizados::Previa(d.id, 3, t);
            mais = tres.pontos.size() + tres.tracos.size() > um.pontos.size() + um.tracos.size() ||
                   tres.legenda != um.legenda;
        }
        CHECK(mais);
    }
}

TEST_CASE("Semestre: cada prova aprovada deixa uma escolha, e a ultima nao") {
    std::vector<Semestre::Prova> provas(3);
    for (int k = 0; k < 3; ++k) provas[static_cast<size_t>(k)].materia = k;
    Semestre::Andamento a(provas);
    CHECK_FALSE(a.EscolhaPendente());
    CHECK(a.ProvaDaEscolha() == nullptr);
    a.Registrar(75.0f);
    REQUIRE(a.EscolhaPendente());
    REQUIRE(a.ProvaDaEscolha() != nullptr);
    CHECK(a.ProvaDaEscolha()->materia == 0);
    a.Escolher(Id::Snapshot);
    CHECK_FALSE(a.EscolhaPendente());
    CHECK(a.Caderno().Nivel(Id::Snapshot) == 1);
    // Escolher sem escolha pendente nao muda nada.
    a.Escolher(Id::Snapshot);
    CHECK(a.Caderno().Nivel(Id::Snapshot) == 1);
    a.Registrar(80.0f);
    CHECK(a.EscolhaPendente());
    a.PularEscolha();
    CHECK_FALSE(a.EscolhaPendente());
    // A ultima: o semestre acabou, e nao ha para onde levar.
    a.Registrar(90.0f);
    CHECK(a.Concluido());
    CHECK_FALSE(a.EscolhaPendente());

    // Reprovar tambem acaba sem escolha.
    Semestre::Andamento b(provas);
    b.Registrar(50.0f);
    CHECK_FALSE(b.EscolhaPendente());

    // O caderno de comeco (a simulacao) vem junto, e nao conta como escolha.
    Aprendizados::Caderno pronto;
    pronto.Aprender(Id::Overclock);
    Semestre::Andamento c(provas, pronto);
    CHECK(c.Caderno().Nivel(Id::Overclock) == 1);
    CHECK_FALSE(c.EscolhaPendente());
}

TEST_CASE("Aprendizados: o caderno escrito em chaves, e lido de volta") {
    Aprendizados::Caderno c;
    CHECK(Aprendizados::Chaves(c).empty());
    c.Aprender(Id::Overclock);
    c.Aprender(Id::ArvoreDeBusca);
    c.Aprender(Id::Overclock);
    // Uma chave por nivel, na ordem em que cada um foi aprendido.
    const std::string chaves = Aprendizados::Chaves(c);
    CHECK(chaves == "overclock,overclock,arvore");
    CHECK(Aprendizados::LerChaves(chaves).Itens() == c.Itens());
    // O que nao e chave de nada volta para quem leu, e o resto se le assim mesmo.
    std::vector<std::string> desconhecidas;
    const Aprendizados::Caderno meio = Aprendizados::LerChaves("snapshot,,voar,snapshot", &desconhecidas);
    CHECK(meio.Nivel(Id::Snapshot) == 2);
    CHECK(meio.Itens().size() == 1u);
    CHECK(desconhecidas == std::vector<std::string>{"voar"});
    CHECK(Aprendizados::LerChaves("").Vazio());
}

TEST_CASE("Semestre: o caderno do piloto e o das escolhas da tela, sempre a primeira carta") {
    const std::vector<std::string> codigos{"INF213", "INF332", "INF250", "INF420", "INF451", "INF429"};
    std::vector<Semestre::Prova> provas(codigos.size());
    for (size_t k = 0; k < provas.size(); ++k) provas[k].materia = static_cast<int>(k);
    for (const std::uint32_t semente : {1u, 7u, 12u}) {
        CAPTURE(semente);
        CHECK(Semestre::CadernoDoPiloto(codigos, semente, 0).Vazio());
        // O semestre jogado: aprovado em cada prova, e a primeira carta das que a tela mostraria.
        Semestre::Andamento a(provas);
        for (int aprovadas = 1; aprovadas <= 5; ++aprovadas) {
            a.Registrar(75.0f);
            REQUIRE(a.EscolhaPendente());
            const int k = a.Feitas() - 1;
            const std::vector<Aprendizados::Carta> cartas = Aprendizados::Sortear(
                a.Caderno(), codigos[static_cast<size_t>(k)], Semestre::SementeDaEscolha(semente, k));
            REQUIRE_FALSE(cartas.empty());
            a.Escolher(cartas.front().id);
            CHECK(Semestre::CadernoDoPiloto(codigos, semente, aprovadas).Itens() == a.Caderno().Itens());
        }
        // A ultima prova nao deixa escolha: aprovado nas seis, sao as mesmas cinco.
        CHECK(Semestre::CadernoDoPiloto(codigos, semente, 6).Itens() == a.Caderno().Itens());
    }
    CHECK(Semestre::CadernoDoPiloto({}, 7, 3).Vazio());
}

TEST_CASE("Semestre: cada escolha tem a sua semente, presa na do semestre") {
    std::set<std::uint32_t> sementes;
    for (int etapa = 0; etapa < 6; ++etapa) {
        sementes.insert(Semestre::SementeDaEscolha(7, etapa));
        CHECK(Semestre::SementeDaEscolha(7, etapa) == Semestre::SementeDaEscolha(7, etapa));
        CHECK(Semestre::SementeDaEscolha(7, etapa) != Semestre::SementeDaProva(7, etapa));
    }
    CHECK(sementes.size() == 6);
}

TEST_CASE("Semestre: a tela diz o que o aluno aprendeu, e o nivel da carta") {
    Aprendizados::Caderno c;
    CHECK(QuadroDoSemestre::Caderno(c) == "Cada prova aprovada vale um aprendizado.");
    c.Aprender(Id::Overclock);
    c.Aprender(Id::ArvoreDeBusca);
    c.Aprender(Id::ArvoreDeBusca);
    CHECK(QuadroDoSemestre::Caderno(c) == "Aprendizados: overclock, árvore de busca (nível 2).");
    CHECK(QuadroDoSemestre::NivelDaCarta(1) == "NOVO");
    CHECK(QuadroDoSemestre::NivelDaCarta(3) == "NÍVEL 3");
}
