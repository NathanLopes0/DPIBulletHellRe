//
// Os sequenciadores da final do Luizinho: as excecoes.
//

#include "Excecao.h"

#include <algorithm>
#include <cmath>

namespace Excecao {

    namespace {
        Quadro Chamada(const std::string& funcao) { return Quadro{funcao, std::nullopt, false}; }
        Quadro Except(const std::string& funcao, const Tipo t) { return Quadro{funcao, t, false}; }
        Quadro Finally(const std::string& funcao) { return Quadro{funcao, std::nullopt, true}; }

        const char* const kPonto = " · ";
        const char* const kSeta = " → ";
    }

    Tipo Pai(const Tipo t) {
        switch (t) {
            case Tipo::EAccessViolation:
            case Tipo::EDivByZero:       return Tipo::EExternal;
            default: return Tipo::Exception;
        }
    }

    bool EhUm(const Tipo t, const Tipo base) {
        Tipo atual = t;
        while (true) {
            if (atual == base) return true;
            if (atual == Tipo::Exception) return false;
            atual = Pai(atual);
        }
    }

    std::string Nome(const Tipo t) {
        switch (t) {
            case Tipo::Exception:        return "Exception";
            case Tipo::EInOutError:          return "EInOutError";
            case Tipo::EExternal:     return "EExternal";
            case Tipo::EAccessViolation: return "EAccessViolation";
            case Tipo::EDivByZero:       return "EDivByZero";
            case Tipo::EReprovado:       return "EReprovado";
        }
        return "";
    }

    Rodada RodadaDaVez(const int k) {
        switch (((k % kRodadas) + kRodadas) % kRodadas) {
            // O except de F trata a EInOutError: so H e G caem, e o finally de G roda.
            case 0: return {{Except("programa", Tipo::Exception), Except("F", Tipo::EInOutError), Finally("G"), Chamada("H")},
                            Tipo::EInOutError};
            // A mesma pilha, outra excecao: F nao a trata, e ela vai ate o programa.
            case 1: return {{Except("programa", Tipo::Exception), Except("F", Tipo::EInOutError), Finally("G"), Chamada("H")},
                            Tipo::EAccessViolation};
            // A hierarquia: o except de EExternal trata a EAccessViolation.
            case 2: return {{Chamada("programa"), Except("F", Tipo::EExternal), Chamada("H")},
                            Tipo::EAccessViolation};
            // Ninguem trata: a pilha inteira cai, e o programa aborta.
            case 3: return {{Chamada("programa"), Finally("F"), Except("G", Tipo::EInOutError), Chamada("H")},
                            Tipo::EAccessViolation};
            // A repescagem e um except.
            default: return {{Except("programa", Tipo::EReprovado), Chamada("F"), Chamada("H")}, Tipo::EReprovado};
        }
    }

    std::vector<Passo> Propagar(const Rodada& r) {
        std::vector<Passo> passos;
        const int ultimo = static_cast<int>(r.pilha.size()) - 1;
        for (int i = ultimo; i >= 0; --i) {
            const Quadro& q = r.pilha[static_cast<size_t>(i)];
            const float quando = static_cast<float>(ultimo - i) * kPorQuadro;
            if (q.captura && EhUm(r.lancada, *q.captura)) {
                passos.push_back({i, Acontece::Captura, quando});
                return passos;
            }
            if (q.finally) passos.push_back({i, Acontece::Finally, quando});
            passos.push_back({i, Acontece::Desempilha, quando});
        }
        passos.push_back({-1, Acontece::Escapa, static_cast<float>(ultimo) * kPorQuadro});
        return passos;
    }

    int QuemCaptura(const Rodada& r) {
        for (const Passo& p : Propagar(r)) if (p.o == Acontece::Captura) return p.quadro;
        return -1;
    }

    std::string Rotulo(const Quadro& q) {
        std::string texto = q.funcao;
        if (q.captura) texto += std::string(kPonto) + "except on " + Nome(*q.captura);
        if (q.finally) texto += std::string(kPonto) + "finally";
        return texto;
    }

    std::string PlacarDasChamadas(const Rodada& r) {
        std::string texto;
        for (size_t i = 0; i < r.pilha.size(); ++i) {
            if (i > 0) texto += kSeta;
            texto += r.pilha[i].funcao;
        }
        return texto;
    }

    std::string PlacarDoLancamento(const Rodada& r) {
        const std::string quem = r.pilha.empty() ? std::string("programa") : r.pilha.back().funcao;
        return PlacarDasChamadas(r) + "\n" + quem + ": " + Comando(r.lancada);
    }

    std::string PlacarDoDesfecho(const Rodada& r) {
        const int k = QuemCaptura(r);
        if (k < 0) return Comando(r.lancada) + "\nAn unhandled exception occurred: " + Nome(r.lancada);
        const Quadro& q = r.pilha[static_cast<size_t>(k)];
        const std::string linha = Comando(r.lancada);
        if (r.lancada == Tipo::EReprovado) return linha + "\nexcept on EReprovado do repescagem;";
        return linha + "\n" + Nome(r.lancada) + " capturada " + (k == 0 ? "no " : "em ") + q.funcao;
    }

    std::string Comando(const Tipo t) {
        switch (t) {
            case Tipo::EAccessViolation: return "p^ := 60;  { p = nil }";
            case Tipo::EDivByZero:       return "nota := nota div n;  { n = 0 }";
            case Tipo::EInOutError:      return "reset(prova);  { sem o arquivo }";
            case Tipo::EReprovado:       return "raise EReprovado.Create('nota < 60');";
            case Tipo::Exception:
            case Tipo::EExternal:        break;
        }
        return "raise " + Nome(t) + ".Create('erro');";
    }

    std::string CaraDaExcecao(const Tipo t) {
        return Nome(t);
    }

    Retangulo Faixa(const int k, const float largura) {
        return {kMargem, kTopoDaPilha + static_cast<float>(k) * (kAlturaDaFaixa + kEntreFaixas),
                largura - 2.0f * kMargem, kAlturaDaFaixa};
    }

    std::vector<float> Cortina(const float xDoAluno, const float largura, const float entre) {
        const float passo = std::max(1.0f, entre);
        const float de = kMargem;
        const float ate = largura - kMargem;
        const float meio = std::clamp(xDoAluno, de, ate);
        float x = meio - std::floor((meio - de) / passo) * passo;
        std::vector<float> xs;
        for (; x <= ate + 0.01f; x += passo) xs.push_back(x);
        return xs;
    }

    Degrau DegrauDo(const Dificuldade::Nivel n) {
        Degrau d;
        d.entreDestrocos = Dificuldade::Escolher(n, kEntreDestrocos, 52.0f);
        d.rapidez = Dificuldade::Escolher(n, 1.0f, 1.2f);
        return d;
    }
    Rodada Gerar(Variacao::Sorteio& s) {
        static const char* const kFuncoes[] = {"programa", "F", "G", "H"};
        static const std::vector<Tipo> kLancaveis = {Tipo::EInOutError, Tipo::EDivByZero,
                                                     Tipo::EAccessViolation};
        static const std::vector<Tipo> kCapturaveis = {Tipo::Exception, Tipo::EInOutError,
                                                       Tipo::EExternal, Tipo::EAccessViolation};
        Rodada r;
        const int n = s.Inteiro(3, kMaiorPilha);
        for (int i = 0; i < n; ++i) {
            Quadro q = Chamada(kFuncoes[i]);
            const bool lanca = (i == n - 1);
            if (!lanca && s.Chance(0.5f)) q.captura = s.Um(kCapturaveis);
            q.finally = s.Chance(lanca ? 0.25f : 0.35f);
            r.pilha.push_back(q);
        }
        r.lancada = s.Um(kLancaveis);
        return r;
    }

    Rodada RodadaDaLuta(Variacao::Sorteio& s, const int k) {
        if (((k % kRodadas) + kRodadas) % kRodadas == kRodadas - 1) return RodadaDaVez(kRodadas - 1);
        return Gerar(s);
    }
}
