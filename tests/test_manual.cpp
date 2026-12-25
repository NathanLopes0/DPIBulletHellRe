//
// O manual do jogo: as paginas da tela "Como Jogar".
//

#include "doctest.h"

#include "../Source/Interface/Manual.h"

using namespace Manual;

namespace {
    /// Um topico que serve, com imagem ou com botao.
    std::string Com(const std::string& campo, const std::string& valor) {
        return "{\"" + campo + "\":\"" + valor + R"(","titulo":"T","texto":"t"})";
    }
    std::string Repetido(const std::string& topico, const int vezes) {
        std::string saida;
        for (int i = 0; i < vezes; ++i) saida += (i ? "," : "") + topico;
        return saida;
    }
    Lido Pagina1(const std::string& topicos) {
        return LerManual(R"({"paginas":[{"titulo":"P","topicos":[)" + topicos + "]}]}");
    }
}

TEST_CASE("Manual: le as paginas, com os topicos de imagem e os de botao") {
    const auto lido = LerManual(R"({
        // comentario vale, como nos outros arquivos de dados
        "paginas": [
            { "titulo": "Um", "topicos": [
                { "imagem": "nota", "titulo": "A nota", "texto": "Chegue aos 60." } ] },
            { "titulo": "Dois", "topicos": [
                { "botao": "manche", "titulo": "Andar", "texto": "a" },
                { "botao": "botao 4", "titulo": "Focar", "texto": "b" } ] }
        ]
    })");
    CHECK(lido.problemas.empty());
    REQUIRE(lido.paginas.size() == 2u);
    CHECK(lido.paginas[0].titulo == "Um");
    CHECK_FALSE(lido.paginas[0].DeBotoes());
    REQUIRE(lido.paginas[0].topicos.size() == 1u);
    CHECK(lido.paginas[0].topicos[0].imagem == "nota");
    CHECK(lido.paginas[0].topicos[0].titulo == "A nota");
    CHECK(lido.paginas[0].topicos[0].texto == "Chegue aos 60.");
    CHECK(lido.paginas[1].DeBotoes());
    REQUIRE(lido.paginas[1].topicos.size() == 2u);
    CHECK(lido.paginas[1].topicos[0].botao == Comando::Manche);
    CHECK(lido.paginas[1].topicos[1].botao == Comando::Foco);
}

TEST_CASE("Manual: o que nao serve fica de fora, com o motivo, e o resto vale") {
    const auto lido = LerManual(R"({ "paginas": [
        { "titulo": "", "topicos": [{ "imagem": "a", "titulo": "T", "texto": "t" }] },
        { "titulo": "Sem topicos", "topicos": [] },
        { "titulo": "Boa", "topicos": [{ "imagem": "a", "titulo": "T", "texto": "t" }, 3] },
        7
    ]})");
    REQUIRE(lido.paginas.size() == 1u);
    CHECK(lido.paginas[0].titulo == "Boa");
    CHECK(lido.paginas[0].topicos.size() == 1u);
    CHECK(lido.problemas.size() == 4u);

    CHECK(LerManual("nao e json").paginas.empty());
    CHECK_FALSE(LerManual("nao e json").problemas.empty());
    CHECK_FALSE(LerManual(R"({"outra": 1})").problemas.empty());
}

TEST_CASE("Manual: o topico precisa de titulo, de texto e de uma imagem ou de um botao") {
    for (const char* ruim : {R"({"imagem":"a","texto":"t"})", R"({"imagem":"a","titulo":"T"})", R"({"titulo":"T","texto":"t"})",
                             R"({"botao":"botao 9","titulo":"T","texto":"t"})",
                             R"({"imagem":"a","botao":"start","titulo":"T","texto":"t"})"}) {
        CAPTURE(ruim);
        const auto lido = Pagina1(Com("imagem", "nota") + "," + ruim);
        REQUIRE(lido.paginas.size() == 1u);
        CHECK(lido.paginas[0].topicos.size() == 1u);
        CHECK(lido.problemas.size() == 1u);
    }
    // A pagina e de imagens ou de botoes: o que destoa do primeiro sai.
    const auto misturada = Pagina1(Com("botao", "start") + "," + Com("imagem", "nota"));
    REQUIRE(misturada.paginas.size() == 1u);
    CHECK(misturada.paginas[0].topicos.size() == 1u);
    CHECK(misturada.problemas.size() == 1u);
}

TEST_CASE("Manual: os topicos que nao cabem na tela ficam de fora, com aviso") {
    const auto imagens = Pagina1(Repetido(Com("imagem", "nota"), kImagensNoMaximo + 1));
    REQUIRE(imagens.paginas.size() == 1u);
    CHECK(static_cast<int>(imagens.paginas[0].topicos.size()) == kImagensNoMaximo);
    CHECK(imagens.problemas.size() == 1u);
    const auto botoes = Pagina1(Repetido(Com("botao", "start"), kBotoesNoMaximo));
    REQUIRE(botoes.paginas.size() == 1u);
    CHECK(static_cast<int>(botoes.paginas[0].topicos.size()) == kBotoesNoMaximo);
    CHECK(botoes.problemas.empty());
}

TEST_CASE("Manual: o botao do topico e o de cada jogador") {
    using Painel::Jogador;
    const Painel::Jeitos teclas(Painel::Jeito::ComATecla);
    CHECK(Painel::Figuras(AcaoDe(Comando::Dois, Jogador::Um, ""), teclas).front().texto == "B");
    CHECK(Painel::Figuras(AcaoDe(Comando::Dois, Jogador::Dois, ""), teclas).front().texto == "E");
    CHECK(Painel::Figuras(AcaoDe(Comando::Foco, Jogador::Dois, ""), teclas).front().texto == "Q");
    CHECK(Painel::Figuras(AcaoDe(Comando::Start, Jogador::Um, ""), teclas).front().texto == "P");
    CHECK(Painel::Figuras(AcaoDe(Comando::Manche, Jogador::Um, ""), teclas).front().forma == Painel::Figura::Forma::Direcoes);
}

TEST_CASE("Manual: virar a pagina para nas pontas") {
    CHECK(Virar(0, 1, 6) == 1);
    CHECK(Virar(5, 1, 6) == 5);    // a ultima nao volta para a primeira
    CHECK(Virar(0, -1, 6) == 0);
    CHECK(Virar(3, -1, 6) == 2);
    CHECK(Virar(0, 1, 0) == 0);    // manual vazio
    CHECK(Indicador(2, 6) == "3 de 6");
}

TEST_CASE("Manual: a pagina das mencoes nao precisa de topicos") {
    const auto lido = LerManual(R"({"paginas":[
        {"titulo":"As mencoes","mostrar":"mencoes"},
        {"titulo":"Outra","mostrar":"tabela","topicos":[{"imagem":"a","titulo":"T","texto":"t"}]},
        {"titulo":"Sem nada"} ]})");
    REQUIRE(lido.paginas.size() == 2u);
    CHECK(lido.paginas[0].mencoes);
    CHECK(lido.paginas[0].topicos.empty());
    CHECK_FALSE(lido.paginas[1].mencoes);   // "tabela" nao existe: avisado, e a pagina fica com os topicos
    CHECK(lido.problemas.size() == 2u);     // o "mostrar" desconhecido e a pagina sem nada
}

TEST_CASE("Manual: a pagina que a matricula nova ve antes das fases e a das mencoes") {
    const auto lido = LerManual(R"({"paginas":[
        {"titulo":"Objetivo","topicos":[{"imagem":"a","titulo":"T","texto":"t"}]},
        {"titulo":"Controles","topicos":[{"imagem":"a","titulo":"T","texto":"t"}]},
        {"titulo":"As mencoes","mostrar":"mencoes"} ]})");
    CHECK(PaginaDasMencoes(lido.paginas) == 2);
    CHECK(PaginaDasMencoes({}) == -1);
    const auto semMencoes = LerManual(R"({"paginas":[{"titulo":"Objetivo","topicos":[{"imagem":"a","titulo":"T","texto":"t"}]}]})");
    CHECK(PaginaDasMencoes(semMencoes.paginas) == -1);
}

TEST_CASE("Manual: a pagina da dupla e a que a dupla ve depois do tutorial dela, com os topicos de sempre") {
    const auto lido = LerManual(R"({"paginas":[
        {"titulo":"Objetivo","topicos":[{"imagem":"a","titulo":"T","texto":"t"}]},
        {"titulo":"Em dupla","mostrar":"dupla","topicos":[{"imagem":"a","titulo":"T","texto":"t"}]},
        {"titulo":"As mencoes","mostrar":"mencoes"} ]})");
    REQUIRE(lido.paginas.size() == 3);
    CHECK(lido.paginas[1].dupla);
    CHECK_FALSE(lido.paginas[1].mencoes);
    CHECK(lido.paginas[1].topicos.size() == 1);
    CHECK(PaginaDaDupla(lido.paginas) == 1);
    CHECK(PaginaDasMencoes(lido.paginas) == 2);
    CHECK(PaginaDaDupla({}) == -1);
    // Sem topicos, a da dupla nao serve.
    const auto vazia = LerManual(R"({"paginas":[{"titulo":"Em dupla","mostrar":"dupla"}]})");
    CHECK(vazia.paginas.empty());
}

TEST_CASE("Manual: as paginas da dupla sao uma sequencia, e a entrada para na ultima") {
    const auto lido = LerManual(R"({"paginas":[
        {"titulo":"A","topicos":[{"imagem":"a","titulo":"T","texto":"t"}]},
        {"titulo":"B","mostrar":"dupla","topicos":[{"imagem":"a","titulo":"T","texto":"t"}]},
        {"titulo":"C","mostrar":"dupla","topicos":[{"imagem":"a","titulo":"T","texto":"t"}]},
        {"titulo":"D","mostrar":"mencoes"} ]})");
    REQUIRE(lido.paginas.size() == 4u);
    CHECK(PaginaDaDupla(lido.paginas) == 1);
    CHECK(UltimaDaDupla(lido.paginas, 1) == 2);
}
