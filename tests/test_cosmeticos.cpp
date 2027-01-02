//
// Os cosmeticos: o catalogo, a compra, o armario, a loja e o movimento dos enfeites.
//

#include "doctest.h"

#include <algorithm>
#include <array>
#include <set>
#include <string>
#include <vector>

#include "../Source/Aluno/Cosmeticos.h"
#include "../Source/Interface/Enfeites.h"
#include "../Source/Interface/QuadroDosCosmeticos.h"

using Cosmeticos::Armario;
using Cosmeticos::Catalogo;
using Cosmeticos::Lugar;
using QuadroDosCosmeticos::Cursor;
using QuadroDosCosmeticos::Estado;

namespace {
    Catalogo Loja() {
        return Cosmeticos::LerCatalogo(R"({ "cosmeticos": [
            { "chave": "pato", "lugar": "cabeca", "preco": 3, "pe": 10, "nome": "Pato", "piada": "Quack." },
            { "chave": "cone", "lugar": "cabeca", "preco": 5, "pe": 12, "nome": "Cone", "piada": "Obras." },
            { "chave": "gato", "lugar": "mascote", "preco": 4, "nome": "Gato", "piada": "Miau." },
            { "chave": "coach", "lugar": "fala", "preco": 8, "quando": "tempo", "nome": "Coach", "piada": "Vai!",
              "frases": ["um", "dois"] }
        ] })");
    }

    std::vector<std::string> Problemas(const std::string& item) {
        const Catalogo c = Cosmeticos::LerCatalogo("{ \"cosmeticos\": [" + item + "] }");
        CHECK(c.itens.empty());
        return c.problemas;
    }
}

TEST_CASE("Cosmeticos: o catalogo le cada lugar, e o item com problema fica de fora com o motivo") {
    const Catalogo loja = Loja();
    CHECK(loja.problemas.empty());
    REQUIRE(loja.itens.size() == 4);
    CHECK(loja.Do(Lugar::Cabeca).size() == 2);
    CHECK(loja.Do(Lugar::Rastro).empty());
    REQUIRE(loja.Por("coach"));
    CHECK(loja.Por("coach")->frases.size() == 2);
    CHECK_FALSE(loja.Por("coach")->aoSerAcertado);
    CHECK(loja.Por("chapeu") == nullptr);

    CHECK(Problemas(R"({ "chave": "../x", "lugar": "cabeca", "preco": 3, "pe": 1, "nome": "a", "piada": "b" })").size() == 1);
    CHECK(Problemas(R"({ "chave": "x", "lugar": "joelho", "preco": 3, "nome": "a", "piada": "b" })").size() == 1);
    CHECK(Problemas(R"({ "chave": "x", "lugar": "mascote", "preco": 0, "nome": "a", "piada": "b" })").size() == 1);
    CHECK(Problemas(R"({ "chave": "x", "lugar": "mascote", "preco": 3, "nome": "a" })").size() == 1);
    CHECK(Problemas(R"({ "chave": "x", "lugar": "cabeca", "preco": 3, "nome": "a", "piada": "b" })").size() == 1);
    // Um rastro sem passo nem tempo nunca soltaria nada.
    CHECK(Problemas(R"({ "chave": "x", "lugar": "rastro", "preco": 3, "nome": "a", "piada": "b" })").size() == 1);
    CHECK(Problemas(R"({ "chave": "x", "lugar": "fala", "quando": "tempo", "preco": 3, "nome": "a", "piada": "b" })").size() == 1);
    CHECK(Problemas("7").size() == 1);
    CHECK(Cosmeticos::LerCatalogo("{").problemas.size() == 1);
    CHECK(Cosmeticos::LerCatalogo("{}").problemas.size() == 1);

    const Catalogo repetido = Cosmeticos::LerCatalogo(R"({ "cosmeticos": [
        { "chave": "a", "lugar": "mascote", "preco": 3, "nome": "a", "piada": "b" },
        { "chave": "a", "lugar": "mascote", "preco": 9, "nome": "a", "piada": "b" } ] })");
    CHECK(repetido.problemas.size() == 1);
    REQUIRE(repetido.itens.size() == 1);
    CHECK(repetido.itens[0].preco == 3);
}

TEST_CASE("Cosmeticos: a moldura e a barra dizem como se animam, e a barra, como se veste") {
    const Catalogo loja = Cosmeticos::LerCatalogo(R"({ "cosmeticos": [
        { "chave": "varal", "lugar": "moldura", "preco": 3, "nome": "Varal", "piada": "Secando." },
        { "chave": "fila", "lugar": "moldura", "preco": 4, "quadros": 2, "porSegundo": 1.5, "nome": "Fila", "piada": "Anda." },
        { "chave": "ouro", "lugar": "barra", "preco": 9, "quadros": 4, "porSegundo": 5, "ponta": 13, "alem": 4, "anda": true,
          "metal": ["FFE48A", "a8701a"], "nome": "Ouro", "piada": "Vale." },
        { "chave": "lisa", "lugar": "barra", "preco": 1, "nome": "Lisa", "piada": "Nada." } ] })");
    CHECK(loja.problemas.empty());
    REQUIRE(loja.itens.size() == 4);
    CHECK(loja.Por("varal")->quadros == 1);
    CHECK(loja.Por("varal")->porSegundo == 0.0f);
    CHECK(loja.Por("fila")->quadros == 2);
    CHECK(loja.Por("fila")->porSegundo == doctest::Approx(1.5f));
    const Cosmeticos::Barra& ouro = loja.Por("ouro")->barra;
    CHECK(ouro.ponta == 13);
    CHECK(ouro.alem == 4);
    CHECK(ouro.anda);
    CHECK(ouro.metal == std::array<unsigned, 2>{0xFFE48A, 0xA8701A});
    // Sem dizer nada, a barra e a de sempre.
    CHECK(loja.Por("lisa")->barra.ponta == 0);
    CHECK(loja.Por("lisa")->barra.metal == Cosmeticos::Barra{}.metal);

    const auto barra = [](const std::string& campos) {
        return Problemas(R"({ "chave": "x", "lugar": "barra", "preco": 3, "nome": "a", "piada": "b", )" + campos + " }").size();
    };
    // Uma animacao sem ritmo, e um ritmo sem animacao.
    CHECK(barra(R"("quadros": 2)") == 1);
    CHECK(barra(R"("porSegundo": 2)") == 1);
    CHECK(barra(R"("quadros": 9, "porSegundo": 2)") == 1);
    CHECK(barra(R"("ponta": 0)") == 1);
    CHECK(barra(R"("ponta": 4.5)") == 1);
    CHECK(barra(R"("alem": -1)") == 1);
    CHECK(barra(R"("metal": ["FFE48A"])") == 1);
    CHECK(barra(R"("metal": ["FFE48A", "dourado"])") == 1);
}

TEST_CASE("Cosmeticos: em dupla, cada lado da tela da prova e de um, e quem nao usa nada cede o seu") {
    const Catalogo loja = Loja();
    const Cosmeticos::Item *pato = loja.Por("pato"), *cone = loja.Por("cone");
    using Lados = std::array<const Cosmeticos::Item*, 2>;
    CHECK(Cosmeticos::PorLado(pato, cone) == Lados{pato, cone});
    CHECK(Cosmeticos::PorLado(pato, nullptr) == Lados{pato, pato});
    CHECK(Cosmeticos::PorLado(nullptr, cone) == Lados{cone, cone});
    CHECK(Cosmeticos::PorLado(nullptr, nullptr) == Lados{nullptr, nullptr});
}

TEST_CASE("Cosmeticos: comprar cobra uma vez so e ja poe; sem horas nada muda") {
    const Catalogo loja = Loja();
    Armario armario;
    int horas = 7;
    CHECK(Cosmeticos::Comprar(*loja.Por("coach"), horas, armario) == 0);
    CHECK(horas == 7);
    CHECK(armario.Vazio());

    CHECK(Cosmeticos::Comprar(*loja.Por("pato"), horas, armario) == 3);
    CHECK(horas == 4);
    CHECK(armario.Usando(Lugar::Cabeca) == "pato");
    CHECK(Cosmeticos::Comprar(*loja.Por("pato"), horas, armario) == 0);
    CHECK(horas == 4);

    // O preco exato paga.
    CHECK(Cosmeticos::Comprar(*loja.Por("gato"), horas, armario) == 4);
    CHECK(horas == 0);
}

TEST_CASE("Cosmeticos: um por lugar, e o que ele nao tem nao se poe") {
    const Catalogo loja = Loja();
    Armario armario;
    CHECK_FALSE(Cosmeticos::Alternar(*loja.Por("pato"), armario));
    armario.Usar(Lugar::Cabeca, "pato");
    CHECK(armario.Usando(Lugar::Cabeca).empty());

    armario.Ganhar("pato");
    armario.Ganhar("cone");
    CHECK(Cosmeticos::Alternar(*loja.Por("pato"), armario));
    CHECK(Cosmeticos::Alternar(*loja.Por("cone"), armario));
    CHECK(armario.Usando(Lugar::Cabeca) == "cone");
    CHECK(armario.Tem("pato"));
    CHECK(Cosmeticos::Alternar(*loja.Por("cone"), armario));
    CHECK(armario.Usando(Lugar::Cabeca).empty());

    // O que saiu do catalogo, ou esta no lugar errado, nao aparece.
    armario.Ganhar("sumiu");
    armario.Usar(Lugar::Mascote, "sumiu");
    armario.Usar(Lugar::Fala, "pato");
    CHECK(Cosmeticos::Usando(loja, armario).empty());
}

TEST_CASE("Cosmeticos: quem tinha o item substituido fica com o novo, sem pagar e sem perder o resto") {
    Catalogo loja = Loja();
    loja.itens[0].antes = "pombo";
    Armario a;
    a.Ganhar("pombo");
    a.Ganhar("gato");
    a.Usar(Lugar::Cabeca, "pombo");
    a.Usar(Lugar::Mascote, "gato");
    const Armario hoje = Cosmeticos::ComAsChavesDeHoje(loja, a);
    CHECK(hoje.Tudo() == std::set<std::string>{"gato", "pato"});
    CHECK(hoje.Usando(Lugar::Cabeca) == "pato");
    CHECK(hoje.Usando(Lugar::Mascote) == "gato");
    // Guardado continua guardado, e quem nao o tinha nao ganha nada.
    a.Usar(Lugar::Cabeca, "");
    CHECK(Cosmeticos::ComAsChavesDeHoje(loja, a).Usando(Lugar::Cabeca).empty());
    CHECK(Cosmeticos::ComAsChavesDeHoje(loja, {}).Vazio());
}

TEST_CASE("Cosmeticos: o numero da piada desce um a cada ano") {
    const Catalogo loja = Cosmeticos::LerCatalogo(R"({ "cosmeticos": [ { "chave": "dino", "lugar": "mascote",
        "preco": 8, "nome": "Dino", "piada": "Volta daqui a {n}.", "contagem": { "de": 20, "em": 2026 } } ] })");
    REQUIRE(loja.itens.size() == 1);
    const auto& dino = loja.itens[0];
    CHECK(Cosmeticos::PiadaEm(dino, 2026) == "Volta daqui a 20.");
    CHECK(Cosmeticos::PiadaEm(dino, 2027) == "Volta daqui a 19.");
    CHECK(Cosmeticos::PiadaEm(dino, 2045) == "Volta daqui a 1.");
    CHECK(Cosmeticos::PiadaEm(dino, 2060) == "Volta daqui a 1.");
    // O relogio do computador zerado.
    CHECK(Cosmeticos::PiadaEm(dino, 1970) == "Volta daqui a 20.");
    CHECK(Cosmeticos::PiadaEm(*Loja().Por("pato"), 2027) == "Quack.");

    CHECK(Problemas(R"({ "chave": "dino", "lugar": "mascote", "preco": 8, "nome": "Dino", "piada": "Sem numero.",
        "contagem": { "de": 20, "em": 2026 } })").size() == 1);
}

TEST_CASE("Cosmeticos: as chaves da linha de comando") {
    const Catalogo loja = Loja();
    std::vector<std::string> desconhecidos;
    const Armario a = Cosmeticos::LerChaves(loja, "pato,,gato,nada", &desconhecidos);
    CHECK(a.Usando(Lugar::Cabeca) == "pato");
    CHECK(a.Usando(Lugar::Mascote) == "gato");
    CHECK(desconhecidos == std::vector<std::string>{"nada"});
    const Armario todos = Cosmeticos::LerChaves(loja, "todos");
    CHECK(todos.Tudo().size() == loja.itens.size());
    CHECK(Cosmeticos::Usando(loja, todos).empty());
    CHECK(Cosmeticos::LerChaves(loja, "").Vazio());
}

TEST_CASE("Cosmeticos: a loja diz o estado de cada um, e o cursor da a volta") {
    const Catalogo loja = Loja();
    const Armario a = Cosmeticos::LerChaves(loja, "todos");
    Armario usando = a;
    usando.Usar(Lugar::Cabeca, "pato");
    const auto& pato = *loja.Por("pato");
    CHECK(QuadroDosCosmeticos::EstadoDe(pato, 0, usando) == Estado::EmUso);
    CHECK(QuadroDosCosmeticos::EstadoDe(pato, 0, a) == Estado::Guardado);
    CHECK(QuadroDosCosmeticos::EstadoDe(pato, 3, {}) == Estado::Compravel);
    CHECK(QuadroDosCosmeticos::EstadoDe(pato, 2, {}) == Estado::FaltamHoras);
    CHECK(QuadroDosCosmeticos::NaCelula(pato, Estado::Compravel) == "3 h");
    CHECK(QuadroDosCosmeticos::Recado(pato, Estado::FaltamHoras, 2) == "Falta 1 h.");
    CHECK(QuadroDosCosmeticos::Recado(pato, Estado::FaltamHoras, 1) == "Faltam 2 h.");

    Cursor c = QuadroDosCosmeticos::Mover(loja, {}, 0, -1);
    CHECK(c.linha == QuadroDosCosmeticos::kNoBotao);
    CHECK(QuadroDosCosmeticos::NoCursor(loja, c) == nullptr);
    // Do botao so se sai para cima ou para baixo.
    CHECK(QuadroDosCosmeticos::Mover(loja, c, 1, 0).coluna == 0);
    CHECK(QuadroDosCosmeticos::Mover(loja, c, 0, 1).linha == 0);
    c = QuadroDosCosmeticos::Mover(loja, c, 0, -1);
    CHECK(c.linha == 1);
    CHECK(QuadroDosCosmeticos::Mover(loja, c, 0, 1).linha == QuadroDosCosmeticos::kNoBotao);
    // A coluna ao lado e mais curta: para na ultima linha dela.
    c = QuadroDosCosmeticos::Mover(loja, c, 1, 0);
    CHECK(QuadroDosCosmeticos::NoCursor(loja, c) == loja.Por("gato"));
    // Para a esquerda da primeira coluna esta a ultima.
    c = QuadroDosCosmeticos::Mover(loja, {}, -1, 0);
    CHECK(c.coluna == static_cast<int>(Cosmeticos::kLugares.size()) - 1);
    CHECK(QuadroDosCosmeticos::NoCursor(loja, QuadroDosCosmeticos::Mover(loja, {}, -3, 0)) == loja.Por("coach"));
    // Uma coluna vazia nao derruba nada.
    CHECK(QuadroDosCosmeticos::NoCursor(loja, QuadroDosCosmeticos::Mover(loja, {}, 2, 1)) == nullptr);
}

TEST_CASE("Cosmeticos: a grade rola o minimo, e deixa um pedaco da linha vizinha a mostra") {
    using QuadroDosCosmeticos::Rolagem;
    // Seis linhas de 70 numa janela de 240: cabem tres e um pedaco de 30.
    const auto ate = [](const float atual, const int linha) { return Rolagem(atual, linha, 6, 70.0f, 240.0f, 30.0f); };
    for (const int linha : {QuadroDosCosmeticos::kNoBotao, 0, 1, 2}) CHECK(ate(0.0f, linha) == 0.0f);
    // A quarta inteira, e um pedaco da quinta.
    CHECK(ate(0.0f, 3) == 70.0f);
    // A ultima encosta embaixo, e o pedaco a mostra passa a ser o de cima.
    CHECK(ate(140.0f, 5) == 180.0f);
    CHECK(ate(180.0f, 3) == 180.0f);
    CHECK(ate(180.0f, 2) == 110.0f);
    CHECK(ate(180.0f, 0) == 0.0f);
    // O que cabe inteiro nao rola.
    CHECK(Rolagem(0.0f, 2, 3, 70.0f, 240.0f, 30.0f) == 0.0f);
}

TEST_CASE("Enfeites: o mascote chega perto e para, sem passar do aluno") {
    Enfeites::Mascote m;
    m.Por(Vector2(100.0f, 100.0f));
    CHECK(m.Quadro() == 0);
    const Vector2 longe(600.0f, 100.0f);
    m.Andar(0.016f, longe);
    CHECK(m.ParaADireita());
    for (int k = 0; k < 300; ++k) m.Andar(0.016f, longe);
    CHECK((longe - m.Onde()).Length() == doctest::Approx(Enfeites::Mascote::kPerto).epsilon(0.02));
    CHECK(m.Quadro() == 0);
    m.Andar(0.016f, Vector2(0.0f, 100.0f));
    CHECK_FALSE(m.ParaADireita());
    // Em cima dele, ele fica onde esta.
    const Vector2 antes = m.Onde();
    m.Andar(0.016f, antes);
    CHECK(m.Onde().x == doctest::Approx(antes.x));
}

TEST_CASE("Enfeites: o rastro sai pelo caminho andado, em roda, e some no fim da vida") {
    Cosmeticos::Rastro como;
    como.passo = 10.0f;
    como.vida = 0.5f;
    Enfeites::Rastro r(como, 3);
    r.Andar(0.016f, Vector2(0.0f, 0.0f));
    r.Andar(0.016f, Vector2(0.0f, 0.0f));
    CHECK(r.Pedacos().empty());
    // Num quadro so de 45 px, os quatro pedacos do caminho.
    r.Andar(0.016f, Vector2(45.0f, 0.0f));
    REQUIRE(r.Pedacos().size() == 4);
    CHECK(r.Pedacos()[1].onde.x == doctest::Approx(20.0f));
    CHECK(r.Pedacos()[2].quadro == 2);
    CHECK(r.Pedacos()[3].quadro == 0);
    CHECK(r.Luz(r.Pedacos()[0]) == doctest::Approx(1.0f));
    // Um salto nao risca o campo.
    r.Andar(0.016f, Vector2(500.0f, 0.0f));
    CHECK(r.Pedacos().size() == 4);
    r.Andar(0.45f, Vector2(500.0f, 0.0f));
    CHECK(r.Luz(r.Pedacos()[0]) < 0.5f);
    r.Andar(0.1f, Vector2(500.0f, 0.0f));
    CHECK(r.Pedacos().empty());

    Cosmeticos::Rastro parado;
    parado.aCada = 0.2f;
    parado.sobe = 50.0f;
    Enfeites::Rastro z(parado, 1);
    for (int k = 0; k < 30; ++k) z.Andar(0.01f, Vector2(0.0f, 0.0f));
    REQUIRE(z.Pedacos().size() == 1);
    CHECK(z.Pedacos()[0].onde.y < 0.0f);
}

TEST_CASE("Enfeites: um rastro de passo largo tambem sai, e um salto de um quadro so nao") {
    Cosmeticos::Rastro como;
    como.passo = 120.0f;
    como.vida = 5.0f;
    Enfeites::Rastro rastro(como, 1);
    for (int i = 0; i <= 50; ++i) rastro.Andar(0.016f, Vector2(5.0f * static_cast<float>(i), 0.0f));
    CHECK(rastro.Pedacos().size() == 2);
    rastro.Andar(0.016f, Vector2(900.0f, 0.0f));
    CHECK(rastro.Pedacos().size() == 2);
}

TEST_CASE("Enfeites: a bola rola a frente de quem anda, e sobe e desce com quem para") {
    using Enfeites::Bola;
    Bola bola;
    Vector2 pe(100.0f, 500.0f);
    const auto andar = [&](const float dx, const int quadros) {
        float maior = 0.0f;
        for (int i = 0; i < quadros; ++i) {
            pe.x += dx;
            bola.Andar(0.016f, pe);
            maior = std::max(maior, pe.y - Bola::kRaio - bola.Onde().y);
        }
        return maior;
    };
    std::set<int> quadros;
    for (int i = 0; i < 60; ++i) {
        CHECK(andar(4.0f, 1) == doctest::Approx(0.0f));
        quadros.insert(bola.Quadro(4));
    }
    CHECK(quadros == std::set<int>{0, 1, 2, 3});
    CHECK(bola.Onde().x - pe.x == doctest::Approx(Bola::kAFrente).epsilon(0.02));

    // Parado, a embaixadinha; e quem sai para o outro lado leva a bola junto, de volta ao chao.
    const float alto = andar(0.0f, 60);
    CHECK(alto > Bola::kAltura * 0.9f);
    CHECK(alto <= Bola::kAltura + 0.01f);
    andar(-4.0f, 60);
    CHECK(andar(-4.0f, 1) == doctest::Approx(0.0f));
    CHECK(bola.Onde().x < pe.x);
}

TEST_CASE("Enfeites: a fala fica em cima do chapeu, por mais alto que ele seja") {
    constexpr float kBalao = 28.0f;
    const float semChapeu = Enfeites::AlturaDaFala(0.0f, kBalao);
    CHECK(semChapeu > 0.0f);
    // Um que nao chega ate ela nao a empurra.
    CHECK(Enfeites::AlturaDaFala(20.0f, kBalao) == semChapeu);
    // Da tela azul as pilastras, o balao inteiro passa do chapeu, e fica perto dele.
    for (const float topo : {42.0f, 66.0f, 82.0f}) {
        CAPTURE(topo);
        const float embaixo = Enfeites::AlturaDaFala(topo, kBalao) - kBalao / 2.0f;
        CHECK(embaixo > topo);
        CHECK(embaixo < topo + 10.0f);
    }
}

TEST_CASE("Enfeites: nenhum canto do chapeu esconde um tiro, e o que passa longe dele nao conta") {
    using Enfeites::AtrasDoChapeu;
    // As pilastras: um retangulo de 64 px de largura, de 20 a 82 acima do meio do aluno.
    for (const float x : {-32.0f, 0.0f, 32.0f}) {
        for (const float y : {-82.0f, -50.0f, -20.0f}) {
            CAPTURE(x);
            CAPTURE(y);
            CHECK(AtrasDoChapeu(Vector2(x, y), 20.0f, 82.0f));
        }
    }
    CHECK_FALSE(AtrasDoChapeu(Vector2(60.0f, -50.0f), 20.0f, 82.0f));
    CHECK_FALSE(AtrasDoChapeu(Vector2(0.0f, 10.0f), 20.0f, 82.0f));
    // Bem acima de um pato, que e baixinho.
    CHECK_FALSE(AtrasDoChapeu(Vector2(0.0f, -80.0f), 22.0f, 50.0f));
}

TEST_CASE("Enfeites: o emote no fim da frase se separa do texto") {
    const auto comEmote = Enfeites::SepararOEmote("Saiu nota {caveira}");
    CHECK(comEmote.texto == "Saiu nota");
    CHECK(comEmote.emote == "caveira");
    const auto soEmote = Enfeites::SepararOEmote("{caveira}");
    CHECK(soEmote.texto.empty());
    CHECK(soEmote.emote == "caveira");
    // Sem chaves no fim, a frase fica como esta.
    for (const char* frase : {"Hoje tem prova?", "{caveira} saiu nota", ""}) {
        CAPTURE(frase);
        CHECK(Enfeites::SepararOEmote(frase).texto == frase);
        CHECK(Enfeites::SepararOEmote(frase).emote.empty());
    }
}

TEST_CASE("Enfeites: a fala passa por todas as frases antes de repetir") {
    for (int quantas = 1; quantas <= 12; ++quantas) {
        CAPTURE(quantas);
        Enfeites::Fala f(quantas, true, 5);
        CHECK(f.Frase() == -1);
        std::set<int> ditas;
        for (int k = 0; k < quantas; ++k) {
            f.FoiAcertado();
            REQUIRE(f.Frase() >= 0);
            REQUIRE(f.Frase() < quantas);
            ditas.insert(f.Frase());
        }
        CHECK(static_cast<int>(ditas.size()) == quantas);
        f.Andar(Enfeites::Fala::kDura + 0.01f);
        CHECK(f.Frase() == -1);
    }
    // A de tempos em tempos nao liga para o acerto, e a do acerto nao fala sozinha.
    Enfeites::Fala tempo(3, false, 0);
    tempo.FoiAcertado();
    CHECK(tempo.Frase() == -1);
    tempo.Andar(Enfeites::Fala::kPrimeira + 0.01f);
    CHECK(tempo.Frase() >= 0);
    Enfeites::Fala acerto(3, true, 0);
    acerto.Andar(60.0f);
    CHECK(acerto.Frase() == -1);
}
