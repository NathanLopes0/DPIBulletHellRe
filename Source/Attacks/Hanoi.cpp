//
// A fase 1 do Arroyo: as Torres de Hanoi.
//

#include "Hanoi.h"

#include <algorithm>
#include <cmath>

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

        /// As quinas do caminho, arredondadas: cada uma vira uma curva (Bezier quadratica) que comeca
        /// e termina a 'raio' dela - ou na metade do lado, se o lado for curto.
        Rota Arredondar(const std::vector<Vector2>& quinas, const float raio) {
            constexpr int kPassos = 6;
            Rota r;
            if (quinas.empty()) return r;
            r.push_back(quinas.front());
            for (size_t i = 1; i + 1 < quinas.size(); ++i) {
                const Vector2 a = quinas[i - 1];
                const Vector2 q = quinas[i];
                const Vector2 b = quinas[i + 1];
                const float la = (a - q).Length();
                const float lb = (b - q).Length();
                if (la < 0.01f || lb < 0.01f) {
                    r.push_back(q);
                    continue;
                }
                const Vector2 de = q + (a - q) * (std::min(raio, la / 2.0f) / la);
                const Vector2 ate = q + (b - q) * (std::min(raio, lb / 2.0f) / lb);
                for (int k = 0; k <= kPassos; ++k) {
                    const float u = static_cast<float>(k) / static_cast<float>(kPassos);
                    r.push_back(de * ((1.0f - u) * (1.0f - u)) + q * (2.0f * (1.0f - u) * u) + ate * (u * u));
                }
            }
            r.push_back(quinas.back());
            return r;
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
        plano.origem = s.Chance(0.5f) ? 0 : kPinos - 1;
        Torres t = Inicio(discos, plano.origem);
        int destino = (plano.origem + s.Inteiro(1, kPinos - 1)) % kPinos;
        bool tortoAntes = false;
        int foraDoTeto = 0;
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
            const bool peloProfessor = std::min(l.de, l.para) <= destino && destino <= std::max(l.de, l.para);
            float forma = s.Real(0.0f, 1.0f);
            if (peloProfessor && foraDoTeto >= kForaDoTeto) forma = 0.0f;
            l.forma = forma < kChanceDoTeto                                  ? Forma::Teto
                    : forma < kChanceDoTeto + kChanceDaAlta                  ? Forma::Alta
                    : forma < kChanceDoTeto + kChanceDaAlta + kChanceDoArco  ? Forma::Arco
                                                                             : Forma::Rasante;
            l.folga = s.Real(0.0f, 1.0f);
            if (peloProfessor) foraDoTeto = l.forma == Forma::Teto ? 0 : foraDoTeto + 1;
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

    float XDoPino(const int pino, const float esquerda, const float largura) {
        return esquerda + largura * static_cast<float>(2 * pino + 1) / static_cast<float>(2 * kPinos);
    }

    float YNaAltura(const int altura, const float base) {
        return base - kAlturaDoDisco * (static_cast<float>(altura) + 0.5f);
    }

    float XDaConta(const int j, const int disco, const float cx) {
        return cx + static_cast<float>(j - disco) * kLarguraDaConta;
    }

    Palco PalcoDo(const float x, const float y, const float largura, const float altura, const int discos) {
        Palco p;
        p.esquerda = x;
        p.largura = largura;
        p.base = y + altura - kChao;
        p.teto = y + std::min(kTeto, altura / 2.0f);
        p.discos = discos;
        return p;
    }

    float Saida(const Palco& p) {
        return p.base - kAlturaDoDisco * static_cast<float>(p.discos) - kFolgaDaSaida;
    }

    Rota Tracar(const Torres& t, const Lance& l, const Palco& p) {
        const auto& origem = t[static_cast<size_t>(l.de)];
        const auto& alvo = t[static_cast<size_t>(l.para)];
        const float xDe = XDoPino(l.de, p.esquerda, p.largura);
        const float xPara = XDoPino(l.para, p.esquerda, p.largura);
        const Vector2 de(xDe, YNaAltura(std::max(0, static_cast<int>(origem.size()) - 1), p.base));
        const Vector2 para(xPara, YNaAltura(static_cast<int>(alvo.size()), p.base));
        const float saida = Saida(p);
        const float folga = std::clamp(l.folga, 0.0f, 1.0f);

        // O mais baixo que o alto e o arco passam; o mais alto e o teto, logo abaixo do professor.
        const float baixo = std::max(p.teto, saida - kAltaMinima);

        std::vector<Vector2> quinas{de};
        if (l.forma == Forma::Arco) {
            // Sobe ate a saida, faz a parabola por cima de tudo, com o alto no meio, e desce no lugar.
            const float alto = p.teto + folga * (baixo - p.teto);
            quinas.emplace_back(xDe, saida);
            for (int k = 1; k < kPassosDoArco; ++k) {
                const float u = static_cast<float>(k) / static_cast<float>(kPassosDoArco);
                quinas.emplace_back(xDe + (xPara - xDe) * u, saida - 4.0f * (saida - alto) * u * (1.0f - u));
            }
            quinas.emplace_back(xPara, saida);
        } else {
            float y = saida - (1.0f - folga) * kSubidaRasante;
            if (l.forma == Forma::Teto) y = p.teto;
            else if (l.forma == Forma::Alta) y = p.teto + folga * (baixo - p.teto);
            quinas.emplace_back(xDe, y);
            quinas.emplace_back(xPara, y);
        }
        quinas.push_back(para);
        return Arredondar(quinas, kRaioDaQuina);
    }

    std::vector<Rota> Rotas(const Plano& plano, const Palco& p) {
        std::vector<Rota> rotas;
        Torres t = Inicio(plano.discos, plano.origem);
        for (const Lance& l : plano.lances) {
            rotas.push_back(Tracar(t, l, p));
            Aplicar(t, l);
        }
        return rotas;
    }

    float Comprimento(const Rota& r) {
        float total = 0.0f;
        for (size_t i = 1; i < r.size(); ++i) total += (r[i] - r[i - 1]).Length();
        return total;
    }

    Vector2 NaRota(const Rota& r, const float u) {
        if (r.empty()) return Vector2::Zero;
        float falta = std::clamp(u, 0.0f, 1.0f) * Comprimento(r);
        for (size_t i = 1; i < r.size(); ++i) {
            const Vector2 lado = r[i] - r[i - 1];
            const float l = lado.Length();
            if (falta <= l && l > 0.0f) return r[i - 1] + lado * (falta / l);
            falta -= l;
        }
        return r.back();
    }

    Degrau DegrauDo(const Dificuldade::Nivel n) {
        Degrau d;
        if (n != Dificuldade::Nivel::Dificil) return d;
        d.discos = 4;
        d.chanceDeErro = 0.2f;
        d.porLance = 0.15f;
        d.velocidade = 1700.0f;
        d.aviso = 0.55f;   // o disco 4 pede ate 166 px de lado para sair da frente: 0,55 s a pe
        d.pausa = 0.15f;
        return d;
    }

    float Ida(const Rota& r, const Degrau& d) {
        return d.porLance + (d.velocidade > 0.0f ? Comprimento(r) / d.velocidade : 0.0f);
    }

    float Duracao(const Lance& l, const float ida) {
        return l.tipo == Tipo::Erro ? ida + kPausaDaBatida + ida / kVolta : ida;
    }

    float Avanco(const Lance& l, const float decorrido, const float ida) {
        if (ida <= 0.0f) return l.tipo == Tipo::Erro ? 0.0f : 1.0f;
        if (l.tipo != Tipo::Erro || decorrido <= ida) return std::clamp(decorrido / ida, 0.0f, 1.0f);
        if (decorrido <= ida + kPausaDaBatida) return 1.0f;
        return std::clamp(1.0f - (decorrido - ida - kPausaDaBatida) * kVolta / ida, 0.0f, 1.0f);
    }

    std::vector<float> Inicios(const Plano& p, const std::vector<Rota>& rotas, const Degrau& d) {
        std::vector<float> inicios;
        float t = kPrimeiroLance;
        for (size_t i = 0; i < p.lances.size(); ++i) {
            const Lance& l = p.lances[i];
            inicios.push_back(t);
            const float ida = i < rotas.size() ? Ida(rotas[i], d) : 0.0f;
            t += Duracao(l, ida) + d.pausa + (l.completou ? kTorrePronta : 0.0f);
        }
        return inicios;
    }
}
