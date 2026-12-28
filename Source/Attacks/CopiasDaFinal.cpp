//
// O que as copias de quem joga fazem na Fase Final (CopiasDaFinal.h).
//

#include "CopiasDaFinal.h"

#include <algorithm>
#include <cmath>
#include <numeric>

namespace CopiasDaFinal {

    namespace {
        using Aprendizados::Id;

        constexpr float kSoltaDe = 28.0f;           ///< do meio da copia a boca dela
        constexpr float kAbreADivisao = 15.0f;
        constexpr float kEntreDivisoes = 0.5f;
        constexpr float kPersegueAte = 1.5f;
        constexpr float kFreiaAVolta = 1.6f;
        constexpr float kPassaNaVolta = 110.0f;     ///< quanto a que volta vai alem de quem joga
        constexpr float kMaximaDaVolta = 620.0f;
        constexpr std::array<int, 6> kFibonacci = {1, 1, 2, 3, 5, 8};

        float Suave(const float u) {
            const float s = std::clamp(u, 0.0f, 1.0f);
            return s * s * (3.0f - 2.0f * s);
        }

        /// O rumo de 'de' a 'ate'; colados, para baixo.
        Vector2 Rumo(const Vector2 de, const Vector2 ate) {
            const Vector2 vai = ate - de;
            const float l = vai.Length();
            return l > 1.0f ? vai * (1.0f / l) : Vector2(0.0f, 1.0f);
        }

        Vector2 Girado(const Vector2 v, const float graus) {
            const float a = Math::ToRadians(graus), c = Math::Cos(a), s = Math::Sin(a);
            return Vector2(v.x * c - v.y * s, v.x * s + v.y * c);
        }

        Vector2 DentroDe(const Campo& c, const Vector2 p, const float folga) {
            return Vector2(std::clamp(p.x, c.x + folga, c.x + c.w - folga), std::clamp(p.y, c.y + folga, c.y + c.h - folga));
        }

        bool NoCampo(const Campo& c, const Vector2 p, const float folga) {
            return p.x > c.x + folga && p.x < c.x + c.w - folga && p.y > c.y + folga && p.y < c.y + c.h - folga;
        }

        /// Um leque de 'quantas', a 'entre' graus uma da outra, com o meio em 'rumo'.
        std::vector<Duvida> Leque(const Vector2 de, const Vector2 rumo, const int quantas, const float entre, const float velocidade, const Duvida& como = {}) {
            std::vector<Duvida> ds;
            for (int k = 0; k < quantas; ++k) {
                Duvida d = como;
                d.v = Girado(rumo, entre * (static_cast<float>(k) - static_cast<float>(quantas - 1) / 2.0f)) * velocidade;
                d.de = de + rumo * kSoltaDe;
                ds.push_back(d);
            }
            return ds;
        }

        Duvida Que(const Programa faz, const float quando, const int vezes = 0, const float escala = 1.0f) {
            Duvida d;
            d.faz = faz;
            d.quando = quando;
            d.vezes = vezes;
            d.escala = escala;
            return d;
        }
    }

    // ---- O que cada uma copiou ----

    Golpe GolpeDe(const Aprendizados::Id id) {
        switch (id) {
            case Id::Pipeline:
            case Id::Css:
            case Id::Kleene:            return Golpe::Levas;
            case Id::Divisao:
            case Id::Fork:
            case Id::Recursao:          return Golpe::Divide;
            case Id::ArvoreDeBusca:
            case Id::Guloso:
            case Id::Ponteiro:
            case Id::Agentes:
            case Id::DuckTyping:        return Golpe::Persegue;
            case Id::Promise:
            case Id::Preguicosa:
            case Id::Turing:
            case Id::Deadlock:
            case Id::Breakpoint:
            case Id::Lote:
            case Id::Amostragem:
            case Id::CodeFreeze:        return Golpe::Espera;
            case Id::Return:
            case Id::Swap:
            case Id::Retropropagacao:
            case Id::Rollback:
            case Id::Snapshot:
            case Id::Redirecionado:     return Golpe::Volta;
            case Id::Predicao:
            case Id::Regressao:
            case Id::Correlacao:        return Golpe::Preve;
            case Id::BalaDePrata:
            case Id::Compilacao:
            case Id::Bolha:             return Golpe::Gigante;
            case Id::Observer:
            case Id::EstadoMorto:
            case Id::Neuronio:          return Golpe::Observa;
            case Id::Gerador:
            case Id::Polling:           return Golpe::Gera;
            case Id::Rpc:
            case Id::FechoConvexo:
            case Id::Rejeita:
            case Id::Alucinacao:
            case Id::KMedias:           return Golpe::Cerca;
            case Id::Join:
            case Id::Simd:
            case Id::PalavraVazia:
            case Id::BuscaBinaria:
            case Id::Sleep:
            case Id::ModoKernel:        return Golpe::Mira;
            case Id::Select:
            case Id::OrderBy:
            case Id::Particao:
            case Id::Semaforo:
            case Id::Histograma:
            case Id::RoundRobin:        return Golpe::Coluna;
            case Id::Distinct:
            case Id::Limit:
            case Id::Hlt:
            case Id::ColetorDeLixo:
            case Id::Escopo:
            case Id::ErroDeCompilacao:
            case Id::Kanban:
            case Id::Interrupcao:       return Golpe::SemTextura;
            case Id::Trigger:
            case Id::VetorDinamico:
            case Id::Dma:
            case Id::Bombeamento:
            case Id::Mochila:
            case Id::LocalStorage:
            case Id::Sobrecarga:
            case Id::Acumulador:
            case Id::Produtor:
            case Id::Reforco:
            case Id::Bootstrap:
            case Id::EntregaContinua:
            case Id::Overcommit:
            case Id::Overflow:          return Golpe::Estrela;
            case Id::Avl:
            case Id::Overclock:
            case Id::Malloc:
            case Id::CasoDeBorda:
            case Id::Chmod:
            case Id::OffByOne:          return Golpe::Bote;
            case Id::Heap:
            case Id::Ecc:
            case Id::NaoDeterminismo:
            case Id::NaoEncontrado:
            case Id::TryCatch:
            case Id::Guardrails:
            case Id::Outlier:
            case Id::Kill9:
            case Id::Redundancia:
            case Id::Pilha:
            case Id::Mutex:             return Golpe::Escudo;
            case Id::Lista:
            case Id::NRainhas:
            case Id::CondicaoDeCorrida:
            case Id::Testes:
            case Id::While:             return Golpe::Orbita;
        }
        return Golpe::Levas;
    }

    std::vector<Papel> Papeis(const std::vector<const Aprendizados::Caderno*>& cadernos, const int quantas, const int desde) {
        std::vector<Papel> papeis;
        const std::size_t alunos = std::max<std::size_t>(1, cadernos.size());
        for (std::size_t k = 0; k < static_cast<std::size_t>(std::max(0, quantas)); ++k) {
            const Aprendizados::Caderno* caderno = cadernos.empty() ? nullptr : cadernos[k % alunos];
            if (!caderno || caderno->Vazio()) {
                papeis.emplace_back();
                continue;
            }
            const std::vector<Id>& itens = caderno->Itens();
            const Aprendizados::Descricao& d = Aprendizados::Da(itens[(k / alunos + static_cast<std::size_t>(std::max(0, desde))) % itens.size()]);
            papeis.push_back(Papel{GolpeDe(d.id), d.tipo, d.curto});
        }
        return papeis;
    }

    std::vector<int> OrdemDasVezes(const std::vector<Papel>& papeis, Variacao::Sorteio& s) {
        const auto golpeDa = [&](const int k) { return static_cast<std::size_t>(papeis[static_cast<std::size_t>(k)].golpe); };
        std::vector<int> faltam(papeis.size());
        std::iota(faltam.begin(), faltam.end(), 0);
        s.Embaralhar(faltam);
        std::array<int, kGolpes> quantas{};
        for (const int k : faltam) ++quantas[golpeDa(k)];
        std::vector<int> ordem;
        while (!faltam.empty()) {
            // O golpe de que mais faltam, sem repetir o de antes: assim nenhum fica para o fim com varias.
            auto vai = faltam.end();
            for (auto it = faltam.begin(); it != faltam.end(); ++it) {
                if (!ordem.empty() && golpeDa(*it) == golpeDa(ordem.back())) continue;
                if (vai == faltam.end() || quantas[golpeDa(*it)] > quantas[golpeDa(*vai)]) vai = it;
            }
            if (vai == faltam.end()) vai = faltam.begin();
            --quantas[golpeDa(*vai)];
            ordem.push_back(*vai);
            faltam.erase(vai);
        }
        return ordem;
    }

    // ---- A vez de uma copia ----

    Tempos TemposDe(const Golpe g) {
        // O fim da vez de quem so solta levas e o da ultima.
        const Salva c = SalvaDe(g);
        const auto levas = [&](const float trava, const float faz) { return Tempos{trava, faz, faz + c.entre * static_cast<float>(std::max(0, c.levas - 1)) + 0.05f}; };
        switch (g) {
            case Golpe::Mira:       return levas(0.65f, 1.0f);
            case Golpe::Gigante:    return levas(0.7f, 0.7f);
            case Golpe::Levas:
            case Golpe::Divide:
            case Golpe::Persegue:
            case Golpe::Espera:
            case Golpe::Volta:
            case Golpe::Preve:
            case Golpe::Gera:
            case Golpe::Cerca:      return levas(0.5f, 0.5f);
            case Golpe::Orbita:     return {0.45f, 0.45f, 2.6f};
            case Golpe::Observa:    return {0.6f, 0.6f, 0.6f + kDuraOOlho};
            case Golpe::Escudo:     return {0.45f, 0.45f, 0.45f + kDuraOEscudo};
            case Golpe::Bote:       return {0.55f, 0.8f, 0.8f + kDuraOBote + kVoltaDoBote};
            case Golpe::Coluna:
            case Golpe::SemTextura:
            case Golpe::Estrela:    return {0.45f, 0.45f, 0.6f};
        }
        return {kMenorAviso, kMenorAviso, kMenorAviso};
    }

    bool PodeAgir(const Vector2 onde, const std::vector<Vector2>& alunos) {
        return std::none_of(alunos.begin(), alunos.end(), [&](const Vector2& a) { return (a - onde).Length() < kLongeParaAgir; });
    }

    // ---- As Duvidas ----

    Salva SalvaDe(const Golpe g) {
        switch (g) {
            case Golpe::Levas:    return {3, 0.2f};
            case Golpe::Divide:   return {1, 0.0f};
            case Golpe::Persegue: return {3, 0.16f};
            case Golpe::Espera:   return {1, 0.0f};
            case Golpe::Volta:    return {1, 0.0f};
            case Golpe::Preve:    return {5, 0.1f};
            case Golpe::Gigante:  return {2, 0.5f};
            case Golpe::Gera:     return {static_cast<int>(kFibonacci.size()), 0.24f};
            case Golpe::Cerca:    return {1, 0.0f};
            case Golpe::Mira:     return {7, 0.05f};
            case Golpe::Orbita:   return {1, 0.0f};
            default:              return {};
        }
    }

    std::vector<Duvida> Leva(const Golpe g, const int leva, const Mirando& m, const Campo& c) {
        const Vector2 rumo = Rumo(m.de, m.aluno);
        std::vector<Duvida> ds;
        switch (g) {
            case Golpe::Levas:   return Leque(m.de, rumo, 3, 15.0f, kVelocidadeDaDuvida);
            case Golpe::Divide:  return Leque(m.de, rumo, 2, 26.0f, 250.0f, Que(Programa::Divide, kEntreDivisoes, 2));
            // Elas saem abertas, uma para cada lado, e se fecham sozinhas.
            case Golpe::Persegue: return Leque(m.de, Girado(rumo, 55.0f * static_cast<float>(leva - 1)), 1, 0.0f, kVelocidadeDaQuePersegue, Que(Programa::Persegue, kPersegueAte));
            case Golpe::Gigante: return Leque(m.de, rumo, 1, 0.0f, 235.0f, Que(Programa::Reta, 0.0f, 0, kEscalaDaGigante));
            case Golpe::Gera: {
                const int quantas = kFibonacci[static_cast<std::size_t>(std::clamp(leva, 0, static_cast<int>(kFibonacci.size()) - 1))];
                return Leque(m.de, rumo, quantas, 14.0f, 250.0f);
            }
            case Golpe::Mira:    return Leque(m.de, Rumo(m.de, m.travado), 1, 0.0f, kVelocidadeDaMira);
            case Golpe::Observa: return Leque(m.de, rumo, 1, 0.0f, kVelocidadeDaQueEsperou);
            case Golpe::Preve: {
                const float v = kVelocidadeDaQueEsperou;
                const Vector2 vai = DentroDe(c, m.aluno + m.anda * ((m.aluno - m.de).Length() / v), 30.0f);
                return Leque(m.de, Rumo(m.de, vai), 1, 0.0f, v);
            }
            case Golpe::Volta: {
                // Freando do comeco ao fim, ela anda metade do que andaria.
                const float v = std::min(kMaximaDaVolta, 2.0f * ((m.aluno - m.de).Length() + kPassaNaVolta) / kFreiaAVolta);
                return Leque(m.de, rumo, 3, 13.0f, v, Que(Programa::Volta, kFreiaAVolta));
            }
            case Golpe::Espera:
                for (int k = 0; k < 5; ++k) {
                    Duvida d = Que(Programa::Espera, 0.55f + 0.17f * static_cast<float>(k));
                    d.de = m.de + Girado(Vector2(1.0f, 0.0f), 45.0f * static_cast<float>(k)) * 62.0f;
                    ds.push_back(d);
                }
                return ds;
            case Golpe::Orbita:
                for (int k = 0; k < 6; ++k) {
                    Duvida d = Que(Programa::Orbita, 1.4f + 0.14f * static_cast<float>(k));
                    d.angulo = 60.0f * static_cast<float>(k);
                    d.de = NaOrbita(d, m.de, 0.0f);
                    ds.push_back(d);
                }
                return ds;
            case Golpe::Cerca:
                for (int k = 0; k < 7; ++k) {
                    Duvida d = Que(Programa::Espera, 0.85f + 0.07f * static_cast<float>(k));
                    d.de = m.aluno + Girado(Vector2(0.0f, -1.0f), 360.0f * static_cast<float>(k) / 7.0f) * kRaioDaCerca;
                    if (NoCampo(c, d.de, 14.0f)) ds.push_back(d);
                }
                return ds;
            default: return ds;
        }
    }

    Vector2 Conduzir(const Duvida& d, const Vector2 onde, const Vector2 v, const Vector2 aluno, const float ha, const float dt) {
        switch (d.faz) {
            case Programa::Persegue: {
                if (ha >= d.quando) return v;
                const Vector2 quer = Rumo(onde, aluno);
                const float falta = Math::ToDegrees(std::atan2(v.x * quer.y - v.y * quer.x, v.x * quer.x + v.y * quer.y));
                return Girado(v, std::clamp(falta, -kGiraPorSegundo * dt, kGiraPorSegundo * dt));
            }
            case Programa::Espera:
            case Programa::Orbita:
                if (ha < d.quando) return Vector2::Zero;
                return v.Length() > 1.0f ? v : Rumo(onde, aluno) * kVelocidadeDaQueEsperou;
            case Programa::Volta:
                return d.v * std::clamp(1.0f - ha / d.quando, -1.0f, 1.0f);
            case Programa::Reta:
            case Programa::Divide: break;
        }
        return v;
    }

    bool SeDivide(const Duvida& d, const float ha) { return d.faz == Programa::Divide && d.vezes > 0 && ha >= d.quando; }

    std::array<Duvida, 2> Dividir(const Duvida& d, const Vector2 onde, const Vector2 v) {
        std::array<Duvida, 2> duas = {d, d};
        for (std::size_t k = 0; k < duas.size(); ++k) {
            duas[k].de = onde;
            duas[k].v = Girado(v, k == 0 ? -kAbreADivisao : kAbreADivisao);
            duas[k].vezes = d.vezes - 1;
        }
        return duas;
    }

    Vector2 NaOrbita(const Duvida& d, const Vector2 centro, const float ha) {
        return centro + Girado(Vector2(1.0f, 0.0f), d.angulo + kGiraNaOrbita * ha) * kRaioDaOrbita;
    }

    bool MudouDeRumo(const Vector2 antes, const Vector2 agora) {
        const float a = antes.Length(), b = agora.Length();
        if (a < 0.01f || b < 0.01f) return (a < 0.01f) != (b < 0.01f);
        return Vector2::Dot(antes, agora) < 0.8f * a * b;
    }

    // ---- O bote ----

    Investida BoteEm(const Vector2 de, const Vector2 alvo, const Campo& c) {
        // Na borda ela para antes, sem sair do rumo: senao passaria ao lado de quem esta encostado nela.
        constexpr float kFolga = 20.0f;
        const Vector2 rumo = Rumo(de, alvo);
        float passa = kPassaDoAlvo;
        const auto cabe = [&passa](const float onde, const float anda, const float menor, const float maior) {
            if (std::fabs(anda) > 0.001f) passa = std::min(passa, ((anda > 0.0f ? maior : menor) - onde) / anda);
        };
        cabe(alvo.x, rumo.x, c.x + kFolga, c.x + c.w - kFolga);
        cabe(alvo.y, rumo.y, c.y + kFolga, c.y + c.h - kFolga);
        return Investida{de, alvo + rumo * std::max(0.0f, passa)};
    }

    Vector2 NoBote(const Investida& b, const float ha, const Vector2 casa) {
        const Tempos t = TemposDe(Golpe::Bote);
        const Vector2 recua = Rumo(b.de, b.ate) * -kRecuo;
        // Travada, ela nao anda mais com as outras, ate voltar.
        if (ha < t.faz) return (ha < t.trava ? casa : b.de) + recua * Suave(ha / t.faz);
        if (ha < t.faz + kDuraOBote) return b.de + recua + (b.ate - b.de - recua) * std::pow((ha - t.faz) / kDuraOBote, 1.4f);
        return b.ate + (casa - b.ate) * Suave((ha - t.faz - kDuraOBote) / kVoltaDoBote);
    }

    bool BoteMachuca(const float ha) { return ha < TemposDe(Golpe::Bote).faz + kDuraOBote; }

    // ---- O escudo ----

    int Devolve(const int antes, const int chegaram) { return (antes + chegaram) / kDevolveUmaEm - antes / kDevolveUmaEm; }

    // ---- O chao ----

    std::vector<Zona> ZonasDe(const Golpe g, const Vector2 aluno, Variacao::Sorteio& s, const Campo& c) {
        if (g == Golpe::SemTextura) {
            const Vector2 centro = DentroDe(c, aluno, kMeiaTextura), meia(kMeiaTextura, kMeiaTextura);
            return {Zona{{centro - meia, centro + meia}, 0.95f, 2.2f, false}};
        }
        if (g != Golpe::Coluna) return {};
        // A dele, e outra ao lado, com lugar entre as duas.
        const auto coluna = [&](const float x) {
            const float meio = std::clamp(x, c.x + kMeiaColuna, c.x + c.w - kMeiaColuna);
            return Zona{{Vector2(meio - kMeiaColuna, c.y), Vector2(meio + kMeiaColuna, c.y + c.h)}, 0.9f, 0.5f, true};
        };
        const float longe = s.Real(150.0f, 250.0f), lado = s.Chance(0.5f) ? 1.0f : -1.0f, x = aluno.x + lado * longe;
        const bool cabe = x > c.x + kMeiaColuna && x < c.x + c.w - kMeiaColuna;
        return {coluna(aluno.x), coluna(cabe ? x : aluno.x - lado * longe)};
    }

    // ---- A estrela ----

    Vector2 AlvoDaEstrela(Variacao::Sorteio& s, const Vector2 aluno, const Campo& c) {
        constexpr float kFolga = 60.0f;
        const float lado = s.Chance(0.5f) ? 1.0f : -1.0f, quanto = s.Real(0.0f, 110.0f);
        const Vector2 acima = DentroDe(c, aluno + Vector2(lado * quanto, -kAcimaDeQuemJoga), kFolga);
        if ((acima - aluno).Length() >= kMaisPertoAEstrela) return acima;
        // No alto do campo nao ha acima: ela vai para o lado em que cabe.
        const float para = aluno.x + lado * kAcimaDeQuemJoga;
        const bool cabe = para > c.x + kFolga && para < c.x + c.w - kFolga;
        return DentroDe(c, Vector2(cabe ? para : aluno.x - lado * kAcimaDeQuemJoga, acima.y), kFolga);
    }

    Vector2 OndeAEstrela(const Vector2 de, const Vector2 alvo, const float ha) {
        const float u = std::clamp(ha / kVoaAEstrela, 0.0f, 1.0f);
        // Ela sai depressa e chega devagar, num arco.
        return de + (alvo - de) * (1.0f - (1.0f - u) * (1.0f - u)) - Vector2(0.0f, 240.0f * u * (1.0f - u));
    }

    std::vector<Vector2> TirosDaEstrela(const float gira) {
        constexpr int kTiros = kPontasDaEstrela * 3;
        std::vector<Vector2> v;
        for (int k = 0; k < kTiros; ++k) {
            v.push_back(Girado(Vector2(1.0f, 0.0f), gira + 360.0f * static_cast<float>(k) / static_cast<float>(kTiros)) * (k % 3 == 0 ? kPontaDaEstrela : kMioloDaEstrela));
        }
        return v;
    }
}
