//
// A cadencia dos quadros (Source/Motor/Cadencia.h).
//

#include "doctest.h"

#include <cmath>

#include "../Source/Motor/Cadencia.h"

TEST_CASE("Cadencia: um divisor da taxa do monitor, e nunca abaixo de 58 por segundo") {
    struct Caso { int hz; int varridas; };
    for (const Caso& c : {Caso{59, 1}, Caso{60, 1}, Caso{75, 1}, Caso{100, 1}, Caso{119, 2}, Caso{120, 2},
                          Caso{144, 2}, Caso{165, 2}, Caso{180, 3}, Caso{240, 4}}) {
        CAPTURE(c.hz);
        Cadencia cadencia;
        cadencia.DefinirMonitor(c.hz, true);
        CHECK(cadencia.Varridas() == c.varridas);
        CHECK(1.0 / cadencia.Intervalo() >= 58.0);
        // A espera acaba depois da varrida anterior a certa, e antes da certa.
        const double varrida = 1.0 / c.hz;
        CHECK(cadencia.Espera() > (c.varridas - 1) * varrida);
        CHECK(cadencia.Espera() < c.varridas * varrida);
    }
}

TEST_CASE("Cadencia: sem a varrida, ou sem saber a taxa, 60 por segundo") {
    Cadencia c;
    c.DefinirMonitor(144, false);
    CHECK(c.Intervalo() == doctest::Approx(1.0 / 60.0));
    CHECK(c.Espera() == doctest::Approx(1.0 / 60.0));
    c.DefinirMonitor(0, true);
    CHECK(c.Intervalo() == doctest::Approx(1.0 / 60.0));
}

TEST_CASE("Cadencia: o ruido do relogio nao chega ao passo, e o tempo total nao foge") {
    Cadencia c;
    c.DefinirMonitor(60, true);
    double medido = 0.0, andado = 0.0;
    for (int k = 0; k < 6000; ++k) {
        // Um milissegundo de ruido para cada lado, num monitor que na verdade e de 59,94 Hz.
        const double m = 1.0 / 59.94 + (k % 2 == 0 ? 0.001 : -0.001);
        const float passo = c.Passo(m);
        medido += m;
        andado += static_cast<double>(passo);
        CHECK(std::fabs(static_cast<double>(passo) - 1.0 / 60.0) < 0.0002);
    }
    CHECK(std::fabs(medido - andado) < 0.005);
}

TEST_CASE("Cadencia: o quadro perdido vale duas varridas, e o travado nao salta") {
    Cadencia c;
    c.DefinirMonitor(60, true);
    CHECK(c.Passo(0.0331) == doctest::Approx(2.0 / 60.0));
    CHECK(c.Passo(1.3) == doctest::Approx(Cadencia::kMaiorPasso));
    // Fora da varrida (o monitor mudou, o driver nao espera): o medido.
    CHECK(c.Passo(0.0245) == doctest::Approx(0.0245));
    CHECK(c.Passo(0.0) == doctest::Approx(0.0));
}
