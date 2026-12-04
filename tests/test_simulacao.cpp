//
// O jogo rodando sozinho, para medir e fotografar: a leitura da linha de comando e as contas dos pilotos.
//

#include "doctest.h"

#include <string>
#include <vector>

#include "../Source/Simulacao/Simulacao.h"
#include "../Source/Regras/Branco.h"
#include "../Source/Regras/Cerco.h"
#include "../Source/Regras/Juntos.h"

using namespace Simulacao;

TEST_CASE("Simulacao: sem parametros, o jogo de sempre") {
    const Configuracao c = Ler({});
    CHECK_FALSE(c.Ativa());
    CHECK(c.batalha.empty());
    CHECK(c.passo == 0.0f);
    CHECK(c.piloto == Piloto::Nenhum);
    CHECK_FALSE(c.semente.has_value());
    // Os do gabinete e do experimento nao sao daqui, e nao ligam nada.
    CHECK_FALSE(Ler({"--arcade", "--ociosidade", "30", "--condicao", "sem-brilho"}).Ativa());
}

TEST_CASE("Simulacao: o enfeite de dezembro se liga e desliga, sem virar simulacao") {
    CHECK_FALSE(Ler({}).natal.has_value());
    const Configuracao liga = Ler({"--natal"});
    REQUIRE(liga.natal.has_value());
    CHECK(*liga.natal);
    CHECK_FALSE(liga.Ativa());
    const Configuracao desliga = Ler({"--sem-natal"});
    REQUIRE(desliga.natal.has_value());
    CHECK_FALSE(*desliga.natal);
}

TEST_CASE("Simulacao: a linha da medicao se le inteira") {
    std::vector<std::string> problemas;
    const Configuracao c = Ler({"--batalha", "10", "--jogadores", "2", "--orientador", "INF213", "--dificil",
                                "--semente", "73", "--variacao", "5", "--passo", "0.016", "--piloto", "segue",
                                "--atira", "--poder", "--relatorio", "--sair-no-fim", "--estado", "StateTwo"},
                               &problemas);
    CHECK(problemas.empty());
    CHECK(c.Ativa());
    CHECK(c.batalha == "10");
    CHECK(c.jogadores == 2);
    CHECK(c.orientador == "INF213");
    CHECK(c.candidatos.empty());
    CHECK(Ler({"--batalha", "10", "--candidatos", "INF110,INF310"}).candidatos == "INF110,INF310");
    CHECK(c.dificil);
    CHECK(c.estado == "StateTwo");
    REQUIRE(c.semente.has_value());
    CHECK(*c.semente == 73u);
    REQUIRE(c.variacao.has_value());
    CHECK(*c.variacao == 5u);
    // O passo e lido como o arnes antigo lia: o mesmo float, bit a bit.
    CHECK(c.passo == static_cast<float>(0.016));
    CHECK(c.piloto == Piloto::Segue);
    CHECK(c.atira);
    CHECK(c.poder);
    CHECK(c.relatorio);
    CHECK(c.sairNoFim);
}

TEST_CASE("Simulacao: o roteiro, as fotos, a janela e o fim forcado") {
    std::vector<std::string> problemas;
    const Configuracao c = Ler({"--teclas", "Space@100,8@200,Return@290", "--fotos", "380,470", "--fotos-em", "/tmp/x",
                                "--janela", "1920x1080", "--fim-em", "600", "--fim-aprovado", "--fim-nota", "74.5",
                                "--pausa-em", "300", "--foco-em", "310", "--imortal", "--piloto", "vaivem"},
                               &problemas);
    CHECK(problemas.empty());
    REQUIRE(c.teclas.size() == 3u);
    CHECK(c.teclas[0].nome == "Space");
    CHECK(c.teclas[0].quadro == 100);
    CHECK(c.teclas[1].nome == "8");
    CHECK(c.teclas[2].nome == "Return");
    CHECK(c.fotos == std::vector<int>{380, 470});
    CHECK(c.pastaDasFotos == "/tmp/x");
    CHECK(c.larguraDaJanela == 1920);
    CHECK(c.alturaDaJanela == 1080);
    CHECK(c.fimNoQuadro == 600);
    CHECK(c.fimAprovado);
    REQUIRE(c.fimComNota.has_value());
    CHECK(*c.fimComNota == doctest::Approx(74.5f));
    CHECK(c.pausaNoQuadro == 300);
    CHECK(c.focoNoQuadro == 310);
    CHECK(c.imortal);
    CHECK(c.piloto == Piloto::VaiVem);
}

TEST_CASE("Simulacao: o que nao se le e dito, e ignorado") {
    std::vector<std::string> problemas;
    const Configuracao c = Ler({"--jogadores", "3", "--passo", "rapido", "--piloto", "voador", "--janela", "grande",
                                "--teclas", "Space,B@x", "--semente"},
                               &problemas);
    CHECK(problemas.size() == 7u);
    CHECK(c.jogadores == 1);
    CHECK(c.passo == 0.0f);
    CHECK(c.piloto == Piloto::Nenhum);
    CHECK(c.larguraDaJanela == 0);
    CHECK(c.teclas.empty());
    CHECK_FALSE(c.semente.has_value());
}

TEST_CASE("Simulacao: cada tecla do roteiro fica apertada tres quadros") {
    const Tecla t{"Space", 100};
    CHECK_FALSE(Apertada(t, 99));
    CHECK(Apertada(t, 100));
    CHECK(Apertada(t, 100 + kQuadrosDeTecla - 1));
    CHECK_FALSE(Apertada(t, 100 + kQuadrosDeTecla));
}

TEST_CASE("Simulacao: o piloto anda para o alvo e para perto dele; o vai e vem vira nas bordas") {
    CHECK(Direcao(100.0f, 300.0f) == 1);
    CHECK(Direcao(300.0f, 100.0f) == -1);
    CHECK(Direcao(100.0f, 101.5f) == 0);    // chegou: a menos de 2 px
    CHECK(Direcao(100.0f, 98.5f) == 0);

    CHECK(SentidoDoVaiVem(600.0f, 1.0f) == 1.0f);
    CHECK(SentidoDoVaiVem(600.0f, -1.0f) == -1.0f);
    CHECK(SentidoDoVaiVem(kVaiVemDireita + 1.0f, 1.0f) == -1.0f);
    CHECK(SentidoDoVaiVem(kVaiVemEsquerda - 1.0f, -1.0f) == 1.0f);
}

TEST_CASE("Simulacao: o piloto que desvia sai da frente do tiro, e sem tiro vai ao alvo") {
    CHECK(Ler({"--piloto", "esquiva"}).piloto == Piloto::Esquiva);
    CHECK(Ler({"--piloto", "colado"}).piloto == Piloto::Colado);
    CHECK(Ler({"--piloto", "colado-perto"}).piloto == Piloto::ColadoPerto);
    const Faixa faixa{0.0f, 0.0f, 1000.0f, 800.0f};
    // Sem tiro nenhum, anda para o alvo (a direita) - e, em cima dele, fica.
    const Rumo livre = Desviar(500.0f, 600.0f, 6.0f, 300.0f, {}, 800.0f, 600.0f, faixa, Rumo{});
    CHECK(livre.dx == 1);
    CHECK(livre.dy == 0);
    const Rumo chegou = Desviar(800.0f, 600.0f, 6.0f, 300.0f, {}, 800.0f, 600.0f, faixa, Rumo{});
    CHECK(chegou.dx == 0);
    CHECK(chegou.dy == 0);
    // Um tiro caindo bem em cima dele: nao fica, e nao vai ao encontro dele - sai de lado, ou corre
    // na frente (ele e mais rapido que o tiro).
    const std::vector<Ameaca> chuva = {Ameaca{500.0f, 540.0f, 0.0f, 260.0f, 8.0f}};
    const Rumo fuga = Desviar(500.0f, 600.0f, 6.0f, 300.0f, chuva, 500.0f, 600.0f, faixa, Rumo{});
    CHECK((fuga.dx != 0 || fuga.dy > 0));
    // Com o chao logo abaixo, nao da para correr na frente: sai de lado.
    const Rumo noChao = Desviar(500.0f, 795.0f, 6.0f, 300.0f, {Ameaca{500.0f, 735.0f, 0.0f, 260.0f, 8.0f}}, 500.0f,
                                795.0f, faixa, Rumo{});
    CHECK(noChao.dx != 0);
    // O tiro longe, andando para longe, nao assusta.
    const std::vector<Ameaca> longe = {Ameaca{500.0f, 300.0f, 0.0f, -260.0f, 8.0f}};
    const Rumo calmo = Desviar(500.0f, 600.0f, 6.0f, 300.0f, longe, 500.0f, 600.0f, faixa, Rumo{});
    CHECK(calmo.dx == 0);
    CHECK(calmo.dy == 0);
    // Encostado na parede da direita, nao foge para ela.
    const std::vector<Ameaca> deLado = {Ameaca{960.0f, 540.0f, 0.0f, 260.0f, 8.0f}};
    CHECK(Desviar(990.0f, 600.0f, 6.0f, 300.0f, deLado, 990.0f, 600.0f, faixa, Rumo{}).dx <= 0);
}

TEST_CASE("Simulacao: no jogo de plataforma, o piloto que desvia pula o que vem rente ao chao, e fica para o que vem alto") {
    using Plataforma::Lado;
    // O chao de sempre: o centro do aluno para em y = 682, e anda de x = 64 a 1136.
    const Simulacao::Chao chao{682.0f, 64.0f, 1136.0f};
    const Vector2 p(600.0f, 682.0f);
    // Nada vindo: anda para o alvo, sem pular.
    const Salto livre = Saltar(p, 0.0f, true, Lado::Baixo, chao, 6.4f, 300.0f, {}, 900.0f, Salto{});
    CHECK(livre.anda == 1);
    CHECK_FALSE(livre.pula);
    // Em cima do alvo, fica.
    const Salto chegou = Saltar(p, 0.0f, true, Lado::Baixo, chao, 6.4f, 300.0f, {}, 600.0f, Salto{});
    CHECK(chegou.anda == 0);
    CHECK_FALSE(chegou.pula);
    // Uma pilha de duas caixas vindo da direita, rente ao chao: pula.
    const std::vector<Ameaca> pilha = {Ameaca{700.0f, 700.0f, -340.0f, 0.0f, 14.0f}, Ameaca{700.0f, 672.0f, -340.0f, 0.0f, 14.0f}};
    CHECK(Saltar(p, 0.0f, true, Lado::Baixo, chao, 6.4f, 300.0f, pilha, 600.0f, Salto{}).pula);
    // Uma lanca alta, na altura de quem pula: nao pula.
    const std::vector<Ameaca> alta = {Ameaca{760.0f, 630.0f, -540.0f, 0.0f, 14.0f}};
    CHECK_FALSE(Saltar(p, 0.0f, true, Lado::Baixo, chao, 6.4f, 300.0f, alta, 600.0f, Salto{}).pula);
    // Na parede esquerda: a lanca de baixo desce rente a parede, e ele pula - para a direita.
    const Simulacao::Chao parede{-64.0f, 64.0f, 682.0f};
    const Vector2 naParede(64.0f, 400.0f);
    const std::vector<Ameaca> rente = {Ameaca{60.0f, 300.0f, 0.0f, 540.0f, 14.0f}};
    CHECK(Saltar(naParede, 0.0f, true, Lado::Esquerda, parede, 6.4f, 300.0f, rente, 400.0f, Salto{}).pula);
}

// ---- O piloto parceiro ----

namespace {
    /// Um cerco valendo em volta de 'centro', ja passado o aviso.
    Cerco::Estado CercoValendo(const Vector2 centro) {
        Cerco::Estado e;
        e.Comecar(centro, Cerco::kTempo);
        for (int q = 0; q < 40; ++q) e.Avancar(0.016f, centro);
        return e;
    }
}

TEST_CASE("Simulacao: na dupla, cada piloto fica do seu lado do professor, nem turma nem perto demais") {
    NaDupla d;
    d.onde = Vector2(600.0f, 690.0f);
    d.parceiro = Vector2(700.0f, 690.0f);
    const Vector2 alvo(600.0f, 690.0f);
    d.eu = 0;
    CHECK(AlvoNaDupla(d, alvo, true).x == doctest::Approx(600.0f - kLadoNaDupla));
    d.eu = 1;
    CHECK(AlvoNaDupla(d, alvo, true).x == doctest::Approx(600.0f + kLadoNaDupla));
    CHECK(AlvoNaDupla(d, alvo, true).y == doctest::Approx(690.0f));
    // O objetivo do TCC e um lugar exato: nao se desvia.
    CHECK(AlvoNaDupla(d, alvo, false).x == doctest::Approx(600.0f));
    // Os dois do seu lado ficam fora da turma e fora do alcance da explicacao.
    CHECK(2.0f * kLadoNaDupla > Juntos::kAlcanceDaTurma);
    CHECK(2.0f * kLadoNaDupla > Branco::kAlcance);
}

TEST_CASE("Simulacao: o piloto vai ate o colega de branco, e de branco vai ate o colega") {
    NaDupla d;
    d.onde = Vector2(400.0f, 690.0f);
    d.parceiro = Vector2(800.0f, 650.0f);
    d.parceiroDeBranco = true;
    CHECK(AlvoNaDupla(d, Vector2(600.0f, 690.0f), true).x == doctest::Approx(800.0f));
    CHECK(AlvoNaDupla(d, Vector2(600.0f, 690.0f), true).y == doctest::Approx(650.0f));
    d.parceiroDeBranco = false;
    d.deBranco = true;
    CHECK(AlvoNaDupla(d, Vector2(600.0f, 690.0f), true).x == doctest::Approx(800.0f));
}

TEST_CASE("Simulacao: na prova oral do colega, o piloto fica embaixo de uma peca e pergunta") {
    const Vector2 centro(600.0f, 617.0f);
    const Cerco::Estado cerco = CercoValendo(centro);
    NaDupla d;
    d.eu = 1;
    d.onde = Vector2(760.0f, 690.0f);
    d.parceiro = Vector2(600.0f, 690.0f);
    d.cerco = &cerco;
    const Vector2 alvo(600.0f, 690.0f);
    const Vector2 quer = AlvoNaDupla(d, alvo, true);
    // Fica na casa, em y, e vai para o x de uma peca que esta acima dela.
    CHECK(quer.y == doctest::Approx(690.0f));
    bool achou = false;
    for (int i = 0; i < Cerco::kPecas; ++i) {
        if (std::fabs(cerco.Peca(i).x - quer.x) < 0.01f) {
            achou = true;
            CHECK(cerco.Peca(i).y < 690.0f - 10.0f);
        }
    }
    CHECK(achou);
    // Mais perto dele que do outro lado da roda.
    CHECK(quer.x > centro.x);
    // A prova oral vem antes de ir ate o colega de branco.
    d.parceiroDeBranco = true;
    CHECK(AlvoNaDupla(d, alvo, true).y == doctest::Approx(690.0f));
}

TEST_CASE("Simulacao: na prova oral dele, o piloto espera a brecha, alinha com ela e sai") {
    const Vector2 centro(600.0f, 617.0f);
    Cerco::Estado cerco = CercoValendo(centro);
    NaDupla d;
    d.eu = 0;
    d.onde = Vector2(600.0f, 690.0f);
    d.parceiro = Vector2(760.0f, 690.0f);
    d.cerco = &cerco;
    d.visado = true;
    // Sem brecha: espera onde esta.
    CHECK(AlvoNaDupla(d, Vector2(600.0f, 690.0f), true).x == doctest::Approx(600.0f));
    // A peca 1 quebrou (a direita, um pouco abaixo do meio): primeiro alinha por dentro...
    CHECK(cerco.Quebrar(1));
    const Vector2 alinha = AlvoNaDupla(d, Vector2(600.0f, 690.0f), true);
    CHECK((alinha - centro).Length() < cerco.Raio());
    CHECK(cerco.NaBrecha(alinha));
    // ...e, alinhado, sai por ela.
    d.onde = alinha;
    const Vector2 sai = AlvoNaDupla(d, Vector2(600.0f, 690.0f), true);
    CHECK((sai - centro).Length() > cerco.Raio() + Cerco::kRaioDaPeca);
    // De branco tambem: sair da prova oral vem primeiro.
    d.deBranco = true;
    CHECK((AlvoNaDupla(d, Vector2(600.0f, 690.0f), true) - centro).Length() > cerco.Raio());
}

TEST_CASE("Simulacao: --tutorial escolhe as partes do tutorial, e so as que existem") {
    CHECK(Ler({"--tutorial", "dupla"}).tutorial == "dupla");
    CHECK(Ler({"--tutorial", "solo"}).tutorial == "solo");
    CHECK(Ler({"--tutorial", "os-dois"}).tutorial == "os-dois");
    CHECK(Ler({"--tutorial", "dupla"}).Ativa());
    std::vector<std::string> problemas;
    CHECK(Ler({"--tutorial", "trio"}, &problemas).tutorial.empty());
    CHECK(problemas.size() == 1);
}
