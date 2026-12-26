// As fases extras do Modo Semestre: a emenda delas nas de sempre, e o que muda na conta da nota.

#include "doctest.h"

#include <algorithm>
#include <string>
#include <vector>

#include "../Source/Attacks/FasesExtras.h"
#include "../Source/Regras/Nota.h"

namespace {

    DescricaoDeFase Nova(const std::string& nome, const std::string& proximo, const std::string& anuncio) {
        DescricaoDeFase f;
        f.nome = nome;
        f.proximo = proximo;
        f.anuncio = anuncio;
        return f;
    }

    /// As quatro fases de um professor, na ordem em que o LerFases as da (a dos nomes).
    std::vector<DescricaoDeFase> DeSempre() {
        return {Nova("StateFinal", "StateOne", "final"), Nova("StateOne", "StateTwo", "um"),
                Nova("StateThree", "", "tres"), Nova("StateTwo", "StateThree", "dois")};
    }

    /// E as duas extras dele.
    std::vector<DescricaoDeFase> Extras() {
        return {Nova("StateFive", "", "cinco"), Nova("StateFour", "", "quatro")};
    }

    const DescricaoDeFase* Achar(const std::vector<DescricaoDeFase>& fases, const std::string& nome) {
        const auto it = std::find_if(fases.begin(), fases.end(), [&](const DescricaoDeFase& f) { return f.nome == nome; });
        return it == fases.end() ? nullptr : &*it;
    }

    /// Os titulos das fases na ordem em que a luta as joga, da primeira ate a que nao tem proxima.
    std::vector<std::string> OCaminho(const std::vector<DescricaoDeFase>& fases) {
        std::vector<std::string> titulos;
        for (const DescricaoDeFase* f = Achar(fases, "StateOne"); f && titulos.size() <= fases.size();
             f = Achar(fases, f->proximo)) {
            titulos.push_back(f->anuncio);
        }
        return titulos;
    }

    bool Menciona(const std::vector<std::string>& problemas, const std::string& trecho) {
        return std::any_of(problemas.begin(), problemas.end(),
                           [&](const std::string& p) { return p.find(trecho) != std::string::npos; });
    }
}

TEST_CASE("FasesExtras: a luta passa por elas depois da terceira, na ordem") {
    using Titulos = std::vector<std::string>;
    const auto nenhuma = FasesExtras::Juntar(DeSempre(), Extras(), 0);
    CHECK(nenhuma.extras == 0);
    CHECK(nenhuma.fases.size() == 4);
    CHECK(OCaminho(nenhuma.fases) == Titulos{"um", "dois", "tres"});

    const auto uma = FasesExtras::Juntar(DeSempre(), Extras(), 1);
    CHECK(uma.extras == 1);
    CHECK(uma.fases.size() == 5);
    CHECK(OCaminho(uma.fases) == Titulos{"um", "dois", "tres", "quatro"});
    CHECK(Achar(uma.fases, "StateFive") == nullptr);

    const auto duas = FasesExtras::Juntar(DeSempre(), Extras(), 2);
    CHECK(duas.extras == 2);
    CHECK(OCaminho(duas.fases) == Titulos{"um", "dois", "tres", "quatro", "cinco"});
    // A prova final segue como estava, e o conjunto fecha.
    REQUIRE(Achar(duas.fases, "StateFinal") != nullptr);
    CHECK(Achar(duas.fases, "StateFinal")->anuncio == "final");
    CHECK(Achar(duas.fases, "StateFinal")->proximo == "StateOne");
    CHECK(ValidarTransicoes(duas.fases, "teste").empty());
}

TEST_CASE("FasesExtras: a ultima fica com o fim que era o da terceira") {
    auto base = DeSempre();
    for (DescricaoDeFase& f : base) {
        if (f.nome == "StateThree") f.proximo = "StateFinal";
    }
    const auto c = FasesExtras::Juntar(base, Extras(), 2);
    CHECK(Achar(c.fases, "StateThree")->proximo == "StateFour");
    CHECK(Achar(c.fases, "StateFour")->proximo == "StateFive");
    CHECK(Achar(c.fases, "StateFive")->proximo == "StateFinal");
}

TEST_CASE("FasesExtras: com menos do que a prova pede, entram as que ha") {
    // Sem arquivo nenhum, o professor joga as de sempre.
    const auto semArquivo = FasesExtras::Juntar(DeSempre(), {}, 2);
    CHECK(semArquivo.extras == 0);
    CHECK(OCaminho(semArquivo.fases).size() == 3);

    // So a quarta escrita.
    const auto soUma = FasesExtras::Juntar(DeSempre(), {Nova("StateFour", "", "quatro")}, 2);
    CHECK(soUma.extras == 1);
    CHECK(OCaminho(soUma.fases).back() == "quatro");

    // So a quinta: sem a quarta, ela nao tem por onde entrar.
    CHECK(FasesExtras::Juntar(DeSempre(), {Nova("StateFive", "", "cinco")}, 2).extras == 0);

    // Um chefe sem a terceira (o tutorial) nao ganha nenhuma.
    const std::vector<DescricaoDeFase> curto = {Nova("StateFinal", "", "final"), Nova("StateOne", "StateFinal", "um")};
    const auto c = FasesExtras::Juntar(curto, Extras(), 1);
    CHECK(c.extras == 0);
    CHECK(c.fases.size() == 2);
}

TEST_CASE("FasesExtras: o que se confere no arquivo delas") {
    CHECK(FasesExtras::Conferir(Extras()).empty());
    CHECK(FasesExtras::Conferir({}).empty());
    CHECK(Menciona(FasesExtras::Conferir({Nova("StateTwo", "", "")}), "\"StateTwo\" nao e uma fase extra"));
    CHECK(Menciona(FasesExtras::Conferir({Nova("StateFive", "", "")}), "\"StateFive\" sem \"StateFour\""));
    CHECK(Menciona(FasesExtras::Conferir({Nova("StateFour", "StateFinal", "")}), "\"proximo\""));
}

TEST_CASE("FasesExtras: a nota decide no fim da ultima, e o bonus da fase limpa se reparte") {
    CHECK(std::string(FasesExtras::UltimaRegular(0)) == "StateThree");
    CHECK(std::string(FasesExtras::UltimaRegular(1)) == "StateFour");
    CHECK(std::string(FasesExtras::UltimaRegular(2)) == "StateFive");

    // Todas limpas pagam o mesmo, com ou sem extras; a prova final paga o dela inteiro.
    for (int extras = 0; extras <= 2; ++extras) {
        CAPTURE(extras);
        const auto c = FasesExtras::Juntar(DeSempre(), Extras(), extras);
        float soma = 0.0f;
        for (const DescricaoDeFase& f : c.fases) {
            if (f.nome != "StateFinal") soma += Nota::kBonusDeFaseLimpa * FasesExtras::FatorDaFaseLimpa(f.nome, extras);
        }
        CHECK(soma == doctest::Approx(3.0f * Nota::kBonusDeFaseLimpa));
        CHECK(FasesExtras::FatorDaFaseLimpa("StateFinal", extras) == doctest::Approx(1.0f));
    }
}
