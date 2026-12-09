//
// A fase 3 do Vitor: o fork e a troca de mensagens.
//

#include "Mensagens.h"

#include <algorithm>
#include <cmath>

namespace Mensagens {

    namespace {
        const char* const kPonto = " · ";

        int Outro(const int processo) { return processo == kCliente ? kServidor : kCliente; }

        /// Quem recebe tira da caixa um envelope de cada vez, o k-esimo a partir de 'de + entre * k' - e
        /// so o que ja chegou. A caixa cabe 'limite': o envio que chega com ela cheia e descartado.
        /// 'envios' sao os indices, em 'e', dos envelopes que vao para essa caixa. Devolve quando sai
        /// cada receive, em ordem.
        std::vector<float> Receber(std::vector<Evento>& e, const std::vector<size_t>& envios, const float de,
                                   const float entre, const int limite) {
            std::vector<size_t> ordem = envios;
            std::stable_sort(ordem.begin(), ordem.end(), [&e](const size_t a, const size_t b) {
                return e[a].quando + e[a].voo < e[b].quando + e[b].voo;
            });
            std::vector<float> recebe;
            for (const size_t i : ordem) {
                const float chega = e[i].quando + e[i].voo;
                const auto tirados = std::count_if(recebe.begin(), recebe.end(), [chega](const float r) { return r <= chega; });
                const int naCaixa = static_cast<int>(recebe.size()) - static_cast<int>(tirados);
                if (naCaixa >= std::max(1, limite)) {
                    e[i].descartado = true;
                    continue;
                }
                const float k = static_cast<float>(recebe.size());
                recebe.push_back(std::max(de + entre * k, chega + kDepoisDeChegar));
            }
            return recebe;
        }

        /// O roteiro sorteado que passou do fim encolhe por igual: os instantes e os voos, e cada
        /// chegada continua antes de quem a espera.
        void Caber(std::vector<Evento>& e, const float limite) {
            float fim = 0.0f;
            for (const Evento& ev : e) fim = std::max({fim, ev.quando, ev.quando + ev.voo});
            if (fim <= limite || fim <= 0.0f) return;
            const float k = limite / fim;
            for (Evento& ev : e) {
                ev.quando *= k;
                ev.voo *= k;
            }
        }
    }

    std::string Nome(const int processo) {
        return processo == kCliente ? "cliente" : "servidor";
    }

    Rodada RodadaDaVez(const int k) {
        switch (((k % kRodadas) + kRodadas) % kRodadas) {
            case 0:  return Rodada::Assincrona;
            case 1:  return Rodada::Sincrona;
            case 2:  return Rodada::Rpc;
            default: return Rodada::Impasse;
        }
    }

    Chamada ChamadaDaVez(const int i) {
        return (((i % kChamadas) + kChamadas) % kChamadas) == 0 ? Chamada{2, 3} : Chamada{3, 4};
    }

    int Soma(const Chamada& c) { return c.a + c.b; }

    std::vector<Evento> Roteiro(const Rodada r, const Plano& plano, const Degrau& d, Variacao::Sorteio* s) {
        // Quanto um envelope leva: sem sorteio, o de sempre.
        auto latencia = [s](const float voo) {
            return s ? voo * s->Real(1.0f - kDesvioDaLatencia, 1.0f + kDesvioDaLatencia) : voo;
        };
        std::vector<Evento> e;
        switch (r) {
            case Rodada::Assincrona: {
                // O servidor manda sem esperar, mais depressa do que o cliente recebe; o cliente tira
                // da caixa o que ja chegou - na ordem em que chegou -, e o que chega com ela cheia se
                // perde.
                std::vector<size_t> envios;
                for (int i = 0; i < d.assincronos; ++i) {
                    const float t = 0.3f + d.entreEnvios * static_cast<float>(i);
                    e.push_back({t, Acontece::Envia, kServidor, 0, latencia(1.3f), false});
                    envios.push_back(e.size() - 1);
                }
                for (const float t : Receber(e, envios, kRecebeDesde, d.entreRecebidos, plano.limiteDaCaixa)) {
                    e.push_back({t, Acontece::Recebe, kCliente});
                }
                break;
            }
            case Rodada::Sincrona: {
                // O cliente manda e espera: quando o envelope chega, o rendezvous - e so depois dele o
                // cliente manda de novo.
                float livre = 0.0f;
                for (int i = 0; i < d.sincronos; ++i) {
                    float t = 0.3f + d.entreSincronos * static_cast<float>(i);
                    if (s) t = std::max(t, livre);
                    const float voo = latencia(d.vooSincrono);
                    e.push_back({t, Acontece::Envia, kCliente, 0, voo, false});
                    e.push_back({t + voo, Acontece::Encontro, kCliente});
                    livre = t + voo + kDepoisDoEncontro;
                }
                break;
            }
            case Rodada::Rpc: {
                // A chamada remota: o pedido vai, o servidor calcula, a resposta volta.
                float t = 0.3f;
                for (int i = 0; i < kChamadas; ++i) {
                    const int valor = Soma(plano.chamadas[static_cast<size_t>(i)]);
                    float ida = 0.85f;
                    float calcula = 0.3f;
                    float volta = 0.85f;
                    if (s) {
                        ida = latencia(ida);
                        calcula *= s->Real(1.0f - kDesvioDoCalculo, 1.0f + kDesvioDoCalculo);
                        volta = latencia(volta);
                        const float escala = 2.0f / (ida + calcula + volta);
                        ida *= escala;
                        calcula *= escala;
                        volta *= escala;
                    }
                    e.push_back({t, Acontece::Envia, kCliente, valor, ida, false});
                    e.push_back({t + ida + calcula, Acontece::Responde, kServidor, valor, volta, false});
                    e.push_back({t + ida + calcula + volta, Acontece::Resultado, kCliente, valor});
                    t += 2.1f;
                }
                break;
            }
            case Rodada::Impasse: {
                // Os dois mandam e os dois esperam: ninguem recebe.
                e.push_back({0.3f, Acontece::Envia, kCliente, 0, latencia(1.1f), true});
                e.push_back({0.3f, Acontece::Envia, kServidor, 0, latencia(1.1f), true});
                e.push_back({2.3f, Acontece::Estoura, kCliente});
                // E depois do timeout, os dois mandam sem esperar, e cada um tira da caixa o que chegou
                // - a caixa de cada um com o mesmo limite.
                std::vector<size_t> doCliente;
                std::vector<size_t> doServidor;
                for (int i = 0; i < d.depoisDoTimeout; ++i) {
                    const float t = 2.6f + d.entreDepoisDoTimeout * static_cast<float>(i);
                    e.push_back({t, Acontece::Envia, kCliente, 0, latencia(1.0f), false});
                    doCliente.push_back(e.size() - 1);
                    e.push_back({t, Acontece::Envia, kServidor, 0, latencia(1.0f), false});
                    doServidor.push_back(e.size() - 1);
                }
                for (const float t : Receber(e, doServidor, 3.7f, d.entreDepoisDoTimeout, plano.limiteDaCaixa)) {
                    e.push_back({t, Acontece::Recebe, kCliente});
                }
                for (const float t : Receber(e, doCliente, 3.7f, d.entreDepoisDoTimeout, plano.limiteDaCaixa)) {
                    e.push_back({t, Acontece::Recebe, kServidor});
                }
                break;
            }
        }
        std::stable_sort(e.begin(), e.end(), [](const Evento& a, const Evento& b) { return a.quando < b.quando; });
        if (s) Caber(e, kPorRodada - kFolgaDoFim);
        return e;
    }

    namespace {
        // A fracao da largura e a altura de cada um, rodada a rodada: o canal muda de inclinacao, e
        // o fundo do arco anda pelo campo.
        constexpr float kLugares[kRodadas][2][2] = {
            {{0.19f, 150.0f}, {0.81f, 150.0f}},
            {{0.28f, 210.0f}, {0.72f, 120.0f}},
            {{0.21f, 120.0f}, {0.79f, 220.0f}},
            {{0.17f, 170.0f}, {0.83f, 170.0f}},
        };

        /// Quanto um lugar sorteado pode sair do de sempre.
        constexpr float kFolgaEmX = 0.04f;
        constexpr float kFolgaEmY = 30.0f;
        constexpr float kMaisAlto = 120.0f;     ///< abaixo do placar, com o cartao do professor
        constexpr float kMaisBaixo = 250.0f;
    }

    Ponto Lugar(const int processo, const int k, const float largura, const Plano& plano) {
        const int r = ((k % kRodadas) + kRodadas) % kRodadas;
        const int p = processo == kCliente ? 0 : 1;
        const Ponto l = plano.lugares[static_cast<size_t>(r)][static_cast<size_t>(p)];
        return {l.x * largura, l.y};
    }

    Plano PlanoDeSempre() {
        Plano p;
        for (int k = 0; k < kRodadas; ++k) {
            p.rodadas[static_cast<size_t>(k)] = RodadaDaVez(k);
            for (int q = 0; q < 2; ++q) {
                p.lugares[static_cast<size_t>(k)][static_cast<size_t>(q)] = {kLugares[k][q][0], kLugares[k][q][1]};
            }
        }
        for (int i = 0; i < kChamadas; ++i) p.chamadas[static_cast<size_t>(i)] = ChamadaDaVez(i);
        return p;
    }

    Plano Sortear(Variacao::Sorteio& s) {
        Plano p = PlanoDeSempre();
        std::vector<Rodada> resto(p.rodadas.begin() + 1, p.rodadas.end());
        s.Embaralhar(resto);
        for (size_t i = 0; i < resto.size(); ++i) p.rodadas[i + 1] = resto[i];

        // Duas somas diferentes, cada uma partida em dois numeros.
        std::vector<int> somas(std::begin(kSomas), std::end(kSomas));
        s.Embaralhar(somas);
        for (int i = 0; i < kChamadas; ++i) {
            const int soma = somas[static_cast<size_t>(i)];
            const int a = s.Inteiro(1, soma - 1);
            p.chamadas[static_cast<size_t>(i)] = {a, soma - a};
        }

        for (auto& par : p.lugares) {
            for (Ponto& l : par) {
                l.x += s.Real(-kFolgaEmX, kFolgaEmX);
                l.y = std::clamp(l.y + s.Real(-kFolgaEmY, kFolgaEmY), kMaisAlto, kMaisBaixo);
            }
        }
        p.limiteDaCaixa = s.Um(std::vector<int>(std::begin(kLimitesDaCaixa), std::end(kLimitesDaCaixa)));
        return p;
    }

    Degrau DegrauDo(const Dificuldade::Nivel n) {
        Degrau d;
        if (n == Dificuldade::Nivel::Dificil) {
            d.sincronos = 4;
            d.vooSincrono = 0.9f;
            d.entreSincronos = 1.0f;
            d.lequeDoRecebido = 3;
            d.aberturaDoRecebido = 12.0f;
            d.assincronos = 15;
            d.entreEnvios = 0.13f;
            d.entreRecebidos = 0.18f;
            d.depoisDoTimeout = 6;
            d.entreDepoisDoTimeout = 0.15f;
            d.anelDoEncontro = 10;
            d.anelDoDescarte = 10;
            d.rapidez = 1.25f;
        }
        return d;
    }

    Ponto Mira(const Ponto de, const Ponto aluno, const Ponto velocidade, const float rapidez, const float quanto) {
        if (rapidez <= 0.0f) return aluno;
        const float dx = aluno.x - de.x;
        const float dy = aluno.y - de.y;
        const float voo = std::sqrt(dx * dx + dy * dy) / rapidez;
        return {aluno.x + velocidade.x * voo * quanto, aluno.y + velocidade.y * voo * quanto};
    }

    float Antecipacao(const int i) { return (i % 2 == 0) ? 0.0f : 1.0f; }

    float GiroDoDescarte(const int k, const int anel) {
        // Um terco do espaco entre dois cacos a cada anel: tres perdas seguidas fecham o circulo.
        return static_cast<float>(((k % 3) + 3) % 3) * (360.0f / static_cast<float>(std::max(1, anel))) / 3.0f;
    }

    Ponto NoArco(const Ponto de, const Ponto para, const float s, const float fundo) {
        const float u = std::clamp(s, 0.0f, 1.0f);
        const float meio = (de.y + para.y) / 2.0f;
        const float flecha = std::max(0.0f, fundo - meio);
        return {de.x + (para.x - de.x) * u, de.y + (para.y - de.y) * u + 4.0f * flecha * u * (1.0f - u)};
    }

    float Fundo(const Rodada r) {
        switch (r) {
            case Rodada::Assincrona: return 700.0f;
            case Rodada::Sincrona:   return 520.0f;
            case Rodada::Rpc:        return 560.0f;
            case Rodada::Impasse:    return 700.0f;
        }
        return 560.0f;
    }

    int NaCaixa(const std::vector<Evento>& roteiro, const int processo, const float u) {
        int n = 0;
        for (const Evento& e : roteiro) {
            if (e.o == Acontece::Envia && e.de == Outro(processo) && !e.paraNaPorta && !e.descartado &&
                e.quando + e.voo <= u) {
                ++n;
            }
            if (e.o == Acontece::Recebe && e.de == processo && e.quando <= u) --n;
        }
        return std::max(0, n);
    }

    std::string Placar(const Rodada r, const int naCaixa, const int chamada, const bool bloqueado, const bool estourou,
                       const Plano& plano) {
        switch (r) {
            case Rodada::Assincrona:
                return "send sem esperar" + std::string(kPonto) + "caixa do cliente: " + std::to_string(naCaixa) + "/" +
                       std::to_string(plano.limiteDaCaixa);
            case Rodada::Sincrona:
                return bloqueado ? "send síncrono" + std::string(kPonto) + "cliente bloqueado" : std::string("rendezvous");
            case Rodada::Rpc: {
                const Chamada c = plano.chamadas[static_cast<size_t>(((chamada % kChamadas) + kChamadas) % kChamadas)];
                if (bloqueado) {
                    return "r = soma(" + std::to_string(c.a) + ", " + std::to_string(c.b) + ")" + kPonto + "rpc no servidor";
                }
                return "return " + std::to_string(Soma(c));
            }
            case Rodada::Impasse:
                return estourou ? "timeout" + std::string(kPonto) + "send sem esperar"
                                : "send() e send()" + std::string(kPonto) + "deadlock";
        }
        return "";
    }
}
