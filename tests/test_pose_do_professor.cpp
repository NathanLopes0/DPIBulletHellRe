#include "doctest.h"

#include <string>

#include "../Source/Regras/PoseDoProfessor.h"

using PoseDoProfessor::Animacao;

TEST_CASE("Pose: os nomes sao os da folha animada") {
    CHECK(std::string(PoseDoProfessor::Nome(Animacao::Parado)) == "Idle");
    CHECK(std::string(PoseDoProfessor::Nome(Animacao::Andando)) == "Andando");
    CHECK(std::string(PoseDoProfessor::Nome(Animacao::Atacando)) == "Atacando");
    CHECK(std::string(PoseDoProfessor::Nome(Animacao::Perguntado)) == "Perguntado");
}

TEST_CASE("Pose: o ritmo cabe os quadros da folha no tempo de cada animacao") {
    using PoseDoProfessor::Ritmo;
    for (const int n : {4, 8, 10}) {
        CHECK(static_cast<float>(n) / Ritmo(Animacao::Andando, n) == doctest::Approx(PoseDoProfessor::kDuracaoDoPasso));
        CHECK(static_cast<float>(n) / Ritmo(Animacao::Atacando, n) == doctest::Approx(PoseDoProfessor::AtaqueDe(n).duracao));
        CHECK(static_cast<float>(n) / Ritmo(Animacao::Perguntado, n) == doctest::Approx(PoseDoProfessor::kDuracaoDaPergunta));
    }
    // A folha curta (a do Ferreira) respira como sempre; a comprida, em tres segundos.
    CHECK(Ritmo(Animacao::Parado, 4) == doctest::Approx(2.5f));
    CHECK(24.0f / Ritmo(Animacao::Parado, 24) == doctest::Approx(3.0f));
    // A do Hugo tem o dobro dos quadros, para o rabo de cavalo correr liso, no mesmo tempo.
    CHECK(48.0f / Ritmo(Animacao::Parado, 48) == doctest::Approx(3.0f));
    CHECK(Ritmo(Animacao::Andando, 0) > 0.0f);
}

TEST_CASE("Pose: quem ergue o objeto da materia demora mais no ataque, e espera mais") {
    PoseDoProfessor::Estado e(10);
    const float dt = 0.1f;
    e.Atacou();
    for (int i = 0; i < 7; ++i) e.Passar(dt, 0.0f);      // 0.7 s
    CHECK(e.Agora() == Animacao::Atacando);
    e.Passar(dt, 0.0f);                                 // 0.8 s: acabou
    CHECK(e.Agora() == Animacao::Parado);
    for (int i = 0; i < 3; ++i) e.Passar(dt, 0.0f);      // 1.1 s: o da folha curta ja voltaria
    e.Atacou();
    CHECK(e.Agora() == Animacao::Parado);
    for (int i = 0; i < 6; ++i) e.Passar(dt, 0.0f);      // 1.7 s
    e.Atacou();
    CHECK(e.Agora() == Animacao::Atacando);
}

TEST_CASE("Pose: parado, sem nada acontecendo") {
    PoseDoProfessor::Estado e;
    CHECK(e.Agora() == Animacao::Parado);
    e.Passar(1.0f / 60.0f, 0.0f);
    CHECK(e.Agora() == Animacao::Parado);
}

TEST_CASE("Pose: anda quando a rapidez passa do limite, e para com folga") {
    PoseDoProfessor::Estado e;
    const float dt = 1.0f / 60.0f;
    for (int i = 0; i < 30; ++i) e.Passar(dt, 100.0f * dt);   // 100 px/s
    CHECK(e.Agora() == Animacao::Andando);
    // Devagar, mas acima de kParaDeAndar: continua andando.
    for (int i = 0; i < 60; ++i) e.Passar(dt, 25.0f * dt);
    CHECK(e.Agora() == Animacao::Andando);
    for (int i = 0; i < 60; ++i) e.Passar(dt, 0.0f);
    CHECK(e.Agora() == Animacao::Parado);
    // E 25 px/s, de parado, nao chega a kComecaAAndar.
    for (int i = 0; i < 60; ++i) e.Passar(dt, 25.0f * dt);
    CHECK(e.Agora() == Animacao::Parado);
}

TEST_CASE("Pose: um salto nao conta como passo") {
    PoseDoProfessor::Estado e;
    for (int i = 0; i < 5; ++i) e.Passar(1.0f / 60.0f, 200.0f);
    CHECK(e.Agora() == Animacao::Parado);
}

TEST_CASE("Pose: o ataque toca uma vez e espera antes de voltar") {
    PoseDoProfessor::Estado e;
    const float dt = 0.05f;
    e.Atacou();
    CHECK(e.Agora() == Animacao::Atacando);
    for (int i = 0; i < 9; ++i) e.Passar(dt, 0.0f);      // 0.45 s
    CHECK(e.Agora() == Animacao::Atacando);
    e.Passar(dt, 0.0f);                                 // 0.5 s: acabou
    CHECK(e.Agora() == Animacao::Parado);
    e.Atacou();                                         // cedo demais: o fluxo nao prende a pose
    CHECK(e.Agora() == Animacao::Parado);
    for (int i = 0; i < 8; ++i) e.Passar(dt, 0.0f);      // 0.9 s desde o comeco
    e.Atacou();
    CHECK(e.Agora() == Animacao::Atacando);
}

TEST_CASE("Pose: a pergunta segura a pose enquanto chega, e o ataque passa na frente") {
    PoseDoProfessor::Estado e;
    const float dt = 0.1f;
    e.FoiPerguntado();
    CHECK(e.Agora() == Animacao::Perguntado);
    for (int i = 0; i < 20; ++i) {                      // perguntando sem parar
        e.Passar(dt, 0.0f);
        e.FoiPerguntado();
    }
    CHECK(e.Agora() == Animacao::Perguntado);
    e.Atacou();
    CHECK(e.Agora() == Animacao::Atacando);
    for (int i = 0; i < 6; ++i) e.Passar(dt, 0.0f);      // o ataque acaba; a ultima pergunta ainda vale
    CHECK(e.Agora() == Animacao::Perguntado);
    for (int i = 0; i < 3; ++i) e.Passar(dt, 0.0f);      // e passa
    CHECK(e.Agora() == Animacao::Parado);
    // Perguntado e andando: a pergunta aparece.
    for (int i = 0; i < 30; ++i) e.Passar(1.0f / 60.0f, 100.0f / 60.0f);
    e.FoiPerguntado();
    CHECK(e.Agora() == Animacao::Perguntado);
}
