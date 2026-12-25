// Que controle e este, e o que a tela mostra com ele na mao.

#include "doctest.h"

#include <set>
#include <string>
#include <vector>

#include "../Source/Entrada/Controles.h"
#include "../Source/Entrada/Painel.h"
#include "../Source/Interface/Botoes.h"
#include "../Source/Interface/Manual.h"
#include "../Source/Interface/Rodape.h"

namespace {
    using Painel::Jeito;
    constexpr Jeito kControles[] = {Jeito::PS3, Jeito::PS4, Jeito::PS5, Jeito::Xbox360, Jeito::Xbox, Jeito::Nintendo};

    std::vector<Painel::Acao> TodosOsBotoes(const Painel::Jogador quem) {
        using namespace Painel;
        return {{quem, Botao::Um, "a"}, {quem, Botao::Dois, "b"}, {quem, Botao::Tres, "c"}, BotaoQuatro(quem, "d"),
                BotaoDeSistema(quem, Sistema::Start, "e"), BotaoDeSistema(quem, Sistema::Select, "f"), Manche(quem, "g")};
    }

    float Medir(const std::string& texto, const int letra) {
        return static_cast<float>(texto.size()) * static_cast<float>(letra) * 0.5f;
    }
}

TEST_CASE("Controles: o tipo sai do fabricante, do produto e do nome") {
    using Controles::Reconhecer;
    CHECK(Reconhecer(0x054C, 0x0268, "") == Jeito::PS3);
    CHECK(Reconhecer(0x054C, 0x05C4, "Wireless Controller") == Jeito::PS4);
    CHECK(Reconhecer(0x054C, 0x09CC, "Wireless Controller") == Jeito::PS4);
    CHECK(Reconhecer(0x054C, 0x0CE6, "Wireless Controller") == Jeito::PS5);
    CHECK(Reconhecer(0x045E, 0x028E, "Xbox 360 Controller") == Jeito::Xbox360);
    CHECK(Reconhecer(0x045E, 0x0B12, "Xbox Series X Controller") == Jeito::Xbox);
    CHECK(Reconhecer(0x057E, 0x2009, "Pro Controller") == Jeito::Nintendo);
    CHECK(Reconhecer(0, 0, "PS4 Controller") == Jeito::PS4);
    CHECK(Reconhecer(0, 0, "DualSense Wireless Controller") == Jeito::PS5);
    // Um Joy-Con sozinho nao tem as letras no lugar; e o que nao tem marca fica com os numeros.
    CHECK(Reconhecer(0x057E, 0x2006, "Joy-Con (L)") == Jeito::SoOPainel);
    CHECK(Reconhecer(0x0079, 0x0006, "DragonRise Inc. Generic USB Joystick") == Jeito::SoOPainel);
    CHECK(Reconhecer(0x045E, 0x0745, "Microsoft Nano Transceiver") == Jeito::SoOPainel);
}

TEST_CASE("Controles: cada botao tem no controle uma imagem so dele") {
    using Forma = Painel::Figura::Forma;
    for (const Jeito jeito : kControles) {
        CHECK(Painel::EControle(jeito));
        std::set<std::string> vistas;
        for (const Painel::Acao& a : TodosOsBotoes(Painel::Jogador::Um)) {
            const auto figuras = Painel::Figuras(a, jeito);
            REQUIRE(figuras.size() == 1);
            const Painel::Figura& f = figuras.front();
            CHECK((f.forma == Forma::Face || f.forma == Forma::Capsula || f.forma == Forma::Direcional));
            if (f.forma == Forma::Face) CHECK(f.icone != 0);
            CHECK(f.controle == jeito);
            vistas.insert(std::to_string(static_cast<int>(f.forma)) + f.texto + f.icone);
            const Rodape::Tamanho t = Rodape::DaFigura(f, Rodape::kLetra, Medir);
            CHECK(t.largura > 0.0f);
            CHECK(t.altura <= static_cast<float>(Rodape::kAltura - 6));
        }
        CHECK(vistas.size() == 7);
    }
    CHECK_FALSE(Painel::EControle(Jeito::SoOPainel));
    CHECK_FALSE(Painel::EControle(Jeito::ComATecla));
}

TEST_CASE("Controles: o texto e os tracos falam do mesmo botao que a imagem") {
    using namespace Painel;
    CHECK(NoTexto(Jogador::Um, Botao::Dois, Jeito::PS4) == "Círculo");
    CHECK(FocoNoTexto(Jogador::Dois, Jeito::PS4) == "Triângulo");
    CHECK(NoTexto(Jogador::Um, Botao::Dois, Jeito::Xbox) == "B");
    CHECK(NoTexto(Jogador::Um, Sistema::Start, Jeito::PS4) == "Options");
    CHECK(NoTexto(Jogador::Um, Sistema::Select, Jeito::Xbox360) == "Back");
    for (const Jeito jeito : kControles) {
        for (const Botao b : kBotoes) {
            const char simbolo = Simbolo(Jogador::Um, b, jeito);
            CHECK(Figuras(Acao{Jogador::Um, b, "x"}, jeito).front().icone == simbolo);
            CHECK_FALSE(Botoes::Tracos(simbolo, Vector2(0.0f, 0.0f), 14.0f).empty());
        }
        const char foco = SimboloDoFoco(Jogador::Um, jeito);
        CHECK(Figuras(BotaoQuatro(Jogador::Um, "x"), jeito).front().icone == foco);
        CHECK_FALSE(Botoes::Tracos(foco, Vector2(0.0f, 0.0f), 14.0f).empty());
    }
}

TEST_CASE("Controles: na dupla, cada um ve o que tem na mao") {
    using Forma = Painel::Figura::Forma;
    const Painel::Jeitos jeitos(Jeito::PS4, Jeito::ComATecla);
    const auto toque = Painel::Figuras(Painel::OsDois(Painel::Botao::Tres, "toca aqui"), jeitos);
    REQUIRE(toque.size() == 2);
    CHECK(toque[0].icone == 'q');
    CHECK(toque[1].forma == Forma::Tecla);
    CHECK(toque[1].texto == "H");
    for (const Painel::Acao& a : TodosOsBotoes(Painel::Jogador::Dois)) {
        const Forma f = Painel::Figuras(a, jeitos).front().forma;
        CHECK((f == Forma::Tecla || f == Forma::Direcoes));
    }
}

TEST_CASE("Controles: o Como Jogar chama os botoes pelo nome do controle") {
    Manual::Pagina p;
    p.linhas = {"{botao 2} volta, {botao 4} foca, {start} pausa, {manche} anda"};
    CHECK(Manual::Linhas(p, false, Jeito::PS5).front() == "Círculo volta, Triângulo foca, Options pausa, Direcional anda");
    CHECK(Manual::Linhas(p, false, Jeito::ComATecla).front() == Manual::Linhas(p, false).front());
}
