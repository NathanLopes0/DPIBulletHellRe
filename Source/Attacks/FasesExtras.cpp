//
// As fases extras do Modo Semestre: as que o professor ganha entre a terceira e a prova final.
//

#include "FasesExtras.h"

#include <algorithm>

namespace FasesExtras {

    namespace {

        constexpr const char* kTerceira = "StateThree";
        constexpr const char* kFinal = "StateFinal";
        constexpr float kRegularesDeSempre = 3.0f;

        const DescricaoDeFase* Achar(const std::vector<DescricaoDeFase>& fases, const std::string& nome) {
            for (const DescricaoDeFase& f : fases) {
                if (f.nome == nome) return &f;
            }
            return nullptr;
        }
    }

    const std::vector<std::string>& Nomes() {
        static const std::vector<std::string> nomes = {"StateFour", "StateFive"};
        return nomes;
    }

    std::vector<std::string> Conferir(const std::vector<DescricaoDeFase>& extras) {
        std::vector<std::string> problemas;
        for (const DescricaoDeFase& f : extras) {
            if (std::find(Nomes().begin(), Nomes().end(), f.nome) == Nomes().end()) {
                problemas.push_back("\"" + f.nome + "\" nao e uma fase extra: elas sao \"" + Nomes().front() +
                                    "\" e \"" + Nomes().back() + "\"");
            }
            if (!f.proximo.empty()) {
                problemas.push_back("a fase extra \"" + f.nome + "\" escreve \"proximo\": a ordem e a dos nomes, e o "
                                    "que vem depois dela depende de quantas a prova pede");
            }
        }
        // A extra que falta corta as seguintes.
        for (std::size_t k = 1; k < Nomes().size(); ++k) {
            if (Achar(extras, Nomes()[k]) && !Achar(extras, Nomes()[k - 1])) {
                problemas.push_back("ha \"" + Nomes()[k] + "\" sem \"" + Nomes()[k - 1] + "\": ela nunca entra");
            }
        }
        return problemas;
    }

    Conjunto Juntar(const std::vector<DescricaoDeFase>& base, const std::vector<DescricaoDeFase>& extras,
                    const int quantas) {
        Conjunto c;
        c.fases = base;

        std::string anterior = kTerceira;
        const DescricaoDeFase* terceira = Achar(base, kTerceira);
        if (!terceira) return c;
        const std::string fim = terceira->proximo;

        for (const std::string& nome : Nomes()) {
            const DescricaoDeFase* extra = Achar(extras, nome);
            if (c.extras >= quantas || !extra) break;
            for (DescricaoDeFase& f : c.fases) {
                if (f.nome == anterior) f.proximo = nome;
            }
            c.fases.push_back(*extra);
            c.fases.back().proximo = fim;
            anterior = nome;
            ++c.extras;
        }
        return c;
    }

    const char* UltimaRegular(const int extras) {
        if (extras <= 0) return kTerceira;
        return Nomes()[std::min(static_cast<std::size_t>(extras), Nomes().size()) - 1].c_str();
    }

    float FatorDaFaseLimpa(const std::string& fase, const int extras) {
        if (extras <= 0 || fase == kFinal) return 1.0f;
        return kRegularesDeSempre / (kRegularesDeSempre + static_cast<float>(extras));
    }
}
