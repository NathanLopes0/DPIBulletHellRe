//
// A fase 2 do Mauro: o fluxo maximo e o corte minimo.
//

#include "FluxoEmRede.h"

#include <algorithm>
#include <limits>
#include <queue>

namespace FluxoEmRede {

    namespace {
        /// Quem se alcanca da fonte pelo que ainda cabe, e por onde: o passo de cada no ('arco' e se foi na mao
        /// dele). Quem nao se alcanca fica com 'arco' -1.
        struct Passo {
            int arco = -1;
            bool naMao = true;
        };
        std::vector<Passo> Alcancar(const std::vector<Arco>& arcos, const std::vector<int>& passa, std::vector<bool>& visto) {
            std::vector<Passo> passos(kNos);
            visto.assign(kNos, false);
            visto[kFonte] = true;
            std::queue<int> fila;
            fila.push(kFonte);
            while (!fila.empty()) {
                const int no = fila.front();
                fila.pop();
                for (std::size_t i = 0; i < arcos.size(); ++i) {
                    const Arco& a = arcos[i];
                    const bool ida = a.de == no && passa[i] < a.capacidade;
                    const bool volta = a.para == no && passa[i] > 0;
                    const int outro = ida ? a.para : a.de;
                    if ((!ida && !volta) || visto[static_cast<std::size_t>(outro)]) continue;
                    visto[static_cast<std::size_t>(outro)] = true;
                    passos[static_cast<std::size_t>(outro)] = {static_cast<int>(i), ida};
                    fila.push(outro);
                }
            }
            return passos;
        }
    }

    Fluxo Maximo(const std::vector<Arco>& arcos) {
        // Ford-Fulkerson, pelo caminho mais curto (Edmonds-Karp).
        Fluxo f;
        f.porArco.assign(arcos.size(), 0);
        std::vector<bool> visto;
        while (true) {
            const std::vector<Passo> passos = Alcancar(arcos, f.porArco, visto);
            if (!visto[kDestino]) return f;
            int cabe = std::numeric_limits<int>::max();
            const auto percorrer = [&](const auto& faz) {
                for (int no = kDestino; no != kFonte;) {
                    const Passo& p = passos[static_cast<std::size_t>(no)];
                    const Arco& a = arcos[static_cast<std::size_t>(p.arco)];
                    faz(static_cast<std::size_t>(p.arco), a, p.naMao);
                    no = p.naMao ? a.de : a.para;
                }
            };
            percorrer([&](const std::size_t i, const Arco& a, const bool ida) {
                cabe = std::min(cabe, ida ? a.capacidade - f.porArco[i] : f.porArco[i]);
            });
            percorrer([&](const std::size_t i, const Arco&, const bool ida) { f.porArco[i] += ida ? cabe : -cabe; });
            f.total += cabe;
        }
    }

    std::vector<std::size_t> CorteMinimo(const std::vector<Arco>& arcos) {
        std::vector<bool> visto;
        Alcancar(arcos, Maximo(arcos).porArco, visto);
        std::vector<std::size_t> corte;
        for (std::size_t i = 0; i < arcos.size(); ++i) {
            const Arco& a = arcos[i];
            if (a.capacidade > 0 && visto[static_cast<std::size_t>(a.de)] && !visto[static_cast<std::size_t>(a.para)]) corte.push_back(i);
        }
        return corte;
    }

    std::vector<Arco> DaVez(const int vez, const bool espelhada) {
        // Sem espelho, o arco que cruza vai de A1 para B2; com ele, de A2 para B1.
        const int a = espelhada ? kA2 : kA1, outroA = espelhada ? kA1 : kA2;
        const int b = espelhada ? kB2 : kB1, outroB = espelhada ? kB1 : kB2;
        std::vector<Arco> arcos = {{kFonte, a, kLargo}, {kFonte, outroA, kLargo}, {a, b, kLargo}, {a, outroB, kLargo},
                                   {outroA, outroB, kLargo}, {b, kDestino, kLargo}, {outroB, kDestino, kLargo}};
        // O gargalo: os dois da fonte; um da fonte e um do meio, do outro lado; os tres do meio.
        static const std::array<std::vector<std::size_t>, 3> kGargalos = {{{0, 1}, {0, 4}, {2, 3, 4}}};
        for (const std::size_t i : kGargalos[static_cast<std::size_t>(std::max(0, vez) % 3)]) arcos[i].capacidade = kGargalo;
        return arcos;
    }

    Vector2 Lugar(const int no) {
        switch (no) {
            case kFonte:   return Vector2(0.5f, 0.24f);
            case kA1:      return Vector2(0.24f, 0.40f);
            case kA2:      return Vector2(0.76f, 0.40f);
            case kB1:      return Vector2(0.24f, 0.68f);
            case kB2:      return Vector2(0.76f, 0.68f);
            default:       return Vector2(0.5f, 0.93f);
        }
    }

    Degrau DegrauDo(const Dificuldade::Nivel n) {
        Degrau d;
        if (n != Dificuldade::Nivel::Dificil) return d;
        d.entrePacotes = 0.24f;
        d.rapidezDoPacote = 215.0f;
        d.entreguesPorAnel = 4;
        d.tirosDoDestino = 11;
        d.velocidadeDoDestino = 195.0f;
        d.vidaDoGargalo = 12.0f;
        d.descanso = 1.2f;
        d.entreLeques = 1.35f;
        d.tirosDoLeque = 5;
        return d;
    }
}
