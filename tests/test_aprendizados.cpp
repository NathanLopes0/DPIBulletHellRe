//
// Os aprendizados do Modo Semestre: o catalogo, o caderno, as cartas e as contas de cada poder.
//

#include "doctest.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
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

    /// O lugar da carta na materia, pela classe: os de tiro primeiro, o de movimento, os de defesa e
    /// os de campo.
    int Lugar(const Aprendizados::Tipo tipo) {
        switch (tipo) {
            case Aprendizados::Tipo::Tiro:      return 0;
            case Aprendizados::Tipo::Movimento: return 1;
            case Aprendizados::Tipo::Defesa:    return 2;
            case Aprendizados::Tipo::Campo:     return 3;
        }
        return -1;
    }

    /// As cartas de 'materia' para quem nao tem nada, com a semente 'semente'.
    std::vector<Id> CartasDe(const std::string& materia, const std::uint32_t semente) {
        return Aprendizados::Cartas(Aprendizados::Caderno{}, materia, semente);
    }
}

TEST_CASE("Aprendizados: o catalogo tem nome, materia, frase e contas de cada um, ate cinco por materia") {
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
    // Cada materia: ate cinco, juntos e pela classe - tiro, movimento, defesa, campo (D14). A que tem
    // os cinco tem as quatro classes: um de cada, e o quinto de qualquer uma.
    for (const auto& [materia, ids] : porMateria) {
        CAPTURE(materia);
        CHECK(ids.size() <= 5u);
        CHECK(Aprendizados::DaMateria(materia) == ids);
        std::set<int> classes;
        for (size_t k = 0; k < ids.size(); ++k) {
            classes.insert(Lugar(Aprendizados::Da(ids[k]).tipo));
            if (k > 0) CHECK(Lugar(Aprendizados::Da(ids[k - 1]).tipo) <= Lugar(Aprendizados::Da(ids[k]).tipo));
        }
        if (ids.size() == 5u) CHECK(classes.size() == 4u);
    }
    // A INF 420 inteira (passos 6 e 7), e os tres de antes.
    CHECK(Aprendizados::DaMateria("INF420") ==
          std::vector<Id>{Id::Agentes, Id::Retropropagacao, Id::Gradiente, Id::Guardrails, Id::Alucinacao});
    CHECK(Aprendizados::Da(Id::Agentes).tipo == Aprendizados::Tipo::Tiro);
    CHECK(Aprendizados::Da(Id::Retropropagacao).tipo == Aprendizados::Tipo::Tiro);
    CHECK(Aprendizados::Da(Id::Gradiente).tipo == Aprendizados::Tipo::Movimento);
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

TEST_CASE("Aprendizados: as cartas sao tres sorteadas entre as da materia, sem as que o aluno ja tem") {
    const std::vector<Id> daIa = Aprendizados::DaMateria("INF420");
    REQUIRE(daIa.size() == 5u);
    std::map<Id, int> vezes;
    std::set<std::vector<Id>> trincas;
    for (std::uint32_t semente = 0; semente < 300u; ++semente) {
        CAPTURE(semente);
        const std::vector<Id> cartas = CartasDe("INF420", semente);
        // Tres, diferentes, da materia, e na ordem do catalogo.
        REQUIRE(cartas.size() == static_cast<size_t>(Aprendizados::kCartas));
        for (size_t k = 0; k < cartas.size(); ++k) {
            const auto onde = std::find(daIa.begin(), daIa.end(), cartas[k]);
            REQUIRE(onde != daIa.end());
            if (k > 0) CHECK(std::find(daIa.begin(), daIa.end(), cartas[k - 1]) < onde);
            ++vezes[cartas[k]];
        }
        // A mesma semente, as mesmas cartas.
        CHECK(CartasDe("INF420", semente) == cartas);
        trincas.insert(cartas);
    }
    // Todas as dez trincas saem, e cada um dos cinco sai mais ou menos tres vezes em cinco.
    CHECK(trincas.size() == 10u);
    for (const Id id : daIa) {
        CAPTURE(Aprendizados::Da(id).chave);
        CHECK(vezes[id] >= 140);
        CHECK(vezes[id] <= 220);
    }

    // Com tres ou menos, saem todos, e a semente nao muda nada.
    for (const std::uint32_t semente : {0u, 7u, 123456u}) {
        CHECK(CartasDe("INF250", semente) == std::vector<Id>{Id::Overclock});
        // Materia sem aprendizado ainda: nenhuma carta, e a escolha e pulada.
        CHECK(CartasDe("INF110", semente).empty());
        CHECK(CartasDe("", semente).empty());
        Aprendizados::Caderno c;
        c.Aprender(Id::Guardrails);
        c.Aprender(Id::Retropropagacao);
        CHECK(Aprendizados::Cartas(c, "INF420", semente) == std::vector<Id>{Id::Agentes, Id::Gradiente, Id::Alucinacao});
        // O que o aluno ja tem nao volta.
        c.Aprender(Id::Agentes);
        CHECK(Aprendizados::Cartas(c, "INF420", semente) == std::vector<Id>{Id::Gradiente, Id::Alucinacao});
        c.Aprender(Id::Gradiente);
        c.Aprender(Id::Alucinacao);
        CHECK(Aprendizados::Cartas(c, "INF420", semente).empty());
    }
    // Com quatro faltando, o sorteio e entre os quatro.
    Aprendizados::Caderno c;
    c.Aprender(Id::Alucinacao);
    for (std::uint32_t semente = 0; semente < 40u; ++semente) {
        const std::vector<Id> cartas = Aprendizados::Cartas(c, "INF420", semente);
        CHECK(cartas.size() == 3u);
        CHECK(std::find(cartas.begin(), cartas.end(), Id::Alucinacao) == cartas.end());
    }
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

TEST_CASE("Aprendizados: a retropropagacao devolve o acerto, no maximo uma vez a cada 1,5 s") {
    using namespace Aprendizados::Retropropagacao;
    CHECK(Volta(0.0f, -1.0f));
    CHECK(Volta(10.0f, -1.0f));
    CHECK_FALSE(Volta(10.0f + kRecarga * 0.5f, 10.0f));
    CHECK(Volta(10.0f + kRecarga, 10.0f));
    // A barra: cheia esperando o acerto; acesa com o fio, esvaziando; e enchendo ate a recarga.
    CHECK_FALSE(EmT(3.0f, -1.0f).agindo);
    CHECK(EmT(3.0f, -1.0f).cheia == doctest::Approx(1.0f));
    CHECK(EmT(10.0f, 10.0f).agindo);
    CHECK(EmT(10.0f, 10.0f).cheia == doctest::Approx(1.0f));
    CHECK(EmT(10.0f + kVidaDoFio / 2.0f, 10.0f).cheia == doctest::Approx(0.5f));
    CHECK_FALSE(EmT(10.0f + kVidaDoFio, 10.0f).agindo);
    CHECK(EmT(10.0f + kVidaDoFio, 10.0f).cheia == doctest::Approx(0.0f));
    CHECK(EmT(10.0f + kRecarga, 10.0f).cheia == doctest::Approx(1.0f));
    CHECK(EmT(30.0f, 10.0f).cheia == doctest::Approx(1.0f));
    // A barra anda sem saltos depois do acerto (no acerto ela esvazia de uma vez, de cheia a acesa).
    float antes = EmT(10.0f, 10.0f).cheia;
    for (float t = 10.016f; t < 14.0f; t += 0.016f) {
        const Aprendizados::Recarga r = EmT(t, 10.0f);
        if (std::fabs(t - 10.0f - kVidaDoFio) > 0.02f) CHECK(std::fabs(r.cheia - antes) < 0.05f);
        antes = r.cheia;
    }
    // As tres saem antes de o fio sumir, e o fio some antes de a recarga acabar.
    CHECK(static_cast<float>(kDuvidas - 1) * kEntreDuvidas < kVidaDoFio);
    CHECK(kVidaDoFio < kRecarga);
}

TEST_CASE("Aprendizados: o gradiente descendente escorrega para longe dos tiros perto") {
    using namespace Aprendizados::Gradiente;
    const Vector2 aluno(400.0f, 600.0f);
    // Sem tiro perto, nao ha relevo nem descida.
    CHECK(Descida(aluno, {}).LengthSq() == doctest::Approx(0.0f));
    const std::vector<Vector2> longe{aluno + Vector2(kAlcance + 1.0f, 0.0f)};
    CHECK(Descida(aluno, longe).LengthSq() == doctest::Approx(0.0f));
    CHECK(Relevo(aluno, longe) == doctest::Approx(0.0f));
    CHECK(Relevo(aluno, {aluno}) == doctest::Approx(1.0f));
    // Um tiro a direita: desce para a esquerda.
    const Vector2 d = Descida(aluno, {aluno + Vector2(60.0f, 0.0f)});
    CHECK(d.x == doctest::Approx(-1.0f));
    CHECK(d.y == doctest::Approx(0.0f));
    // Dois iguais, um de cada lado: equilibrados, nao ha para onde.
    CHECK(Descida(aluno, {aluno + Vector2(50.0f, 0.0f), aluno - Vector2(50.0f, 0.0f)}).LengthSq() ==
          doctest::Approx(0.0f));
    // O mais perto pesa mais: um a 30 px a direita e um a 100 px a esquerda, desce para a esquerda.
    CHECK(Descida(aluno, {aluno + Vector2(30.0f, 0.0f), aluno - Vector2(100.0f, 0.0f)}).x < 0.0f);

    // A descida e o contrario do gradiente do relevo: a conta pela derivada bate com a de diferencas,
    // e andar um pouco nela baixa o relevo.
    const std::vector<Vector2> tiros{aluno + Vector2(40.0f, -30.0f), aluno + Vector2(-20.0f, -70.0f),
                                     aluno + Vector2(90.0f, 50.0f), aluno + Vector2(200.0f, 0.0f)};
    const Vector2 desce = Descida(aluno, tiros);
    CHECK(desce.Length() == doctest::Approx(1.0f));
    constexpr float h = 0.5f;
    Vector2 numerica(-(Relevo(aluno + Vector2(h, 0.0f), tiros) - Relevo(aluno - Vector2(h, 0.0f), tiros)) / (2.0f * h),
                     -(Relevo(aluno + Vector2(0.0f, h), tiros) - Relevo(aluno - Vector2(0.0f, h), tiros)) / (2.0f * h));
    numerica.Normalize();
    CHECK(Vector2::Dot(numerica, desce) > 0.999f);
    CHECK(Relevo(aluno + desce * 2.0f, tiros) < Relevo(aluno, tiros));
    CHECK(Relevo(aluno - desce * 2.0f, tiros) > Relevo(aluno, tiros));

    // O Declive e o mesmo gradiente, sem a norma: a Descida e ele unitario.
    Vector2 declive = Declive(aluno, tiros);
    declive.Normalize();
    CHECK(Vector2::Dot(declive, desce) == doctest::Approx(1.0f));

    // O escorregao: na descida, mais forte quanto mais perto o tiro, e nunca mais que kEscorregao.
    CHECK(Inclinacao(aluno, {}) == doctest::Approx(0.0f));
    CHECK(Escorregao(aluno, {}).LengthSq() == doctest::Approx(0.0f));
    for (const float d : {10.0f, 40.0f, 75.0f, 120.0f, 140.0f}) {
        CAPTURE(d);
        const std::vector<Vector2> um{aluno + Vector2(0.0f, -d)};
        CHECK(Inclinacao(aluno, um) == doctest::Approx(1.0f - d / kAlcance));
        const Vector2 e = Escorregao(aluno, um);
        CHECK(e.Length() == doctest::Approx(kEscorregao * (1.0f - d / kAlcance)));
        CHECK(e.y > 0.0f);
        CHECK(e.x == doctest::Approx(0.0f));
    }
    CHECK(Escorregao(aluno, {aluno + Vector2(0.0f, -10.0f)}).Length() >
          Escorregao(aluno, {aluno + Vector2(0.0f, -100.0f)}).Length());
    // Muitos perto do mesmo lado: a inclinacao para em 1, e o escorregao em kEscorregao.
    const std::vector<Vector2> cacho{aluno + Vector2(20.0f, 0.0f), aluno + Vector2(22.0f, 8.0f),
                                     aluno + Vector2(25.0f, -6.0f), aluno + Vector2(18.0f, 3.0f)};
    CHECK(Inclinacao(aluno, cacho) == doctest::Approx(1.0f));
    CHECK(Escorregao(aluno, cacho).Length() == doctest::Approx(kEscorregao));
    CHECK(Escorregao(aluno, cacho).x < 0.0f);
    // Ele ainda manda: o escorregao e mais lento que o aluno andando.
    CHECK(kEscorregao < 300.0f);
    CHECK(kRitmo.duracao < kRitmo.periodo);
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

TEST_CASE("Semestre: cada escolha tem a sua semente, presa na do semestre") {
    std::set<std::uint32_t> sementes;
    for (int etapa = 0; etapa < 5; ++etapa) {
        CAPTURE(etapa);
        sementes.insert(Semestre::SementeDaEscolha(1234u, etapa));
        CHECK(Semestre::SementeDaEscolha(1234u, etapa) == Semestre::SementeDaEscolha(1234u, etapa));
        CHECK(Semestre::SementeDaEscolha(1234u, etapa) != Semestre::SementeDaEscolha(1235u, etapa));
        CHECK(Semestre::SementeDaEscolha(1234u, etapa) != Semestre::SementeDaProva(1234u, etapa));
    }
    CHECK(sementes.size() == 5u);
}

TEST_CASE("Semestre: o piloto escolhe em rodizio entre as cartas sorteadas, ou a ultima que houver") {
    CHECK(Semestre::CartaDoPiloto(0, 3) == 0);
    CHECK(Semestre::CartaDoPiloto(1, 3) == 1);
    CHECK(Semestre::CartaDoPiloto(2, 3) == 2);
    CHECK(Semestre::CartaDoPiloto(3, 3) == 0);
    CHECK(Semestre::CartaDoPiloto(4, 3) == 1);
    CHECK(Semestre::CartaDoPiloto(2, 2) == 1);
    CHECK(Semestre::CartaDoPiloto(1, 1) == 0);
    CHECK(Semestre::CartaDoPiloto(0, 0) == -1);

    // A INF 420 em cada etapa: a carta do rodizio entre as tres sorteadas na escolha daquela etapa.
    for (const std::uint32_t semente : {1u, 7u, 99u}) {
        for (int etapa = 0; etapa < 3; ++etapa) {
            CAPTURE(semente);
            CAPTURE(etapa);
            std::vector<std::string> codigos(static_cast<size_t>(etapa), "INF110");
            codigos.emplace_back("INF420");
            codigos.emplace_back("INF213");
            const std::vector<Id> cartas = CartasDe("INF420", Semestre::SementeDaEscolha(semente, etapa));
            REQUIRE(cartas.size() == 3u);
            CHECK(Semestre::CadernoDoPiloto(codigos, etapa + 1, semente).Itens() ==
                  std::vector<Id>{cartas[static_cast<size_t>(etapa)]});
        }
    }
}

TEST_CASE("Semestre: o caderno do piloto e o das escolhas da tela, na carta do rodizio") {
    const std::vector<std::string> codigos{"INF213", "INF332", "INF250", "INF420", "INF451", "INF429"};
    std::vector<Semestre::Prova> provas(codigos.size());
    for (size_t k = 0; k < provas.size(); ++k) provas[k].materia = static_cast<int>(k);
    const std::vector<Id> daIa = Aprendizados::DaMateria("INF420");
    std::set<Id> daIaNoCaderno;
    for (const std::uint32_t semente : {1u, 7u, 20u, 4242u}) {
        CAPTURE(semente);
        CHECK(Semestre::CadernoDoPiloto(codigos, 0, semente).Vazio());
        // O semestre jogado: aprovado em cada prova, e a carta do rodizio das que a tela mostraria
        // (Game::CartasDoSemestre: o sorteio preso na semente do semestre e na prova que deu a escolha).
        Semestre::Andamento a(provas);
        for (int aprovadas = 1; aprovadas <= 5; ++aprovadas) {
            a.Registrar(75.0f);
            REQUIRE(a.EscolhaPendente());
            const int k = a.Feitas() - 1;
            const std::vector<Id> cartas = Aprendizados::Cartas(a.Caderno(), codigos[static_cast<size_t>(k)],
                                                                Semestre::SementeDaEscolha(semente, k));
            const int qual = Semestre::CartaDoPiloto(k, static_cast<int>(cartas.size()));
            if (qual >= 0) a.Escolher(cartas[static_cast<size_t>(qual)]);
            else a.PularEscolha();
            CHECK(Semestre::CadernoDoPiloto(codigos, aprovadas, semente).Itens() == a.Caderno().Itens());
        }
        // A ultima prova nao deixa escolha: aprovado nas seis, sao as mesmas.
        CHECK(Semestre::CadernoDoPiloto(codigos, 6, semente).Itens() == a.Caderno().Itens());
        // Um de cada materia que tem: a arvore, o overclock, um dos cinco da INF 420 e o snapshot.
        const std::vector<Id>& itens = a.Caderno().Itens();
        REQUIRE(itens.size() == 4u);
        CHECK(itens[0] == Id::ArvoreDeBusca);
        CHECK(itens[1] == Id::Overclock);
        CHECK(std::find(daIa.begin(), daIa.end(), itens[2]) != daIa.end());
        CHECK(itens[3] == Id::Snapshot);
        daIaNoCaderno.insert(itens[2]);
    }
    // O sorteio muda de semestre para semestre: o piloto nao leva sempre o mesmo da INF 420.
    CHECK(daIaNoCaderno.size() >= 2u);
    CHECK(Semestre::CadernoDoPiloto({}, 3, 1u).Vazio());
}

TEST_CASE("Semestre: a tela diz o que o aluno aprendeu") {
    Aprendizados::Caderno c;
    CHECK(QuadroDoSemestre::Caderno(c) == "Cada prova aprovada vale um aprendizado.");
    c.Aprender(Id::Overclock);
    c.Aprender(Id::ArvoreDeBusca);
    c.Aprender(Id::ArvoreDeBusca);
    CHECK(QuadroDoSemestre::Caderno(c) == "Aprendizados: overclock, árvore de busca.");
}
