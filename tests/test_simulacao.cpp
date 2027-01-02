//
// O jogo rodando sozinho, para medir e fotografar: a leitura da linha de comando e as contas dos pilotos.
//

#include "doctest.h"

#include <string>
#include <vector>

#include "../Source/Simulacao/Simulacao.h"
#include "../Source/Regras/Branco.h"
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

TEST_CASE("Simulacao: no semestre, o piloto gasta o Ponto Extra no aperto, ou com o bolso cheio e o que limpar") {
    // Apertado, gasta com qualquer bolso.
    CHECK(GastarPontoExtra(1, 3, kAperto, kAperto));
    CHECK_FALSE(GastarPontoExtra(1, 3, kAperto - 1, 40));
    // Cheio, a proxima se perderia: basta haver o que limpar.
    CHECK(GastarPontoExtra(3, 3, 0, kValeAPena));
    CHECK_FALSE(GastarPontoExtra(3, 3, 0, kValeAPena - 1));
    CHECK_FALSE(GastarPontoExtra(3, 6, 0, 40));
    CHECK(GastarPontoExtra(6, 6, 0, 40));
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

TEST_CASE("Simulacao: o --dia enfeita o jogo sem virar simulacao, e um dia que nao existe nao vale") {
    CHECK_FALSE(Ler({}).dia.has_value());
    const Configuracao junho = Ler({"--dia", "2027-06-23"});
    REQUIRE(junho.dia.has_value());
    CHECK(*junho.dia == DatasDoAno::Dia{2027, 6, 23});
    CHECK_FALSE(junho.Ativa());
    CHECK_FALSE(Ler({"--dia", "2027-02-30"}).dia.has_value());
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

TEST_CASE("Simulacao: --etapa le a prova do semestre, de 1 em diante") {
    std::vector<std::string> problemas;
    const Configuracao c = Ler({"--semestre", "--etapa", "3", "--aprendizados", "piloto"}, &problemas);
    CHECK(problemas.empty());
    CHECK(c.etapa == 3);
    CHECK(c.aprendizados == "piloto");
    CHECK(Ler({"--etapa", "2"}).Ativa());
    CHECK(Ler({}).etapa == 0);
    for (const char* errado : {"0", "-1", "cem", "100"}) {
        CAPTURE(errado);
        std::vector<std::string> p;
        CHECK(Ler({"--etapa", errado}, &p).etapa == 0);
        CHECK(p.size() == 1u);
    }
}

TEST_CASE("Simulacao: na dupla, os --aprendizados de cada aluno sao separados por ponto e virgula") {
    const Configuracao dois = Ler({"--semestre", "--jogadores", "2", "--aprendizados", "hlt,limit;overclock"});
    CHECK(dois.CadernoDe(0) == "hlt,limit");
    CHECK(dois.CadernoDe(1) == "overclock");
    // Uma parte so vale para os dois, e uma vazia e um caderno vazio.
    const Configuracao um = Ler({"--semestre", "--jogadores", "2", "--aprendizados", "piloto"});
    CHECK(um.CadernoDe(0) == "piloto");
    CHECK(um.CadernoDe(1) == "piloto");
    const Configuracao soODois = Ler({"--semestre", "--jogadores", "2", "--aprendizados", ";hlt"});
    CHECK(soODois.CadernoDe(0).empty());
    CHECK(soODois.CadernoDe(1) == "hlt");
    CHECK(Ler({"--semestre"}).CadernoDe(1).empty());
}

TEST_CASE("Simulacao: as --melhorias sao de cada aluno, como os --aprendizados, e as --horas, um numero") {
    std::vector<std::string> problemas;
    const Configuracao dois = Ler({"--semestre", "--jogadores", "2", "--melhorias", "todas;bolsa:1", "--horas", "40"}, &problemas);
    CHECK(problemas.empty());
    CHECK(dois.MelhoriasDe(0) == "todas");
    CHECK(dois.MelhoriasDe(1) == "bolsa:1");
    CHECK(dois.horas == 40);
    // Sem os dois, ninguem tem nada: e o que mantem as linhas de base.
    CHECK(Ler({"--semestre"}).MelhoriasDe(0).empty());
    CHECK(Ler({"--semestre"}).horas == 0);
    for (const char* errado : {"-1", "dez", "10000"}) {
        CAPTURE(errado);
        std::vector<std::string> p;
        CHECK(Ler({"--horas", errado}, &p).horas == 0);
        CHECK(p.size() == 1u);
    }
}

TEST_CASE("Simulacao: o ciclo do foco segura, solta e recomeca") {
    // Um quarto de segundo por quadro: 1 s segurado sao os quadros 0 a 3, e 0,5 s solto, o 4 e o 5.
    CHECK(NoCicloDoFoco(0, 0.25f, 1.0f, 0.5f));
    CHECK(NoCicloDoFoco(3, 0.25f, 1.0f, 0.5f));
    CHECK_FALSE(NoCicloDoFoco(4, 0.25f, 1.0f, 0.5f));
    CHECK_FALSE(NoCicloDoFoco(5, 0.25f, 1.0f, 0.5f));
    CHECK(NoCicloDoFoco(6, 0.25f, 1.0f, 0.5f));
    // Sem tempo segurado, nunca; sem passo, o relogio de 60 quadros por segundo.
    CHECK_FALSE(NoCicloDoFoco(0, 0.25f, 0.0f, 0.5f));
    CHECK(NoCicloDoFoco(59, 0.0f, 1.0f, 0.5f));
    CHECK_FALSE(NoCicloDoFoco(61, 0.0f, 1.0f, 0.5f));

    // O foco pedido na linha de comando: --em-foco sempre, --foco-em-ciclos no ciclo.
    CHECK_FALSE(Ler({}).FocoPedido());
    CHECK(Ler({"--em-foco"}).FocoPedido());
    const Configuracao c = Ler({"--foco-em-ciclos", "1,0.5", "--passo", "0.25"});
    CHECK(c.FocoPedido());
    CHECK(c.FocoDoPiloto(3));
    CHECK_FALSE(c.FocoDoPiloto(4));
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
    // Fugindo do que vem de baixo, ele passa da borda de cima da faixa; dali ele volta, e nao segue subindo
    // para tras do professor. Subindo e o que o empate manteria.
    const Faixa daMetade{0.0f, 240.0f, 1000.0f, 800.0f};
    const Rumo subindo{0, -1};
    CHECK(Desviar(500.0f, 235.0f, 6.0f, 300.0f, {}, 500.0f, 600.0f, daMetade, subindo).dy == 1);
    CHECK(Desviar(500.0f, 60.0f, 6.0f, 300.0f, {}, 500.0f, 600.0f, daMetade, subindo).dy == 1);
}

TEST_CASE("Simulacao: o piloto que desvia conta com o impulso so ate ele acabar") {
    const Faixa faixa{0.0f, 0.0f, 1000.0f, 800.0f};
    // Encostado no chao, com o alvo a direita e uma coluna de tiros caindo no meio. A 480 px/s, ele passa antes
    // do primeiro; a 300, ficaria embaixo dele.
    std::vector<Ameaca> coluna;
    for (int k = 0; k < 6; ++k) coluna.push_back(Ameaca{545.0f, 719.0f - 30.0f * static_cast<float>(k), 0.0f, 400.0f, 14.0f});
    const auto rumo = [&](const float rapidez, const Impulso& impulso) {
        return Desviar(500.0f, 795.0f, 6.0f, rapidez, coluna, 700.0f, 795.0f, faixa, Rumo{}, {}, impulso).dx;
    };
    CHECK(rumo(480.0f, {}) == 1);
    CHECK(rumo(300.0f, {}) == 0);
    // O impulso que dura mais que o olhar dele leva ate o outro lado; o que acaba no meio do caminho, nao.
    CHECK(rumo(480.0f, {1.6f, 1.0f}) == 1);
    CHECK(rumo(480.0f, {1.6f, 0.05f}) == 0);
}

TEST_CASE("Simulacao: o piloto que caca mira o contorno vermelho mais perto acima dele") {
    CHECK(Ler({"--piloto", "caca"}).piloto == Piloto::Caca);
    // Sem presa, nenhuma mira: ele segue o chefe.
    CHECK_FALSE(MiraDaCaca(500.0f, 600.0f, {}).has_value());
    // A mais perto das que estao acima.
    const auto mira = MiraDaCaca(500.0f, 600.0f, {{300.0f, 200.0f}, {560.0f, 400.0f}, {900.0f, 500.0f}});
    REQUIRE(mira.has_value());
    CHECK(*mira == 560.0f);
    // A que ja passou (abaixo dele, ou na altura dele) nao conta, nem a que esta longe demais.
    CHECK_FALSE(MiraDaCaca(500.0f, 600.0f, {{510.0f, 650.0f}, {490.0f, 600.0f}}).has_value());
    CHECK_FALSE(MiraDaCaca(500.0f, 600.0f, {{500.0f, 600.0f - kAlcanceDaCaca - 1.0f}}).has_value());
    // No empate, a primeira.
    const auto empate = MiraDaCaca(500.0f, 600.0f, {{400.0f, 500.0f}, {600.0f, 500.0f}});
    REQUIRE(empate.has_value());
    CHECK(*empate == 400.0f);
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

TEST_CASE("Simulacao: com --em-foco, os dois ficam ao alcance do fio, e com fio entre eles") {
    std::vector<std::string> problemas;
    const Configuracao c = Ler({"--em-foco"}, &problemas);
    CHECK(problemas.empty());
    CHECK(c.emFoco);
    CHECK(c.Ativa());
    CHECK_FALSE(Ler({}).emFoco);

    NaDupla d;
    d.emFoco = true;
    const Vector2 alvo(600.0f, 690.0f);
    d.eu = 0;
    CHECK(AlvoNaDupla(d, alvo, true).x == doctest::Approx(600.0f - kLadoNoFio));
    d.eu = 1;
    CHECK(AlvoNaDupla(d, alvo, true).x == doctest::Approx(600.0f + kLadoNoFio));
    // O lugar exato (o objetivo do TCC) tambem: um de cada lado dele, e nao os dois empilhados.
    CHECK(AlvoNaDupla(d, alvo, false).x == doctest::Approx(600.0f + kLadoNoFio));
    d.eu = 0;
    CHECK(AlvoNaDupla(d, alvo, false).x == doctest::Approx(600.0f - kLadoNoFio));
    // Ligados: dentro do alcance, e longe o bastante para sobrar fio entre os corpos.
    CHECK(2.0f * kLadoNoFio < Juntos::kAlcanceDoFio);
    CHECK(2.0f * kLadoNoFio > 2.0f * Juntos::kPontaDoFio);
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

TEST_CASE("Simulacao: --tutorial escolhe as partes do tutorial, e so as que existem") {
    CHECK(Ler({"--tutorial", "dupla"}).tutorial == "dupla");
    CHECK(Ler({"--tutorial", "solo"}).tutorial == "solo");
    CHECK(Ler({"--tutorial", "os-dois"}).tutorial == "os-dois");
    CHECK(Ler({"--tutorial", "dupla"}).Ativa());
    std::vector<std::string> problemas;
    CHECK(Ler({"--tutorial", "trio"}, &problemas).tutorial.empty());
    CHECK(problemas.size() == 1);
}
