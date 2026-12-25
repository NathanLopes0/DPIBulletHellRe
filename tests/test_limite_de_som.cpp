//
// O limite dos efeitos sonoros (Source/Motor/LimiteDeSom.h).
//

#include "doctest.h"

#include <set>
#include <string>
#include <vector>

#include "../Source/Motor/LimiteDeSom.h"

TEST_CASE("LimiteDeSom: o disparo nao empilha - duas copias no maximo, e com intervalo") {
    using namespace LimiteDeSom;
    Controle c;
    CHECK(c.PodeTocar("disparo", 1000, 0, kDisparo));
    // Logo depois, nao: o intervalo.
    CHECK_FALSE(c.PodeTocar("disparo", 1050, 1, kDisparo));
    CHECK(c.PodeTocar("disparo", 1110, 1, kDisparo));
    // Com duas tocando, nem depois do intervalo.
    CHECK_FALSE(c.PodeTocar("disparo", 1500, 2, kDisparo));
    CHECK(c.PodeTocar("disparo", 1500, 1, kDisparo));
    // A recusa nao conta como comeco: o intervalo vale desde o ultimo que tocou.
    CHECK_FALSE(c.PodeTocar("disparo", 1560, 1, kDisparo));
    CHECK(c.PodeTocar("disparo", 1610, 1, kDisparo));
}

TEST_CASE("LimiteDeSom: cada grupo conta o seu, e o relogio que volta nao trava") {
    using namespace LimiteDeSom;
    Controle c;
    CHECK(c.PodeTocar("disparo", 500, 0, kDisparo));
    CHECK(c.PodeTocar("tiro", 510, 0, kTiro));
    CHECK_FALSE(c.PodeTocar("tiro", 540, 0, kTiro));
    CHECK(c.PodeTocar("tiro", 570, 1, kTiro));
    CHECK(c.PodeTocar("disparo", 100, 0, kDisparo));
    // Um chefe que solta uma gota a cada 60 ms toca, no maximo, um disparo a cada 120 ms.
    Controle chuva;
    int tocou = 0;
    for (std::uint32_t t = 0; t < 1200; t += 60) if (chuva.PodeTocar("disparo", t, 0, kDisparo)) ++tocou;
    CHECK(tocou == 10);
}

TEST_CASE("LimiteDeSom: o rodizio usa todas as variacoes, e nunca a mesma duas vezes seguidas") {
    LimiteDeSom::Rodizio rodizio;
    std::set<std::string> sairam;
    std::vector<std::string> ordem;
    for (int i = 0; i < 200; ++i) {
        ordem.push_back(rodizio.Proximo("tiro", 4));
        if (i > 0) CHECK(ordem[i] != ordem[i - 1]);
        sairam.insert(ordem[i]);
    }
    CHECK(sairam == std::set<std::string>{"tiro1.wav", "tiro2.wav", "tiro3.wav", "tiro4.wav"});
    // Um sorteio, e nao uma volta: a ordem dos quatro primeiros nao se repete em todos os outros.
    int iguais = 0;
    for (int i = 4; i < 200; ++i) iguais += ordem[i] == ordem[i % 4] ? 1 : 0;
    CHECK(iguais < 100);
}

TEST_CASE("LimiteDeSom: o rodizio de um som nao anda com o do outro, e o que so tem um toca esse") {
    LimiteDeSom::Rodizio sozinho, juntos;
    for (int i = 0; i < 30; ++i) {
        const std::string tiro = sozinho.Proximo("tiro", 4);
        juntos.Proximo("disparo", 4);
        CHECK(juntos.Proximo("tiro", 4) == tiro);
    }
    CHECK(sozinho.Proximo("unico", 1) == "unico1.wav");
    CHECK(sozinho.Proximo("unico", 1) == "unico1.wav");
}
