//
// A tela de resultado da batalha: o resumo e o que fazer em seguida.
//

#include "Resultado.h"
#include "../Regras/Nota.h"

#include <cstdio>

namespace Resultado {

    namespace {
        /// Com duas casas e ponto, como a barra da nota.
        std::string Nota(const float n) {
            char b[16];
            std::snprintf(b, sizeof(b), "%.2f", static_cast<double>(n));
            return b;
        }
    }

    const char* Texto(const Opcao o) {
        switch (o) {
            case Opcao::TentarDeNovo: return "Tentar de novo";
            case Opcao::Voltar:       return "Voltar às matérias";
        }
        return "";
    }

    int Mover(const int atual, const int passo) {
        const int r = (atual + passo) % kQuantas;
        return r < 0 ? r + kQuantas : r;
    }

    const char* Titulo(const bool aprovado) {
        return aprovado ? "APROVADE!" : "REPROVADE";
    }

    bool Formou(const Resumo& r) {
        // So quem passou se forma; a batalha nem preenche a lista de quem reprovou.
        return r.aprovado && !r.formados.empty();
    }

    const char* Titulo(const Resumo& r) {
        return Formou(r) ? "FORMADE!" : Titulo(r.aprovado);
    }

    namespace {
        /// A linha logo antes das causas: a fase em que a nota mais caiu, ou a frase do chefe.
        bool TemLinhaDaFase(const Resumo& r) {
            return !r.aprovado && (r.piorFase || !r.fraseDoFim.empty());
        }
        /// As linhas de antes da devolutiva: as de sempre - tres sem ficha, quatro com -, a da formatura, a
        /// das mencoes, a do rival e a do semestre.
        int AntesDaDevolutiva(const Resumo& r) {
            return (r.temFicha ? 4 : 3) + (Formou(r) ? 1 : 0) + (LinhaDasMencoes(r) >= 0 ? 1 : 0) +
                   (LinhaDoRival(r) >= 0 ? 1 : 0) + (LinhaDoSemestre(r) >= 0 ? 1 : 0);
        }
    }

    bool NovoRecorde(const Resumo& r) {
        if (!r.temFicha) return false;
        if (::Nota::ECheia(r.nota) && ::Nota::ECheia(r.recordeAntes)) return r.extra >= r.extraAntes + 0.05f;
        return r.nota >= r.recordeAntes + 0.01f;
    }

    namespace {
        /// A nota com a extra ao lado, quando ela e um 100 com extra: "100.00  +37.5".
        std::string ComExtra(const float nota, const float extra) {
            if (!::Nota::ECheia(nota) || extra <= 0.0f) return Nota(nota);
            return Nota(nota) + "  " + ::Nota::TextoDaExtra(extra);
        }
    }

    std::vector<std::string> Linhas(const Resumo& r) {
        std::vector<std::string> linhas;
        linhas.push_back("Nota final: " + ComExtra(r.nota, r.extra) +
                         (r.provaDaSemana.empty() ? "" : "  ·  prova da semana: " + r.provaDaSemana));
        if (NovoRecorde(r)) {
            linhas.push_back("NOVO RECORDE!");
        } else if (r.temFicha) {
            linhas.push_back("Recorde: " + ComExtra(r.recordeAntes, r.extraAntes));
        }
        linhas.push_back("Fases limpas: " + std::to_string(r.fasesLimpas));
        linhas.push_back("Acertos sofridos: " + std::to_string(r.acertosSofridos));
        if (Formou(r)) {
            // No solo e "voce"; na dupla, os dois ou o nome de quem se formou agora (o outro ja tinha).
            const std::string quem = r.partes.size() < 2 ? "Você"
                                   : r.formados.size() >= 2 ? "A dupla" : r.formados.front();
            // "Para sempre" so quando ficou na ficha.
            linhas.push_back(quem + " ganhou o chapéu de formatura" +
                             (r.formaturaGravada ? ", para sempre." : "."));
        }
        if (LinhaDasMencoes(r) >= 0) linhas.push_back(r.mencoes);
        if (LinhaDoRival(r) >= 0) linhas.push_back(r.rival);
        if (LinhaDoSemestre(r) >= 0) linhas.push_back(r.semestre);
        // A devolutiva: so de quem reprovou.
        if (TemLinhaDaFase(r)) {
            linhas.push_back(!r.fraseDoFim.empty() ? r.fraseDoFim : Devolutiva::LinhaDaFase(*r.piorFase));
        }
        if (LinhaDasCausas(r) >= 0) linhas.emplace_back("");
        for (size_t i = 0; i < r.partes.size(); ++i) {
            const Devolutiva::Parte& p = r.partes[i];
            if (LinhasPorParte(r) == 2) {
                linhas.push_back(p.quem + ", " + r.titulos[i]);
                linhas.push_back(Devolutiva::NumerosDaParte(p));
            } else {
                linhas.push_back(Devolutiva::LinhaDaParte(p));
            }
        }
        return linhas;
    }

    int LinhasPorParte(const Resumo& r) {
        return !r.partes.empty() && r.titulos.size() == r.partes.size() ? 2 : 1;
    }

    int LinhaDasCausas(const Resumo& r) {
        if (r.aprovado || r.causas.empty()) return -1;
        return AntesDaDevolutiva(r) + (TemLinhaDaFase(r) ? 1 : 0);
    }

    int LinhaDaFraseDoFim(const Resumo& r) {
        return r.aprovado || r.fraseDoFim.empty() ? -1 : AntesDaDevolutiva(r);
    }

    int LinhaDaParte(const Resumo& r, const size_t quem) {
        if (quem >= r.partes.size()) return -1;
        const int antes = AntesDaDevolutiva(r) + (TemLinhaDaFase(r) ? 1 : 0) + (LinhaDasCausas(r) >= 0 ? 1 : 0);
        return antes + static_cast<int>(quem) * LinhasPorParte(r);
    }

    int LinhaDaFormatura(const Resumo& r) {
        // Logo depois das de sempre (tres sem ficha, quatro com): quem passou nao tem devolutiva.
        if (!Formou(r)) return -1;
        return r.temFicha ? 4 : 3;
    }

    int LinhaDasMencoes(const Resumo& r) {
        if (!r.aprovado || r.mencoes.empty()) return -1;
        return (r.temFicha ? 4 : 3) + (Formou(r) ? 1 : 0);
    }

    int LinhaDoRival(const Resumo& r) {
        if (r.rival.empty()) return -1;
        return (r.temFicha ? 4 : 3) + (Formou(r) ? 1 : 0) + (LinhaDasMencoes(r) >= 0 ? 1 : 0);
    }

    int LinhaDoSemestre(const Resumo& r) {
        if (r.semestre.empty()) return -1;
        return (r.temFicha ? 4 : 3) + (Formou(r) ? 1 : 0) + (LinhaDasMencoes(r) >= 0 ? 1 : 0) +
               (LinhaDoRival(r) >= 0 ? 1 : 0);
    }

    int LinhaEmDestaque(const Resumo& r) {
        // A segunda, logo abaixo da nota que bateu o recorde (Linhas).
        return NovoRecorde(r) ? 1 : -1;
    }

    bool VoltaSozinha(const bool arcade, const float segundosNaTela, const bool haRevelacao) {
        if (haRevelacao) return segundosNaTela >= kEsperaDaRevelacao;
        return arcade && segundosNaTela >= kEsperaNoGabinete;
    }
}
