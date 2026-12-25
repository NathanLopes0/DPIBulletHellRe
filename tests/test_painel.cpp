// O painel de controle do gabinete.

#include "doctest.h"

#include "../Source/Entrada/Painel.h"
#include "../Source/Interface/Botoes.h"

#include <iterator>
#include <string>
#include <vector>

namespace {

/// Um teclado zerado do tamanho que a SDL entrega, com uma tecla apertada.
std::vector<Uint8> TecladoCom(const SDL_Scancode tecla) {
    std::vector<Uint8> teclado(SDL_NUM_SCANCODES, 0);
    teclado[tecla] = 1;
    return teclado;
}

/// Todas as teclas do painel, as duas posicoes juntas: quatro do manche e tres botoes de cada lado.
std::vector<SDL_Scancode> TodasAsTeclas() {
    std::vector<SDL_Scancode> teclas;
    for (const Painel::Jogador quem : Painel::kJogadores) {
        for (const Painel::Direcao d : Painel::kDirecoes) teclas.push_back(Painel::Tecla(quem, d));
        for (const Painel::Botao b : Painel::kBotoes)     teclas.push_back(Painel::Tecla(quem, b));
    }
    return teclas;
}

} // namespace

TEST_CASE("Painel: o gabinete tem duas posicoes, e nenhuma tecla serve as duas") {

    // Este e o teste do co-op.
    const std::vector<SDL_Scancode> teclas = TodasAsTeclas();

    CHECK(teclas.size() == 14);   // (4 do manche + 3 botoes) x 2 posicoes

    for (size_t i = 0; i < teclas.size(); ++i) {
        CHECK(teclas[i] != SDL_SCANCODE_UNKNOWN);
        for (size_t j = i + 1; j < teclas.size(); ++j) {
            CHECK(teclas[i] != teclas[j]);
        }
    }
}

TEST_CASE("Painel: as setas sao do jogador 1 e o W A S D e do jogador 2") {

    // O rodape ja dizia "SETAS" enquanto o jogo tambem aceitava W A S D.
    CHECK(Painel::Tecla(Painel::Jogador::Um, Painel::Direcao::Cima)     == SDL_SCANCODE_UP);
    CHECK(Painel::Tecla(Painel::Jogador::Um, Painel::Direcao::Baixo)    == SDL_SCANCODE_DOWN);
    CHECK(Painel::Tecla(Painel::Jogador::Um, Painel::Direcao::Esquerda) == SDL_SCANCODE_LEFT);
    CHECK(Painel::Tecla(Painel::Jogador::Um, Painel::Direcao::Direita)  == SDL_SCANCODE_RIGHT);

    CHECK(Painel::Tecla(Painel::Jogador::Dois, Painel::Direcao::Cima)     == SDL_SCANCODE_W);
    CHECK(Painel::Tecla(Painel::Jogador::Dois, Painel::Direcao::Baixo)    == SDL_SCANCODE_S);
    CHECK(Painel::Tecla(Painel::Jogador::Dois, Painel::Direcao::Esquerda) == SDL_SCANCODE_A);
    CHECK(Painel::Tecla(Painel::Jogador::Dois, Painel::Direcao::Direita)  == SDL_SCANCODE_D);
}

TEST_CASE("Painel: cada botao tem um nome so dele, e o nome NAO depende da posicao") {

    // O gabinete tem os botoes 1, 2 e 3 dos dois lados.
    CHECK(std::string(Painel::Nome(Painel::Botao::Um))   == "1");
    CHECK(std::string(Painel::Nome(Painel::Botao::Dois)) == "2");
    CHECK(std::string(Painel::Nome(Painel::Botao::Tres)) == "3");
}

TEST_CASE("Painel: o nome da tecla nao e vazio nem repetido, em nenhuma posicao") {

    // Ele aparece escrito na tela no computador.
    std::vector<std::string> nomes;
    for (const Painel::Jogador quem : Painel::kJogadores) {
        nomes.emplace_back(Painel::NomeDoManche(quem));
        for (const Painel::Botao b : Painel::kBotoes) nomes.emplace_back(Painel::NomeDaTecla(quem, b));
    }

    for (size_t i = 0; i < nomes.size(); ++i) {
        CHECK(nomes[i].empty() == false);
        for (size_t j = i + 1; j < nomes.size(); ++j) {
            CHECK(nomes[i] != nomes[j]);
        }
    }
}

TEST_CASE("Painel: Apertado responde pela tecla daquele controle, e so por ela") {

    // Com a tabela anterior, apertar o W acendia o cima do jogador 1.
    for (const Painel::Jogador dono : Painel::kJogadores) {
        for (const Painel::Direcao mandada : Painel::kDirecoes) {
            const std::vector<Uint8> teclado = TecladoCom(Painel::Tecla(dono, mandada));

            for (const Painel::Jogador quem : Painel::kJogadores) {
                for (const Painel::Direcao d : Painel::kDirecoes) {
                    CHECK(Painel::Apertado(teclado.data(), quem, d)
                          == (quem == dono && d == mandada));
                }
                for (const Painel::Botao b : Painel::kBotoes) {
                    CHECK(Painel::Apertado(teclado.data(), quem, b) == false);
                }
            }
        }

        for (const Painel::Botao apertado : Painel::kBotoes) {
            const std::vector<Uint8> teclado = TecladoCom(Painel::Tecla(dono, apertado));

            for (const Painel::Jogador quem : Painel::kJogadores) {
                for (const Painel::Botao b : Painel::kBotoes) {
                    CHECK(Painel::Apertado(teclado.data(), quem, b)
                          == (quem == dono && b == apertado));
                }
                for (const Painel::Direcao d : Painel::kDirecoes) {
                    CHECK(Painel::Apertado(teclado.data(), quem, d) == false);
                }
            }
        }
    }
}

TEST_CASE("Painel: teclado ausente nao e botao nem manche apertado") {

    // A cena recebe o ponteiro da SDL e o repassa.
    for (const Painel::Jogador quem : Painel::kJogadores) {
        for (const Painel::Botao b : Painel::kBotoes)     CHECK(Painel::Apertado(nullptr, quem, b) == false);
        for (const Painel::Direcao d : Painel::kDirecoes) CHECK(Painel::Apertado(nullptr, quem, d) == false);
    }
}

TEST_CASE("Painel: a imagem do botao e o numero no gabinete e a tecla daquela posicao no computador") {
    using Forma = Painel::Figura::Forma;
    for (const Painel::Jogador quem : Painel::kJogadores) {
        for (const Painel::Botao b : Painel::kBotoes) {
            const Painel::Acao acao{quem, b, "jogar"};
            CHECK(acao.oQueFaz == "jogar");

            const auto noGabinete = Painel::Figuras(acao, Painel::Jeito::SoOPainel);
            REQUIRE(noGabinete.size() == 1);
            CHECK(noGabinete[0].forma == Forma::Disco);
            CHECK(noGabinete[0].texto == Painel::Nome(b));

            const auto noComputador = Painel::Figuras(acao, Painel::Jeito::ComATecla);
            REQUIRE(noComputador.size() == 1);
            CHECK(noComputador[0].forma == Forma::Tecla);
            CHECK(noComputador[0].texto == Painel::NomeDaTecla(quem, b));
        }
    }
    // O exemplo do pedido: o mesmo botao e B no teclado e 2 no gabinete.
    const Painel::Acao voltar{Painel::Jogador::Um, Painel::Botao::Dois, "voltar"};
    CHECK(Painel::Figuras(voltar, Painel::Jeito::ComATecla)[0].texto == "B");
    CHECK(Painel::Figuras(voltar, Painel::Jeito::SoOPainel)[0].texto == "2");
}

TEST_CASE("Painel: o manche mostra so os lados que valem, e no computador as teclas daquela posicao") {
    using Forma = Painel::Figura::Forma;
    const Painel::Acao lados = Painel::Manche(Painel::Jogador::Um, "trocar", Painel::kParaOsLados);
    for (const Painel::Jeito jeito : {Painel::Jeito::SoOPainel, Painel::Jeito::ComATecla}) {
        const Painel::Figura f = Painel::Figuras(lados, jeito).front();
        CHECK(f.forma == (jeito == Painel::Jeito::SoOPainel ? Forma::Manche : Forma::Direcoes));
        CHECK(f.texto.empty());
        CHECK(f.lados.esquerda);
        CHECK(f.lados.direita);
        CHECK_FALSE(f.lados.cima);
        CHECK_FALSE(f.lados.baixo);
    }
    // As letras do jogador 2, na ordem de Painel::Direcao, sao as teclas que ele aperta.
    const std::string letras = Painel::Figuras(Painel::Manche(Painel::Jogador::Dois, "x"), Painel::Jeito::ComATecla)[0].texto;
    REQUIRE(letras.size() == std::size(Painel::kDirecoes));
    for (std::size_t k = 0; k < letras.size(); ++k) {
        CHECK(Painel::Tecla(Painel::Jogador::Dois, Painel::kDirecoes[k]) == SDL_SCANCODE_A + (letras[k] - 'A'));
    }
}

TEST_CASE("Painel: os dois botoes juntos sao duas imagens, a de cada posicao") {
    const Painel::Acao toque = Painel::OsDois(Painel::Botao::Tres, "toca aqui");
    const auto teclas = Painel::Figuras(toque, Painel::Jeito::ComATecla);
    REQUIRE(teclas.size() == 2);
    CHECK(teclas[0].texto == Painel::NomeDaTecla(Painel::Jogador::Um, Painel::Botao::Tres));
    CHECK(teclas[1].texto == Painel::NomeDaTecla(Painel::Jogador::Dois, Painel::Botao::Tres));
    CHECK(Painel::Figuras(toque, Painel::Jeito::SoOPainel).size() == 2);
}

TEST_CASE("Painel: o texto corrido e o desenho em tracos chamam o botao como a maquina dele") {
    CHECK(Painel::NoTexto(Painel::Jogador::Um, Painel::Botao::Dois, Painel::Jeito::SoOPainel) == "Botão 2");
    CHECK(Painel::NoTexto(Painel::Jogador::Um, Painel::Botao::Dois, Painel::Jeito::ComATecla) == "B");
    CHECK(Painel::NoTexto(Painel::Jogador::Dois, Painel::Botao::Dois, Painel::Jeito::ComATecla) == "E");
    for (const Painel::Jogador quem : Painel::kJogadores) {
        for (const Painel::Botao b : Painel::kBotoes) {
            for (const Painel::Jeito jeito : {Painel::Jeito::SoOPainel, Painel::Jeito::ComATecla}) {
                const char simbolo = Painel::Simbolo(quem, b, jeito);
                CAPTURE(simbolo);
                CHECK_FALSE(Botoes::Tracos(simbolo, Vector2(0.0f, 0.0f), 14.0f).empty());
            }
        }
    }
    CHECK(Painel::Simbolo(Painel::Jogador::Um, Painel::Botao::Dois, Painel::Jeito::ComATecla) == 'B');
    CHECK(Painel::Simbolo(Painel::Jogador::Um, Painel::Botao::Um, Painel::Jeito::ComATecla) == '_');
}

TEST_CASE("Painel: tecla de letra se chama pela propria letra") {

    // Amarra as duas colunas da tabela.
    for (const Painel::Jogador quem : Painel::kJogadores) {
        for (const Painel::Botao b : Painel::kBotoes) {
            const SDL_Scancode tecla = Painel::Tecla(quem, b);
            if (tecla < SDL_SCANCODE_A || tecla > SDL_SCANCODE_Z) continue;

            const std::string esperado(1, static_cast<char>('A' + (tecla - SDL_SCANCODE_A)));
            CHECK(std::string(Painel::NomeDaTecla(quem, b)) == esperado);
        }
    }
}

TEST_CASE("Painel: o nome do manche diz as teclas dele") {

    // "SETAS" e "WASD" sao nomes de conjunto, e nao de uma tecla.
    CHECK(std::string(Painel::NomeDoManche(Painel::Jogador::Um)) == "SETAS");

    const std::string dois = Painel::NomeDoManche(Painel::Jogador::Dois);
    for (const Painel::Direcao d : Painel::kDirecoes) {
        const SDL_Scancode tecla = Painel::Tecla(Painel::Jogador::Dois, d);
        REQUIRE(tecla >= SDL_SCANCODE_A);
        REQUIRE(tecla <= SDL_SCANCODE_Z);

        const char letra = static_cast<char>('A' + (tecla - SDL_SCANCODE_A));
        CHECK(dois.find(letra) != std::string::npos);
    }
}

TEST_CASE("Painel: cada posicao tem START e SELECT, e nenhuma tecla deles e de outro botao") {
    std::vector<SDL_Scancode> teclas = TodasAsTeclas();
    for (const Painel::Jogador quem : Painel::kJogadores) {
        for (const Painel::Sistema s : Painel::kSistemas) {
            const SDL_Scancode t = Painel::Tecla(quem, s);
            CHECK(t != SDL_SCANCODE_UNKNOWN);
            CHECK(t != SDL_SCANCODE_ESCAPE);   // o ESC e de quem desenvolve, e o Ctrl + Esc e a saida
            // Os digitos sao a matricula digitada no teclado de quem desenvolve.
            CHECK((t < SDL_SCANCODE_1 || t > SDL_SCANCODE_0));
            teclas.push_back(t);
        }
        // E o foco, um de cada.
        teclas.push_back(Painel::TeclaDoFoco(quem));
    }
    for (size_t i = 0; i < teclas.size(); ++i) {
        for (size_t j = i + 1; j < teclas.size(); ++j) CHECK(teclas[i] != teclas[j]);
    }

    // O START do jogador 1 e o P, a tecla da pausa de antes.
    CHECK(Painel::Tecla(Painel::Jogador::Um, Painel::Sistema::Start) == SDL_SCANCODE_P);
    const SDL_Scancode select2 = Painel::Tecla(Painel::Jogador::Dois, Painel::Sistema::Select);
    CHECK(Painel::Apertado(TecladoCom(select2).data(), Painel::Jogador::Dois, Painel::Sistema::Select));
    CHECK_FALSE(Painel::Apertado(TecladoCom(select2).data(), Painel::Jogador::Um, Painel::Sistema::Select));
    CHECK(Painel::AlgumApertado(TecladoCom(select2).data(), Painel::Sistema::Select));
    CHECK_FALSE(Painel::AlgumApertado(TecladoCom(select2).data(), Painel::Sistema::Start));
    CHECK_FALSE(Painel::AlgumApertado(nullptr, Painel::Sistema::Start));
}

TEST_CASE("Painel: START e SELECT no rodape, com a tecla so no computador") {
    const Painel::Acao start = Painel::BotaoDeSistema(Painel::Jogador::Um, Painel::Sistema::Start, "continuar");
    CHECK(Painel::Figuras(start, Painel::Jeito::SoOPainel)[0].texto == "START");
    CHECK(Painel::Figuras(start, Painel::Jeito::SoOPainel)[0].forma == Painel::Figura::Forma::Capsula);
    CHECK(Painel::Figuras(start, Painel::Jeito::ComATecla)[0].texto == "P");
    CHECK(std::string(Painel::Nome(Painel::Sistema::Select)) == "SELECT");
}

TEST_CASE("Painel: o foco e de cada posicao, e so dela") {
    const SDL_Scancode um = Painel::TeclaDoFoco(Painel::Jogador::Um);
    const SDL_Scancode dois = Painel::TeclaDoFoco(Painel::Jogador::Dois);
    CHECK(um != dois);
    CHECK(um != SDL_SCANCODE_LCTRL);    // o Ctrl + Esc e a saida do operador
    CHECK(Painel::FocoApertado(TecladoCom(um).data(), Painel::Jogador::Um));
    CHECK_FALSE(Painel::FocoApertado(TecladoCom(um).data(), Painel::Jogador::Dois));
    CHECK_FALSE(Painel::FocoApertado(nullptr, Painel::Jogador::Um));
    CHECK(std::string(Painel::NomeDoFoco()) == "FOCO");
    CHECK(std::string(Painel::NomeDaTeclaDoFoco(Painel::Jogador::Dois)) == "Q");
}
