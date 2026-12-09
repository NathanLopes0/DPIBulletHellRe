//
// A nuvem do Vitor: o fork da fase 3 passa por ela.
//

#include "doctest.h"

#include "../Source/Attacks/Mensagens.h"
#include "../Source/Attacks/Nuvem.h"

TEST_CASE("Nuvem: o fork vem em ordem - juntam, ele entra, ela abre, eles saem -, e antes das mensagens") {
    const Nuvem::Fork f;   // 0,5 / 0,9 / 1,4 / 1,9
    CHECK(0.0f < f.junta);
    CHECK(f.junta < f.entra);
    CHECK(f.entra < f.abre);
    CHECK(f.abre < f.sai);
    // As rodadas das mensagens so comecam com os dois no lugar.
    CHECK(f.sai <= Mensagens::kComeca);
}

TEST_CASE("Nuvem: no fork o original some quando a nuvem chega, e os dois aparecem quando ela abre") {
    const Nuvem::Fork f;
    CHECK(Nuvem::Visivel(f, 0.0f, false));
    CHECK(Nuvem::Visivel(f, f.entra - 0.01f, false));
    CHECK_FALSE(Nuvem::Visivel(f, f.entra, false));
    CHECK_FALSE(Nuvem::Visivel(f, f.abre - 0.01f, false));
    CHECK(Nuvem::Visivel(f, f.abre, false));
    CHECK(Nuvem::Visivel(f, 5.0f, false));

    // O outro corpo nasce dentro da nuvem: nao aparece antes de ela abrir - nem no comeco da fase,
    // quando a nuvem ainda esta se formando.
    CHECK_FALSE(Nuvem::Visivel(f, 0.0f, true));
    CHECK_FALSE(Nuvem::Visivel(f, f.entra - 0.01f, true));
    CHECK_FALSE(Nuvem::Visivel(f, f.abre - 0.01f, true));
    CHECK(Nuvem::Visivel(f, f.abre, true));
}

TEST_CASE("Nuvem: a saida do fork anda de 0 a 1 entre abrir e sair, sem solavanco") {
    const Nuvem::Fork f;
    const float meio = (f.abre + f.sai) / 2.0f;
    CHECK(Nuvem::Saida(f, 0.0f) == 0.0f);
    CHECK(Nuvem::Saida(f, f.abre) == 0.0f);
    CHECK(Nuvem::Saida(f, meio) == doctest::Approx(0.5f));
    CHECK(Nuvem::Saida(f, f.sai) == 1.0f);
    CHECK(Nuvem::Saida(f, 9.0f) == 1.0f);

    float antes = 0.0f;
    for (float t = f.abre; t <= f.sai; t += 0.01f) {
        const float s = Nuvem::Saida(f, t);
        CHECK(s >= antes);
        antes = s;
    }

    // Devagar nas pontas: o primeiro e o ultimo centesimo andam bem menos que o centesimo do meio.
    const float doMeio = Nuvem::Saida(f, meio + 0.005f) - Nuvem::Saida(f, meio - 0.005f);
    CHECK(Nuvem::Saida(f, f.abre + 0.01f) - Nuvem::Saida(f, f.abre) < doMeio / 10.0f);
    CHECK(Nuvem::Saida(f, f.sai) - Nuvem::Saida(f, f.sai - 0.01f) < doMeio / 10.0f);
}

TEST_CASE("Nuvem: um fork que abre e sai no mesmo instante pula para o lugar") {
    const Nuvem::Fork f{0.2f, 0.4f, 1.0f, 1.0f};
    CHECK(Nuvem::Saida(f, 0.99f) == 0.0f);
    CHECK(Nuvem::Saida(f, 1.01f) == 1.0f);
}

TEST_CASE("Nuvem: a nuvem cresce de juntar a cobrir o professor, e so nesse trecho") {
    const Nuvem::Fork f;
    CHECK(Nuvem::Crescimento(f, 0.0f) == 0.0f);
    CHECK(Nuvem::Crescimento(f, f.junta) == 0.0f);
    CHECK(Nuvem::Crescimento(f, (f.junta + f.entra) / 2.0f) == doctest::Approx(0.5f));
    CHECK(Nuvem::Crescimento(f, f.entra) == 1.0f);
    CHECK(Nuvem::Crescimento(f, f.sai) == 1.0f);
    float antes = 0.0f;
    for (float t = 0.0f; t <= f.sai; t += 0.01f) {
        const float c = Nuvem::Crescimento(f, t);
        CHECK(c >= antes);
        antes = c;
    }
}
