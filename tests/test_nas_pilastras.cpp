// A formatura nas Quatro Pilastras: a cena de quem passa no TCC.

#include "doctest.h"

#include "../Source/Aluno/Progresso.h"
#include "../Source/Curso/Materias.h"
#include "../Source/Interface/NasPilastras.h"
#include "../Source/Interface/Resultado.h"

#include <algorithm>
#include <cmath>

using namespace NasPilastras;

namespace {
    constexpr float kQuadro = 1.0f / 60.0f;

    Materias::Lista Curso() {
        const auto materia = [](const char* codigo, const char* chefe) {
            Materias::Materia m;
            m.codigo = codigo;
            m.chefe = chefe;
            return m;
        };
        Materias::Lista l;
        l.materias = {materia("INF110", "andre"), materia("INF213", "salles"), materia("TCC", "hugo"),
                      materia("INF425", "daniel"), materia("INF216", "ferreira"), materia("INF191", "generico"),
                      materia("INF999", "")};
        l.materias[3].optativa = true;
        l.materias[4].optativa = l.materias[4].secreta = true;
        l.materias[5].tutorial = true;
        return l;
    }
    constexpr int kSalles = 1, kTcc = 2, kOptativa = 3, kFerreira = 4, kTutorial = 5, kSemChefe = 6;

    Progresso Aprovado(const std::vector<int>& materias) {
        Progresso p;
        for (const int m : materias) p.RegistrarNota(m, 80.0f, Dificuldade::Nivel::Normal);
        return p;
    }
}

TEST_CASE("NasPilastras: a luta some, a avenida aparece, e tudo vem na ordem") {
    CHECK(Cobertura(0.0f) == doctest::Approx(0.0f));
    CHECK_FALSE(NaAvenida(0.0f));
    // A troca e por baixo dos blocos, com a tela inteira coberta.
    float t = 0.0f;
    while (!NaAvenida(t)) t += 0.001f;
    CHECK(Cobertura(t) > 0.98f);
    CHECK(Cobertura(1.0f) == doctest::Approx(0.0f));

    CHECK(kMarcha < kChega);
    CHECK(kChega < kCapelo);
    CHECK(kCapelo < kDiploma);
    CHECK(kDiploma < kFim);
    // Curta: menos de seis segundos, e o botao vale quase desde o comeco, depois da trava do resultado.
    CHECK(kFim < 6.0f);
    CHECK(kPodePular < 1.0f);
    CHECK(kPodePular >= Resultado::kTravaDoMenu);
}

TEST_CASE("NasPilastras: cada luminaria acende na vez dela, e todas estao acesas quando o aluno chega") {
    for (int k = 0; k < kPilastras; ++k) {
        CHECK(LuminariaDe(k, Acende(k) - kQuadro) == Luminaria::Apagada);
        CHECK(LuminariaDe(k, Acende(k)) == Luminaria::Clarao);
        CHECK(LuminariaDe(k, kChega) == Luminaria::Acesa);
        CHECK(LuminariaDe(k, kFim) == Luminaria::Acesa);
        // O clarao passa antes de a proxima acender.
        CHECK(LuminariaDe(k, Acende(k + 1)) == Luminaria::Acesa);
        if (k > 0) CHECK(Acende(k) > Acende(k - 1));
        if (k > 0) CHECK(XDaPilastra(k) > XDaPilastra(k - 1));
    }
    CHECK(Acende(kPilastras - 1) < kChega);
    // Duas de cada lado da avenida.
    CHECK(XDaPilastra(0) + XDaPilastra(3) == doctest::Approx(2.0f * kMeioDaTela));
    CHECK(XDaPilastra(1) + XDaPilastra(2) == doctest::Approx(2.0f * kMeioDaTela));
}

TEST_CASE("NasPilastras: o aluno vem de baixo da tela, passa entre as pilastras do meio e para do outro lado") {
    for (const int quantos : {1, 2}) {
        for (int quem = 0; quem < quantos; ++quem) {
            const Vector2 comeco = PesDoAluno(quem, quantos, 0.0f), fim = PesDoAluno(quem, quantos, kChega);
            CHECK(comeco.y > 800.0f + 90.0f);
            CHECK(fim.y < kChaoDasPilastras);
            CHECK(PesDoAluno(quem, quantos, 60.0f).y == doctest::Approx(fim.y));
            CHECK(fim.x > XDaPilastra(1) + 80.0f);
            CHECK(fim.x < XDaPilastra(2) - 80.0f);
            float antes = comeco.y;
            for (float t = 0.0f; t < kChega; t += kQuadro) {
                const float y = PesDoAluno(quem, quantos, t).y;
                CHECK(y <= antes);
                antes = y;
            }
        }
    }
    CHECK(PesDoAluno(0, 1, 0.0f).x == doctest::Approx(kMeioDaTela));
    // Lado a lado, sem um por cima do outro.
    CHECK(PesDoAluno(1, 2, 0.0f).x - PesDoAluno(0, 2, 0.0f).x > 80.0f);
    // So pula na festa.
    CHECK(PuloDoAluno(kDiploma - kQuadro) == doctest::Approx(0.0f));
    CHECK(PuloDoAluno(kDiploma + kBatida) > 10.0f);
}

TEST_CASE("NasPilastras: o capelo e o diploma saem da mao de quem joga e chegam no aluno, um depois do outro") {
    const Vector2 mao(480.0f, 330.0f), aluno(600.0f, 440.0f);
    const auto confere = [&](Arremesso (*em)(float, const Vector2&, const Vector2&), const float chega) {
        CHECK_FALSE(em(0.0f, mao, aluno).voando);
        CHECK_FALSE(em(0.0f, mao, aluno).chegou);
        const Arremesso meio = em(chega - kBatida, mao, aluno);
        CHECK(meio.voando);
        CHECK(meio.onde.x > mao.x);
        CHECK(meio.onde.x < aluno.x);
        // Em arco: passa por cima dos dois.
        CHECK(meio.onde.y < mao.y);
        const Arremesso fim = em(chega + kQuadro, mao, aluno);
        CHECK(fim.chegou);
        CHECK_FALSE(fim.voando);
        CHECK(fim.onde.x == doctest::Approx(aluno.x));
        CHECK(fim.onde.y == doctest::Approx(aluno.y));
    };
    confere(CapeloEm, kCapelo);
    confere(DiplomaEm, kDiploma);
    // So um no ar de cada vez.
    for (float t = 0.0f; t < kFim; t += kQuadro) {
        const bool osDois = CapeloEm(t, mao, aluno).voando && DiplomaEm(t, mao, aluno).voando;
        CHECK_FALSE(osDois);
    }
    CHECK_FALSE(CapeloEm(kChega - kQuadro, mao, aluno).voando);
}

TEST_CASE("NasPilastras: so vem os professores das materias em que o aluno ja passou, e o orientador entrega o diploma") {
    const Materias::Lista curso = Curso();
    Progresso aluno = Aprovado({0, kSalles, kTcc, kTutorial, kSemChefe});
    // Reprovar nao basta: o da optativa nao vem.
    aluno.RegistrarNota(kOptativa, 40.0f, Dificuldade::Nivel::Normal);
    const Convidados c = Convidar(curso, {&aluno}, kTcc, kSalles);
    CHECK(c.capelo == kTcc);
    CHECK(c.diploma == kSalles);
    // Sem quem ja entrega, sem o do tutorial e sem a materia que nao tem professor em jogo.
    CHECK(c.outros == std::vector<int>{0});

    // Na dupla, basta um dos dois ter passado, e ninguem vem duas vezes.
    const Progresso parceiro = Aprovado({0, kOptativa, kTcc});
    CHECK(Convidar(curso, {&aluno, &parceiro}, kTcc, kSalles).outros == std::vector<int>{0, kOptativa});
    CHECK(Convidar(curso, {&parceiro, &aluno}, kTcc, kSalles).outros == std::vector<int>{0, kOptativa});

    // Sem orientador, quem entrega o diploma e o da primeira materia aprovada, na ordem do curso.
    for (const int ninguem : {-1, kTcc}) {
        const Convidados sem = Convidar(curso, {&aluno}, kTcc, ninguem);
        CHECK(sem.capelo == kTcc);
        CHECK(sem.diploma == 0);
        CHECK(sem.outros == std::vector<int>{kSalles});
    }

    // So com o TCC, o professor dele entrega os dois; com orientador, vem os dois.
    const Progresso soOTcc = Aprovado({kTcc});
    const Convidados um = Convidar(curso, {&soOTcc}, kTcc, -1);
    CHECK(um.capelo == kTcc);
    CHECK(um.diploma == kTcc);
    CHECK(um.outros.empty());
    CHECK(Convidar(curso, {&soOTcc}, kTcc, kSalles).diploma == kSalles);
}

TEST_CASE("NasPilastras: o professor da materia secreta so vem para quem ja passou com ele") {
    const Materias::Lista curso = Curso();
    const Progresso conhece = Aprovado({kTcc, kFerreira}), naoConhece = Aprovado({kTcc});
    const auto veio = [&](const std::vector<const Progresso*>& alunos) {
        const Convidados c = Convidar(curso, alunos, kTcc, kSalles);
        return std::count(c.outros.begin(), c.outros.end(), kFerreira) == 1;
    };
    CHECK(veio({&conhece}));
    CHECK_FALSE(veio({&naoConhece}));
    // Na dupla, a festa nao conta o segredo ao parceiro.
    CHECK_FALSE(veio({&conhece, &naoConhece}));
    CHECK(veio({&conhece, &conhece}));
    // Quem orientou ja lutou ao lado deles: vem sempre.
    CHECK(Convidar(curso, {&conhece, &naoConhece}, kTcc, kFerreira).diploma == kFerreira);
}

TEST_CASE("NasPilastras: cada professor tem o seu lugar, a vista e longe do caminho") {
    std::vector<Lugar> lugares{LugarDoCapelo(), LugarDoDiploma()};
    for (int k = 0; k < kOutros; ++k) lugares.push_back(LugarDoConvidado(k));
    constexpr float kMeioCorpo = 32.0f, kMeioRosto = 26.0f, kMeiaPilastra = 50.0f;
    for (std::size_t i = 0; i < lugares.size(); ++i) {
        const Lugar& l = lugares[i];
        CHECK(l.pes.x > 0.0f);
        CHECK(l.pes.x < 2.0f * kMeioDaTela);
        // Do outro lado das pilastras, e com o rosto inteiro fora de tras delas.
        CHECK(l.pes.y < kChaoDasPilastras);
        for (int k = 0; k < kPilastras; ++k) CHECK(std::fabs(l.pes.x - XDaPilastra(k)) >= kMeioRosto + kMeiaPilastra);
        // Na mesma fila, ninguem na frente do rosto de ninguem; na da frente, nem do corpo.
        const float vao = 2.0f * (l.atras ? kMeioRosto : kMeioCorpo);
        for (std::size_t j = 0; j < i; ++j) {
            if (lugares[j].atras == l.atras) CHECK(std::fabs(l.pes.x - lugares[j].pes.x) >= vao);
        }
    }
    // O caminho dos alunos, sozinho ou em dupla, fica livre na fila da frente.
    for (const int quantos : {1, 2}) {
        for (int quem = 0; quem < quantos; ++quem) {
            for (const Lugar& l : lugares) {
                if (!l.atras) CHECK(std::fabs(l.pes.x - PesDoAluno(quem, quantos, kChega).x) > kMeioCorpo + 24.0f);
            }
        }
    }
}

TEST_CASE("NasPilastras: os professores esperam, quem joga levanta os bracos, e todos comemoram juntos") {
    int acenando = 0;
    for (int k = 0; k < kOutros; ++k) {
        CHECK(GestoDoConvidado(k, 0.5f) == Gesto::Esperando);
        CHECK(GestoDoConvidado(k, kChega) != Gesto::Comemorando);
        if (GestoDoConvidado(k, kCapelo) == Gesto::Acenando) ++acenando;
        CHECK(GestoDoConvidado(k, kDiploma + 0.4f) == Gesto::Comemorando);
        CHECK(PuloDoProfessor(k, kDiploma) == doctest::Approx(0.0f));
        float maior = 0.0f;
        for (float t = kDiploma; t < kFim; t += kQuadro) {
            const float p = PuloDoProfessor(k, t);
            CHECK(p >= 0.0f);
            CHECK(p <= kMaiorPulo);
            maior = std::max(maior, p);
        }
        CHECK(maior >= 0.45f * kMaiorPulo);
    }
    // Uns acenam, outros so esperam.
    CHECK(acenando > 0);
    CHECK(acenando < kOutros);
    for (const bool osDois : {false, true}) {
        CHECK(GestoDoCapelo(kChega - kQuadro, osDois) == Gesto::Esperando);
        CHECK(GestoDoCapelo(kChega + kBatida, osDois) == Gesto::Comemorando);
        // Com o diploma no ar, so fica de bracos levantados se foi ele quem jogou.
        CHECK(GestoDoCapelo(kCapelo + kBatida, osDois) == (osDois ? Gesto::Comemorando : Gesto::Esperando));
        CHECK(GestoDoCapelo(kFim, osDois) == Gesto::Comemorando);
    }
    CHECK(GestoDoDiploma(kCapelo - kQuadro) == Gesto::Esperando);
    CHECK(GestoDoDiploma(kCapelo + kBatida) == Gesto::Comemorando);
}

TEST_CASE("NasPilastras: o papel picado comeca com a festa e continua caindo") {
    CHECK(PapelPicado(kDiploma - kQuadro, 1200.0f, 800.0f).empty());
    for (const float t : {kDiploma + 1.0f, kFim, kFim + 20.0f}) {
        const std::vector<Papel> papeis = PapelPicado(t, 1200.0f, 800.0f);
        CHECK(papeis.size() == static_cast<std::size_t>(kPapeis));
        for (const Papel& p : papeis) {
            CHECK(p.cor >= 0);
            CHECK(p.cor < kCoresDoPapel);
            CHECK(p.onde.y >= -16.0f);
            CHECK(p.onde.y <= 816.0f);
        }
    }
}
