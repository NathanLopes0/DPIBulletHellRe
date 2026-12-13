//
// Os aprendizados do Modo Semestre (Aprendizados.h).
//

#include "Aprendizados.h"

#include <algorithm>
#include <cmath>
#include <tuple>
#include <utility>

#include "../Regras/Variacao.h"

namespace Aprendizados {

    const std::vector<Descricao>& Catalogo() {
        static const std::vector<Descricao> catalogo = {
            {Id::ArvoreDeBusca, "arvore", "INF213", "árvore de busca", "árvore", Tipo::Tiro,
             "Uma Dúvida em cada duas busca o professor como a chave desce na árvore.",
             "Em cada comparação, < ou >, ela vira para o lado dele, cada vez menos."},
            {Id::Overclock, "overclock", "INF250", "overclock", "overclock", Tipo::Movimento,
             "O clock sobe sozinho; em 8 GHz, você arranca.",
             "De 1 a 8 GHz em 8 s. No arranque, 1,5 s mais rápido e uma Dúvida a mais em cada borda do clock."},
            {Id::Agentes, "agentes", "INF420", "agentes", "agentes", Tipo::Tiro,
             "Dois agentes voam com você e atiram sozinhos.",
             "A cada 12 s, por 6 s. Cada um mira no professor e lança uma Dúvida a cada 0,4 s."},
            {Id::Retropropagacao, "retropropagacao", "INF420", "retropropagação", "backprop", Tipo::Tiro,
             "Cada acerto que você sofre volta para o professor.",
             "Três Dúvidas saem de você, uma a cada 0,1 s, no professor mais perto. No máximo uma vez a "
             "cada 1,5 s."},
            {Id::Gradiente, "gradiente", "INF420", "gradiente descendente", "gradiente", Tipo::Movimento,
             "Os tiros perto de você viram um relevo, e você escorrega morro abaixo.",
             "A cada 10 s, por 3,5 s. Você desliza sozinho para onde há menos tiros; quanto mais perto "
             "eles estão, mais rápido."},
            {Id::Guardrails, "guardrails", "INF420", "guardrails", "guardrails", Tipo::Defesa,
             "Os guardrails sobem em volta de você e barram tiros.",
             "A cada 15 s, por 5 s. Barram até três tiros; barrados os três, caem antes da hora."},
            {Id::Alucinacao, "alucinacao", "INF420", "alucinação", "alucinação", Tipo::Campo,
             "O professor alucina: um em cada três tiros dele é falso.",
             "A cada 12 s, por 2,5 s. O tiro falso passa por você sem acertar."},
            {Id::Snapshot, "snapshot", "INF451", "snapshot", "snapshot", Tipo::Defesa,
             "A cada 5 s sem levar tiro, a VM guarda onde você está.",
             "O acerto é desfeito: você volta ao snapshot sem perder nota, e o reboot apaga os tiros em "
             "volta. Outro em 8 s."},
        };
        return catalogo;
    }

    const Descricao& Da(const Id id) {
        for (const Descricao& d : Catalogo()) {
            if (d.id == id) return d;
        }
        return Catalogo().front();
    }

    std::vector<Id> DaMateria(const std::string& codigo) {
        std::vector<Id> daMateria;
        for (const Descricao& d : Catalogo()) {
            if (d.materia == codigo) daMateria.push_back(d.id);
        }
        return daMateria;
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

    bool Caderno::Tem(const Id id) const {
        return std::find(mItens.begin(), mItens.end(), id) != mItens.end();
    }

    bool Caderno::Aprender(const Id id) {
        if (Tem(id)) return false;
        mItens.push_back(id);
        return true;
    }

    std::string Chaves(const Caderno& caderno) {
        std::string chaves;
        for (const Id id : caderno.Itens()) {
            if (!chaves.empty()) chaves += ",";
            chaves += Da(id).chave;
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

    // ---- As cartas ----

    std::vector<Id> Cartas(const Caderno& caderno, const std::string& materia, const std::uint32_t semente) {
        std::vector<Id> faltam;
        for (const Id id : DaMateria(materia)) {
            if (!caderno.Tem(id)) faltam.push_back(id);
        }
        if (static_cast<int>(faltam.size()) <= kCartas) return faltam;

        // O sorteio (D14): kCartas das que faltam, embaralhadas pelo Sorteio do jogo - o mesmo em
        // qualquer maquina -, e de volta na ordem do catalogo.
        std::vector<int> quais(faltam.size());
        for (size_t k = 0; k < quais.size(); ++k) quais[k] = static_cast<int>(k);
        Variacao::Sorteio sorteio(semente);
        sorteio.Embaralhar(quais);
        quais.resize(static_cast<size_t>(kCartas));
        std::sort(quais.begin(), quais.end());
        std::vector<Id> cartas;
        for (const int k : quais) cartas.push_back(faltam[static_cast<size_t>(k)]);
        return cartas;
    }

    // ---- O ritmo ----

    Recarga Enchendo(const float de, const float ate, const float t) {
        if (ate <= de) return {false, t >= ate ? 1.0f : 0.0f};
        return {false, std::clamp((t - de) / (ate - de), 0.0f, 1.0f)};
    }

    int Ritmo::Vezes(const float t) const {
        if (t < primeiro || periodo <= 0.0f) return t < primeiro ? 0 : 1;
        return 1 + static_cast<int>(std::floor((t - primeiro) / periodo));
    }

    float Ritmo::Comeco(const int n) const {
        return primeiro + periodo * static_cast<float>(std::max(0, n));
    }

    bool Ritmo::Agindo(const float t) const {
        const int n = Vezes(t);
        return n > 0 && t < Comeco(n - 1) + duracao;
    }

    Recarga Ritmo::EmT(const float t) const {
        const int n = Vezes(t);
        if (n == 0) return Enchendo(0.0f, primeiro, t);
        const float comeco = Comeco(n - 1);
        if (t < comeco + duracao) return {true, std::clamp(1.0f - (t - comeco) / duracao, 0.0f, 1.0f)};
        return Enchendo(comeco + duracao, Comeco(n), t);
    }

    // ---- A arvore de busca ----

    float ArvoreDeBusca::Lado(const int k) {
        return kAlcance * std::pow(0.5f, static_cast<float>(std::max(0, k) + 1));
    }

    bool ArvoreDeBusca::Busca(const int n) {
        return n >= 0 && n % 2 == 0;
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

    // ---- O overclock ----

    float Overclock::Clock(const float t) {
        const Recarga r = kRitmo.EmT(t);
        if (r.agindo) return kClockMaximo;
        return kClockMinimo + (kClockMaximo - kClockMinimo) * r.cheia;
    }

    // ---- Os agentes ----

    Vector2 Agentes::Lugar(const int k, const float t) {
        const float lado = (k % 2 == 0) ? -1.0f : 1.0f;
        const float fase = static_cast<float>(k) * Math::Pi;
        return Vector2(lado * kAoLado + 4.0f * std::sin(t * 2.1f + fase), -14.0f + 6.0f * std::sin(t * 3.3f + fase));
    }

    float Agentes::Tamanho(const float t, const float duracao) {
        const float nascer = std::clamp(t / kNascer, 0.0f, 1.0f);
        const float sair = std::clamp((duracao - t) / kNascer, 0.0f, 1.0f);
        return std::min(nascer, sair);
    }

    int Agentes::Pensando(const float desde) {
        return std::clamp(static_cast<int>(std::floor(desde / kEntreTiros * 4.0f)), 0, 3);
    }

    // ---- A retropropagacao ----

    bool Retropropagacao::Volta(const float t, const float ultimo) {
        return ultimo < 0.0f || t - ultimo >= kRecarga;
    }

    Recarga Retropropagacao::EmT(const float t, const float ultimo) {
        if (ultimo < 0.0f) return {false, 1.0f};
        const float desde = t - ultimo;
        if (desde < kVidaDoFio) return {true, std::clamp(1.0f - desde / kVidaDoFio, 0.0f, 1.0f)};
        return Enchendo(ultimo + kVidaDoFio, ultimo + kRecarga, t);
    }

    // ---- O gradiente descendente ----

    float Gradiente::Relevo(const Vector2 onde, const std::vector<Vector2>& tiros) {
        float relevo = 0.0f;
        for (const Vector2& tiro : tiros) {
            const float d = (onde - tiro).Length();
            if (d >= kAlcance) continue;
            const float u = 1.0f - d / kAlcance;
            relevo += u * u;
        }
        return relevo;
    }

    Vector2 Gradiente::Declive(const Vector2 onde, const std::vector<Vector2>& tiros) {
        // Cada tiro perto empurra para longe dele, com a derivada do morro dele, 2 (1 - d / R) / R -
        // aqui vezes R / 2, para o tamanho ser a inclinacao.
        Vector2 declive(0.0f, 0.0f);
        for (const Vector2& tiro : tiros) {
            const Vector2 longe = onde - tiro;
            const float d = longe.Length();
            if (d >= kAlcance || d < 0.001f) continue;
            declive += longe * ((1.0f - d / kAlcance) / d);
        }
        return declive;
    }

    Vector2 Gradiente::Descida(const Vector2 onde, const std::vector<Vector2>& tiros) {
        Vector2 descida = Declive(onde, tiros);
        // Equilibrados em volta (ou nenhum), nao ha para onde descer.
        if (descida.LengthSq() < 1e-6f) return Vector2(0.0f, 0.0f);
        descida.Normalize();
        return descida;
    }

    float Gradiente::Inclinacao(const Vector2 onde, const std::vector<Vector2>& tiros) {
        return std::min(1.0f, Declive(onde, tiros).Length());
    }

    Vector2 Gradiente::Escorregao(const Vector2 onde, const std::vector<Vector2>& tiros) {
        return Descida(onde, tiros) * (kEscorregao * Inclinacao(onde, tiros));
    }

    // ---- Os guardrails ----

    bool Guardrails::Encosta(const Vector2 centro, const Vector2 onde, const float raio) {
        const float alcance = kRaio + std::max(0.0f, raio);
        return (onde - centro).LengthSq() <= alcance * alcance;
    }

    int Guardrails::Trecho(const Vector2 centro, const Vector2 onde) {
        float a = std::atan2(onde.y - centro.y, onde.x - centro.x);
        if (a < 0.0f) a += Math::TwoPi;
        const int k = static_cast<int>(std::floor(a / (Math::TwoPi / static_cast<float>(kTrechos))));
        return std::clamp(k, 0, kTrechos - 1);
    }

    // ---- A alucinacao ----

    bool Alucinacao::Falso(const int n) {
        return n >= 0 && n % 3 == 0;
    }

    float Alucinacao::Desdobrado(const float t) {
        return std::clamp(t / kDesdobrar, 0.0f, 1.0f);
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

        Quadro PreviaDaArvore(const float t) {
            Quadro q;
            constexpr float kProfessor = 0.7f;
            q.pontos.push_back({Marca::Professor, kProfessor, 0.14f});
            constexpr float kAlunoX = 0.42f;
            constexpr float kAlunoY = 0.88f;
            q.pontos.push_back({Marca::Aluno, kAlunoX, kAlunoY});

            const std::vector<NoDaBusca> caminho = CaminhoDaBusca(kAlunoX, kAlunoY - 0.04f, kProfessor);
            constexpr float kVoo = 0.75f;   // s do aluno ao professor
            for (int n = 0; n < 4; ++n) {
                const float desde = 0.15f + 0.7f * static_cast<float>(n);
                const float u = (t - desde) / kVoo;
                if (u < 0.0f) continue;
                if (!ArvoreDeBusca::Busca(n)) {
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
            }
            q.legenda = t < 0.9f ? "a Dúvida compara < ou > e vira" : "uma em cada duas busca o professor";
            return q;
        }

        Quadro PreviaDoOverclock(const float t) {
            Quadro q;
            q.pontos.push_back({Marca::Professor, 0.5f, 0.14f});
            constexpr float kDe = 0.28f;
            constexpr float kAte = 0.74f;
            constexpr float kY = 0.78f;
            // Os 8 s da subida e o 1,5 s do arranque, apertados no ciclo da previa.
            constexpr float kCarga = 1.6f;
            constexpr float kFimDoArranque = 2.4f;

            const float u = Fase(t, kCarga, kFimDoArranque);
            const float x = kDe + (kAte - kDe) * (1.0f - (1.0f - u) * (1.0f - u));
            // Na subida o aluno anda devagar no lugar; no arranque, dispara para o outro lado.
            const float xAgora = t < kCarga ? kDe + 0.02f * std::sin(t * 4.0f) : x;

            // A coluna de tiros cai onde o aluno estava: o arranque sai dela.
            for (int k = 0; k < 3; ++k) {
                const float y = 0.2f + (t - 0.9f - 0.2f * static_cast<float>(k)) * 0.55f;
                if (y > 0.2f && y < 0.98f) q.pontos.push_back({Marca::TiroDoProfessor, kDe, y});
            }

            if (t < kCarga) {
                // A onda quadrada embaixo dele acelera com o clock, e o mostrador diz quanto.
                const float clock = Overclock::kClockMinimo +
                                    (Overclock::kClockMaximo - Overclock::kClockMinimo) * (t / kCarga);
                OndaQuadrada(q, xAgora - 0.1f, xAgora + 0.1f, kY + 0.1f, clock / 2.0f, 0.035f);
                q.rotulos.push_back({std::to_string(static_cast<int>(std::floor(clock))) + " GHz", xAgora + 0.2f, kY + 0.1f});
                q.legenda = "o clock sobe sozinho, até 8 GHz";
            } else if (t < kFimDoArranque) {
                // O arranque: o rastro e a propria onda, e o ar treme em cima dele.
                if (x - kDe > 0.02f) OndaQuadrada(q, kDe, x, kY, (x - kDe) * 18.0f, 0.03f);
                for (int k = -1; k <= 1; ++k) {
                    const float bx = x + 0.025f * static_cast<float>(k);
                    const float onda = 0.006f * std::sin(t * 30.0f + static_cast<float>(k));
                    Tracar(q, Marca::Efeito, bx + onda, kY - 0.05f, bx - onda, kY - 0.09f);
                }
                q.rotulos.push_back({"8 GHz", x, kY + 0.12f});
                q.legenda = "em 8 GHz, arranca e solta Dúvidas";
            } else {
                OndaQuadrada(q, kAte - 0.1f, kAte + 0.1f, kY + 0.1f, 0.5f, 0.035f);
                q.rotulos.push_back({"1 GHz", kAte, kY + 0.17f});
                q.legenda = "e volta a 1 GHz";
            }
            // Uma Duvida em cada borda do arranque: as que ja sairam do rastro sobem.
            for (int b = 1; b <= 5; ++b) {
                const float ub = static_cast<float>(b) / 6.0f;
                const float tb = kCarga + (1.0f - std::sqrt(1.0f - ub)) * (kFimDoArranque - kCarga);
                if (t < tb) continue;
                const float y = kY - (t - tb) * 1.6f;
                if (y > 0.05f) q.pontos.push_back({Marca::Duvida, kDe + (kAte - kDe) * ub, y});
            }
            q.pontos.push_back({Marca::Aluno, xAgora, kY});
            return q;
        }

        Quadro PreviaDosAgentes(const float t) {
            Quadro q;
            constexpr float kProfX = 0.64f;
            constexpr float kProfY = 0.14f;
            q.pontos.push_back({Marca::Professor, kProfX, kProfY});
            constexpr float kAlunoX = 0.44f;
            constexpr float kAlunoY = 0.82f;
            q.pontos.push_back({Marca::Aluno, kAlunoX, kAlunoY});

            // A vez dos agentes, apertada no ciclo: nascem, voam com ele, atiram e somem.
            constexpr float kNascem = 0.35f;
            constexpr float kSomem = 2.85f;
            constexpr float kEntreTiros = 0.36f;
            constexpr float kVoo = 0.5f;
            const float vida = t - kNascem;
            const float tamanho = Agentes::Tamanho(vida, kSomem - kNascem);
            for (int k = 0; k < Agentes::kQuantos; ++k) {
                const float lado = (k == 0) ? -1.0f : 1.0f;
                const float ax = kAlunoX + lado * 0.13f + 0.008f * std::sin(t * 2.1f + static_cast<float>(k) * 3.1f);
                const float ay = kAlunoY - 0.05f + 0.012f * std::sin(t * 3.3f + static_cast<float>(k) * 3.1f);
                if (vida >= 0.0f && t < kSomem) {
                    // O agente: o losango do token, crescendo ao nascer e encolhendo ao sair, e o fio
                    // fino ate o professor.
                    Circulo(q, Marca::Efeito, ax, ay, 0.03f * tamanho, 8);
                    q.pontos.push_back({Marca::Efeito, ax, ay});
                    Tracar(q, Marca::Apagado, ax, ay, kProfX, kProfY + 0.04f);
                    // Pensa (...) e atira.
                    const float desde = std::fmod(vida + 0.13f * static_cast<float>(k), kEntreTiros);
                    const int pontos = std::clamp(static_cast<int>(desde / kEntreTiros * 4.0f), 0, 3);
                    if (pontos > 0) q.rotulos.push_back({std::string(static_cast<size_t>(pontos), '.'), ax, ay - 0.07f});
                }
                // As Duvidas de cada um, voando ate o professor.
                for (int n = 0; n < 8; ++n) {
                    const float sai = kNascem + kEntreTiros * static_cast<float>(n + 1) - 0.13f * static_cast<float>(k);
                    if (sai >= kSomem || t < sai) continue;
                    const float u = (t - sai) / kVoo;
                    if (u >= 1.0f) continue;
                    q.pontos.push_back({Marca::Duvida, ax + (kProfX - ax) * u, ay + (kProfY + 0.04f - ay) * u});
                }
            }
            q.legenda = t < kNascem ? "a cada 12 s, dois agentes nascem"
                        : t < 1.3f  ? "eles voam com você por 6 s"
                        : t < kSomem ? "cada um mira no professor e atira"
                                     : "e voltam daqui a 12 s";
            return q;
        }

        Quadro PreviaDaRetropropagacao(const float t) {
            Quadro q;
            constexpr float kProfX = 0.66f;
            constexpr float kProfY = 0.14f;
            q.pontos.push_back({Marca::Professor, kProfX, kProfY});
            constexpr float kAlunoX = 0.38f;
            constexpr float kAlunoY = 0.8f;

            // O tiro do professor desce ate o aluno, e acerta.
            constexpr float kAcerto = 0.85f;
            const float vindo = Fase(t, 0.15f, kAcerto);
            if (vindo > 0.0f && t < kAcerto) {
                q.pontos.push_back({Marca::TiroDoProfessor, kProfX + (kAlunoX - kProfX) * vindo,
                                    kProfY + 0.06f + (kAlunoY - 0.05f - kProfY - 0.06f) * vindo});
            }

            // O erro volta pelo fio tracejado, que corre para o professor e some (os 0,6 s, esticados).
            const float idade = t - kAcerto;
            const float x0 = kAlunoX;
            const float y0 = kAlunoY - 0.05f;
            const float dx = kProfX - x0;
            const float dy = kProfY + 0.05f - y0;
            constexpr float kFio = 1.2f;
            if (idade >= 0.0f && idade < 0.25f) Circulo(q, Marca::TiroDoProfessor, kAlunoX, kAlunoY, 0.05f + 0.1f * idade, 10);
            if (idade >= 0.0f && idade < kFio) {
                const Marca cor = idade < kFio * 0.65f ? Marca::Efeito : Marca::Apagado;
                constexpr float kTraco = 0.05f;
                constexpr float kVao = 0.035f;
                const float comprimento = std::hypot(dx, dy);
                const float correu = std::fmod(idade * 0.12f, kTraco + kVao);
                for (float s = correu - kTraco; s < comprimento; s += kTraco + kVao) {
                    const float a = std::max(0.0f, s) / comprimento;
                    const float b = std::min(comprimento, s + kTraco) / comprimento;
                    if (b > a) Tracar(q, cor, x0 + dx * a, y0 + dy * a, x0 + dx * b, y0 + dy * b);
                }
                if (idade < 0.8f) q.rotulos.push_back({"backward()", kAlunoX - 0.12f, kAlunoY - 0.17f});
            }
            // As tres Duvidas sobem pelo fio, uma depois da outra, e o professor sente cada uma.
            constexpr float kEntre = 0.18f;
            constexpr float kSubida = 0.55f;
            for (int n = 0; n < Retropropagacao::kDuvidas; ++n) {
                const float u = (idade - kEntre * static_cast<float>(n)) / kSubida;
                if (u >= 0.0f && u < 1.0f) q.pontos.push_back({Marca::Duvida, x0 + dx * u, y0 + dy * u});
                const float chegou = idade - kEntre * static_cast<float>(n) - kSubida;
                if (chegou >= 0.0f && chegou < 0.2f) Circulo(q, Marca::Efeito, kProfX, kProfY, 0.05f + 0.15f * chegou, 10);
            }
            q.pontos.push_back({Marca::Aluno, kAlunoX, kAlunoY});
            q.legenda = t < kAcerto ? "o professor acerta você"
                        : t < 2.3f  ? "o erro volta: três Dúvidas nele"
                                    : "uma vez a cada 1,5 s, no máximo";
            return q;
        }

        Quadro PreviaDoGradiente(const float t) {
            Quadro q;
            q.pontos.push_back({Marca::Professor, 0.5f, 0.14f});
            // A previa e um pedaco do campo de perto: 1 de largura sao 500 px, e a altura vai na
            // proporcao do quadro da carta (kTelaX x kTelaY px de tela).
            constexpr float kTelaX = 244.0f;
            constexpr float kTelaY = 176.0f;
            constexpr float kPxX = 500.0f;
            constexpr float kPxY = kPxX * kTelaY / kTelaX;

            // A vez, apertada no ciclo: o relevo aparece, e o aluno escorrega ate sair dele.
            constexpr float kComeca = 0.35f;
            constexpr float kDesce = 1.1f;
            constexpr float kParou = 2.0f;
            constexpr float kDe = 0.62f;
            constexpr float kAte = 0.38f;
            constexpr float kAlunoY = 0.8f;
            const auto ondeEsta = [&](const float s) {
                const float u = Fase(s, kDesce, kParou);
                return kDe + (kAte - kDe) * (1.0f - (1.0f - u) * (1.0f - u));
            };
            const float ax = ondeEsta(t);

            // Os tiros caem devagar, em cacho, do lado direito do aluno.
            const float cai = 0.025f * t;
            std::vector<Vector2> emPx;
            for (const auto& [x, y] : {std::pair<float, float>{0.70f, 0.70f}, {0.76f, 0.78f}, {0.69f, 0.86f}}) {
                q.pontos.push_back({Marca::TiroDoProfessor, x, y + cai});
                emPx.emplace_back(x * kPxX, (y + cai) * kPxY);
            }

            // 'comprimento' px de tela ao longo de 'd' a partir do aluno, e 'lado' px para o lado.
            const auto ao = [&](const Vector2 d, const float comprimento, const float lado) {
                return std::pair<float, float>{ax + (d.x * comprimento - d.y * lado) / kTelaX,
                                               kAlunoY + (d.y * comprimento + d.x * lado) / kTelaY};
            };
            const Vector2 d = Gradiente::Descida(Vector2(ax * kPxX, kAlunoY * kPxY), emPx);
            if (t >= kComeca && d.LengthSq() > 0.5f) {
                // O nabla na base da seta: o triangulo de ponta para baixo.
                const auto [bx, by] = ao(d, 15.0f, 0.0f);
                const float lx = 5.0f / kTelaX;
                const float ly = 4.5f / kTelaY;
                Tracar(q, Marca::Aluno, bx - lx, by - ly, bx + lx, by - ly);
                Tracar(q, Marca::Aluno, bx + lx, by - ly, bx, by + ly);
                Tracar(q, Marca::Aluno, bx, by + ly, bx - lx, by - ly);
                // A seta da descida.
                const auto [x0, y0] = ao(d, 23.0f, 0.0f);
                const auto [x1, y1] = ao(d, 48.0f, 0.0f);
                const auto [ex, ey] = ao(d, 41.0f, 5.0f);
                const auto [fx, fy] = ao(d, 41.0f, -5.0f);
                Tracar(q, Marca::Efeito, x0, y0, x1, y1);
                Tracar(q, Marca::Efeito, ex, ey, x1, y1);
                Tracar(q, Marca::Efeito, fx, fy, x1, y1);
                // Tres curvas de nivel do lado dos tiros: arcos em volta do morro atras do aluno.
                constexpr float kMorro = 64.0f;
                for (int k = 0; k < 3; ++k) {
                    const float raio = 26.0f + 11.0f * static_cast<float>(k);
                    const float abertura = 0.55f - 0.08f * static_cast<float>(k);
                    std::pair<float, float> antes{};
                    for (int s = 0; s <= 6; ++s) {
                        const float a = -abertura + 2.0f * abertura * static_cast<float>(s) / 6.0f;
                        const Vector2 r(d.x * std::cos(a) - d.y * std::sin(a), d.x * std::sin(a) + d.y * std::cos(a));
                        const std::pair<float, float> p{ax + (r.x * raio - d.x * kMorro) / kTelaX,
                                                        kAlunoY + (r.y * raio - d.y * kMorro) / kTelaY};
                        if (s > 0) Tracar(q, k == 0 ? Marca::Efeito : Marca::Apagado, antes.first, antes.second, p.first, p.second);
                        antes = p;
                    }
                }
            }
            // Escorregando: o rastro de setas pequenas.
            for (int k = 1; k <= 4; ++k) {
                const float tk = t - 0.1f * static_cast<float>(k);
                if (tk < kDesce || tk > 1.78f) continue;
                const float xk = ondeEsta(tk);
                const Marca cor = k <= 2 ? Marca::Efeito : Marca::Apagado;
                Tracar(q, cor, xk + 4.0f / kTelaX, kAlunoY - 4.0f / kTelaY, xk, kAlunoY);
                Tracar(q, cor, xk + 4.0f / kTelaX, kAlunoY + 4.0f / kTelaY, xk, kAlunoY);
            }
            q.pontos.push_back({Marca::Aluno, ax, kAlunoY});
            q.legenda = t < kComeca ? "os tiros perto de você viram um relevo"
                        : t < kDesce ? "a seta aponta a descida: menos tiros"
                        : t < 2.2f   ? "e você escorrega para lá, sozinho"
                                     : "a cada 10 s, por 3,5 s";
            return q;
        }

        Quadro PreviaDosGuardrails(const float t) {
            Quadro q;
            q.pontos.push_back({Marca::Professor, 0.5f, 0.14f});
            constexpr float kAlunoX = 0.5f;
            constexpr float kAlunoY = 0.78f;
            constexpr float kRaio = 0.12f;
            constexpr float kSobe = 0.25f;
            // Os tres tiros chegam na grade nestes tempos, cada um de um lado.
            constexpr float kChegam[Guardrails::kBarreiras] = {0.8f, 1.35f, 1.9f};
            constexpr float kDe[Guardrails::kBarreiras] = {-0.75f, 0.0f, 0.75f};   // o angulo, do alto
            constexpr float kCai = 0.3f;

            int barrados = 0;
            for (int k = 0; k < Guardrails::kBarreiras; ++k) {
                const float a = kDe[k] - Math::Pi / 2.0f;
                const float dx = std::cos(a);
                const float dy = std::sin(a);
                const float bate = kRaio + 0.015f;
                const float falta = kChegam[k] - t;
                if (falta > 0.0f) {
                    // O tiro vindo: do alto, na direcao do aluno.
                    const float d = bate + falta * 0.6f;
                    const float x = kAlunoX + dx * d;
                    const float y = kAlunoY + dy * d;
                    if (y > 0.2f && x > 0.02f && x < 0.98f) q.pontos.push_back({Marca::TiroDoProfessor, x, y});
                    continue;
                }
                ++barrados;
                // O trecho que barra acende, e sai o carimbo.
                if (-falta < 0.3f) {
                    const float a0 = a - 0.3f;
                    const float a1 = a + 0.3f;
                    Tracar(q, Marca::Aluno, kAlunoX + std::cos(a0) * kRaio, kAlunoY + std::sin(a0) * kRaio,
                           kAlunoX + std::cos(a1) * kRaio, kAlunoY + std::sin(a1) * kRaio);
                }
                if (-falta < 0.45f) q.rotulos.push_back({"bloqueado", kAlunoX + dx * 0.2f, kAlunoY + dy * 0.2f - 0.03f});
            }

            // A grade: sobe, e cai depois do terceiro.
            const float caiu = Fase(t, kChegam[Guardrails::kBarreiras - 1], kChegam[Guardrails::kBarreiras - 1] + kCai);
            const float altura = Fase(t, 0.1f, 0.1f + kSobe) * (1.0f - caiu);
            if (altura > 0.0f) {
                const float r = kRaio * (0.7f + 0.3f * altura);
                Circulo(q, Marca::Efeito, kAlunoX, kAlunoY, r, 20);
                Circulo(q, Marca::Efeito, kAlunoX, kAlunoY, r - 0.016f, 20);
                for (int p = 0; p < 10; ++p) {
                    const float a = Math::TwoPi * static_cast<float>(p) / 10.0f;
                    Tracar(q, Marca::Efeito, kAlunoX + std::cos(a) * (r - 0.024f), kAlunoY + std::sin(a) * (r - 0.024f),
                           kAlunoX + std::cos(a) * (r + 0.008f), kAlunoY + std::sin(a) * (r + 0.008f));
                }
                // O contador: tres contas na faixa, no alto da grade, como na luta; cada tiro barrado
                // apaga uma, que fica um traco cinza.
                for (int k = 0; k < Guardrails::kBarreiras; ++k) {
                    const float a = -Math::Pi / 2.0f + 0.35f * static_cast<float>(k - 1);
                    const float x = kAlunoX + std::cos(a) * (r - 0.008f);
                    const float y = kAlunoY + std::sin(a) * (r - 0.008f);
                    if (k < Guardrails::kBarreiras - barrados) {
                        q.pontos.push_back({Marca::Efeito, x, y});
                    } else {
                        Tracar(q, Marca::Apagado, x - 0.014f, y, x + 0.014f, y);
                    }
                }
            }
            q.pontos.push_back({Marca::Aluno, kAlunoX, kAlunoY});
            q.legenda = t < 0.5f   ? "a cada 15 s, os guardrails sobem"
                        : t < 1.95f ? "e barram até três tiros"
                                    : "barrados os três, caem antes da hora";
            return q;
        }

        Quadro PreviaDaAlucinacao(const float t) {
            Quadro q;
            constexpr float kProfX = 0.5f;
            constexpr float kProfY = 0.14f;
            q.pontos.push_back({Marca::Professor, kProfX, kProfY});
            constexpr float kAlunoX = 0.5f;
            constexpr float kAlunoY = 0.82f;
            // A alucinacao, apertada no ciclo.
            constexpr float kComeca = 0.45f;
            constexpr float kAcaba = 2.6f;
            if (t >= kComeca && t < kComeca + 0.6f) q.rotulos.push_back({"alucinação", kProfX, kProfY - 0.08f});

            // Seis tiros em leque; os que vao no aluno sao os falsos: um em cada tres.
            constexpr float kRapidez = 0.5f;
            for (int n = 0; n < 6; ++n) {
                const float sai = 0.15f + 0.3f * static_cast<float>(n);
                if (t < sai) continue;
                const bool falso = Alucinacao::Falso(n) && sai + 0.6f >= kComeca && sai < kAcaba;
                const float rumoX = falso ? (kAlunoX - kProfX) : (n % 3 == 1 ? -0.32f : 0.32f);
                const float rumoY = kAlunoY - kProfY;
                const float norma = std::hypot(rumoX, rumoY);
                const float d = (t - sai) * kRapidez;
                const float x = kProfX + rumoX / norma * d;
                const float y = kProfY + 0.05f + rumoY / norma * d;
                if (y > 0.98f || x < 0.02f || x > 0.98f) continue;
                if (!falso || t < kComeca) {
                    q.pontos.push_back({Marca::TiroDoProfessor, x, y});
                    continue;
                }
                // O falso treme e se desdobra em duas copias fantasmas, com um '?'.
                const float desdobra = 0.03f * Alucinacao::Desdobrado((t - std::max(sai, kComeca)) / 0.6f);
                const float treme = 0.004f * std::sin(t * 60.0f + static_cast<float>(n));
                q.pontos.push_back({Marca::TiroDoProfessor, x + treme, y});
                q.pontos.push_back({Marca::Apagado, x - desdobra, y - 0.01f});
                q.pontos.push_back({Marca::Apagado, x + desdobra, y - 0.01f});
                q.rotulos.push_back({"?", x + 0.04f, y - 0.04f});
            }
            q.pontos.push_back({Marca::Aluno, kAlunoX, kAlunoY});
            if (q.rotulos.size() > static_cast<size_t>(kRotulos)) q.rotulos.resize(static_cast<size_t>(kRotulos));
            q.legenda = t < kComeca ? "a cada 12 s, o professor alucina"
                        : t < 1.6f  ? "um em cada três tiros dele é falso"
                                    : "o falso passa por você sem acertar";
            return q;
        }

        Quadro PreviaDoSnapshot(const float t) {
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
            // Os tiros que chegam perto do snapshot, e o reboot apaga.
            const float reboot = Fase(t, kChegou, kChegou + 0.3f);
            for (const auto& [dx, dy] : {std::pair<float, float>{0.09f, -0.05f}, {-0.08f, -0.07f}}) {
                const float raio = std::hypot(dx, dy);
                if (reboot * 0.13f >= raio) continue;
                const float y = sy + dy + std::max(0.0f, t - 0.8f) * 0.04f;
                if (t > 0.8f) q.pontos.push_back({Marca::TiroDoProfessor, sx + dx, y});
            }
            if (reboot > 0.0f && reboot < 1.0f) Circulo(q, Marca::Efeito, sx, sy, 0.13f * reboot, 16);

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

            q.legenda = t < kTirou             ? "5 s sem levar tiro: a VM tira um snapshot"
                        : t < kAcerto          ? "o snapshot fica onde você estava"
                        : t < kChegou          ? "o acerto é desfeito: de volta, sem perder nota"
                        : t < kChegou + 0.8f   ? "reboot: os tiros em volta somem"
                                               : "outro snapshot em 8 s";
            return q;
        }
    }

    Quadro Previa(const Id id, const float tempo) {
        const float t = std::fmod(std::max(0.0f, tempo), kCicloDaPrevia);
        switch (id) {
            case Id::ArvoreDeBusca: return PreviaDaArvore(t);
            case Id::Overclock:     return PreviaDoOverclock(t);
            case Id::Agentes:       return PreviaDosAgentes(t);
            case Id::Retropropagacao: return PreviaDaRetropropagacao(t);
            case Id::Gradiente:     return PreviaDoGradiente(t);
            case Id::Guardrails:    return PreviaDosGuardrails(t);
            case Id::Alucinacao:    return PreviaDaAlucinacao(t);
            case Id::Snapshot:      return PreviaDoSnapshot(t);
        }
        return {};
    }
}
