// O painel quando o encoder do gabinete e joystick.

#include "doctest.h"

#include "../Source/Entrada/MapaDoManche.h"

#include <fstream>
#include <sstream>
#include <string>
#include <vector>

namespace {

/// Um joystick de encoder comum: dois eixos, um direcional e dez botoes, tudo solto.
MapaDoManche::Leitura Solto() {
    MapaDoManche::Leitura l;
    l.eixos = {0, 0};
    l.hats = {0};
    l.botoes.assign(10, 0);
    return l;
}

/// As teclas que a leitura aperta para 'quem', num teclado zerado.
std::vector<Uint8> Teclado(const MapaDoManche::Leitura& l, const MapaDoManche::Posicao& p, const Painel::Jogador quem) {
    std::vector<Uint8> teclado(SDL_NUM_SCANCODES, 0);
    MapaDoManche::Apertar(l, p, 0.5f, quem, teclado.data(), static_cast<int>(teclado.size()));
    return teclado;
}

int Apertadas(const std::vector<Uint8>& teclado) {
    int n = 0;
    for (const Uint8 t : teclado) n += t != 0;
    return n;
}

} // namespace

TEST_CASE("MapaDoManche: o padrao e um joystick por posicao") {
    const MapaDoManche::Configuracao c = MapaDoManche::Padrao();
    CHECK(c.posicoes[0].dispositivo == 0);
    CHECK(c.posicoes[1].dispositivo == 1);
    CHECK(c.posicoes[0].botoes == std::array<int, 3>{0, 1, 2});
    CHECK(c.zonaMorta == doctest::Approx(0.5f));
}

TEST_CASE("MapaDoManche: solto, nada e apertado") {
    const MapaDoManche::Posicao p;
    CHECK(Apertadas(Teclado(Solto(), p, Painel::Jogador::Um)) == 0);
}

TEST_CASE("MapaDoManche: o eixo empurra o manche so depois da zona morta") {
    const MapaDoManche::Posicao p;
    MapaDoManche::Leitura l = Solto();
    l.eixos[0] = 10000;   // menos da metade do curso
    CHECK_FALSE(MapaDoManche::Empurrado(l, p, 0.5f, Painel::Direcao::Direita));
    l.eixos[0] = 32767;
    CHECK(MapaDoManche::Empurrado(l, p, 0.5f, Painel::Direcao::Direita));
    CHECK_FALSE(MapaDoManche::Empurrado(l, p, 0.5f, Painel::Direcao::Esquerda));
    l.eixos[1] = -32768;  // para cima, como o SDL manda
    CHECK(MapaDoManche::Empurrado(l, p, 0.5f, Painel::Direcao::Cima));

    const std::vector<Uint8> t = Teclado(l, p, Painel::Jogador::Um);
    CHECK(t[Painel::Tecla(Painel::Jogador::Um, Painel::Direcao::Direita)] == 1);
    CHECK(t[Painel::Tecla(Painel::Jogador::Um, Painel::Direcao::Cima)] == 1);
    CHECK(Apertadas(t) == 2);
}

TEST_CASE("MapaDoManche: inverter troca o lado do eixo") {
    MapaDoManche::Posicao p;
    p.inverterY = true;
    MapaDoManche::Leitura l = Solto();
    l.eixos[1] = 32767;
    CHECK(MapaDoManche::Empurrado(l, p, 0.5f, Painel::Direcao::Cima));
    CHECK_FALSE(MapaDoManche::Empurrado(l, p, 0.5f, Painel::Direcao::Baixo));
}

TEST_CASE("MapaDoManche: o direcional digital tambem move, e na diagonal aperta os dois") {
    const MapaDoManche::Posicao p;
    MapaDoManche::Leitura l = Solto();
    l.hats[0] = 0x04 | 0x08;   // baixo e esquerda
    const std::vector<Uint8> t = Teclado(l, p, Painel::Jogador::Dois);
    CHECK(t[Painel::Tecla(Painel::Jogador::Dois, Painel::Direcao::Baixo)] == 1);
    CHECK(t[Painel::Tecla(Painel::Jogador::Dois, Painel::Direcao::Esquerda)] == 1);
    CHECK(Apertadas(t) == 2);
}

TEST_CASE("MapaDoManche: os botoes viram os botoes do painel, de quem e a posicao") {
    MapaDoManche::Posicao p;
    p.botoes = {4, 5, 6};
    MapaDoManche::Leitura l = Solto();
    l.botoes[5] = 1;
    CHECK(MapaDoManche::Apertado(l, p, Painel::Botao::Dois));
    CHECK_FALSE(MapaDoManche::Apertado(l, p, Painel::Botao::Um));
    const std::vector<Uint8> t = Teclado(l, p, Painel::Jogador::Dois);
    CHECK(t[Painel::Tecla(Painel::Jogador::Dois, Painel::Botao::Dois)] == 1);
    CHECK(t[Painel::Tecla(Painel::Jogador::Um, Painel::Botao::Dois)] == 0);
}

TEST_CASE("MapaDoManche: o manche que chega como botoes") {
    MapaDoManche::Posicao p;
    p.eixoX = p.eixoY = p.hat = MapaDoManche::kNenhum;
    p.direcoes = {6, 7, 8, 9};
    MapaDoManche::Leitura l = Solto();
    l.botoes[8] = 1;
    CHECK(MapaDoManche::Empurrado(l, p, 0.5f, Painel::Direcao::Esquerda));
    CHECK_FALSE(MapaDoManche::Empurrado(l, p, 0.5f, Painel::Direcao::Cima));
}

TEST_CASE("MapaDoManche: o que o joystick nao tem nao aperta nada") {
    MapaDoManche::Posicao p;
    p.eixoX = 7;
    p.hat = 3;
    p.botoes = {20, 21, 22};
    MapaDoManche::Leitura l;   // sem eixo, sem direcional, sem botao
    CHECK(Apertadas(Teclado(l, p, Painel::Jogador::Um)) == 0);
}

TEST_CASE("MapaDoManche: o joystick nunca solta o teclado de verdade") {
    std::vector<Uint8> teclado(SDL_NUM_SCANCODES, 0);
    teclado[SDL_SCANCODE_RETURN] = 1;
    MapaDoManche::Apertar(Solto(), MapaDoManche::Posicao{}, 0.5f, Painel::Jogador::Um, teclado.data(),
                          static_cast<int>(teclado.size()));
    CHECK(teclado[SDL_SCANCODE_RETURN] == 1);
}

TEST_CASE("MapaDoManche: ler o arquivo") {
    std::vector<std::string> problemas;
    const MapaDoManche::Configuracao c = MapaDoManche::Ler(R"({
        // comentario, como nos outros arquivos de dados
        "zonaMorta": 0.3,
        "jogadores": [
            {"dispositivo": 0, "eixoX": 2, "inverterY": true, "botoes": [3, 4, 5]},
            {"dispositivo": 0, "eixoX": 3, "eixoY": 4, "hat": -1, "direcoes": [10, 11, 12, 13]}
        ]
    })", &problemas);
    CHECK(problemas.empty());
    CHECK(c.zonaMorta == doctest::Approx(0.3f));
    CHECK(c.posicoes[0].eixoX == 2);
    CHECK(c.posicoes[0].eixoY == 1);          // o que falta fica no padrao
    CHECK(c.posicoes[0].inverterY);
    CHECK(c.posicoes[0].botoes == std::array<int, 3>{3, 4, 5});
    CHECK(c.posicoes[1].dispositivo == 0);    // um encoder so para as duas posicoes
    CHECK(c.posicoes[1].hat == MapaDoManche::kNenhum);
    CHECK(c.posicoes[1].direcoes == std::array<int, 4>{10, 11, 12, 13});
}

TEST_CASE("MapaDoManche: o arquivo com erro nao derruba nada") {
    std::vector<std::string> problemas;
    MapaDoManche::Configuracao c = MapaDoManche::Ler("{ isto nao e json", &problemas);
    CHECK(problemas.size() == 1);
    CHECK(c.posicoes[1].dispositivo == 1);

    problemas.clear();
    c = MapaDoManche::Ler(R"({"zonaMorta": 2, "jogadores": [{"botoes": [1, 2], "eixoX": "x"}]})", &problemas);
    CHECK(problemas.size() == 3);
    CHECK(c.zonaMorta == doctest::Approx(0.5f));
    CHECK(c.posicoes[0].botoes == std::array<int, 3>{0, 1, 2});
    CHECK(c.posicoes[0].eixoX == 0);
}

TEST_CASE("MapaDoManche: o Assets/painel.json do jogo se le sem problema e e o padrao") {
    std::ifstream arquivo(std::string(DPI_ASSETS_DIR) + "/painel.json");
    REQUIRE(arquivo.good());
    std::stringstream texto;
    texto << arquivo.rdbuf();
    std::vector<std::string> problemas;
    const MapaDoManche::Configuracao c = MapaDoManche::Ler(texto.str(), &problemas);
    CHECK(problemas.empty());
    const MapaDoManche::Configuracao padrao = MapaDoManche::Padrao();
    for (size_t i = 0; i < 2; ++i) {
        CHECK(c.posicoes[i].dispositivo == padrao.posicoes[i].dispositivo);
        CHECK(c.posicoes[i].botoes == padrao.posicoes[i].botoes);
        CHECK(c.posicoes[i].eixoX == padrao.posicoes[i].eixoX);
        CHECK(c.posicoes[i].eixoY == padrao.posicoes[i].eixoY);
        CHECK(c.posicoes[i].hat == padrao.posicoes[i].hat);
        CHECK(c.posicoes[i].direcoes == padrao.posicoes[i].direcoes);
        CHECK(c.posicoes[i].start == padrao.posicoes[i].start);
        CHECK(c.posicoes[i].select == padrao.posicoes[i].select);
        CHECK(c.posicoes[i].foco == padrao.posicoes[i].foco);
    }
}

TEST_CASE("MapaDoManche: o START e o SELECT do joystick apertam as teclas da posicao") {
    MapaDoManche::Posicao p;
    CHECK(p.start == 9);   // a numeracao comum dos encoders "zero delay"
    CHECK(p.select == 8);
    MapaDoManche::Leitura l = Solto();
    l.botoes[9] = 1;
    std::vector<Uint8> t = Teclado(l, p, Painel::Jogador::Dois);
    CHECK(t[Painel::Tecla(Painel::Jogador::Dois, Painel::Sistema::Start)] == 1);
    CHECK(Apertadas(t) == 1);
    l.botoes[9] = 0;
    l.botoes[8] = 1;
    t = Teclado(l, p, Painel::Jogador::Um);
    CHECK(t[Painel::Tecla(Painel::Jogador::Um, Painel::Sistema::Select)] == 1);
    CHECK(Apertadas(t) == 1);

    p.select = MapaDoManche::kNenhum;
    CHECK(Apertadas(Teclado(l, p, Painel::Jogador::Um)) == 0);

    // "pausa" e o nome antigo do START, e ainda vale.
    std::vector<std::string> problemas;
    const MapaDoManche::Configuracao c = MapaDoManche::Ler(
        R"({"jogadores": [{"pausa": 7, "select": 6}, {"start": -1, "select": 11}]})", &problemas);
    CHECK(problemas.empty());
    CHECK(c.posicoes[0].start == 7);
    CHECK(c.posicoes[0].select == 6);
    CHECK(c.posicoes[1].start == MapaDoManche::kNenhum);
    CHECK(c.posicoes[1].select == 11);
}

TEST_CASE("MapaDoManche: o foco do joystick segura a tecla do foco da posicao") {
    MapaDoManche::Posicao p;
    CHECK(p.foco == 3);   // o primeiro livre depois dos tres
    MapaDoManche::Leitura l = Solto();
    l.botoes[3] = 1;
    const std::vector<Uint8> t = Teclado(l, p, Painel::Jogador::Um);
    CHECK(t[Painel::TeclaDoFoco(Painel::Jogador::Um)] == 1);
    CHECK(Apertadas(t) == 1);

    std::vector<std::string> problemas;
    const MapaDoManche::Configuracao c = MapaDoManche::Ler(R"({"jogadores": [{"foco": 6}, {"foco": -1}]})", &problemas);
    CHECK(problemas.empty());
    CHECK(c.posicoes[0].foco == 6);
    CHECK(c.posicoes[1].foco == MapaDoManche::kNenhum);
}

TEST_CASE("MapaDoManche: o SELECT e o START acham o dono mesmo com o joystick numerado de outro jeito") {
    using MapaDoManche::DonoDoSistema;
    MapaDoManche::Configuracao c = MapaDoManche::Padrao();   // jogador 1 no 0, jogador 2 no 1; SELECT 8, START 9
    // O caso certo: cada um no seu dispositivo.
    CHECK(DonoDoSistema(c, 0, 8, Painel::Sistema::Select) == 0);
    CHECK(DonoDoSistema(c, 1, 8, Painel::Sistema::Select) == 1);
    CHECK(DonoDoSistema(c, 1, 9, Painel::Sistema::Start) == 1);
    // O gabinete que da outro numero ao joystick: o botao 8 ainda e um SELECT - o do primeiro.
    CHECK(DonoDoSistema(c, 3, 8, Painel::Sistema::Select) == 0);
    CHECK(DonoDoSistema(c, -1, 9, Painel::Sistema::Start) == 0);
    // Outro botao nao e SELECT de ninguem.
    CHECK(DonoDoSistema(c, 0, 7, Painel::Sistema::Select) == -1);
    CHECK(DonoDoSistema(c, 0, 8, Painel::Sistema::Start) == -1);
    // Um encoder so para os dois lados, com numeros diferentes: cada botao acha o seu dono.
    c.posicoes[1].dispositivo = 0;
    c.posicoes[1].select = 18;
    CHECK(DonoDoSistema(c, 0, 18, Painel::Sistema::Select) == 1);
    CHECK(DonoDoSistema(c, 0, 8, Painel::Sistema::Select) == 0);
    // Sem SELECT configurado (-1), nenhum botao o aperta.
    c.posicoes[0].select = MapaDoManche::kNenhum;
    c.posicoes[1].select = MapaDoManche::kNenhum;
    CHECK(DonoDoSistema(c, 0, -1, Painel::Sistema::Select) == -1);
    CHECK(DonoDoSistema(c, 0, 8, Painel::Sistema::Select) == -1);
}

TEST_CASE("Manche: o controle reconhecido e lido na ordem do SDL, com o START e o SELECT dele") {
    const MapaDoManche::Posicao p = MapaDoManche::DoControle(1);
    CHECK(p.dispositivo == 1);
    // Os botoes de SDL_GameController: A, B, X, Y, BACK, GUIDE e START; e o L2.
    const std::vector<SDL_Scancode> esperadas = {
        Painel::Tecla(Painel::Jogador::Dois, Painel::Botao::Um), Painel::Tecla(Painel::Jogador::Dois, Painel::Botao::Dois),
        Painel::Tecla(Painel::Jogador::Dois, Painel::Botao::Tres), Painel::TeclaDoFoco(Painel::Jogador::Dois),
        Painel::Tecla(Painel::Jogador::Dois, Painel::Sistema::Select), SDL_SCANCODE_UNKNOWN,
        Painel::Tecla(Painel::Jogador::Dois, Painel::Sistema::Start), Painel::TeclaDoFoco(Painel::Jogador::Dois)};
    for (size_t b = 0; b < esperadas.size(); ++b) {
        MapaDoManche::Leitura l;
        l.eixos = {0, 0};
        l.hats = {0};
        l.botoes.assign(esperadas.size(), 0);
        l.botoes[b] = 1;
        std::vector<Uint8> teclado(SDL_NUM_SCANCODES, 0);
        MapaDoManche::Apertar(l, p, 0.5f, Painel::Jogador::Dois, teclado.data(), SDL_NUM_SCANCODES);
        for (int t = 1; t < SDL_NUM_SCANCODES; ++t) {
            CAPTURE(b);
            CAPTURE(t);
            CHECK((teclado[static_cast<size_t>(t)] != 0) == (t == esperadas[b]));
        }
    }
}

TEST_CASE("Manche: o painel do gabinete nao tem outro foco alem do numero dele") {
    for (const MapaDoManche::Posicao& p : MapaDoManche::Padrao().posicoes) CHECK(p.focoTambem == MapaDoManche::kNenhum);
}
