//
// A fase 1 do Arroyo: as Torres de Hanoi.
//

#include "Hanoi.h"

#include <algorithm>
#include <cstdlib>

namespace Hanoi {

    namespace {
        /// O lance que leva os discos 1..k para 'alvo'; disco 0 se eles ja estao la.
        Lance Mover(const Torres& t, int k, const int alvo) {
            for (; k >= 1; --k) {
                const int p = PinoDo(t, k);
                if (p == alvo || p < 0) continue;
                const int outro = 3 - p - alvo;
                const Lance antes = Mover(t, k - 1, outro);
                if (antes.disco != 0) return antes;
                Lance l;
                l.disco = k;
                l.de = p;
                l.para = alvo;
                return l;
            }
            return Lance{};
        }

        int Contar(const Torres& t, const int k, const int alvo) {
            if (k <= 0) return 0;
            const int p = PinoDo(t, k);
            if (p == alvo || p < 0) return Contar(t, k - 1, alvo);
            return Contar(t, k - 1, 3 - p - alvo) + 1 + Minimo(k - 1);
        }
    }

    Torres Inicio(const int discos, const int pino) {
        Torres t;
        for (int d = discos; d >= 1; --d) t[static_cast<size_t>(pino)].push_back(d);
        return t;
    }

    int PinoDo(const Torres& t, const int disco) {
        for (int p = 0; p < kPinos; ++p) {
            const auto& pilha = t[static_cast<size_t>(p)];
            if (std::find(pilha.begin(), pilha.end(), disco) != pilha.end()) return p;
        }
        return -1;
    }

    bool Pronta(const Torres& t, const int discos, const int destino) {
        return static_cast<int>(t[static_cast<size_t>(destino)].size()) == discos;
    }

    bool Cabe(const Torres& t, const int de, const int para) {
        const auto& origem = t[static_cast<size_t>(de)];
        const auto& alvo = t[static_cast<size_t>(para)];
        if (de == para || origem.empty()) return false;
        return alvo.empty() || alvo.back() > origem.back();
    }

    Lance Proximo(const Torres& t, const int discos, const int destino) {
        Lance l = Mover(t, discos, destino);
        l.destino = destino;
        return l;
    }

    int Faltam(const Torres& t, const int discos, const int destino) {
        return Contar(t, discos, destino);
    }

    void Aplicar(Torres& t, const Lance& l) {
        if (l.tipo == Tipo::Erro || l.disco == 0) return;
        auto& origem = t[static_cast<size_t>(l.de)];
        if (origem.empty() || origem.back() != l.disco) return;
        origem.pop_back();
        t[static_cast<size_t>(l.para)].push_back(l.disco);
    }

    Plano Planejar(Variacao::Sorteio& s, const int discos, const float chanceDeErro, const int lances) {
        Plano plano;
        plano.discos = discos;
        plano.origem = s.Inteiro(0, kPinos - 1);
        Torres t = Inicio(discos, plano.origem);
        int destino = (plano.origem + s.Inteiro(1, kPinos - 1)) % kPinos;
        bool tortoAntes = false;
        Lance anterior;
        for (int i = 0; i < lances; ++i) {
            if (Pronta(t, discos, destino)) destino = (destino + s.Inteiro(1, kPinos - 1)) % kPinos;
            Lance l = Proximo(t, discos, destino);
            if (i >= kSemErro && !tortoAntes && s.Chance(chanceDeErro)) {
                const bool erro = s.Chance(0.5f);
                std::vector<Lance> opcoes;
                for (int de = 0; de < kPinos; ++de) {
                    const auto& pilha = t[static_cast<size_t>(de)];
                    if (pilha.empty()) continue;
                    for (int para = 0; para < kPinos; ++para) {
                        if (para == de) continue;
                        const bool cabe = Cabe(t, de, para);
                        Lance o;
                        o.disco = pilha.back();
                        o.de = de;
                        o.para = para;
                        o.destino = destino;
                        if (erro && !cabe) {
                            o.tipo = Tipo::Erro;
                            opcoes.push_back(o);
                        } else if (!erro && cabe) {
                            // Nem o lance do algoritmo, nem o que desfaz o anterior.
                            const bool doAlgoritmo = de == l.de && para == l.para;
                            const bool desfaz = o.disco == anterior.disco && de == anterior.para && para == anterior.de;
                            if (doAlgoritmo || desfaz) continue;
                            o.tipo = Tipo::Desvio;
                            opcoes.push_back(o);
                        }
                    }
                }
                if (!opcoes.empty()) l = s.Um(opcoes);
            }
            tortoAntes = l.tipo != Tipo::Certo;
            Aplicar(t, l);
            l.completou = l.tipo != Tipo::Erro && Pronta(t, discos, destino);
            plano.lances.push_back(l);
            if (l.tipo != Tipo::Erro) anterior = l;
        }
        return plano;
    }

    std::string NomeDoPino(const int pino) {
        return std::string(1, static_cast<char>('A' + std::clamp(pino, 0, kPinos - 1)));
    }

    Degrau DegrauDo(const Dificuldade::Nivel n) {
        Degrau d;
        if (n != Dificuldade::Nivel::Dificil) return d;
        d.discos = 5;
        d.chanceDeErro = 0.2f;
        d.porLance = 0.44f;
        d.porPino = 0.2f;
        d.entreGotas = 0.28f;
        return d;
    }

    float Duracao(const Lance& l, const Degrau& d) {
        const float ida = d.porLance + d.porPino * static_cast<float>(std::abs(l.para - l.de) - 1);
        return l.tipo == Tipo::Erro ? ida * kIdaEVolta : ida;
    }

    std::vector<float> Inicios(const Plano& p, const Degrau& d) {
        std::vector<float> inicios;
        float t = kPrimeiroLance;
        for (const Lance& l : p.lances) {
            inicios.push_back(t);
            t += Duracao(l, d) + kEntreLances + (l.completou ? kTorrePronta : 0.0f);
        }
        return inicios;
    }

    float XDoPino(const int pino, const float esquerda, const float largura) {
        return esquerda + largura * static_cast<float>(2 * pino + 1) / static_cast<float>(2 * kPinos);
    }

    float YNaAltura(const int altura, const float base) {
        return base - kAlturaDoDisco * (static_cast<float>(altura) + 0.5f);
    }

    float XDaConta(const int j, const int disco, const float cx) {
        return cx + static_cast<float>(j - disco) * kLarguraDaConta;
    }

    Vector2 NoArco(const Vector2& de, const Vector2& para, const float topo, const float u) {
        // Uma Bezier cubica com os dois controles na altura que poe o meio do arco em 'topo': o disco
        // sobe quase reto, atravessa por cima e desce quase reto - o jeito de tirar um disco do pino.
        const float v = std::clamp(u, 0.0f, 1.0f);
        const float alto = (8.0f * topo - de.y - para.y) / 6.0f;
        const Vector2 c1(de.x, alto);
        const Vector2 c2(para.x, alto);
        const float a = (1.0f - v) * (1.0f - v) * (1.0f - v);
        const float b = 3.0f * (1.0f - v) * (1.0f - v) * v;
        const float c = 3.0f * (1.0f - v) * v * v;
        const float e = v * v * v;
        return de * a + c1 * b + c2 * c + para * e;
    }
}
