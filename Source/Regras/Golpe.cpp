//
// O golpe do orientador no TCC: o da materia que ele da.
//

#include "Golpe.h"

#include <algorithm>
#include <cmath>
#include <numeric>

namespace Golpe {

    Materia DoProfessor(const std::string& professor) {
        if (professor == "André" || professor == "Andre") return Materia::Andre;
        if (professor == "Salles") return Materia::Salles;
        if (professor == "Ricardo") return Materia::Ricardo;
        if (professor == "Thiago") return Materia::Thiago;
        if (professor == "Luizinho") return Materia::Luizinho;
        if (professor == "Vladimir") return Materia::Vladimir;
        if (professor == "Júlio" || professor == "Julio") return Materia::Julio;
        if (professor == "Maria Lúcia" || professor == "Maria Lucia") return Materia::MariaLucia;
        if (professor == "Lucas") return Materia::Lucas;
        if (professor == "Vitor") return Materia::Vitor;
        if (professor == "Arroyo") return Materia::Arroyo;
        if (professor == "Goulart") return Materia::Goulart;
        if (professor == "Daniel") return Materia::Daniel;
        if (professor == "Michel") return Materia::Michel;
        if (professor == "Sabrina") return Materia::Sabrina;
        if (professor == "Lucas Ferreira") return Materia::Ferreira;
        if (professor == "Mauro") return Materia::Mauro;
        return Materia::Generico;
    }

    namespace {
        // A rodada de cada materia (DaVez).

        void DoAndre(Rodada& r) {
            // For (i = 0; i < 4; i++) - um tiro por volta do laco.
            r.duracao = 2.0f;
            for (int i = 0; i < 4; ++i) {
                Tiro t;
                t.quando = 0.1f * static_cast<float>(i);
                r.tiros.push_back(t);
            }
        }

        void DoSalles(Rodada& r) {
            // Push, push, push, push - cada um em cima do outro -, e o pop comeca pelo de cima.
            r.duracao = 2.0f;
            for (int i = 0; i < 4; ++i) {
                Tiro t;
                t.quando = 0.2f * static_cast<float>(i);
                t.dy = -34.0f - 22.0f * static_cast<float>(i);
                const float pop = 0.9f + 0.15f * static_cast<float>(3 - i);
                t.espera = pop - t.quando;
                r.tiros.push_back(t);
            }
        }

        void DoRicardo(Rodada& r, Variacao::Sorteio& s) {
            // O barramento: oito fios, e so os bits 1 do byte atiram.
            r.duracao = 1.5f;
            const auto bits = Byte(s);
            for (int b = 0; b < 8; ++b) {
                if (!bits[static_cast<size_t>(b)]) continue;
                Tiro t;
                t.dx = (static_cast<float>(b) - 3.5f) * 12.0f;
                t.paralelo = true;
                r.tiros.push_back(t);
            }
        }

        void DoThiago(Rodada& r) {
            // Cada escrita fica na linha, esperando o commit.
            r.duracao = 3.0f;
            for (int i = 0; i < 6; ++i) {
                Tiro t;
                t.quando = 0.3f * static_cast<float>(i);
                t.dx = -50.0f + 20.0f * static_cast<float>(i);
                t.dy = -40.0f;
                t.espera = 2.0f - t.quando;
                r.tiros.push_back(t);
            }
        }

        void DoLuizinho(Rodada& r) {
            // Dois ponteiros, um de cada lado, apontando para o chefe.
            r.duracao = 1.0f;
            for (const float lado : {-60.0f, 60.0f}) {
                Tiro t;
                t.desvio = lado;
                t.velocidade = 650.0f;
                t.curva = 260.0f;
                r.tiros.push_back(t);
            }
        }

        void DoVladimir(Rodada& r) {
            // S -> S S, duas vezes: um tiro, dois, quatro.
            r.duracao = 2.0f;
            Tiro t;
            t.divide = 0.14f;
            t.geracoes = 1;
            r.tiros.push_back(t);
        }

        void DoJulio(Rodada& r) {
            // O gradiente: cada passo erra para um lado, e erra menos.
            r.duracao = 1.5f;
            for (int i = 0; i < 3; ++i) {
                Tiro t;
                t.quando = 0.15f * static_cast<float>(i);
                t.onda = (i % 2 == 0) ? 60.0f : -60.0f;
                r.tiros.push_back(t);
            }
        }

        void DaMariaLucia(Rodada& r) {
            // O observer nao tem relogio: quem dispara e o aluno.
            r.duracao = 1.0f;
        }

        void DoLucas(Rodada& r) {
            // O fetch vai ao servidor, de lado, e a resposta volta no chefe.
            r.duracao = 1.5f;
            for (int i = 0; i < 3; ++i) {
                Tiro t;
                t.quando = 0.12f * static_cast<float>(i);
                t.desvio = (i % 2 == 0) ? 50.0f : -50.0f;
                t.reMira = 0.3f;
                r.tiros.push_back(t);
            }
        }

        void DoVitor(Rodada& r, const int k) {
            // A janela: uma rajada do tamanho dela.
            r.duracao = 2.2f;
            const int n = Janela(k);
            for (int i = 0; i < n; ++i) {
                Tiro t;
                t.quando = 0.08f * static_cast<float>(i);
                r.tiros.push_back(t);
            }
        }

        void DoArroyo(Rodada& r, const int k) {
            // A busca binaria: cada rodada corta o intervalo pela metade - os dois tiros saem
            // abertos, viram para o chefe no meio do voo e se fecham nele, cada vez mais perto.
            r.duracao = 1.2f;
            const float metade = 48.0f / static_cast<float>(1 << (k % 4));
            for (const float lado : {-metade, metade}) {
                Tiro t;
                t.desvio = lado;
                t.reMira = 0.22f;
                r.tiros.push_back(t);
            }
        }

        void DoGoulart(Rodada& r, const int k) {
            // O Round Robin: cada rodada e o quantum de um processo - uma rajada curta -, e o
            // seguinte vem de outro lado.
            r.duracao = 1.4f;
            const float lado = 12.0f * static_cast<float>(k % 3 - 1);
            for (int i = 0; i < 3; ++i) {
                Tiro t;
                t.quando = 0.08f * static_cast<float>(i);
                t.desvio = lado;
                r.tiros.push_back(t);
            }
        }

        void DoDaniel(Rodada& r) {
            // O comite: tres arvores, de tres lugares, votam no mesmo alvo - cada tiro sai
            // aberto para um lado e mira de novo no chefe.
            r.duracao = 1.5f;
            for (int i = 0; i < 3; ++i) {
                Tiro t;
                t.quando = 0.05f * static_cast<float>(i);
                t.dx = 26.0f * static_cast<float>(i - 1);
                t.desvio = 30.0f * static_cast<float>(i - 1);
                t.reMira = 0.22f;
                r.tiros.push_back(t);
            }
        }

        void DoMichel(Rodada& r) {
            // O bloco 2x2 do max pooling: quatro tiros num quadrado, que voam juntos, em paralelo.
            r.duracao = 2.0f;
            for (int i = 0; i < 4; ++i) {
                Tiro t;
                const int metade = i / 2;   // inteira: 0, 0, 1, 1
                t.dx = 9.0f * static_cast<float>(2 * (i % 2) - 1);
                t.dy = 9.0f * static_cast<float>(2 * metade - 1);
                t.paralelo = true;
                r.tiros.push_back(t);
            }
        }

        void DaSabrina(Rodada& r) {
            // A dupla helice: duas fitas saem juntas e se enroscam no caminho, cada uma para um
            // lado - e o par seguinte vem logo atras.
            r.duracao = 1.8f;
            for (int i = 0; i < 4; ++i) {
                Tiro t;
                const int par = i / 2;      // inteira: o par de fitas
                t.quando = 0.18f * static_cast<float>(par);
                t.onda = (i % 2 == 0) ? 46.0f : -46.0f;
                r.tiros.push_back(t);
            }
        }

        void DoFerreira(Rodada& r) {
            // O codigo Konami: cima, cima, baixo, baixo, esquerda, direita, esquerda, direita - cada
            // tiro sai um pouco para o lado da seta dele -, e B e A, os dois que se dividem em dois.
            r.duracao = 5.8f;
            constexpr float kSetas[8][2] = {{0, -1}, {0, -1}, {0, 1}, {0, 1}, {-1, 0}, {1, 0}, {-1, 0}, {1, 0}};
            for (int i = 0; i < 8; ++i) {
                Tiro t;
                t.quando = 0.3f * static_cast<float>(i);
                t.dx = 12.0f * kSetas[i][0];
                t.dy = 12.0f * kSetas[i][1];
                r.tiros.push_back(t);
            }
            for (int i = 0; i < 2; ++i) {
                Tiro t;
                t.quando = 2.9f + 0.35f * static_cast<float>(i);
                t.divide = 0.25f;
                r.tiros.push_back(t);
            }
        }

        void DoMauro(Rodada& r) {
            // O Simplex: os tiros saem de vertice em vertice de um losango em volta dele, um por vez, e
            // o ultimo - o otimo - ainda acerta a mira no caminho.
            r.duracao = 2.0f;
            constexpr float kVertices[4][2] = {{-1, 0}, {0, 1}, {1, 0}, {0, -1}};
            for (int i = 0; i < 4; ++i) {
                Tiro t;
                t.quando = 0.14f * static_cast<float>(i);
                t.dx = 22.0f * kVertices[i][0];
                t.dy = 22.0f * kVertices[i][1];
                if (i == 3) t.reMira = 0.25f;
                r.tiros.push_back(t);
            }
        }

        void DoGenerico(Rodada& r) {
            r.duracao = 1.5f;
            for (const float d : {-7.0f, 0.0f, 7.0f}) {
                Tiro t;
                t.desvio = d;
                r.tiros.push_back(t);
            }
        }
    }

    Rodada DaVez(const Materia m, const int k, Variacao::Sorteio& s) {
        Rodada r;
        switch (m) {
            case Materia::Andre: DoAndre(r); break;
            case Materia::Salles: DoSalles(r); break;
            case Materia::Ricardo: DoRicardo(r, s); break;
            case Materia::Thiago: DoThiago(r); break;
            case Materia::Luizinho: DoLuizinho(r); break;
            case Materia::Vladimir: DoVladimir(r); break;
            case Materia::Julio: DoJulio(r); break;
            case Materia::MariaLucia: DaMariaLucia(r); break;
            case Materia::Lucas: DoLucas(r); break;
            case Materia::Vitor: DoVitor(r, k); break;
            case Materia::Arroyo: DoArroyo(r, k); break;
            case Materia::Goulart: DoGoulart(r, k); break;
            case Materia::Daniel: DoDaniel(r); break;
            case Materia::Michel: DoMichel(r); break;
            case Materia::Sabrina: DaSabrina(r); break;
            case Materia::Ferreira: DoFerreira(r); break;
            case Materia::Mauro: DoMauro(r); break;
            case Materia::Generico:
            default: DoGenerico(r); break;
        }
        return r;
    }

    Vector2 Rumo(const Vector2& de, const Vector2& alvo, const float desvio) {
        Vector2 d = alvo - de;
        if (d.Length() < 1.0f) d = Vector2(0.0f, -1.0f);
        d.Normalize();
        const float a = Math::ToRadians(desvio);
        const float c = Math::Cos(a), sn = Math::Sin(a);
        return Vector2(d.x * c - d.y * sn, d.x * sn + d.y * c);
    }

    Vector2 Curvar(const Vector2& velocidade, const Vector2& paraOAlvo, const float grausPorSegundo, const float dt) {
        const float modulo = velocidade.Length();
        if (modulo < 1e-3f || paraOAlvo.Length() < 1e-3f) return velocidade;
        const float agora = Math::Atan2(velocidade.y, velocidade.x);
        const float quer = Math::Atan2(paraOAlvo.y, paraOAlvo.x);
        float falta = std::remainder(quer - agora, 2.0f * Math::Pi);
        const float passo = Math::ToRadians(grausPorSegundo) * dt;
        falta = std::clamp(falta, -passo, passo);
        const float a = agora + falta;
        return Vector2(Math::Cos(a), Math::Sin(a)) * modulo;
    }

    float Oscilacao(const float t, const float amplitude) {
        if (t <= 0.0f) return 0.0f;
        return amplitude * std::exp(-t / kTempoDaOnda) * std::sin(2.0f * Math::Pi * kVoltasDaOnda * t);
    }

    int Notificacoes(const int doAluno, const int dela) {
        return std::max(0, doAluno / kNotificacoes - dela);
    }

    int Janela(const int k) {
        if (k <= 0) return 1;
        if (k == 1) return 2;
        if (k == 2) return 4;
        if (k == 3) return 5;
        if (k == 4) return 6;
        return 3 + (k - 5) % 4;   // a perda: metade, e o dente recomeca
    }

    std::array<bool, 8> Byte(Variacao::Sorteio& s, const int uns) {
        std::vector<int> fios(8);
        std::iota(fios.begin(), fios.end(), 0);
        s.Embaralhar(fios);
        std::array<bool, 8> bits{};
        for (int i = 0; i < std::clamp(uns, 0, 8); ++i) bits[static_cast<size_t>(fios[static_cast<size_t>(i)])] = true;
        return bits;
    }

    namespace {
        Vector2 Girar(const Vector2& d, const float graus) {
            const float a = Math::ToRadians(graus);
            const float c = Math::Cos(a), sn = Math::Sin(a);
            return Vector2(d.x * c - d.y * sn, d.x * sn + d.y * c);
        }
    }

    Saida Sair(const Tiro& t, const Vector2& fonte, const Vector2& alvo) {
        Saida s;
        if (t.paralelo) {
            s.direcao = Rumo(fonte, alvo, t.desvio);
            s.de = fonte + Vector2(-s.direcao.y, s.direcao.x) * t.dx + Vector2(0.0f, t.dy);
        } else {
            s.de = fonte + Vector2(t.dx, t.dy);
            s.direcao = Rumo(s.de, alvo, t.desvio);
        }
        return s;
    }

    Voo Comecar(const Tiro& tiro, const Vector2& direcao) {
        Voo v;
        v.tiro = tiro;
        v.partiu = tiro.espera <= 0.0f;
        v.deLado = Vector2(-direcao.y, direcao.x);
        return v;
    }

    Passo Avancar(Voo& v, const Vector2& posicao, const Vector2& velocidade,
                  const Vector2& ancora, const Vector2& alvo, const float dt) {
        Passo p;
        p.posicao = posicao;
        p.velocidade = velocidade;
        v.idade += dt;
        const Tiro& t = v.tiro;

        // A espera: parado junto de quem atirou.
        if (!v.partiu) {
            if (v.idade < t.espera) {
                p.posicao = ancora + Vector2(t.dx, t.dy);
                p.velocidade = Vector2::Zero;
                return p;
            }
            v.partiu = true;
            // O paralelo parte no rumo de quem atirou: a linha inteira anda junta.
            const Vector2 direcao = Rumo(t.paralelo ? ancora : posicao, alvo, t.desvio);
            p.velocidade = direcao * t.velocidade;
            v.deLado = Vector2(-direcao.y, direcao.x);
        }
        const float voo = v.idade - std::max(0.0f, t.espera);

        // O ponteiro: curva na direcao do alvo.
        if (t.curva > 0.0f && voo < t.curvaAte) {
            p.velocidade = Curvar(p.velocidade, alvo - posicao, t.curva, dt);
        }
        // O fetch: a resposta volta, e aponta para o alvo de uma vez.
        if (t.reMira > 0.0f && !v.remirou && voo >= t.reMira) {
            v.remirou = true;
            p.velocidade = Rumo(posicao, alvo, 0.0f) * p.velocidade.Length();
        }
        // O gradiente: o desvio de lado, que se apaga.
        if (t.onda != 0.0f) {
            const float agora = Oscilacao(voo, t.onda);
            p.posicao = p.posicao + v.deLado * (agora - v.deslocado);
            v.deslocado = agora;
        }
        // A gramatica: s -> s s.
        if (t.divide > 0.0f && voo >= t.divide) p.divide = true;
        return p;
    }

    std::array<Filho, 2> Filhos(const Voo& v, const Vector2& posicao, const Vector2& velocidade,
                                const Vector2& alvo) {
        const Tiro& t = v.tiro;
        Vector2 base = Rumo(posicao, alvo, 0.0f);
        if (t.herdaRumo && velocidade.Length() > 1e-3f) {
            base = velocidade;
            base.Normalize();
        }
        std::array<Filho, 2> filhos;
        for (int i = 0; i < 2; ++i) {
            Tiro f;
            f.velocidade = t.velocidade;
            f.abertura = t.abertura;
            f.herdaRumo = t.herdaRumo;
            if (t.geracoes > 0) {
                f.divide = t.divide;
                f.geracoes = t.geracoes - 1;
            }
            filhos[static_cast<size_t>(i)] = {f, Girar(base, (i == 0 ? -0.5f : 0.5f) * t.abertura)};
        }
        return filhos;
    }
}
