// O catalogo de pecas da personagem, e o que ele faz com uma aparencia. Testes puros: montam um
// catalogo pequeno em memoria.

#include "doctest.h"

#include <set>
#include <string>

#include "../Source/Personagem/Personagens.h"
#include "Ajudantes.h"

using namespace Personagens;

namespace {

    /// Um catalogo minimo, com duas categorias e uma camada fixa no meio delas.
    std::string CatalogoBasico() {
        return R"({
          "fixas": [ { "arte": "fixa/olho", "ordem": 20 } ],
          "categorias": [
            {
              "id": "pele", "nome": "Pele", "ordem": 10,
              "pecas": [ { "id": "corpo", "nome": "Corpo", "arte": "arte/corpo" } ],
              "cores": [ { "id": "claro", "nome": "Claro", "rgb": "ffcc99" },
                         { "id": "escuro", "nome": "Escuro", "rgb": "553322" } ]
            },
            {
              "id": "cabelo", "nome": "Cabelo", "ordem": 30,
              "pecas": [ { "id": "curto", "nome": "Curto", "arte": "arte/curto" },
                         { "id": "longo", "nome": "Longo", "arte": "arte/longo" } ],
              "cores": [ { "id": "preto", "nome": "Preto", "rgb": "222222" },
                         { "id": "loiro", "nome": "Loiro", "rgb": "ddbb66" } ]
            }
          ]
        })";
    }

    bool Menciona(const std::vector<std::string>& problemas, const std::string& trecho) {
        for (const auto& p : problemas) {
            if (p.find(trecho) != std::string::npos) return true;
        }
        return false;
    }
}

// ---- Basico ----

TEST_CASE("Personagens: um catalogo valido entra inteiro") {

    const Catalogo c = LerCatalogo(CatalogoBasico());

    CHECK(c.problemas.empty());
    REQUIRE(c.categorias.size() == 2);
    CHECK(c.Por("pele") != nullptr);
    CHECK(c.Por("cabelo") != nullptr);
    CHECK(c.Por("barba") == nullptr);
    REQUIRE(c.fixas.size() == 1);
    CHECK(c.fixas[0].arte == "fixa/olho");
}

TEST_CASE("Personagens: a aparencia sorteada do jogar agora e valida, e a semente a repete") {
    const Catalogo c = LerCatalogo(CatalogoBasico());
    std::set<std::string> cabelos, cores;
    for (std::uint32_t semente = 0; semente < 64; ++semente) {
        const Aparencia a = c.Aleatoria(semente);
        for (const Categoria& cat : c.categorias) {
            const Escolha* e = a.Por(cat.id);
            REQUIRE(e != nullptr);
            CHECK(cat.PecaPor(e->peca) != nullptr);
            CHECK(cat.CorPor(e->cor) != nullptr);
        }
        cabelos.insert(a.Por("cabelo")->peca);
        cores.insert(a.Por("cabelo")->cor);
        // A mesma semente, a mesma aparencia.
        CHECK(ChaveDaAparencia(c.Aleatoria(semente)) == ChaveDaAparencia(a));
    }
    // E o sorteio passa por todas as opcoes.
    CHECK(cabelos.size() == 2u);
    CHECK(cores.size() == 2u);
}

TEST_CASE("Personagens: a aparencia padrao e a primeira peca e a primeira cor") {

    const Catalogo c = LerCatalogo(CatalogoBasico());
    const Aparencia a = Ajudantes::Padrao(c);

    REQUIRE(a.Por("pele") != nullptr);
    CHECK(a.Por("pele")->peca == "corpo");
    CHECK(a.Por("pele")->cor == "claro");

    REQUIRE(a.Por("cabelo") != nullptr);
    CHECK(a.Por("cabelo")->peca == "curto");
    CHECK(a.Por("cabelo")->cor == "preto");
}

namespace {
    /// O basico, com o cabelo dizendo o padrao dele: a segunda peca e a segunda cor.
    std::string CatalogoComPadrao(const std::string& padrao) {
        std::string s = CatalogoBasico();
        const std::string ancora = R"("id": "cabelo", "nome": "Cabelo", "ordem": 30,)";
        s.insert(s.find(ancora) + ancora.size(), " \"padrao\": " + padrao + ",");
        return s;
    }
}

TEST_CASE("Personagens: o \"padrao\" da categoria vale no lugar da primeira da lista") {

    // As cores vao na tela em ordem de tom; o padrao e quem nao escolheu continuam os de antes.
    const Catalogo c = LerCatalogo(CatalogoComPadrao(R"({ "peca": "longo", "cor": "loiro" })"));
    CHECK(c.problemas.empty());

    const Aparencia a = Ajudantes::Padrao(c);
    CHECK(a.Por("cabelo")->peca == "longo");
    CHECK(a.Por("cabelo")->cor == "loiro");
    // A categoria sem padrao continua na primeira.
    CHECK(a.Por("pele")->cor == "claro");

    // E o que caiu de um save cai no padrao, e nao na primeira.
    Aparencia pedida;
    pedida.Definir("cabelo", Escolha{"moicano", "verde"});
    const Aparencia r = c.Resolver(pedida);
    CHECK(r.Por("cabelo")->peca == "longo");
    CHECK(r.Por("cabelo")->cor == "loiro");
}

TEST_CASE("Personagens: um \"padrao\" pela metade so troca a metade que diz") {
    const Catalogo c = LerCatalogo(CatalogoComPadrao(R"({ "cor": "loiro" })"));
    CHECK(c.problemas.empty());
    const Aparencia a = Ajudantes::Padrao(c);
    CHECK(a.Por("cabelo")->peca == "curto");
    CHECK(a.Por("cabelo")->cor == "loiro");
}

TEST_CASE("Personagens: um \"padrao\" que nao existe e dito, e cai na primeira") {
    const Catalogo c = LerCatalogo(CatalogoComPadrao(R"({ "peca": "moicano", "cor": "verde" })"));
    CHECK(Menciona(c.problemas, "moicano"));
    CHECK(Menciona(c.problemas, "verde"));
    // A categoria nao e descartada por isso.
    REQUIRE(c.Por("cabelo") != nullptr);
    const Aparencia a = Ajudantes::Padrao(c);
    CHECK(a.Por("cabelo")->peca == "curto");
    CHECK(a.Por("cabelo")->cor == "preto");
}

// ---- Cores ----

TEST_CASE("Personagens: cor hexadecimal com e sem cerquilha") {

    unsigned char r = 0, g = 0, b = 0;

    REQUIRE(LerCorHex("ff8000", r, g, b));
    CHECK(r == 255); CHECK(g == 128); CHECK(b == 0);

    // Com "#" tambem vale: quem edita o arquivo a mao escreve das duas formas.
    REQUIRE(LerCorHex("#00FF10", r, g, b));
    CHECK(r == 0); CHECK(g == 255); CHECK(b == 16);

    CHECK_FALSE(LerCorHex("ff80", r, g, b));        // curto demais
    CHECK_FALSE(LerCorHex("ff80000", r, g, b));     // comprido demais
    CHECK_FALSE(LerCorHex("gg0000", r, g, b));      // nao e hexadecimal
    CHECK_FALSE(LerCorHex("", r, g, b));
}

TEST_CASE("Personagens: cor com rgb invalido e descartada, e as outras ficam") {

    const Catalogo c = LerCatalogo(R"({
      "categorias": [ {
        "id": "cabelo", "ordem": 1,
        "pecas": [ { "id": "curto", "arte": "a" } ],
        "cores": [ { "id": "bom", "rgb": "112233" },
                   { "id": "ruim", "rgb": "naoehex" },
                   { "id": "outro", "rgb": "445566" } ]
      } ]
    })");

    REQUIRE(c.categorias.size() == 1);
    CHECK(c.categorias[0].cores.size() == 2);
    CHECK(c.categorias[0].CorPor("ruim") == nullptr);
    CHECK(Menciona(c.problemas, "rgb"));
}

// ---- Descartes ----

TEST_CASE("Personagens: categoria sem peca ou sem cor e descartada inteira") {

    // Nao daria para escolher nada nela, e na tela seria uma linha que nao
    // responde a nada.
    const Catalogo c = LerCatalogo(R"({
      "categorias": [
        { "id": "semcor", "ordem": 1,
          "pecas": [ { "id": "x", "arte": "a" } ], "cores": [] },
        { "id": "sempeca", "ordem": 2,
          "pecas": [], "cores": [ { "id": "y", "rgb": "112233" } ] },
        { "id": "boa", "ordem": 3,
          "pecas": [ { "id": "z", "arte": "a" } ],
          "cores": [ { "id": "w", "rgb": "112233" } ] }
      ]
    })");

    REQUIRE(c.categorias.size() == 1);
    CHECK(c.categorias[0].id == "boa");
}

TEST_CASE("Personagens: peca sem arte e descartada") {

    const Catalogo c = LerCatalogo(R"({
      "categorias": [ {
        "id": "cabelo", "ordem": 1,
        "pecas": [ { "id": "bom", "arte": "a" }, { "id": "mudo" } ],
        "cores": [ { "id": "c", "rgb": "112233" } ]
      } ]
    })");

    REQUIRE(c.categorias.size() == 1);
    CHECK(c.categorias[0].pecas.size() == 1);
    CHECK(Menciona(c.problemas, "arte"));
}

TEST_CASE("Personagens: id repetido fica com o primeiro") {

    const Catalogo c = LerCatalogo(R"({
      "categorias": [ {
        "id": "cabelo", "ordem": 1,
        "pecas": [ { "id": "curto", "arte": "primeiro" },
                   { "id": "curto", "arte": "segundo" } ],
        "cores": [ { "id": "c", "rgb": "112233" } ]
      } ]
    })");

    REQUIRE(c.categorias.size() == 1);
    REQUIRE(c.categorias[0].pecas.size() == 1);
    CHECK(c.categorias[0].pecas[0].arte == "primeiro");
    CHECK(Menciona(c.problemas, "duas vezes"));
}

TEST_CASE("Personagens: ordem de desenho repetida e relatada") {

    // Nao descarta - so avisa.
    const Catalogo c = LerCatalogo(R"({
      "fixas": [ { "arte": "f", "ordem": 10 } ],
      "categorias": [
        { "id": "a", "ordem": 10, "pecas": [ { "id": "p", "arte": "x" } ],
          "cores": [ { "id": "c", "rgb": "112233" } ] },
        { "id": "b", "ordem": 20, "pecas": [ { "id": "p", "arte": "y" } ],
          "cores": [ { "id": "c", "rgb": "112233" } ] }
      ]
    })");

    CHECK(c.categorias.size() == 2);
    CHECK(Menciona(c.problemas, "mesma ordem"));
}

// ---- A formatura ----

namespace {
    /// O catalogo basico com o capelo de quem passou em "TCC", por cima de tudo.
    std::string CatalogoComFormatura(const std::string& formatura) {
        std::string texto = CatalogoBasico();
        texto.insert(texto.find('{') + 1, "\"formatura\": " + formatura + ",");
        return texto;
    }
}

TEST_CASE("Personagens: a formatura entra com a materia, a arte e a ordem") {

    const Catalogo c = LerCatalogo(CatalogoComFormatura(
        R"({ "materia": "TCC", "arte": "arte/capelo", "ordem": 70 })"));

    CHECK(c.problemas.empty());
    REQUIRE(c.formatura.Existe());
    CHECK(c.formatura.materia == "TCC");
    CHECK(c.formatura.arte == "arte/capelo");
    CHECK(c.formatura.ordem == 70);
}

TEST_CASE("Personagens: formatura sem materia ou sem arte e ignorada, com aviso") {

    for (const char* formatura : {R"({ "arte": "arte/capelo", "ordem": 70 })",
                                  R"({ "materia": "TCC", "ordem": 70 })",
                                  R"("TCC")"}) {
        CAPTURE(formatura);
        const Catalogo c = LerCatalogo(CatalogoComFormatura(formatura));
        CHECK_FALSE(c.formatura.Existe());
        CHECK(Menciona(c.problemas, "formatura"));
        // O resto do catalogo entra.
        CHECK(c.categorias.size() == 2);
    }
}

TEST_CASE("Personagens: sem formatura no arquivo, ninguem ganha camada a mais") {

    const Catalogo c = LerCatalogo(CatalogoBasico());
    CHECK_FALSE(c.formatura.Existe());
    CHECK(c.Camadas(Ajudantes::Padrao(c), true).size() == c.Camadas(Ajudantes::Padrao(c)).size());
}

TEST_CASE("Personagens: quem se formou ganha o capelo por cima de tudo, sem tinta") {

    const Catalogo c = LerCatalogo(CatalogoComFormatura(
        R"({ "materia": "TCC", "arte": "arte/capelo", "ordem": 70 })"));

    const Aparencia a = Ajudantes::Padrao(c);
    const std::vector<Camada> sem = c.Camadas(a);
    const std::vector<Camada> com = c.Camadas(a, true);

    REQUIRE(sem.size() == 3);
    REQUIRE(com.size() == 4);
    // As de antes, iguais e na mesma ordem; o capelo por ultimo.
    for (size_t i = 0; i < sem.size(); ++i) CHECK(com[i].arte == sem[i].arte);
    CHECK(com[3].arte == "arte/capelo");
    CHECK(com[3].ordem == 70);
    CHECK_FALSE(com[3].tingida);
}

TEST_CASE("Personagens: o capelo na ordem de outra camada e relatado") {

    // O cabelo do catalogo basico e o 30.
    const Catalogo c = LerCatalogo(CatalogoComFormatura(
        R"({ "materia": "TCC", "arte": "arte/capelo", "ordem": 30 })"));

    CHECK(c.formatura.Existe());
    CHECK(Menciona(c.problemas, "mesma ordem"));
}

// ---- Resolver ----

TEST_CASE("Personagens: uma aparencia valida passa intacta por Resolver") {

    const Catalogo c = LerCatalogo(CatalogoBasico());

    Aparencia pedida;
    pedida.Definir("pele", Escolha{"corpo", "escuro"});
    pedida.Definir("cabelo", Escolha{"longo", "loiro"});

    std::vector<std::string> trocas;
    const Aparencia r = c.Resolver(pedida, &trocas);

    CHECK(trocas.empty());
    CHECK(r.Por("pele")->cor == "escuro");
    CHECK(r.Por("cabelo")->peca == "longo");
    CHECK(r.Por("cabelo")->cor == "loiro");
}

TEST_CASE("Personagens: peca que sumiu cai no padrao SEM levar a cor junto") {

    // Se o tipo de cabelo sai do catalogo, a cor que o aluno escolheu continua valendo.
    const Catalogo c = LerCatalogo(CatalogoBasico());

    Aparencia pedida;
    pedida.Definir("pele", Escolha{"corpo", "escuro"});
    pedida.Definir("cabelo", Escolha{"moicano", "loiro"});   // "moicano" nao existe

    std::vector<std::string> trocas;
    const Aparencia r = c.Resolver(pedida, &trocas);

    CHECK(r.Por("cabelo")->peca == "curto");    // caiu no padrao
    CHECK(r.Por("cabelo")->cor == "loiro");     // mas a cor ficou
    CHECK(r.Por("pele")->cor == "escuro");      // e a outra camada nem foi tocada
    CHECK(Menciona(trocas, "moicano"));
}

TEST_CASE("Personagens: cor que sumiu cai no padrao SEM levar a peca junto") {

    const Catalogo c = LerCatalogo(CatalogoBasico());

    Aparencia pedida;
    pedida.Definir("cabelo", Escolha{"longo", "verde"});   // "verde" nao existe

    std::vector<std::string> trocas;
    const Aparencia r = c.Resolver(pedida, &trocas);

    CHECK(r.Por("cabelo")->peca == "longo");    // a peca ficou
    CHECK(r.Por("cabelo")->cor == "preto");     // so a cor caiu
    CHECK(Menciona(trocas, "verde"));
}

TEST_CASE("Personagens: categoria ausente na aparencia cai no padrao, calada") {

    // Nao ha nada de errado nisso, entao nao vira problema relatado.
    const Catalogo c = LerCatalogo(CatalogoBasico());

    Aparencia pedida;
    pedida.Definir("cabelo", Escolha{"longo", "loiro"});   // nao fala de pele

    std::vector<std::string> trocas;
    const Aparencia r = c.Resolver(pedida, &trocas);

    REQUIRE(r.Por("pele") != nullptr);
    CHECK(r.Por("pele")->peca == "corpo");
    CHECK(r.Por("pele")->cor == "claro");
    CHECK(trocas.empty());
}

TEST_CASE("Personagens: escolha de categoria que nao existe mais e descartada") {

    const Catalogo c = LerCatalogo(CatalogoBasico());

    Aparencia pedida = Ajudantes::Padrao(c);
    pedida.Definir("chapeu", Escolha{"cartola", "preto"});

    std::vector<std::string> trocas;
    const Aparencia r = c.Resolver(pedida, &trocas);

    CHECK(r.Por("chapeu") == nullptr);
    CHECK(r.escolhas.size() == 2);
    CHECK(Menciona(trocas, "chapeu"));
}

TEST_CASE("Personagens: Resolver de uma aparencia vazia da a padrao") {

    const Catalogo c = LerCatalogo(CatalogoBasico());

    const Aparencia r = c.Resolver(Aparencia{});
    const Aparencia padrao = Ajudantes::Padrao(c);

    REQUIRE(r.escolhas.size() == padrao.escolhas.size());
    for (const auto& par : padrao.escolhas) {
        REQUIRE(r.Por(par.first) != nullptr);
        CHECK(r.Por(par.first)->peca == par.second.peca);
        CHECK(r.Por(par.first)->cor == par.second.cor);
    }
}

// ---- Camadas ----

TEST_CASE("Personagens: as camadas saem em ordem de desenho, com as fixas no meio") {

    const Catalogo c = LerCatalogo(CatalogoBasico());

    Aparencia a;
    a.Definir("pele", Escolha{"corpo", "escuro"});
    a.Definir("cabelo", Escolha{"longo", "loiro"});

    const std::vector<Camada> camadas = c.Camadas(a);

    REQUIRE(camadas.size() == 3);

    // Pele (10), olho fixo (20), cabelo (30)
    CHECK(camadas[0].arte == "arte/corpo");
    CHECK(camadas[1].arte == "fixa/olho");
    CHECK(camadas[2].arte == "arte/longo");

    for (size_t i = 1; i < camadas.size(); ++i) {
        CHECK(camadas[i - 1].ordem <= camadas[i].ordem);
    }
}

TEST_CASE("Personagens: a camada fixa nao e tingida, e as outras sao") {

    const Catalogo c = LerCatalogo(CatalogoBasico());
    const std::vector<Camada> camadas = c.Camadas(Ajudantes::Padrao(c));

    REQUIRE(camadas.size() == 3);
    CHECK(camadas[0].tingida);
    CHECK_FALSE(camadas[1].tingida);
    CHECK(camadas[2].tingida);
}

TEST_CASE("Personagens: a cor da camada e a cor escolhida") {

    const Catalogo c = LerCatalogo(CatalogoBasico());

    Aparencia a;
    a.Definir("pele", Escolha{"corpo", "escuro"});    // 553322
    const std::vector<Camada> camadas = c.Camadas(a);

    REQUIRE(!camadas.empty());
    CHECK(camadas[0].r == 0x55);
    CHECK(camadas[0].g == 0x33);
    CHECK(camadas[0].b == 0x22);
}

TEST_CASE("Personagens: a cor de faixas muda na diagonal e recomeca em cada quadro") {

    const Catalogo c = LerCatalogo(R"({ "categorias": [ {
        "id": "cabelo", "nome": "Cabelo", "ordem": 10,
        "pecas": [ { "id": "curto", "nome": "Curto", "arte": "arte/curto" } ],
        "cores": [ { "id": "preto", "nome": "Preto", "rgb": "222222" },
                   { "id": "colorido", "nome": "Colorido", "rgb": "4fa8c8",
                     "faixas": [ "ff0000", "torto", "00ff00", 7, "0000ff" ] } ] } ] })");

    // As duas invalidas sao ditas e caem; a cor fica, com as outras tres.
    CHECK(c.problemas.size() == 2);
    CHECK(Menciona(c.problemas, "faixa invalida"));

    Aparencia a;
    a.Definir("cabelo", Escolha{"curto", "colorido"});
    const std::vector<Camada> camadas = c.Camadas(a);
    REQUIRE(camadas.size() == 1);
    const Camada& k = camadas[0];
    REQUIRE(k.faixas.size() == 3);

    const Rgb vermelho{255, 0, 0}, verde{0, 255, 0}, azul{0, 0, 255};
    CHECK(k.CorEm(0, 0) == vermelho);
    CHECK(k.CorEm(kLarguraDaFaixa - 1, 0) == vermelho);
    CHECK(k.CorEm(kLarguraDaFaixa, 0) == verde);
    CHECK(k.CorEm(0, kLarguraDaFaixa) == verde);
    CHECK(k.CorEm(kLarguraDaFaixa, kLarguraDaFaixa) == azul);
    CHECK(k.CorEm(3 * kLarguraDaFaixa, 0) == vermelho);
    // O mesmo ponto dos quatro quadros tem a mesma cor.
    for (const int dx : {0, kLadoDoQuadro}) {
        for (const int dy : {0, kLadoDoQuadro}) CHECK(k.CorEm(20 + dx, 9 + dy) == k.CorEm(20, 9));
    }

    // Sem faixas, a cor e a mesma em todo ponto.
    a.Definir("cabelo", Escolha{"curto", "preto"});
    const Camada liso = c.Camadas(a).at(0);
    CHECK(liso.CorEm(0, 0) == Rgb{0x22, 0x22, 0x22});
    CHECK(liso.CorEm(40, 99) == Rgb{0x22, 0x22, 0x22});
}

TEST_CASE("Personagens: Camadas conserta sozinha uma aparencia estragada") {

    // Quem desenha nao precisa lembrar de chamar Resolver antes.
    const Catalogo c = LerCatalogo(CatalogoBasico());

    Aparencia a;
    a.Definir("cabelo", Escolha{"moicano", "roxo"});   // nada disso existe

    const std::vector<Camada> camadas = c.Camadas(a);

    REQUIRE(camadas.size() == 3);
    CHECK(camadas[2].arte == "arte/curto");
}

// ---- Prontas ----

TEST_CASE("Personagens: combinacoes prontas entram ja resolvidas") {

    const Catalogo c = LerCatalogo(R"({
      "categorias": [
        { "id": "cabelo", "ordem": 10,
          "pecas": [ { "id": "curto", "arte": "a" }, { "id": "longo", "arte": "b" } ],
          "cores": [ { "id": "preto", "rgb": "222222" } ] }
      ],
      "predefinidas": [
        { "id": "ok",   "escolhas": { "cabelo": { "peca": "longo", "cor": "preto" } } },
        { "id": "ruim", "escolhas": { "cabelo": { "peca": "moicano", "cor": "preto" } } }
      ]
    })");

    REQUIRE(c.predefinidas.size() == 2);
    CHECK(c.predefinidas[0].aparencia.Por("cabelo")->peca == "longo");

    // A que citava peca inexistente nao e perdida.
    CHECK(c.predefinidas[1].aparencia.Por("cabelo")->peca == "curto");
    CHECK(Menciona(c.problemas, "moicano"));
}

// ---- Entrada ruim ----

TEST_CASE("Personagens: texto que nao e JSON nao derruba nada") {

    const Catalogo c = LerCatalogo("isto nao e json {{{");

    CHECK(c.categorias.empty());
    CHECK_FALSE(c.problemas.empty());
}

TEST_CASE("Personagens: catalogo sem categorias e relatado") {

    const Catalogo c = LerCatalogo(R"({ "fixas": [] })");

    CHECK(c.categorias.empty());
    CHECK(Menciona(c.problemas, "categorias"));
}

TEST_CASE("Personagens: identificador so aceita letra, numero, hifen e sublinhado") {

    CHECK(IdServe("curto"));
    CHECK(IdServe("tom3"));
    CHECK(IdServe("cabelo_longo"));
    CHECK(IdServe("meio-termo"));

    CHECK_FALSE(IdServe(""));
    CHECK_FALSE(IdServe("com espaco"));
    CHECK_FALSE(IdServe("acento/barra"));
}

TEST_CASE("Personagens: Padrao de um catalogo vazio nao quebra") {

    const Catalogo c;
    const Aparencia a = Ajudantes::Padrao(c);
    CHECK(a.Vazia());
    CHECK(c.Camadas(a).empty());
}

// ---- Tingimento ----

TEST_CASE("Personagens: multiplicar por branco nao muda nada") {

    // E a propriedade que faz a peca sair exatamente na cor escolhida.
    for (int v = 0; v <= 255; ++v) {
        CHECK(Multiplicar(static_cast<unsigned char>(v), 255) == static_cast<unsigned char>(v));
    }
}

TEST_CASE("Personagens: luminancia cheia devolve a cor escolhida") {

    CHECK(Multiplicar(255, 0) == 0);
    CHECK(Multiplicar(255, 128) == 128);
    CHECK(Multiplicar(255, 77) == 77);
}

TEST_CASE("Personagens: multiplicar por preto zera") {

    for (int v = 0; v <= 255; ++v) {
        CHECK(Multiplicar(static_cast<unsigned char>(v), 0) == 0);
    }
}

TEST_CASE("Personagens: o tom medio vira a sombra da cor") {

    // 185 e o tom de sombra usado nas pecas.
    CHECK(Multiplicar(185, 200) == 145);
    CHECK(Multiplicar(185, 0) == 0);
}

// ---- Chave ----

TEST_CASE("Personagens: a mesma aparencia da sempre a mesma chave") {

    const Catalogo c = LerCatalogo(CatalogoBasico());

    Aparencia a;
    a.Definir("cabelo", Escolha{"longo", "loiro"});
    a.Definir("pele", Escolha{"corpo", "escuro"});

    // A mesma aparencia montada na ordem inversa.
    Aparencia b;
    b.Definir("pele", Escolha{"corpo", "escuro"});
    b.Definir("cabelo", Escolha{"longo", "loiro"});

    CHECK(ChaveDaAparencia(a) == ChaveDaAparencia(b));
}

TEST_CASE("Personagens: aparencias diferentes dao chaves diferentes") {

    const Catalogo c = LerCatalogo(CatalogoBasico());

    Aparencia a = Ajudantes::Padrao(c);
    Aparencia b = Ajudantes::Padrao(c);
    b.Definir("cabelo", Escolha{"longo", "loiro"});

    CHECK(ChaveDaAparencia(a) != ChaveDaAparencia(b));
}

TEST_CASE("Personagens: a mesma aparencia com e sem capelo da chaves diferentes") {

    // Sao duas texturas no cache: a de antes da formatura nao pode ser reaproveitada depois.
    const Catalogo c = LerCatalogo(CatalogoBasico());
    const Aparencia a = Ajudantes::Padrao(c);

    CHECK(ChaveDaAparencia(a, true) != ChaveDaAparencia(a));
    CHECK(ChaveDaAparencia(a, false) == ChaveDaAparencia(a));
}

TEST_CASE("Personagens: a chave nao se confunde com um caminho de arquivo") {

    const Catalogo c = LerCatalogo(CatalogoBasico());
    const std::string chave = ChaveDaAparencia(Ajudantes::Padrao(c));

    // Ela entra no mesmo cache das texturas de arquivo, entao nao pode parecer um caminho.
    CHECK(chave.find('<') == 0);
    CHECK(chave.find(".png") == std::string::npos);
}
