//
// A fase 2 do Vitor: as threads.
//

#include "Threads.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace Threads {

    std::string Nome(const int i) { return "T" + std::to_string(i + 1); }

    const char* NomeDoPrograma(const Programa p) {
        switch (p) {
            case Programa::Produtor: return "produtor";
            case Programa::Consumidor: return "consumidor";
            case Programa::ForkJoin: return "fork/join";
            case Programa::Barreira: return "barreira";
        }
        return "";
    }

    Degrau DegrauDo(const Dificuldade::Nivel n) {
        Degrau d;
        if (n != Dificuldade::Nivel::Dificil) return d;
        d.quantumMenor = 0.7f;
        d.quantumMaior = 1.3f;
        d.capacidadeMenor = 6;
        d.capacidadeMaior = 8;
        d.entreProducoes = 0.35f;
        d.entreConsumos = 0.58f;
        d.velocidadeDoConsumo = 350.0f;
        d.niveisDoFork = 3;
        d.entreDivisoes = 0.45f;
        d.aberturaDoFork = 17.0f;
        d.velocidadeDoFork = 190.0f;
        d.miraDoJoin = 0.8f;
        d.velocidadeDoJoin = 400.0f;
        d.descansoDoFork = 0.8f;
        d.trabalhadoresMenor = 7;
        d.trabalhadoresMaior = 8;
        d.velocidadeDoTrabalhadorMenor = 140.0f;
        d.velocidadeDoTrabalhadorMaior = 340.0f;
        d.entreTrabalhadores = 0.11f;
        d.esperaNaBarreira = 0.3f;
        d.velocidadeDaBarreira = 300.0f;
        d.descansoDaBarreira = 0.7f;
        return d;
    }

    Plano Sortear(Variacao::Sorteio& s, const Degrau& d) {
        Plano p;
        std::vector<Programa> programas = {Programa::Produtor, Programa::Consumidor, Programa::ForkJoin,
                                           Programa::Barreira};
        s.Embaralhar(programas);
        std::vector<int> vagas = {0, 1, 2, 3};
        s.Embaralhar(vagas);
        for (size_t i = 0; i < static_cast<size_t>(kThreads); ++i) {
            p.programa[i] = programas[i];
            p.vaga[i] = vagas[i];
        }
        p.capacidade = s.Inteiro(d.capacidadeMenor, d.capacidadeMaior);

        // Os trechos: sempre um de um nucleo e um de quatro; o resto, qualquer um. Nunca dois seguidos
        // iguais - seriam um trecho so.
        const int quantos = s.Inteiro(3, 4);
        std::vector<int> nucleos = {1, 4};
        const std::vector<int> qualquer = {1, 2, 4};
        while (static_cast<int>(nucleos.size()) < quantos) nucleos.push_back(s.Um(qualquer));
        const auto repete = [](const std::vector<int>& v) {
            for (size_t k = 1; k < v.size(); ++k) if (v[k] == v[k - 1]) return true;
            return false;
        };
        s.Embaralhar(nucleos);
        for (int tentativa = 0; tentativa < 32 && repete(nucleos); ++tentativa) s.Embaralhar(nucleos);
        if (repete(nucleos)) {
            // Sobrou um par igual (so acontece com tres valores iguais em quatro): o do meio vira 2.
            for (size_t k = 1; k < nucleos.size(); ++k) {
                if (nucleos[k] == nucleos[k - 1]) nucleos[k] = nucleos[k] == 2 ? 1 : 2;
            }
        }

        std::vector<float> pesos;
        float soma = 0.0f;
        for (int k = 0; k < quantos; ++k) {
            pesos.push_back(s.Real(0.8f, 1.2f));
            soma += pesos.back();
        }
        float de = kDivide;
        for (int k = 0; k < quantos; ++k) {
            const float ate = k + 1 == quantos ? kJunta : de + (kJunta - kDivide) * pesos[static_cast<size_t>(k)] / soma;
            p.trechos.push_back({nucleos[static_cast<size_t>(k)], de, ate});
            de = ate;
        }
        return p;
    }

    int NucleosEm(const Plano& p, const float t) {
        for (const Trecho& tr : p.trechos) {
            if (t >= tr.de && t < tr.ate) return tr.nucleos;
        }
        return 0;
    }

    int QuemRoda(const Plano& p, const Programa programa) {
        for (int i = 0; i < kThreads; ++i) {
            if (p.programa[static_cast<size_t>(i)] == programa) return i;
        }
        return -1;
    }

    float XDaVaga(const int v) { return (2.0f * static_cast<float>(std::clamp(v, 0, kThreads - 1)) + 1.0f) / 8.0f; }

    Escalonador Comecar(Variacao::Sorteio& s) {
        Escalonador e;
        std::vector<int> ordem = {0, 1, 2, 3};
        s.Embaralhar(ordem);
        e.fila.assign(ordem.begin(), ordem.end());
        return e;
    }

    bool Rodando(const Escalonador& e, const int i) {
        return i >= 0 && i < kThreads && e.estado[static_cast<size_t>(i)] == Estado::Rodando;
    }

    int QuantasRodando(const Escalonador& e) {
        return static_cast<int>(std::count(e.estado.begin(), e.estado.end(), Estado::Rodando));
    }

    bool Escalar(Escalonador& e, const float agora, const int nucleos, const std::array<bool, kThreads>& bloqueada,
                 Variacao::Sorteio& s, const Degrau& d) {
        bool mudou = false;
        e.nucleos = std::max(0, nucleos);
        const auto tirarDaFila = [&e](const int i) {
            e.fila.erase(std::remove(e.fila.begin(), e.fila.end(), i), e.fila.end());
        };

        // Quem bloqueia sai do processador e da fila; quem desbloqueia volta ao fim dela.
        for (int i = 0; i < kThreads; ++i) {
            Estado& estado = e.estado[static_cast<size_t>(i)];
            const bool presa = bloqueada[static_cast<size_t>(i)];
            if (presa && estado != Estado::Bloqueada) {
                if (estado == Estado::Rodando) mudou = true;
                tirarDaFila(i);
                estado = Estado::Bloqueada;
            } else if (!presa && estado == Estado::Bloqueada) {
                estado = Estado::Pronta;
                e.fila.push_back(i);
            }
        }

        // O quantum acabou: para o fim da fila, se alguem espera; se ninguem, mais um quantum.
        for (int i = 0; i < kThreads; ++i) {
            if (!Rodando(e, i) || agora < e.fimDoQuantum[static_cast<size_t>(i)]) continue;
            if (e.fila.empty()) {
                e.fimDoQuantum[static_cast<size_t>(i)] = agora + s.Real(d.quantumMenor, d.quantumMaior);
                continue;
            }
            e.estado[static_cast<size_t>(i)] = Estado::Pronta;
            e.fila.push_back(i);
            mudou = true;
        }

        // Menos nucleos do que quem roda: sai quem esta mais perto do fim do quantum.
        while (QuantasRodando(e) > e.nucleos) {
            int sai = -1;
            float menor = std::numeric_limits<float>::max();
            for (int i = 0; i < kThreads; ++i) {
                if (Rodando(e, i) && e.fimDoQuantum[static_cast<size_t>(i)] < menor) {
                    menor = e.fimDoQuantum[static_cast<size_t>(i)];
                    sai = i;
                }
            }
            e.estado[static_cast<size_t>(sai)] = Estado::Pronta;
            e.fila.push_back(sai);
            mudou = true;
        }

        // Nucleo livre: a primeira da fila.
        while (QuantasRodando(e) < e.nucleos && !e.fila.empty()) {
            const int i = e.fila.front();
            e.fila.pop_front();
            e.estado[static_cast<size_t>(i)] = Estado::Rodando;
            e.fimDoQuantum[static_cast<size_t>(i)] = agora + s.Real(d.quantumMenor, d.quantumMaior);
            mudou = true;
        }
        return mudou;
    }

    bool Cheio(const Buffer& b) { return b.itens >= b.capacidade; }

    bool Vazio(const Buffer& b) { return b.itens <= 0; }

    Rotina NovaRotina(const Programa p, const Degrau& d) {
        Rotina r;
        r.programa = p;
        if (p == Programa::Produtor) r.proximo = d.entreProducoes * 0.5f;
        if (p == Programa::Consumidor) r.proximo = d.entreConsumos * 0.5f;
        return r;
    }

    bool Bloqueada(const Rotina& r, const Buffer& b) {
        if (r.programa == Programa::Produtor) return Cheio(b);
        if (r.programa == Programa::Consumidor) return Vazio(b);
        return false;
    }

    float MiraDoFork(const Degrau& d) { return static_cast<float>(d.niveisDoFork) * d.entreDivisoes + kAntesDaMira; }

    float JoinDoFork(const Degrau& d) { return MiraDoFork(d) + d.miraDoJoin; }

    float CicloDoFork(const Degrau& d) { return JoinDoFork(d) + d.descansoDoFork; }

    int TarefasDoFork(const Degrau& d) { return 1 << std::max(0, d.niveisDoFork); }

    float AberturaDaDivisao(const Degrau& d, const int nivel) {
        const int falta = std::clamp(d.niveisDoFork - nivel, 0, 16);
        return d.aberturaDoFork * static_cast<float>(1 << falta);
    }

    float LequeDoFork(const Degrau& d) { return d.aberturaDoFork * static_cast<float>(TarefasDoFork(d) - 1); }

    namespace {
        /// O ciclo da barreira comeca: quantos, onde cada um espera (espalhados pela largura, numa ordem
        /// sorteada), a velocidade de cada um e quando chega.
        void NovaBarreira(Rotina& r, const Degrau& d, Variacao::Sorteio& s, const Geometria& g) {
            const int n = s.Inteiro(d.trabalhadoresMenor, d.trabalhadoresMaior);
            std::vector<float> xs;
            const float largura = g.xMaior - g.xMenor;
            for (int i = 0; i < n; ++i) {
                const float u = (static_cast<float>(i) + 0.5f + s.Real(-0.25f, 0.25f)) / static_cast<float>(n);
                xs.push_back(g.xMenor + largura * u);
            }
            s.Embaralhar(xs);
            r.trabalhadores.clear();
            for (int i = 0; i < n; ++i) {
                Trabalhador w;
                w.x = xs[static_cast<size_t>(i)];
                w.velocidade = s.Real(d.velocidadeDoTrabalhadorMenor, d.velocidadeDoTrabalhadorMaior);
                w.saida = static_cast<float>(i) * d.entreTrabalhadores;
                w.chegada = w.saida + std::hypot(w.x - g.x, g.yDaBarreira - g.y) / w.velocidade;
                r.trabalhadores.push_back(w);
            }
            r.passo = 0;
            r.liberou = false;
        }

        void RodarOProdutor(Rotina& r, const float dt, Buffer& b, const Degrau& d, std::vector<Acontecimento>& a) {
            // Cheio, ele nao adianta o relogio alem do proximo item: espera.
            r.t = std::min(r.t + dt, Cheio(b) ? std::max(r.t, r.proximo) : std::numeric_limits<float>::max());
            while (r.t >= r.proximo && !Cheio(b)) {
                ++b.itens;
                a.push_back({Evento::Produziu, b.itens});
                r.proximo += d.entreProducoes;
            }
        }

        void RodarOConsumidor(Rotina& r, const float dt, Buffer& b, const Degrau& d, std::vector<Acontecimento>& a) {
            r.t = std::min(r.t + dt, Vazio(b) ? std::max(r.t, r.proximo) : std::numeric_limits<float>::max());
            while (r.t >= r.proximo && !Vazio(b)) {
                --b.itens;
                a.push_back({Evento::Consumiu, b.itens});
                r.proximo += d.entreConsumos;
            }
        }

        void RodarOFork(Rotina& r, const float dt, const Degrau& d, std::vector<Acontecimento>& a) {
            r.t += dt;
            const int niveis = std::max(0, d.niveisDoFork);
            while (true) {
                if (r.passo == 0) {
                    a.push_back({Evento::Lancou, 0});
                    ++r.passo;
                } else if (r.passo <= niveis && r.t >= static_cast<float>(r.passo) * d.entreDivisoes) {
                    a.push_back({Evento::Dividiu, r.passo});
                    ++r.passo;
                } else if (r.passo == niveis + 1 && r.t >= MiraDoFork(d)) {
                    a.push_back({Evento::Mirou, 0});
                    ++r.passo;
                } else if (r.passo == niveis + 2 && r.t >= JoinDoFork(d)) {
                    a.push_back({Evento::Juntou, 0});
                    ++r.passo;
                } else if (r.passo == niveis + 3 && r.t >= CicloDoFork(d)) {
                    r.t -= CicloDoFork(d);
                    r.passo = 0;
                } else {
                    break;
                }
            }
        }

        void RodarABarreira(Rotina& r, const float dt, const Degrau& d, Variacao::Sorteio& s, const Geometria& g,
                            std::vector<Acontecimento>& a) {
            if (r.trabalhadores.empty()) NovaBarreira(r, d, s, g);
            r.t += dt;
            const int n = static_cast<int>(r.trabalhadores.size());
            while (r.passo < n && r.t >= r.trabalhadores[static_cast<size_t>(r.passo)].saida) {
                a.push_back({Evento::Soltou, r.passo});
                ++r.passo;
            }
            float ultimo = 0.0f;
            bool todos = true;
            for (int i = 0; i < n; ++i) {
                Trabalhador& w = r.trabalhadores[static_cast<size_t>(i)];
                if (!w.chegou && i < r.passo && r.t >= w.chegada) {
                    w.chegou = true;
                    a.push_back({Evento::Chegou, i});
                }
                todos = todos && w.chegou;
                ultimo = std::max(ultimo, w.chegada);
            }
            if (todos && !r.liberou && r.t >= ultimo + d.esperaNaBarreira) {
                r.liberou = true;
                r.liberouEm = r.t;
                a.push_back({Evento::Liberou, n});
            }
            if (r.liberou && r.t >= r.liberouEm + d.descansoDaBarreira) {
                // O ciclo seguinte: outros trabalhadores, outras velocidades.
                r.t = 0.0f;
                NovaBarreira(r, d, s, g);
            }
        }
    }

    std::vector<Acontecimento> Rodar(Rotina& r, const float dt, Buffer& b, const Degrau& d, Variacao::Sorteio& s,
                                     const Geometria& g) {
        std::vector<Acontecimento> a;
        if (dt < 0.0f) return a;
        r.cpu += dt;
        switch (r.programa) {
            case Programa::Produtor: RodarOProdutor(r, dt, b, d, a); break;
            case Programa::Consumidor: RodarOConsumidor(r, dt, b, d, a); break;
            case Programa::ForkJoin: RodarOFork(r, dt, d, a); break;
            case Programa::Barreira: RodarABarreira(r, dt, d, s, g, a); break;
        }
        return a;
    }

    float Balanco(const float cpu) {
        constexpr float kDoisPi = 6.28318530718f;
        return kBalanco * std::sin(kDoisPi * cpu / kPeriodoDoBalanco);
    }

    std::string Placar(const Escalonador& e, const float t) {
        if (t < kDivide) return "pthread_create()";
        if (t >= kJunta) return "pthread_join()";
        std::string texto = std::to_string(e.nucleos) + (e.nucleos == 1 ? " núcleo ·" : " núcleos ·");
        int rodando = 0;
        for (int i = 0; i < kThreads; ++i) {
            if (!Rodando(e, i)) continue;
            texto += " " + Nome(i);
            ++rodando;
        }
        return texto + (rodando == 0 ? " ociosos" : " rodando");
    }

    std::string Rotulo(const int i, const Programa p, const Estado e) {
        std::string texto = Nome(i) + " " + NomeDoPrograma(p);
        if (e == Estado::Bloqueada) {
            if (p == Programa::Produtor) texto += " (cheio)";
            else if (p == Programa::Consumidor) texto += " (vazio)";
        }
        return texto;
    }

    std::string TextoDoBuffer(const Buffer& b) {
        return "buffer " + std::to_string(b.itens) + "/" + std::to_string(b.capacidade);
    }
}
