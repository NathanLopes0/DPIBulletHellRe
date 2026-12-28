//
// O que as copias de quem joga fazem na Fase Final (CopiasDaFinal.h).
//

#include "doctest.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "../Source/Attacks/CopiasDaFinal.h"
#include "../Source/Curso/Aprendizados/Caderno.h"

namespace {
    using namespace CopiasDaFinal;

    /// O campo da luta, em 1200 x 800.
    constexpr JogosDigitais::Campo kCampo{0.0f, 0.0f, 1200.0f, 746.0f};
    constexpr float kAluno = 300.0f;    // Player::kVelocidade
    constexpr float kDt = 1.0f / 60.0f;

    float Longe(const Vector2 a, const Vector2 b) { return (a - b).Length(); }
    /// De 'p' ao caminho reto de 'a' a 'b'.
    float LongeDoCaminho(const Vector2 p, const Vector2 a, const Vector2 b) {
        const Vector2 vai = b - a;
        const float l = vai.LengthSq();
        return Longe(p, l < 0.01f ? a : a + vai * std::clamp(Vector2::Dot(p - a, vai) / l, 0.0f, 1.0f));
    }
    float Graus(const Vector2 v) { return Math::ToDegrees(std::atan2(v.y, v.x)); }
    /// De um rumo ao outro, em graus, de -180 a 180.
    float Giro(const Vector2 de, const Vector2 ate) { return std::remainder(Graus(ate) - Graus(de), 360.0f); }

    bool Dentro(const Vector2 p, const float folga = 0.0f) {
        return p.x >= kCampo.x + folga && p.x <= kCampo.x + kCampo.w - folga && p.y >= kCampo.y + folga && p.y <= kCampo.y + kCampo.h - folga;
    }

    std::vector<Golpe> Todos() {
        std::vector<Golpe> g;
        for (int k = 0; k < kGolpes; ++k) g.push_back(static_cast<Golpe>(k));
        return g;
    }

    /// Um punhado de lugares do campo, com as beiradas e os cantos.
    std::vector<Vector2> Lugares() {
        std::vector<Vector2> l;
        for (const float x : {12.0f, 200.0f, 600.0f, 930.0f, 1188.0f}) {
            for (const float y : {12.0f, 260.0f, 500.0f, 734.0f}) l.emplace_back(x, y);
        }
        return l;
    }

    Mirando Mira(const Vector2 de, const Vector2 aluno, const Vector2 anda = Vector2::Zero) { return Mirando{de, aluno, aluno, anda}; }

    /// Uma Duvida solta em 'd', com quem joga parado em 'aluno': onde ela esta a cada quadro, por 'ate' segundos.
    std::vector<Vector2> Voo(const Duvida& d, const Vector2 aluno, const float ate) {
        std::vector<Vector2> p = {d.de};
        Vector2 v = d.v;
        for (float ha = 0.0f; ha < ate; ha += kDt) {
            v = Conduzir(d, p.back(), v, aluno, ha, kDt);
            p.push_back(p.back() + v * kDt);
        }
        return p;
    }
}

// ---- O que cada uma copiou ----

TEST_CASE("Copias da final: cada aprendizado tem um golpe, e todo golpe e de algum") {
    std::map<Golpe, int> quantos;
    for (const Aprendizados::Descricao& d : Aprendizados::Catalogo()) {
        CAPTURE(d.chave);
        const Golpe g = GolpeDe(d.id);
        CHECK(static_cast<int>(g) < kGolpes);
        ++quantos[g];
    }
    CHECK(quantos.size() == static_cast<std::size_t>(kGolpes));
    // Nenhum fica com um quinto do catalogo: com um caderno qualquer as copias fazem coisas diferentes.
    for (const auto& [g, n] : quantos) {
        CAPTURE(static_cast<int>(g));
        CHECK(n * 5 < static_cast<int>(Aprendizados::Catalogo().size()));
    }
    // Os que dao nome ao golpe.
    const auto golpeDe = [](const char* chave) { return GolpeDe(Aprendizados::LerChaves(chave).Itens().front()); };
    CHECK(golpeDe("fork") == Golpe::Divide);
    CHECK(golpeDe("ponteiro") == Golpe::Persegue);
    CHECK(golpeDe("promise") == Golpe::Espera);
    CHECK(golpeDe("return") == Golpe::Volta);
    CHECK(golpeDe("select") == Golpe::Coluna);
    CHECK(golpeDe("guardrails") == Golpe::Escudo);
    CHECK(golpeDe("gerador") == Golpe::Gera);
    CHECK(golpeDe("observer") == Golpe::Observa);
}

TEST_CASE("Copias da final: cada copia leva um aprendizado do caderno, na ordem, e na dupla uma de cada aluno") {
    const Aprendizados::Caderno um = Aprendizados::LerChaves("fork,select,guardrails"), outro = Aprendizados::LerChaves("return,ponteiro"), vazio;
    const std::vector<Papel> so = Papeis({&um}, 5);
    REQUIRE(so.size() == 5);
    CHECK(so[0].golpe == Golpe::Divide);
    CHECK(so[1].golpe == Golpe::Coluna);
    CHECK(so[2].golpe == Golpe::Escudo);
    CHECK(so[3] == so[0]);
    CHECK(so[4] == so[1]);
    for (std::size_t k = 0; k < 3; ++k) {
        const Aprendizados::Descricao& d = Aprendizados::Da(um.Itens()[k]);
        CHECK(so[k].nome == d.curto);
        CHECK(so[k].tipo == d.tipo);
    }
    // 'desde': as do laco comecam mais adiante.
    CHECK(Papeis({&um}, 2, 2) == std::vector<Papel>{so[2], so[0]});
    // Na dupla, alternadas; e quem nao aprendeu nada so tem as levas.
    const std::vector<Papel> dupla = Papeis({&um, &outro}, 6);
    REQUIRE(dupla.size() == 6);
    CHECK(dupla[0] == so[0]);
    CHECK(dupla[1].golpe == Golpe::Volta);
    CHECK(dupla[2] == so[1]);
    CHECK(dupla[3].golpe == Golpe::Persegue);
    CHECK(dupla[4] == so[2]);
    CHECK(dupla[5] == dupla[1]);
    const std::vector<Papel> metade = Papeis({&um, &vazio}, 4);
    CHECK(metade[0] == so[0]);
    CHECK(metade[1] == Papel{});
    CHECK(metade[3] == Papel{});
    for (const auto& cadernos : std::vector<std::vector<const Aprendizados::Caderno*>>{{}, {&vazio}, {nullptr}}) {
        const std::vector<Papel> nada = Papeis(cadernos, 3);
        REQUIRE(nada.size() == 3);
        for (const Papel& p : nada) CHECK(p.golpe == Golpe::Levas);
    }
    CHECK(Papeis({&um}, 0).empty());
}

TEST_CASE("Copias da final: todas agem uma vez antes de alguma repetir, e o mesmo golpe nao vem duas vezes seguidas") {
    const auto deGolpes = [](const std::vector<Golpe>& gs) {
        std::vector<Papel> p;
        for (const Golpe g : gs) p.push_back(Papel{g, Aprendizados::Tipo::Tiro, "?"});
        return p;
    };
    const Golpe a = Golpe::Levas, b = Golpe::Escudo, c = Golpe::Mira;
    for (const auto& papeis : {deGolpes({a, a, a, a, a, a, b, b, b, c, c, c}), deGolpes({a, a, a, b, b}), deGolpes({a, b, c, a, b, c})}) {
        for (std::uint32_t semente = 1; semente <= 30; ++semente) {
            CAPTURE(semente);
            Variacao::Sorteio s(semente);
            const std::vector<int> ordem = OrdemDasVezes(papeis, s);
            CHECK(ordem.size() == papeis.size());
            CHECK(std::set<int>(ordem.begin(), ordem.end()).size() == papeis.size());
            for (std::size_t k = 1; k < ordem.size(); ++k) CHECK(papeis[static_cast<std::size_t>(ordem[k])].golpe != papeis[static_cast<std::size_t>(ordem[k - 1])].golpe);
        }
    }
    // Sem como evitar, elas so vem.
    Variacao::Sorteio s(3);
    CHECK(OrdemDasVezes(deGolpes({a, a, a}), s).size() == 3);
    CHECK(OrdemDasVezes({}, s).empty());
    // E a ordem nao e sempre a mesma.
    const std::vector<Papel> seis = deGolpes({a, b, c, a, b, c});
    std::set<std::vector<int>> ordens;
    for (int k = 0; k < 20; ++k) ordens.insert(OrdemDasVezes(seis, s));
    CHECK(ordens.size() > 5);
}

// ---- A vez de uma copia ----

TEST_CASE("Copias da final: tudo tem aviso, e a vez so acaba depois da ultima leva") {
    for (const Golpe g : Todos()) {
        CAPTURE(static_cast<int>(g));
        const Tempos t = TemposDe(g);
        CHECK(t.trava > 0.0f);
        CHECK(t.trava <= t.faz);
        CHECK(t.faz >= kMenorAviso);
        CHECK(t.faz < t.acaba);
        CHECK(t.acaba < 4.5f);
        const Salva s = SalvaDe(g);
        if (s.levas > 0) CHECK(t.faz + s.entre * static_cast<float>(s.levas - 1) < t.acaba);
    }
    // O que e rapido demais para se ver chegando trava antes, com tempo de sair de cima: a mira e o bote.
    for (const Golpe g : {Golpe::Mira, Golpe::Bote}) CHECK(TemposDe(g).faz - TemposDe(g).trava >= 0.2f);
    // Quem segue quem joga demora mais entre uma vez e outra que a fila, que nao sai de longe; e o laco, menos.
    CHECK(kEntreVezesAtras > kEntreVezes);
    CHECK(kEntreVezesNoLaco < kEntreVezes);
    CHECK(kEntreVezesAtrasNoLaco < kEntreVezesAtras);
}

TEST_CASE("Copias da final: so age quem esta longe de todos os que jogam") {
    const Vector2 copia(600.0f, 300.0f);
    CHECK(PodeAgir(copia, {Vector2(600.0f, 300.0f + kLongeParaAgir + 1.0f)}));
    CHECK_FALSE(PodeAgir(copia, {Vector2(600.0f, 300.0f + kLongeParaAgir - 1.0f)}));
    CHECK_FALSE(PodeAgir(copia, {Vector2(100.0f, 700.0f), Vector2(640.0f, 330.0f)}));
    CHECK(PodeAgir(copia, {}));
}

// ---- As Duvidas ----

TEST_CASE("Copias da final: quem solta Duvidas as solta de perto dela, e quem nao solta tem o que fazer") {
    Variacao::Sorteio s(5);
    for (const Golpe g : Todos()) {
        CAPTURE(static_cast<int>(g));
        const Salva salva = SalvaDe(g);
        for (const Vector2 de : Lugares()) {
            for (const Vector2 aluno : Lugares()) {
                if (Longe(de, aluno) < kLongeParaAgir) continue;
                const std::size_t zonas = ZonasDe(g, aluno, s, kCampo).size();
                CHECK((zonas > 0) == (g == Golpe::Coluna || g == Golpe::SemTextura));
                int total = 0;
                for (int leva = 0; leva < salva.levas; ++leva) {
                    const std::vector<Duvida> ds = Leva(g, leva, Mira(de, aluno), kCampo);
                    total += static_cast<int>(ds.size());
                    for (const Duvida& d : ds) {
                        CHECK(d.v.Length() <= kVelocidadeDaMira + 21.0f);
                        CHECK(Longe(d.de, g == Golpe::Cerca ? aluno : de) <= (g == Golpe::Cerca ? kRaioDaCerca : 63.0f) + 0.5f);
                    }
                }
                CHECK((total > 0) == (salva.levas > 0));
                CHECK(total <= 20);
            }
        }
    }
    CHECK(SalvaDe(Golpe::Bote).levas == 0);
    CHECK(SalvaDe(Golpe::Escudo).levas == 0);
    // O olho atira no olhar, e nao em levas.
    CHECK(SalvaDe(Golpe::Observa).levas == 0);
    CHECK(Leva(Golpe::Observa, 0, Mira(Vector2(600.0f, 200.0f), Vector2(300.0f, 600.0f)), kCampo).size() == 1);
}

TEST_CASE("Copias da final: o gerador solta 1, 1, 2, 3, 5 e 8, em leque, e a mira vai para onde travou") {
    const Mirando m{Vector2(600.0f, 200.0f), Vector2(300.0f, 600.0f), Vector2(900.0f, 600.0f), Vector2::Zero};
    std::vector<std::size_t> quantas;
    for (int leva = 0; leva < SalvaDe(Golpe::Gera).levas; ++leva) {
        const std::vector<Duvida> ds = Leva(Golpe::Gera, leva, m, kCampo);
        quantas.push_back(ds.size());
        // O meio do leque aponta para quem joga.
        Vector2 soma;
        for (const Duvida& d : ds) soma += d.v;
        CHECK(std::fabs(Giro(soma, m.aluno - m.de)) < 0.1f);
    }
    CHECK(quantas == std::vector<std::size_t>{1, 1, 2, 3, 5, 8});
    const Duvida tiro = Leva(Golpe::Mira, 0, m, kCampo).front();
    CHECK(std::fabs(Giro(tiro.v, m.travado - m.de)) < 0.1f);
    CHECK(tiro.v.Length() == doctest::Approx(kVelocidadeDaMira));
    CHECK(Leva(Golpe::Gigante, 0, m, kCampo).front().escala == doctest::Approx(kEscalaDaGigante));
}

TEST_CASE("Copias da final: quem preve acerta quem segue reto, e quem muda de rumo escapa") {
    const Vector2 de(600.0f, 150.0f), aluno(400.0f, 600.0f), anda(kAluno, 0.0f);
    const Duvida d = Leva(Golpe::Preve, 0, Mira(de, aluno, anda), kCampo).front();
    const auto maisPerto = [&](const Vector2 vai) {
        float perto = 1e9f;
        const std::vector<Vector2> voo = Voo(d, aluno, 3.0f);
        for (std::size_t k = 0; k < voo.size(); ++k) perto = std::min(perto, Longe(voo[k], aluno + vai * (static_cast<float>(k) * kDt)));
        return perto;
    };
    CHECK(maisPerto(anda) < 70.0f);
    CHECK(maisPerto(Vector2::Zero) > 150.0f);
    // Perto da parede ela mira dentro do campo.
    const Duvida parede = Leva(Golpe::Preve, 0, Mira(de, Vector2(1150.0f, 600.0f), anda), kCampo).front();
    const float ate = (600.0f - parede.de.y) / parede.v.y;
    CHECK(parede.de.x + parede.v.x * ate <= kCampo.w - 29.0f);
}

TEST_CASE("Copias da final: a que persegue faz a curva devagar, por pouco tempo, e quem anda de lado escapa") {
    const Vector2 de(300.0f, 200.0f);
    const Duvida d = Leva(Golpe::Persegue, 0, Mira(de, Vector2(600.0f, 600.0f)), kCampo).front();
    Vector2 onde = d.de, v = d.v;
    float perto = 1e9f;
    for (float ha = 0.0f; ha < 4.0f; ha += kDt) {
        // Quem joga corre para o lado, dando a volta na curva dela.
        const Vector2 aluno(600.0f - kAluno * ha, 600.0f);
        const Vector2 antes = v;
        v = Conduzir(d, onde, v, aluno, ha, kDt);
        CHECK(std::fabs(Giro(antes, v)) <= kGiraPorSegundo * kDt + 0.05f);
        CHECK(v.Length() == doctest::Approx(antes.Length()).epsilon(0.001));
        if (ha >= d.quando) CHECK(Giro(antes, v) == doctest::Approx(0.0f));
        onde += v * kDt;
        perto = std::min(perto, Longe(onde, aluno));
    }
    CHECK(perto > 30.0f);
    // Parado, ela chega nele.
    float parado = 1e9f;
    for (const Vector2& p : Voo(d, Vector2(600.0f, 600.0f), 4.0f)) parado = std::min(parado, Longe(p, Vector2(600.0f, 600.0f)));
    CHECK(parado < 30.0f);
    // As tres saem para lados diferentes.
    std::set<int> rumos;
    for (int leva = 0; leva < SalvaDe(Golpe::Persegue).levas; ++leva) {
        rumos.insert(static_cast<int>(std::lround(Graus(Leva(Golpe::Persegue, leva, Mira(de, Vector2(600.0f, 600.0f)), kCampo).front().v))));
    }
    CHECK(rumos.size() == 3);
}

TEST_CASE("Copias da final: a que espera fica parada e so mira na hora de sair") {
    const Vector2 de(600.0f, 200.0f), aluno(500.0f, 600.0f);
    for (const Golpe g : {Golpe::Espera, Golpe::Cerca, Golpe::Orbita}) {
        CAPTURE(static_cast<int>(g));
        const std::vector<Duvida> ds = Leva(g, 0, Mira(de, aluno), kCampo);
        CHECK(ds.size() >= 5);
        std::set<int> quando;
        for (const Duvida& d : ds) {
            // Ela aparece antes de poder machucar alguem: da para ver onde.
            CHECK(d.quando >= 0.5f);
            quando.insert(static_cast<int>(std::lround(d.quando * 1000.0f)));
            CHECK(Conduzir(d, d.de, Vector2::Zero, aluno, d.quando - 0.05f, kDt).Length() == doctest::Approx(0.0f));
            const Vector2 foi(200.0f, 650.0f);
            const Vector2 v = Conduzir(d, d.de, Vector2::Zero, foi, d.quando + 0.001f, kDt);
            CHECK(v.Length() == doctest::Approx(kVelocidadeDaQueEsperou));
            CHECK(std::fabs(Giro(v, foi - d.de)) < 0.1f);
            // Depois de sair ela vai reto.
            CHECK(Giro(Conduzir(d, d.de, v, Vector2(900.0f, 100.0f), d.quando + 0.5f, kDt), v) == doctest::Approx(0.0f));
        }
        // Uma de cada vez.
        CHECK(quando.size() == ds.size());
    }
    // As que cercam aparecem longe dele, e so dentro do campo.
    for (const Vector2 lugar : Lugares()) {
        for (const Duvida& d : Leva(Golpe::Cerca, 0, Mira(de, lugar), kCampo)) {
            CHECK(Dentro(d.de));
            CHECK(Longe(d.de, lugar) == doctest::Approx(kRaioDaCerca));
        }
    }
    // E as que orbitam, em volta dela, enquanto ela anda.
    const Duvida gira = Leva(Golpe::Orbita, 0, Mira(de, aluno), kCampo)[2];
    CHECK(Longe(gira.de, NaOrbita(gira, de, 0.0f)) < 0.01f);
    for (const float ha : {0.0f, 0.4f, 1.1f}) CHECK(Longe(NaOrbita(gira, Vector2(700.0f, 240.0f), ha), Vector2(700.0f, 240.0f)) == doctest::Approx(kRaioDaOrbita));
    CHECK(Longe(NaOrbita(gira, de, 0.0f), NaOrbita(gira, de, 0.4f)) > 40.0f);
}

TEST_CASE("Copias da final: a que volta passa de quem joga, freia e volta para onde saiu") {
    const Vector2 de(600.0f, 150.0f), aluno(600.0f, 480.0f);
    const Duvida d = Leva(Golpe::Volta, 0, Mira(de, aluno), kCampo)[1];
    const std::vector<Vector2> voo = Voo(d, aluno, d.quando * 2.0f);
    float longe = 0.0f;
    for (const Vector2& p : voo) longe = std::max(longe, p.y);
    CHECK(longe > aluno.y + 60.0f);
    CHECK(longe < aluno.y + 180.0f);
    CHECK(Longe(voo.back(), d.de) < 25.0f);
}

TEST_CASE("Copias da final: a que se divide vira duas, e depois quatro") {
    const Vector2 de(600.0f, 150.0f), aluno(600.0f, 600.0f);
    std::vector<Duvida> agora = Leva(Golpe::Divide, 0, Mira(de, aluno), kCampo);
    CHECK(agora.size() == 2);
    const float rapidez = agora.front().v.Length();
    for (const std::size_t quantas : {4u, 8u}) {
        std::vector<Duvida> depois;
        for (const Duvida& d : agora) {
            CHECK_FALSE(SeDivide(d, d.quando - 0.01f));
            REQUIRE(SeDivide(d, d.quando));
            const auto duas = Dividir(d, Vector2(500.0f, 300.0f), d.v);
            CHECK(Giro(duas[0].v, d.v) == doctest::Approx(-Giro(duas[1].v, d.v)).epsilon(0.01));
            CHECK(std::fabs(Giro(duas[0].v, duas[1].v)) > 20.0f);
            for (const Duvida& nova : duas) {
                CHECK(nova.v.Length() == doctest::Approx(rapidez));
                CHECK(nova.de.x == doctest::Approx(500.0f));
                depois.push_back(nova);
            }
        }
        agora = depois;
        CHECK(agora.size() == quantas);
    }
    for (const Duvida& d : agora) CHECK_FALSE(SeDivide(d, 9.0f));
}

TEST_CASE("Copias da final: o olho ve parar, sair e virar, e nao ve quem segue no mesmo rumo") {
    const Vector2 direita(1.0f, 0.0f), baixo(0.0f, 1.0f);
    CHECK(MudouDeRumo(Vector2::Zero, direita));
    CHECK(MudouDeRumo(direita, Vector2::Zero));
    CHECK(MudouDeRumo(direita, direita * -1.0f));
    CHECK(MudouDeRumo(direita, baixo));
    CHECK(MudouDeRumo(direita, direita + baixo));
    CHECK_FALSE(MudouDeRumo(direita, direita * 0.4f));
    CHECK_FALSE(MudouDeRumo(Vector2::Zero, Vector2::Zero));
    CHECK(static_cast<float>(kOlhares) * kEntreOlhares < kDuraOOlho);
}

// ---- O bote ----

TEST_CASE("Copias da final: o bote passa por cima de onde quem joga estava, avisa antes, e a volta nao machuca") {
    const Tempos t = TemposDe(Golpe::Bote);
    for (const Vector2 de : Lugares()) {
        for (const Vector2 aluno : Lugares()) {
            if (Longe(de, aluno) < kLongeParaAgir) continue;
            const Investida b = BoteEm(de, aluno, kCampo);
            CHECK(Dentro(b.ate));
            float perto = 1e9f, salto = 0.0f;
            Vector2 antes = NoBote(b, 0.0f, de);
            for (float ha = 0.0f; ha <= t.acaba; ha += kDt) {
                const Vector2 onde = NoBote(b, ha, de);
                if (ha < t.faz) CHECK(Longe(onde, de) <= kRecuo + 0.1f);
                if (ha >= t.faz && BoteMachuca(ha)) perto = std::min(perto, LongeDoCaminho(aluno, antes, onde));
                if (ha >= t.faz + kDuraOBote) CHECK_FALSE(BoteMachuca(ha));
                salto = std::max(salto, Longe(onde, antes));
                antes = onde;
            }
            CHECK(perto < 21.0f);
            CHECK(salto < 80.0f);
            CHECK(Longe(NoBote(b, t.acaba, Vector2(77.0f, 88.0f)), Vector2(77.0f, 88.0f)) < 0.5f);
        }
    }
    // Do travar ao sair da para dar mais que a largura dela para o lado.
    CHECK((t.faz - t.trava) * kAluno > 60.0f);
}

// ---- O escudo ----

TEST_CASE("Copias da final: do escudo volta uma em cada quatro perguntas, contadas todas") {
    int contadas = 0, voltaram = 0;
    for (const int chegaram : {1, 0, 2, 5, 1, 1, 3, 9, 2}) {
        const int v = Devolve(contadas, chegaram);
        CHECK(v >= 0);
        contadas += chegaram;
        voltaram += v;
        CHECK(voltaram == contadas / kDevolveUmaEm);
    }
    CHECK(kVelocidadeDaVolta < kAluno);
    CHECK(kRaioDoEscudo < kLongeParaAgir);
}

// ---- O chao ----

TEST_CASE("Copias da final: o chao so machuca depois do aviso, onde quem joga estava, e ha para onde sair") {
    Variacao::Sorteio s(9);
    for (const Vector2 aluno : Lugares()) {
        CAPTURE(aluno.x);
        CAPTURE(aluno.y);
        const auto dentroDa = [&](const Zona& z) { return aluno.x >= z.caixa.de.x && aluno.x <= z.caixa.ate.x && aluno.y >= z.caixa.de.y && aluno.y <= z.caixa.ate.y; };
        const std::vector<Zona> chao = ZonasDe(Golpe::SemTextura, aluno, s, kCampo);
        REQUIRE(chao.size() == 1);
        CHECK(dentroDa(chao.front()));
        CHECK(Dentro(chao.front().caixa.de));
        CHECK(Dentro(chao.front().caixa.ate));
        // Atravessar o lado inteiro, e ainda sobra tempo de reagir.
        CHECK(2.0f * kMeiaTextura / kAluno + 0.3f < chao.front().avisa);
        for (int vez = 0; vez < 12; ++vez) {
            const std::vector<Zona> colunas = ZonasDe(Golpe::Coluna, aluno, s, kCampo);
            REQUIRE(colunas.size() == 2);
            CHECK(dentroDa(colunas.front()));
            for (const Zona& z : colunas) {
                CHECK(z.coluna);
                CHECK(z.caixa.de.x >= kCampo.x - 0.01f);
                CHECK(z.caixa.ate.x <= kCampo.x + kCampo.w + 0.01f);
                CHECK(z.caixa.ate.y - z.caixa.de.y == doctest::Approx(kCampo.h));
                CHECK(kMeiaColuna * 2.0f / kAluno + 0.3f < z.avisa);
            }
            // Entre as duas cabe quem joga.
            CHECK(std::fabs(colunas[0].caixa.de.x - colunas[1].caixa.de.x) - 2.0f * kMeiaColuna > 60.0f);
        }
    }
    CHECK(ZonasDe(Golpe::Levas, Vector2(600.0f, 500.0f), s, kCampo).empty());
}

// ---- A estrela ----

TEST_CASE("Copias da final: a estrela para no campo, longe de quem joga, e estoura noutra de cinco pontas") {
    Variacao::Sorteio s(4);
    for (const Vector2 aluno : Lugares()) {
        CAPTURE(aluno.x);
        CAPTURE(aluno.y);
        for (int vez = 0; vez < 12; ++vez) {
            const Vector2 alvo = AlvoDaEstrela(s, aluno, kCampo);
            CHECK(Dentro(alvo, 59.0f));
            CHECK(Longe(alvo, aluno) >= kMaisPertoAEstrela - 0.5f);
        }
    }
    const Vector2 de(200.0f, 300.0f), alvo(700.0f, 350.0f);
    CHECK(Longe(OndeAEstrela(de, alvo, 0.0f), de) < 0.01f);
    CHECK(Longe(OndeAEstrela(de, alvo, kVoaAEstrela), alvo) < 0.01f);
    CHECK(Longe(OndeAEstrela(de, alvo, kVoaAEstrela + kTremeAEstrela), alvo) < 0.01f);
    const std::vector<Vector2> tiros = TirosDaEstrela(20.0f);
    REQUIRE(tiros.size() == static_cast<std::size_t>(kPontasDaEstrela * 3));
    CHECK(std::count_if(tiros.begin(), tiros.end(), [](const Vector2& v) { return v.Length() > (kPontaDaEstrela + kMioloDaEstrela) / 2.0f; }) == kPontasDaEstrela);
    for (std::size_t k = 0; k < tiros.size(); ++k) {
        CHECK(std::fabs(Giro(tiros[k], tiros[(k + 1) % tiros.size()])) == doctest::Approx(360.0f / static_cast<float>(tiros.size())).epsilon(0.01));
    }
    CHECK(kPontaDaEstrela < kAluno);
}
