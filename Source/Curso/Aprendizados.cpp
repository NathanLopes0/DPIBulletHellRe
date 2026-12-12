//
// Os aprendizados do Modo Semestre (Aprendizados.h).
//

#include "Aprendizados.h"

#include <algorithm>
#include <cmath>
#include <tuple>

#include "../Regras/Variacao.h"

namespace Aprendizados {

    const std::vector<Descricao>& Catalogo() {
        static const std::vector<Descricao> catalogo = {
            {Id::ArvoreDeBusca, "arvore", "INF213", "árvore de busca", "árvore", Tipo::Tiro,
             "A Dúvida busca o professor como a chave desce na árvore.",
             {"Uma Dúvida em cada três compara < ou > e vira, cada vez menos.",
              "Todas as Dúvidas buscam.",
              "Em cada comparação nasce o outro filho, que derruba o que achar."}},
            {Id::Overclock, "overclock", "INF250", "overclock", "overclock", Tipo::Movimento,
             "Segure o foco para subir o clock; solte para arrancar.",
             {"Quanto mais clock, mais longe e mais rápido o arranque.",
              "No arranque, uma Dúvida a mais em cada borda do clock.",
              "No primeiro ciclo do arranque, você atravessa os tiros."}},
            {Id::Snapshot, "snapshot", "INF451", "snapshot", "snapshot", Tipo::Defesa,
             "A cada 5 s sem levar tiro, a VM guarda onde você está.",
             {"O acerto é desfeito: você volta ao snapshot, sem perder nota.",
              "A VM tira outro snapshot em 8 s, e não em 12.",
              "Ao restaurar, um reboot apaga os tiros em volta do snapshot."}},
        };
        return catalogo;
    }

    const Descricao& Da(const Id id) {
        for (const Descricao& d : Catalogo()) {
            if (d.id == id) return d;
        }
        return Catalogo().front();
    }

    std::optional<Id> DaMateria(const std::string& codigo) {
        for (const Descricao& d : Catalogo()) {
            if (d.materia == codigo) return d.id;
        }
        return std::nullopt;
    }

    std::optional<Id> DaChave(const std::string& chave) {
        for (const Descricao& d : Catalogo()) {
            if (d.chave == chave) return d.id;
        }
        return std::nullopt;
    }

    std::string NomeDoTipo(const Tipo tipo) {
        switch (tipo) {
            case Tipo::Tiro:      return "TIRO";
            case Tipo::Movimento: return "MOVIMENTO";
            case Tipo::Defesa:    return "DEFESA";
            case Tipo::Campo:     return "CAMPO";
        }
        return "";
    }

    // ---- O caderno ----

    int Caderno::Nivel(const Id id) const {
        for (const auto& [quem, nivel] : mItens) {
            if (quem == id) return nivel;
        }
        return 0;
    }

    int Caderno::Aprender(const Id id) {
        for (auto& [quem, nivel] : mItens) {
            if (quem != id) continue;
            nivel = std::min(kNivelMaximo, nivel + 1);
            return nivel;
        }
        mItens.emplace_back(id, 1);
        return 1;
    }

    // ---- As cartas ----

    std::vector<Carta> Sortear(const Caderno& caderno, const std::string& materia, const std::uint32_t semente) {
        std::vector<Carta> cartas;
        std::vector<Id> livres;
        for (const Descricao& d : Catalogo()) {
            if (!caderno.NoMaximo(d.id)) livres.push_back(d.id);
        }

        // A da materia que acabou de ser aprovada vem primeiro: o jogo dele ganha um conceito dela.
        if (const std::optional<Id> propria = DaMateria(materia); propria && !caderno.NoMaximo(*propria)) {
            cartas.push_back({*propria, caderno.Nivel(*propria) + 1, true});
            livres.erase(std::remove(livres.begin(), livres.end(), *propria), livres.end());
        }

        // As outras, sorteadas; entre elas, primeiro as de um tipo que ainda nao saiu.
        Variacao::Sorteio sorteio(semente);
        sorteio.Embaralhar(livres);
        while (static_cast<int>(cartas.size()) < kCartas && !livres.empty()) {
            auto novo = std::find_if(livres.begin(), livres.end(), [&cartas](const Id id) {
                return std::none_of(cartas.begin(), cartas.end(),
                                    [id](const Carta& c) { return Da(c.id).tipo == Da(id).tipo; });
            });
            if (novo == livres.end()) novo = livres.begin();
            cartas.push_back({*novo, caderno.Nivel(*novo) + 1, false});
            livres.erase(novo);
        }
        return cartas;
    }

    // ---- O overclock ----

    float Overclock::Clock(const float segurado) {
        const float u = std::clamp(segurado / kCargaCheia, 0.0f, 1.0f);
        return kClockMinimo + (kClockMaximo - kClockMinimo) * u;
    }

    Overclock::Arranque Overclock::DoClock(const float clock) {
        const float u = std::clamp((clock - kClockMinimo) / (kClockMaximo - kClockMinimo), 0.0f, 1.0f);
        return {0.18f + 0.32f * u, 1.6f + 1.2f * u};
    }

    float Overclock::EntreBordas(const float clock) {
        return 0.5f / std::max(kClockMinimo, clock);
    }

    // ---- A arvore de busca ----

    float ArvoreDeBusca::Lado(const int k) {
        return kAlcance * std::pow(0.5f, static_cast<float>(std::max(0, k) + 1));
    }

    bool ArvoreDeBusca::Busca(const int nivel, const int n) {
        if (nivel >= 2) return true;
        return nivel == 1 && n % 3 == 0;
    }

    int ArvoreDeBusca::Comparar(const float x, const float alvo) {
        const float d = alvo - x;
        if (std::fabs(d) < kAchou) return 0;
        return d < 0.0f ? -1 : 1;
    }

    Vector2 ArvoreDeBusca::Rumo(const int k, const int sinal) {
        Vector2 v(static_cast<float>(sinal) * Lado(k), -kAlturaDoPasso);
        v.Normalize();
        return v;
    }

    // ---- O snapshot ----

    float Snapshot::Espera(const int nivel) {
        return nivel >= 2 ? 8.0f : 12.0f;
    }

    // ---- A previa ----

    namespace {
        /// Quanto de [a, b] o tempo 't' ja andou, de 0 a 1.
        float Fase(const float t, const float a, const float b) {
            return std::clamp((t - a) / (b - a), 0.0f, 1.0f);
        }

        void Tracar(Quadro& q, const Marca cor, const float x0, const float y0, const float x1, const float y1) {
            q.tracos.push_back({cor, x0, y0, x1, y1});
        }

        void Circulo(Quadro& q, const Marca cor, const float cx, const float cy, const float raio, const int lados = 12) {
            for (int k = 0; k < lados; ++k) {
                const float a0 = Math::TwoPi * static_cast<float>(k) / static_cast<float>(lados);
                const float a1 = Math::TwoPi * static_cast<float>(k + 1) / static_cast<float>(lados);
                Tracar(q, cor, cx + raio * std::cos(a0), cy + raio * std::sin(a0), cx + raio * std::cos(a1),
                       cy + raio * std::sin(a1));
            }
        }

        /// A onda quadrada de 'x0' a 'x1' em volta de 'y': 'ciclos' ciclos, com 'altura' de pico a pico.
        void OndaQuadrada(Quadro& q, const float x0, const float x1, const float y, const float ciclos,
                          const float altura) {
            const int meios = std::max(1, static_cast<int>(std::lround(ciclos * 2.0f)));
            const float passo = (x1 - x0) / static_cast<float>(meios);
            float yAgora = y - altura / 2.0f;
            for (int k = 0; k < meios; ++k) {
                const float xa = x0 + passo * static_cast<float>(k);
                Tracar(q, Marca::Efeito, xa, yAgora, xa + passo, yAgora);
                if (k + 1 < meios) {
                    const float yDepois = (yAgora < y) ? y + altura / 2.0f : y - altura / 2.0f;
                    Tracar(q, Marca::Efeito, xa + passo, yAgora, xa + passo, yDepois);
                    yAgora = yDepois;
                }
            }
        }

        /// O no da arvore: o circulo e o '<' ou '>' dentro dele, em tracos.
        void No(Quadro& q, const float x, const float y, const int sinal) {
            Circulo(q, Marca::Efeito, x, y, 0.022f, 10);
            if (sinal == 0) {
                Tracar(q, Marca::Efeito, x - 0.01f, y - 0.005f, x + 0.01f, y - 0.005f);
                Tracar(q, Marca::Efeito, x - 0.01f, y + 0.005f, x + 0.01f, y + 0.005f);
                return;
            }
            const float s = static_cast<float>(sinal);
            Tracar(q, Marca::Efeito, x - 0.008f * s, y - 0.01f, x + 0.008f * s, y);
            Tracar(q, Marca::Efeito, x + 0.008f * s, y, x - 0.008f * s, y + 0.01f);
        }

        /// O caminho da busca numa previa: os nos (x, y e o lado escolhido), do aluno ao professor.
        struct NoDaBusca {
            float x = 0.0f;
            float y = 0.0f;
            int sinal = 0;
        };
        std::vector<NoDaBusca> CaminhoDaBusca(const float x0, const float y0, const float alvo) {
            // O campo da previa tem 1 de largura; o de verdade, uns 1000 px.
            constexpr float kEscala = 1.0f / 1000.0f;
            std::vector<NoDaBusca> nos;
            float x = x0;
            float y = y0;
            for (int k = 0; k < ArvoreDeBusca::kPassos; ++k) {
                const int sinal = ArvoreDeBusca::Comparar(x / kEscala, alvo / kEscala);
                nos.push_back({x, y, sinal});
                x += static_cast<float>(sinal) * ArvoreDeBusca::Lado(k) * kEscala;
                y -= ArvoreDeBusca::kAlturaDoPasso * kEscala * 1.4f;
            }
            nos.push_back({x, y, 0});
            return nos;
        }

        /// A posicao em 'u' (0 a 1) de um caminho de pontos, pelo comprimento.
        std::pair<float, float> NoCaminho(const std::vector<NoDaBusca>& nos, const float u, size_t& ultimo) {
            float total = 0.0f;
            for (size_t i = 1; i < nos.size(); ++i) total += std::hypot(nos[i].x - nos[i - 1].x, nos[i].y - nos[i - 1].y);
            float falta = std::clamp(u, 0.0f, 1.0f) * total;
            for (size_t i = 1; i < nos.size(); ++i) {
                const float trecho = std::hypot(nos[i].x - nos[i - 1].x, nos[i].y - nos[i - 1].y);
                if (falta <= trecho || i + 1 == nos.size()) {
                    const float f = trecho > 0.0f ? std::min(1.0f, falta / trecho) : 1.0f;
                    ultimo = i - 1;
                    return {nos[i - 1].x + (nos[i].x - nos[i - 1].x) * f, nos[i - 1].y + (nos[i].y - nos[i - 1].y) * f};
                }
                falta -= trecho;
            }
            ultimo = nos.size() - 1;
            return {nos.back().x, nos.back().y};
        }

        Quadro PreviaDoOverclock(const int nivel, const float t) {
            Quadro q;
            q.pontos.push_back({Marca::Professor, 0.5f, 0.14f});
            constexpr float kDe = 0.28f;
            constexpr float kAte = 0.74f;
            constexpr float kY = 0.78f;
            constexpr float kCarga = 1.5f;
            constexpr float kFimDoArranque = 2.1f;

            const float clock = Overclock::Clock(std::min(t, kCarga) / kCarga * Overclock::kCargaCheia);
            const float u = Fase(t, kCarga, kFimDoArranque);
            const float x = kDe + (kAte - kDe) * (1.0f - (1.0f - u) * (1.0f - u));

            // A coluna de tiros cai onde o aluno estava: o arranque sai dela.
            for (int k = 0; k < 3; ++k) {
                const float y = 0.2f + (t - 0.6f - 0.2f * static_cast<float>(k)) * 0.55f;
                if (y > 0.2f && y < 0.98f) q.pontos.push_back({Marca::TiroDoProfessor, kDe, y});
            }
            // O nivel 3 atravessa o tiro que cruza o caminho.
            if (nivel >= 3) {
                const float y = 0.2f + (t - 0.6f) * 0.55f;
                if (y > 0.2f && y < 0.98f) q.pontos.push_back({Marca::TiroDoProfessor, 0.5f, y});
            }

            if (t < kCarga) {
                // Focado: a onda quadrada embaixo dele acelera, com o mostrador.
                OndaQuadrada(q, x - 0.1f, x + 0.1f, kY + 0.1f, clock / 2.0f, 0.035f);
                q.rotulos.push_back({std::to_string(static_cast<int>(std::lround(clock))) + " GHz", x + 0.2f, kY + 0.1f});
                q.legenda = "segure o foco: o clock sobe até 8 GHz";
            } else if (t < kFimDoArranque + 0.25f) {
                // O arranque: o rastro e a propria onda, e o ar treme em cima dele.
                if (x - kDe > 0.02f) OndaQuadrada(q, kDe, x, kY, (x - kDe) * 18.0f, 0.03f);
                for (int k = -1; k <= 1; ++k) {
                    const float bx = x + 0.025f * static_cast<float>(k);
                    const float onda = 0.006f * std::sin(t * 30.0f + static_cast<float>(k));
                    Tracar(q, Marca::Efeito, bx + onda, kY - 0.05f, bx - onda, kY - 0.09f);
                }
                if (nivel >= 2) {
                    // Uma Duvida em cada borda: as que ja sairam do rastro sobem.
                    for (int b = 1; b <= 5; ++b) {
                        const float ub = static_cast<float>(b) / 6.0f;
                        const float tb = kCarga + (1.0f - std::sqrt(1.0f - ub)) * (kFimDoArranque - kCarga);
                        if (t < tb) continue;
                        const float y = kY - (t - tb) * 1.6f;
                        if (y > 0.05f) q.pontos.push_back({Marca::Duvida, kDe + (kAte - kDe) * ub, y});
                    }
                }
                if (nivel >= 3) {
                    // O rastro vira copias dele em fila, como as instrucoes no pipeline.
                    for (int k = 1; k <= 3; ++k) {
                        const float xc = x - 0.07f * static_cast<float>(k);
                        if (xc > kDe) q.pontos.push_back({Marca::Apagado, xc, kY});
                    }
                }
                q.legenda = nivel >= 3   ? "solte: o primeiro ciclo atravessa os tiros"
                            : nivel == 2 ? "solte: uma Dúvida em cada borda do clock"
                                         : "solte: o arranque";
            } else {
                q.legenda = "mais clock, mais longe";
            }
            q.pontos.push_back({Marca::Aluno, x, kY});
            return q;
        }

        Quadro PreviaDaArvore(const int nivel, const float t) {
            Quadro q;
            constexpr float kProfessor = 0.7f;
            q.pontos.push_back({Marca::Professor, kProfessor, 0.14f});
            constexpr float kAlunoX = 0.42f;
            constexpr float kAlunoY = 0.88f;
            q.pontos.push_back({Marca::Aluno, kAlunoX, kAlunoY});

            const std::vector<NoDaBusca> caminho = CaminhoDaBusca(kAlunoX, kAlunoY - 0.04f, kProfessor);
            constexpr float kVoo = 0.75f;   // s do aluno ao professor
            for (int n = 0; n < 3; ++n) {
                const float desde = 0.15f + 0.7f * static_cast<float>(n);
                const float u = (t - desde) / kVoo;
                if (u < 0.0f) continue;
                if (!ArvoreDeBusca::Busca(nivel, n)) {
                    // A que nao busca sobe reto, como sempre.
                    const float y = kAlunoY - 0.04f - u * 0.8f;
                    if (y > 0.04f) q.pontos.push_back({Marca::Duvida, kAlunoX, y});
                    continue;
                }
                // O galho fica meio segundo depois que ela chega, e some.
                if (u > 1.0f + ArvoreDeBusca::kVidaDoGalho / kVoo) continue;
                size_t ultimo = 0;
                const auto [x, y] = NoCaminho(caminho, u, ultimo);
                for (size_t i = 0; i <= ultimo && i < caminho.size(); ++i) {
                    No(q, caminho[i].x, caminho[i].y, caminho[i].sinal);
                    const float x1 = (i < ultimo) ? caminho[i + 1].x : x;
                    const float y1 = (i < ultimo) ? caminho[i + 1].y : y;
                    Tracar(q, Marca::Efeito, caminho[i].x, caminho[i].y, x1, y1);
                }
                if (u <= 1.0f) q.pontos.push_back({Marca::Duvida, x, y});

                // O nivel 3: o outro filho sai das primeiras comparacoes para o outro lado.
                if (nivel >= 3) {
                    for (int k = 0; k < ArvoreDeBusca::kPassosComOutroFilho && k < static_cast<int>(ultimo); ++k) {
                        const NoDaBusca& no = caminho[static_cast<size_t>(k)];
                        const float uk = static_cast<float>(k) / static_cast<float>(caminho.size() - 1);
                        const float s = (u - uk) * kVoo;
                        const Vector2 r = ArvoreDeBusca::Rumo(k, -no.sinal);
                        const float fx = no.x + r.x * s * 0.6f;
                        const float fy = no.y + r.y * s * 0.6f;
                        if (fx > 0.02f && fx < 0.98f && fy > 0.04f) q.pontos.push_back({Marca::Duvida, fx, fy});
                    }
                }
            }
            // O tiro do professor que o outro filho derruba, no nivel 3.
            if (nivel >= 3 && t < 0.15f + kVoo * 0.45f) q.pontos.push_back({Marca::TiroDoProfessor, 0.2f, 0.62f});

            q.legenda = t < 0.9f     ? "a Dúvida compara < ou > e vira"
                        : nivel >= 3 ? "o outro filho derruba o que achar"
                        : nivel == 2 ? "todas buscam: a árvore cresce"
                                     : "uma em cada três busca";
            return q;
        }

        Quadro PreviaDoSnapshot(const int nivel, const float t) {
            Quadro q;
            q.pontos.push_back({Marca::Professor, 0.5f, 0.14f});
            // O aluno anda da esquerda para a direita; o snapshot fica onde ele estava aos 0,35 s.
            const auto andando = [](const float s) {
                const float u = std::clamp(s / 1.3f, 0.0f, 1.0f);
                return std::pair<float, float>{0.25f + 0.45f * u, 0.82f - 0.12f * u};
            };
            constexpr float kTirou = 0.35f;
            constexpr float kAcerto = 1.3f;
            constexpr float kChegou = kAcerto + Snapshot::kRestaurar;
            const auto [sx, sy] = andando(kTirou);

            // O aluno: andando, depois puxado de volta pelo mesmo caminho.
            float ax = 0.0f;
            float ay = 0.0f;
            if (t < kAcerto) {
                std::tie(ax, ay) = andando(t);
            } else {
                const float volta = Fase(t, kAcerto, kChegou);
                std::tie(ax, ay) = andando(kAcerto - volta * (kAcerto - kTirou));
            }

            // O tiro que acertaria: desce ate o aluno e some no acerto.
            if (t < kAcerto) {
                const auto [hx, hy] = andando(kAcerto);
                const float y = hy - (kAcerto - t) * 0.5f;
                if (y > 0.2f) q.pontos.push_back({Marca::TiroDoProfessor, hx, y});
            }
            // No nivel 3, os tiros que chegam perto do snapshot e o reboot apaga.
            const float reboot = Fase(t, kChegou, kChegou + 0.3f);
            if (nivel >= 3) {
                for (const auto& [dx, dy] : {std::pair<float, float>{0.09f, -0.05f}, {-0.08f, -0.07f}}) {
                    const float raio = std::hypot(dx, dy);
                    if (reboot * 0.13f >= raio) continue;
                    const float y = sy + dy + std::max(0.0f, t - 0.8f) * 0.04f;
                    if (t > 0.8f) q.pontos.push_back({Marca::TiroDoProfessor, sx + dx, y});
                }
                if (reboot > 0.0f && reboot < 1.0f) Circulo(q, Marca::Efeito, sx, sy, 0.13f * reboot, 16);
            }

            // A janela da VM, com o aluno em contorno dentro, enquanto o snapshot existe. Restaurando,
            // a barra de titulo enche, como a de progresso, e o titulo diz quanto - como na batalha.
            if (t >= kTirou && t < kChegou) {
                const float w = 0.075f;
                const float topo = sy - 0.09f;
                const float baixo = sy + 0.06f;
                Tracar(q, Marca::Efeito, sx - w, topo, sx + w, topo);
                Tracar(q, Marca::Efeito, sx + w, topo, sx + w, baixo);
                Tracar(q, Marca::Efeito, sx + w, baixo, sx - w, baixo);
                Tracar(q, Marca::Efeito, sx - w, baixo, sx - w, topo);
                Tracar(q, Marca::Efeito, sx - w, topo + 0.025f, sx + w, topo + 0.025f);
                q.pontos.push_back({Marca::Apagado, sx, sy});
                if (t >= kAcerto) {
                    const float p = Fase(t, kAcerto, kChegou);
                    for (int k = 1; k <= 3; ++k) {
                        const float y = topo + 0.00625f * static_cast<float>(k);
                        Tracar(q, Marca::Efeito, sx - w, y, sx - w + 2.0f * w * p, y);
                    }
                    q.rotulos.push_back({"restaurando... " + std::to_string(static_cast<int>(p * 100.0f)) + "%", sx, topo - 0.04f});
                } else {
                    q.rotulos.push_back({"snapshot 1", sx, topo - 0.04f});
                }
            } else if (t >= kChegou && t < kChegou + 0.8f) {
                q.rotulos.push_back({"restaurado", sx, sy - 0.14f});
            }
            q.pontos.push_back({Marca::Aluno, ax, ay});

            q.legenda = t < kTirou   ? "5 s sem levar tiro: a VM tira um snapshot"
                        : t < kAcerto ? "o snapshot fica onde você estava"
                        : t < kChegou ? "o acerto é desfeito: de volta, sem perder nota"
                        : nivel >= 3  ? "reboot: os tiros em volta somem"
                        : nivel == 2  ? "outro snapshot em 8 s"
                                      : "outro snapshot em 12 s";
            return q;
        }
    }

    std::string Chaves(const Caderno& caderno) {
        std::string chaves;
        for (const auto& [id, nivel] : caderno.Itens()) {
            for (int k = 0; k < nivel; ++k) {
                if (!chaves.empty()) chaves += ",";
                chaves += Da(id).chave;
            }
        }
        return chaves;
    }

    Caderno LerChaves(const std::string& chaves, std::vector<std::string>* desconhecidas) {
        Caderno caderno;
        for (size_t de = 0; de < chaves.size();) {
            const size_t ate = std::min(chaves.find(',', de), chaves.size());
            const std::string chave = chaves.substr(de, ate - de);
            if (const auto id = DaChave(chave)) caderno.Aprender(*id);
            else if (!chave.empty() && desconhecidas) desconhecidas->push_back(chave);
            de = ate + 1;
        }
        return caderno;
    }

    Quadro Previa(const Id id, const int nivel, const float tempo) {
        const float t = std::fmod(std::max(0.0f, tempo), kCicloDaPrevia);
        const int n = std::clamp(nivel, 1, kNivelMaximo);
        switch (id) {
            case Id::Overclock:     return PreviaDoOverclock(n, t);
            case Id::ArvoreDeBusca: return PreviaDaArvore(n, t);
            case Id::Snapshot:      return PreviaDoSnapshot(n, t);
        }
        return {};
    }
}
