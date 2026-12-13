//
// Os aprendizados do Modo Semestre: o catalogo, o caderno, as cartas e as contas de cada poder.
//

#include "doctest.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "../Source/Curso/Aprendizados.h"
#include "../Source/Curso/Semestre.h"
#include "../Source/Interface/QuadroDoSemestre.h"

using Aprendizados::Id;

namespace {
    /// Quantos caracteres tem o texto em UTF-8 (os bytes que nao continuam outro).
    size_t Caracteres(const std::string& s) {
        return static_cast<size_t>(std::count_if(s.begin(), s.end(), [](const char c) {
            return (static_cast<unsigned char>(c) & 0xC0u) != 0x80u;
        }));
    }

    /// O lugar da carta na materia: o de tiro primeiro, o de defesa (ou movimento) e o de campo.
    int Lugar(const Aprendizados::Tipo tipo) {
        switch (tipo) {
            case Aprendizados::Tipo::Tiro:      return 0;
            case Aprendizados::Tipo::Movimento:
            case Aprendizados::Tipo::Defesa:    return 1;
            case Aprendizados::Tipo::Campo:     return 2;
        }
        return -1;
    }
}

TEST_CASE("Aprendizados: o catalogo tem nome, materia, frase e contas de cada um, ate tres por materia") {
    std::set<std::string> chaves;
    std::map<std::string, std::vector<Id>> porMateria;
    for (const Aprendizados::Descricao& d : Aprendizados::Catalogo()) {
        CAPTURE(d.chave);
        CHECK(chaves.insert(d.chave).second);
        porMateria[d.materia].push_back(d.id);
        CHECK(!d.nome.empty());
        // O nome curto cabe na celula da grade do canto da luta (GradeDoSemestre): ate 10 letras.
        CHECK(!d.curto.empty());
        CHECK(Caracteres(d.curto) <= 10u);
        CHECK(!d.linha.empty());
        CHECK(!d.conta.empty());
        CHECK(Aprendizados::Da(d.id).chave == d.chave);
        CHECK(Aprendizados::DaChave(d.chave) == d.id);
        CHECK(!Aprendizados::NomeDoTipo(d.tipo).empty());
    }
    // Cada materia: ate tres, um de cada lugar - tiro, defesa, campo -, nessa ordem (D8).
    for (const auto& [materia, ids] : porMateria) {
        CAPTURE(materia);
        CHECK(ids.size() <= static_cast<size_t>(Aprendizados::kCartas));
        CHECK(Aprendizados::DaMateria(materia) == ids);
        for (size_t k = 1; k < ids.size(); ++k) {
            CHECK(Lugar(Aprendizados::Da(ids[k - 1]).tipo) < Lugar(Aprendizados::Da(ids[k]).tipo));
        }
    }
    // A INF 420 inteira (passo 6), e os tres de antes.
    CHECK(Aprendizados::DaMateria("INF420") == std::vector<Id>{Id::Agentes, Id::Guardrails, Id::Alucinacao});
    CHECK(Aprendizados::Da(Id::Agentes).tipo == Aprendizados::Tipo::Tiro);
    CHECK(Aprendizados::Da(Id::Guardrails).tipo == Aprendizados::Tipo::Defesa);
    CHECK(Aprendizados::Da(Id::Alucinacao).tipo == Aprendizados::Tipo::Campo);
    CHECK(Aprendizados::Da(Id::Overclock).tipo == Aprendizados::Tipo::Movimento);
    CHECK(Aprendizados::Da(Id::ArvoreDeBusca).tipo == Aprendizados::Tipo::Tiro);
    CHECK(Aprendizados::Da(Id::Snapshot).tipo == Aprendizados::Tipo::Defesa);
    CHECK(Aprendizados::DaMateria("INF110").empty());
    CHECK(!Aprendizados::DaChave("nada").has_value());
}

TEST_CASE("Aprendizados: o caderno aprende cada um uma vez so, e guarda a ordem") {
    Aprendizados::Caderno c;
    CHECK(c.Vazio());
    CHECK_FALSE(c.Tem(Id::Snapshot));
    CHECK(c.Aprender(Id::Snapshot));
    CHECK(c.Aprender(Id::Overclock));
    CHECK_FALSE(c.Aprender(Id::Snapshot));
    CHECK(c.Tem(Id::Snapshot));
    CHECK(c.Tem(Id::Overclock));
    CHECK_FALSE(c.Tem(Id::Agentes));
    CHECK(c.Itens() == std::vector<Id>{Id::Snapshot, Id::Overclock});
}

TEST_CASE("Aprendizados: as cartas sao as da materia aprovada, sem as que o aluno ja tem") {
    const Aprendizados::Caderno vazio;
    CHECK(Aprendizados::Cartas(vazio, "INF420") == std::vector<Id>{Id::Agentes, Id::Guardrails, Id::Alucinacao});
    CHECK(Aprendizados::Cartas(vazio, "INF250") == std::vector<Id>{Id::Overclock});
    // Materia sem aprendizado ainda: nenhuma carta, e a escolha e pulada.
    CHECK(Aprendizados::Cartas(vazio, "INF110").empty());
    CHECK(Aprendizados::Cartas(vazio, "").empty());

    Aprendizados::Caderno c;
    c.Aprender(Id::Guardrails);
    CHECK(Aprendizados::Cartas(c, "INF420") == std::vector<Id>{Id::Agentes, Id::Alucinacao});
    c.Aprender(Id::Agentes);
    c.Aprender(Id::Alucinacao);
    CHECK(Aprendizados::Cartas(c, "INF420").empty());
}

TEST_CASE("Aprendizados: o ritmo age de tempos em tempos, e a barra enche e esvazia") {
    const Aprendizados::Ritmo r{3.0f, 12.0f, 6.0f};
    CHECK(r.Vezes(0.0f) == 0);
    CHECK(r.Vezes(2.99f) == 0);
    CHECK(r.Vezes(3.0f) == 1);
    CHECK(r.Vezes(14.9f) == 1);
    CHECK(r.Vezes(15.0f) == 2);
    CHECK(r.Comeco(0) == doctest::Approx(3.0f));
    CHECK(r.Comeco(2) == doctest::Approx(27.0f));
    CHECK_FALSE(r.Agindo(2.0f));
    CHECK(r.Agindo(3.0f));
    CHECK(r.Agindo(8.9f));
    CHECK_FALSE(r.Agindo(9.1f));
    CHECK(r.Agindo(15.5f));

    // Antes da primeira, enchendo desde o comeco da luta.
    CHECK_FALSE(r.EmT(0.0f).agindo);
    CHECK(r.EmT(0.0f).cheia == doctest::Approx(0.0f));
    CHECK(r.EmT(1.5f).cheia == doctest::Approx(0.5f));
    // Agindo: acesa, esvaziando com a vez.
    CHECK(r.EmT(3.0f).agindo);
    CHECK(r.EmT(3.0f).cheia == doctest::Approx(1.0f));
    CHECK(r.EmT(6.0f).cheia == doctest::Approx(0.5f));
    // Depois: vazia no fim da vez, cheia de novo na proxima.
    CHECK_FALSE(r.EmT(9.0f).agindo);
    CHECK(r.EmT(9.0f).cheia == doctest::Approx(0.0f));
    CHECK(r.EmT(12.0f).cheia == doctest::Approx(0.5f));
    CHECK(r.EmT(14.99f).cheia == doctest::Approx(1.0f).epsilon(0.01));
    // A barra anda sem saltos: de um quadro para o outro, muda pouco.
    float antes = r.EmT(0.0f).cheia;
    for (float t = 0.016f; t < 40.0f; t += 0.016f) {
        const float agora = r.EmT(t).cheia;
        CHECK(std::fabs(agora - antes) < 0.05f);
        antes = agora;
    }
    // Enchendo: vazia antes, cheia depois, e o meio no meio.
    CHECK(Aprendizados::Enchendo(2.0f, 4.0f, 1.0f).cheia == doctest::Approx(0.0f));
    CHECK(Aprendizados::Enchendo(2.0f, 4.0f, 3.0f).cheia == doctest::Approx(0.5f));
    CHECK(Aprendizados::Enchendo(2.0f, 4.0f, 9.0f).cheia == doctest::Approx(1.0f));
    CHECK_FALSE(Aprendizados::Enchendo(2.0f, 4.0f, 3.0f).agindo);
}

TEST_CASE("Aprendizados: o overclock sobe de 1 a 8 GHz sozinho, arranca e volta a 1") {
    using namespace Aprendizados::Overclock;
    CHECK(Clock(0.0f) == doctest::Approx(kClockMinimo));
    CHECK(Clock(kSubida / 2.0f) == doctest::Approx(4.5f));
    // Em 8 GHz, arranca; no arranque, fica em 8.
    CHECK(kRitmo.Agindo(kSubida));
    CHECK(Clock(kSubida + kArranque / 2.0f) == doctest::Approx(kClockMaximo));
    // E volta a 1 GHz, para subir de novo em 8 s.
    CHECK(Clock(kSubida + kArranque) == doctest::Approx(kClockMinimo));
    CHECK(Clock(kSubida + kArranque + kSubida / 2.0f) == doctest::Approx(4.5f));
    CHECK(kRitmo.Agindo(2.0f * kSubida + kArranque));
    // Sobe sem descer no caminho ate o arranque.
    float antes = Clock(0.0f);
    for (float t = 0.05f; t < kSubida; t += 0.05f) {
        CHECK(Clock(t) >= antes);
        antes = Clock(t);
    }
    // Uma Duvida a mais em cada borda: algumas por arranque, nao uma chuva.
    const float porArranque = kArranque / kEntreBordas;
    CHECK(porArranque >= 6.0f);
    CHECK(porArranque <= 16.0f);
    CHECK(kFator > 1.0f);
}

TEST_CASE("Aprendizados: a arvore de busca compara, vira e anda a metade a cada passo") {
    using namespace Aprendizados::ArvoreDeBusca;
    CHECK(Lado(0) == doctest::Approx(kAlcance / 2.0f));
    for (int k = 1; k < kPassos; ++k) CHECK(Lado(k) == doctest::Approx(Lado(k - 1) / 2.0f));
    CHECK(Comparar(100.0f, 300.0f) == 1);
    CHECK(Comparar(300.0f, 100.0f) == -1);
    CHECK(Comparar(100.0f, 100.0f + kAchou / 2.0f) == 0);
    // Uma em cada duas.
    int buscam = 0;
    for (int n = 0; n < 20; ++n) buscam += Busca(n) ? 1 : 0;
    CHECK(buscam == 10);
    CHECK(Busca(0));
    CHECK_FALSE(Busca(1));
    CHECK_FALSE(Busca(-1));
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

TEST_CASE("Aprendizados: os agentes voam dos lados do aluno, nascem, somem e pensam antes de atirar") {
    using namespace Aprendizados::Agentes;
    for (float t = 0.0f; t < 6.0f; t += 0.1f) {
        CAPTURE(t);
        const Vector2 esquerda = Lugar(0, t);
        const Vector2 direita = Lugar(1, t);
        CHECK(esquerda.x < -kAoLado + 6.0f);
        CHECK(esquerda.x > -kAoLado - 6.0f);
        CHECK(direita.x > kAoLado - 6.0f);
        CHECK(direita.x < kAoLado + 6.0f);
        // Um pouco acima do aluno, balancando.
        CHECK(esquerda.y < 0.0f);
        CHECK(esquerda.y > -24.0f);
        CHECK(direita.y < 0.0f);
    }
    const float vez = kRitmo.duracao;
    CHECK(Tamanho(0.0f, vez) == doctest::Approx(0.0f));
    CHECK(Tamanho(kNascer, vez) == doctest::Approx(1.0f));
    CHECK(Tamanho(vez / 2.0f, vez) == doctest::Approx(1.0f));
    CHECK(Tamanho(vez, vez) == doctest::Approx(0.0f));
    // O '...': um ponto a mais a cada quarto do tempo entre dois tiros.
    CHECK(Pensando(0.0f) == 0);
    CHECK(Pensando(kEntreTiros * 0.3f) == 1);
    CHECK(Pensando(kEntreTiros * 0.6f) == 2);
    CHECK(Pensando(kEntreTiros * 0.99f) == 3);
    CHECK(Pensando(kEntreTiros * 5.0f) == 3);
    // Por vez, umas trinta Duvidas dos dois juntos.
    const float tiros = static_cast<float>(kQuantos) * (vez - 2.0f * kNascer) / kEntreTiros;
    CHECK(tiros >= 20.0f);
    CHECK(tiros <= 40.0f);
}

TEST_CASE("Aprendizados: os guardrails barram o que encosta na grade, de fora ou de dentro") {
    using namespace Aprendizados::Guardrails;
    const Vector2 c(300.0f, 500.0f);
    CHECK(Encosta(c, c + Vector2(kRaio + 5.0f, 0.0f), 6.0f));
    CHECK_FALSE(Encosta(c, c + Vector2(kRaio + 7.0f, 0.0f), 6.0f));
    CHECK(Encosta(c, c + Vector2(0.0f, -10.0f), 4.0f));
    CHECK(Encosta(c, c, 0.0f));
    CHECK_FALSE(Encosta(c, c + Vector2(0.0f, -(kRaio + 1.0f)), 0.0f));
    // O trecho do lado do tiro: cada angulo cai num so, e todos aparecem na volta.
    std::set<int> trechos;
    for (int k = 0; k < 360; ++k) {
        const float a = Math::TwoPi * static_cast<float>(k) / 360.0f;
        const int t = Trecho(c, c + Vector2(std::cos(a), std::sin(a)) * 30.0f);
        CHECK(t >= 0);
        CHECK(t < kTrechos);
        trechos.insert(t);
    }
    CHECK(trechos.size() == static_cast<size_t>(kTrechos));
    CHECK(Trecho(c, c + Vector2(10.0f, 0.1f)) == 0);
    CHECK(kBarreiras == 3);
    CHECK(kRitmo.duracao < kRitmo.periodo);
}

TEST_CASE("Aprendizados: na alucinacao, um em cada tres tiros e falso, e o falso se desdobra") {
    using namespace Aprendizados::Alucinacao;
    int falsos = 0;
    for (int n = 0; n < 30; ++n) falsos += Falso(n) ? 1 : 0;
    CHECK(falsos == 10);
    CHECK(Falso(0));
    CHECK_FALSE(Falso(1));
    CHECK_FALSE(Falso(2));
    CHECK(Falso(3));
    CHECK_FALSE(Falso(-3));
    CHECK(Desdobrado(0.0f) == doctest::Approx(0.0f));
    CHECK(Desdobrado(kDesdobrar / 2.0f) == doctest::Approx(0.5f));
    CHECK(Desdobrado(kDesdobrar * 4.0f) == doctest::Approx(1.0f));
    CHECK(kRitmo.duracao < kRitmo.periodo);
}

TEST_CASE("Aprendizados: o snapshot sai depois de 5 s sem levar tiro, e a VM espera 8 s depois de restaurar") {
    using namespace Aprendizados::Snapshot;
    CHECK(kIntervalo == doctest::Approx(5.0f));
    CHECK(kEspera == doctest::Approx(8.0f));
    CHECK(kIntervalo < kEspera);
}

TEST_CASE("Aprendizados: a previa de cada um tem desenho e legenda o ciclo inteiro, dentro do campo") {
    for (const Aprendizados::Descricao& d : Aprendizados::Catalogo()) {
        std::set<std::string> legendas;
        for (float t = 0.0f; t < Aprendizados::kCicloDaPrevia; t += 0.05f) {
            CAPTURE(d.chave);
            CAPTURE(t);
            const Aprendizados::Quadro q = Aprendizados::Previa(d.id, t);
            CHECK(!q.legenda.empty());
            legendas.insert(q.legenda);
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
        // A previa conta uma historia: a legenda muda pelo menos uma vez no ciclo.
        CAPTURE(d.chave);
        CHECK(legendas.size() >= 2u);
        // E volta ao comeco a cada ciclo.
        CHECK(Aprendizados::Previa(d.id, 0.3f).legenda ==
              Aprendizados::Previa(d.id, 0.3f + Aprendizados::kCicloDaPrevia).legenda);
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
    CHECK(a.Caderno().Tem(Id::Snapshot));
    // Escolher sem escolha pendente nao muda nada.
    a.Escolher(Id::Overclock);
    CHECK_FALSE(a.Caderno().Tem(Id::Overclock));
    CHECK(a.Caderno().Itens().size() == 1u);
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
    CHECK(c.Caderno().Tem(Id::Overclock));
    CHECK_FALSE(c.EscolhaPendente());
}

TEST_CASE("Aprendizados: o caderno escrito em chaves, e lido de volta") {
    Aprendizados::Caderno c;
    CHECK(Aprendizados::Chaves(c).empty());
    c.Aprender(Id::Overclock);
    c.Aprender(Id::ArvoreDeBusca);
    c.Aprender(Id::Overclock);
    c.Aprender(Id::Guardrails);
    // Uma chave por aprendizado, na ordem em que cada um foi aprendido.
    const std::string chaves = Aprendizados::Chaves(c);
    CHECK(chaves == "overclock,arvore,guardrails");
    CHECK(Aprendizados::LerChaves(chaves).Itens() == c.Itens());
    // O que nao e chave de nada volta para quem leu; a repetida conta uma vez.
    std::vector<std::string> desconhecidas;
    const Aprendizados::Caderno meio = Aprendizados::LerChaves("snapshot,,voar,snapshot,alucinacao", &desconhecidas);
    CHECK(meio.Itens() == std::vector<Id>{Id::Snapshot, Id::Alucinacao});
    CHECK(desconhecidas == std::vector<std::string>{"voar"});
    CHECK(Aprendizados::LerChaves("").Vazio());
    // Todas as chaves do catalogo se leem.
    for (const Aprendizados::Descricao& d : Aprendizados::Catalogo()) CHECK(Aprendizados::LerChaves(d.chave).Tem(d.id));
}

TEST_CASE("Semestre: o piloto escolhe em rodizio - tiro, defesa, campo -, ou a ultima carta que houver") {
    CHECK(Semestre::CartaDoPiloto(0, 3) == 0);
    CHECK(Semestre::CartaDoPiloto(1, 3) == 1);
    CHECK(Semestre::CartaDoPiloto(2, 3) == 2);
    CHECK(Semestre::CartaDoPiloto(3, 3) == 0);
    CHECK(Semestre::CartaDoPiloto(4, 3) == 1);
    CHECK(Semestre::CartaDoPiloto(2, 2) == 1);
    CHECK(Semestre::CartaDoPiloto(1, 1) == 0);
    CHECK(Semestre::CartaDoPiloto(0, 0) == -1);

    // A INF 420 em cada etapa da um poder diferente.
    CHECK(Semestre::CadernoDoPiloto({"INF420", "INF110"}, 1).Itens() == std::vector<Id>{Id::Agentes});
    CHECK(Semestre::CadernoDoPiloto({"INF110", "INF420", "INF213"}, 2).Itens() == std::vector<Id>{Id::Guardrails});
    CHECK(Semestre::CadernoDoPiloto({"INF110", "INF213", "INF420", "INF451"}, 3).Itens() ==
          std::vector<Id>{Id::ArvoreDeBusca, Id::Alucinacao});
}

TEST_CASE("Semestre: o caderno do piloto e o das escolhas da tela, na carta do rodizio") {
    const std::vector<std::string> codigos{"INF213", "INF332", "INF250", "INF420", "INF451", "INF429"};
    std::vector<Semestre::Prova> provas(codigos.size());
    for (size_t k = 0; k < provas.size(); ++k) provas[k].materia = static_cast<int>(k);
    CHECK(Semestre::CadernoDoPiloto(codigos, 0).Vazio());
    // O semestre jogado: aprovado em cada prova, e a carta do rodizio das que a tela mostraria.
    Semestre::Andamento a(provas);
    for (int aprovadas = 1; aprovadas <= 5; ++aprovadas) {
        a.Registrar(75.0f);
        REQUIRE(a.EscolhaPendente());
        const int k = a.Feitas() - 1;
        const std::vector<Id> cartas = Aprendizados::Cartas(a.Caderno(), codigos[static_cast<size_t>(k)]);
        const int qual = Semestre::CartaDoPiloto(k, static_cast<int>(cartas.size()));
        if (qual >= 0) a.Escolher(cartas[static_cast<size_t>(qual)]);
        else a.PularEscolha();
        CHECK(Semestre::CadernoDoPiloto(codigos, aprovadas).Itens() == a.Caderno().Itens());
    }
    // A ultima prova nao deixa escolha: aprovado nas seis, sao as mesmas.
    CHECK(Semestre::CadernoDoPiloto(codigos, 6).Itens() == a.Caderno().Itens());
    CHECK(a.Caderno().Itens() == std::vector<Id>{Id::ArvoreDeBusca, Id::Overclock, Id::Agentes, Id::Snapshot});
    CHECK(Semestre::CadernoDoPiloto({}, 3).Vazio());
}

TEST_CASE("Semestre: a tela diz o que o aluno aprendeu") {
    Aprendizados::Caderno c;
    CHECK(QuadroDoSemestre::Caderno(c) == "Cada prova aprovada vale um aprendizado.");
    c.Aprender(Id::Overclock);
    c.Aprender(Id::ArvoreDeBusca);
    c.Aprender(Id::ArvoreDeBusca);
    CHECK(QuadroDoSemestre::Caderno(c) == "Aprendizados: overclock, árvore de busca.");
}
