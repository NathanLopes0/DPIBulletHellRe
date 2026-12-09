//
// As correntes do Vitor: saem dos quatro cantos do campo e prendem o aluno.
//

#include "Correntes.h"

#include <algorithm>
#include <cmath>

namespace Correntes {

    namespace {
        constexpr float kPi = 3.14159265358979f;

        float Distancia(const Ponto a, const Ponto b) { return std::hypot(b.x - a.x, b.y - a.y); }

        Ponto Entre(const Ponto a, const Ponto b, const float u) {
            return Ponto{a.x + (b.x - a.x) * u, a.y + (b.y - a.y) * u};
        }

        /// A direcao de 'de' para 'ate', de tamanho 1; sem distancia, para a direita.
        Ponto Direcao(const Ponto de, const Ponto ate) {
            const float d = Distancia(de, ate);
            if (d <= 1e-3f) return Ponto{1.0f, 0.0f};
            return Ponto{(ate.x - de.x) / d, (ate.y - de.y) / d};
        }

        /// A ponta anda de 'de' ate 'ate' a 'velocidade': onde ela esta 't' segundos depois, e se chegou.
        bool Andar(const Ponto de, const Ponto ate, const float velocidade, const float t, Ponto& ponta) {
            const float d = Distancia(de, ate);
            if (d <= 1e-3f || velocidade <= 0.0f || t * velocidade >= d) {
                ponta = ate;
                return true;
            }
            ponta = Entre(de, ate, t * velocidade / d);
            return false;
        }

        /// No aviso: kArmado px fora do canto, na direcao da mira, tremendo.
        Ponto Armada(const Corrente& c) {
            const Ponto u = Direcao(c.de, c.mira);
            const Ponto tremor = Tremor(c.t);
            return Ponto{c.de.x + u.x * kArmado + tremor.x, c.de.y + u.y * kArmado + tremor.y};
        }

        /// Um contorno fechado de 'lados' lados em volta de 'c': 'a' ao longo de 'u', 'b' ao longo de 'n'.
        void Contorno(std::vector<Traco>& tracos, const Ponto c, const Ponto u, const float a, const float b,
                      const int lados, const bool claro) {
            const auto ponto = [&](const int k) {
                const float th = 2.0f * kPi * static_cast<float>(k) / static_cast<float>(lados);
                const float ca = std::cos(th) * a;
                const float sb = std::sin(th) * b;
                return Ponto{c.x + u.x * ca - u.y * sb, c.y + u.y * ca + u.x * sb};
            };
            for (int k = 0; k < lados; ++k) tracos.push_back({ponto(k), ponto(k + 1), claro});
        }
    }

    bool FaseDasCorrentes(const std::string& fase) {
        return std::any_of(kFases.begin(), kFases.end(), [&fase](const char* f) { return fase == f; });
    }

    Ponto NoCanto(const Canto c, const Campo& campo) {
        const bool direita = c == Canto::CimaDireita || c == Canto::BaixoDireita;
        const bool baixo = c == Canto::BaixoDireita || c == Canto::BaixoEsquerda;
        return Ponto{direita ? campo.x + campo.w - kRecuoDoCanto : campo.x + kRecuoDoCanto,
                     baixo ? campo.y + campo.h - kRecuoDoCanto : campo.y + kRecuoDoCanto};
    }

    Degrau DegrauDo(const Dificuldade::Nivel n) {
        Degrau d;
        if (n != Dificuldade::Nivel::Dificil) return d;
        d.primeira = 2.2f;
        d.entreRajadasMenor = 3.4f;
        d.entreRajadasMaior = 4.8f;
        d.entreCorrentesMenor = 0.32f;
        d.entreCorrentesMaior = 0.5f;
        d.aviso = 0.72f;
        d.velocidade = 1320.0f;
        d.recuo = 820.0f;
        return d;
    }

    Rajada SortearRajada(Variacao::Sorteio& s, const Degrau& d) {
        Rajada r;
        std::vector<Canto> cantos = {Canto::CimaEsquerda, Canto::CimaDireita, Canto::BaixoDireita,
                                     Canto::BaixoEsquerda};
        s.Embaralhar(cantos);
        float quando = d.aviso;
        for (size_t k = 0; k < static_cast<size_t>(kCantos); ++k) {
            r.ordem[k] = cantos[k];
            if (k > 0) quando += s.Real(d.entreCorrentesMenor, d.entreCorrentesMaior);
            r.saida[k] = quando;
        }
        return r;
    }

    float EntreRajadas(Variacao::Sorteio& s, const Degrau& d) {
        return s.Real(d.entreRajadasMenor, d.entreRajadasMaior);
    }

    bool CabeNaFase(const Rajada& r, const float agora, const float duracaoDaFase) {
        return agora + r.saida.back() <= duracaoDaFase - kFimDasRajadas;
    }

    Corrente Nova(const Rajada& r, const int k, const Degrau& d, const Campo& campo) {
        Corrente c;
        c.canto = r.ordem[static_cast<size_t>(k)];
        c.de = NoCanto(c.canto, campo);
        c.ponta = c.de;
        c.mira = c.de;
        c.espera = std::max(0.0f, r.saida[static_cast<size_t>(k)] - d.aviso);
        return c;
    }

    Ponto AlvoDoAvanco(const Ponto de, const Ponto mira, const Campo& campo) {
        const Ponto u = Direcao(de, mira);
        // O alem para na borda, pela reta, sem mudar o rumo; a mira, nunca: o aluno colado na parede
        // tambem e pego.
        float alem = kAlem;
        const auto limitar = [&alem](const float p, const float du, const float menor, const float maior) {
            if (du < -1e-6f) alem = std::min(alem, std::max(0.0f, (menor - p) / du));
            if (du > 1e-6f) alem = std::min(alem, std::max(0.0f, (maior - p) / du));
        };
        limitar(mira.x, u.x, campo.x + kRecuoDoCanto, campo.x + campo.w - kRecuoDoCanto);
        limitar(mira.y, u.y, campo.y + kRecuoDoCanto, campo.y + campo.h - kRecuoDoCanto);
        return Ponto{mira.x + u.x * alem, mira.y + u.y * alem};
    }

    bool Avancar(Corrente& c, const float dt, const Ponto aluno, const Degrau& d, const Campo& campo) {
        switch (c.estado) {
            case Estado::Esperando:
                c.espera -= dt;
                if (c.espera > 0.0f) return false;
                // O que sobrou do quadro ja conta no aviso.
                c.estado = Estado::Avisando;
                c.t = -c.espera;
                c.espera = 0.0f;
                break;
            case Estado::Acabou:
                return false;
            default:
                c.t += dt;
                break;
        }

        switch (c.estado) {
            case Estado::Avisando:
                c.mira = aluno;
                if (c.t < d.aviso) {
                    c.ponta = Armada(c);
                    return false;
                }
                // Saiu: a mira trava onde o aluno esta agora, e a ponta corre para la.
                c.alvo = AlvoDoAvanco(c.de, c.mira, campo);
                c.estado = Estado::Avancando;
                c.t -= d.aviso;
                if (Andar(c.de, c.alvo, d.velocidade, c.t, c.ponta)) {
                    c.estado = Estado::NaPonta;
                    c.t = 0.0f;
                }
                return true;
            case Estado::Avancando:
                if (Andar(c.de, c.alvo, d.velocidade, c.t, c.ponta)) {
                    c.estado = Estado::NaPonta;
                    c.t = 0.0f;
                }
                return false;
            case Estado::NaPonta:
                c.ponta = c.alvo;
                if (c.t >= kNaPonta) Recolher(c);
                return false;
            case Estado::Recuando:
                if (Andar(c.recuaDe, c.de, d.recuo, c.t, c.ponta)) c.estado = Estado::Acabou;
                return false;
            default:
                return false;
        }
    }

    void Prender(Corrente& c, const int quem, const Ponto onde) {
        c.estado = Estado::Presa;
        c.t = 0.0f;
        c.aluno = quem;
        c.ponta = onde;
    }

    void Puxar(Corrente& c, const Ponto onde) {
        if (c.estado == Estado::Presa) c.ponta = onde;
    }

    void Recolher(Corrente& c) {
        if (c.estado == Estado::Acabou || c.estado == Estado::Recuando) return;
        if (c.estado == Estado::Esperando) {
            c.estado = Estado::Acabou;
            return;
        }
        c.recuaDe = c.ponta;
        c.estado = Estado::Recuando;
        c.t = 0.0f;
    }

    bool Machuca(const Corrente& c) { return c.estado == Estado::Avancando; }

    bool Aparece(const Corrente& c) { return c.estado != Estado::Esperando && c.estado != Estado::Acabou; }

    bool Saiu(const Corrente& c) { return c.estado != Estado::Esperando && c.estado != Estado::Avisando; }

    Ponto Tremor(const float t) {
        // Duas frequencias que nao se casam: o tremor nao parece uma mola.
        return Ponto{kTremor * std::sin(t * kRitmoDoTremor),
                     kTremor * 0.7f * std::sin(t * kRitmoDoTremor * 1.37f + 1.0f)};
    }

    bool MiraAcesa(const float t, const float aviso) {
        if (aviso <= 0.0f) return true;
        // O pisca acelera de 6 a 22 vezes por segundo; no ultimo decimo do aviso, fica acesa.
        const float u = std::clamp(t / aviso, 0.0f, 1.0f);
        if (u >= 0.9f) return true;
        const float voltas = t * (6.0f + 16.0f * u);
        return voltas - std::floor(voltas) < 0.6f;
    }

    std::vector<Ponto> Elos(const Ponto de, const Ponto ate) {
        std::vector<Ponto> elos;
        const float d = Distancia(de, ate);
        const int n = static_cast<int>(d / kPassoDoElo);
        elos.reserve(static_cast<size_t>(n) + 1);
        for (int i = 0; i <= n; ++i) {
            elos.push_back(d > 1e-3f ? Entre(de, ate, static_cast<float>(i) * kPassoDoElo / d) : de);
        }
        return elos;
    }

    std::vector<Traco> Tracos(const Ponto de, const Ponto ate) {
        std::vector<Traco> tracos;
        const Ponto u = Direcao(de, ate);
        const auto elos = Elos(de, ate);
        tracos.reserve(elos.size() * 10);
        for (size_t i = 0; i < elos.size(); ++i) {
            const Ponto c = elos[i];
            if (i % 2 == 0) {
                // De frente: um oval, o contorno escuro e o brilho por dentro.
                Contorno(tracos, c, u, kMeioElo, kMeiaLargura, 8, false);
                Contorno(tracos, c, u, kMeioElo - 1.5f, kMeiaLargura - 1.5f, 8, true);
            } else {
                // De lado: uma barra de tres linhas, a do meio clara.
                for (const float lado : {-1.0f, 0.0f, 1.0f}) {
                    const Ponto o{-u.y * lado, u.x * lado};
                    tracos.push_back({Ponto{c.x - u.x * kMeioElo + o.x, c.y - u.y * kMeioElo + o.y},
                                      Ponto{c.x + u.x * kMeioElo + o.x, c.y + u.y * kMeioElo + o.y}, lado == 0.0f});
                }
            }
        }
        return tracos;
    }

    Ponto Tornozelo(const Ponto aluno) { return Ponto{aluno.x, aluno.y + kNoTornozelo}; }

    std::vector<Traco> Algema(const Ponto centro) {
        std::vector<Traco> tracos;
        const Ponto u{1.0f, 0.0f};
        Contorno(tracos, centro, u, kMeiaLarguraDaAlgema, kMeiaAlturaDaAlgema, 16, false);
        Contorno(tracos, centro, u, kMeiaLarguraDaAlgema - 1.5f, kMeiaAlturaDaAlgema - 1.5f, 16, true);
        // O cadeado, pendurado na frente do aro: uma caixinha com o buraco da chave.
        const float x0 = centro.x - 4.0f;
        const float x1 = centro.x + 4.0f;
        const float y0 = centro.y + kMeiaAlturaDaAlgema - 1.0f;
        const float y1 = centro.y + kMeiaAlturaDaAlgema + 6.0f;
        tracos.push_back({Ponto{x0, y0}, Ponto{x1, y0}, false});
        tracos.push_back({Ponto{x1, y0}, Ponto{x1, y1}, false});
        tracos.push_back({Ponto{x1, y1}, Ponto{x0, y1}, false});
        tracos.push_back({Ponto{x0, y1}, Ponto{x0, y0}, false});
        tracos.push_back({Ponto{centro.x, y0 + 2.0f}, Ponto{centro.x, y1 - 2.0f}, true});
        return tracos;
    }

    std::vector<Traco> Tracejado(const Ponto de, const Ponto ate) {
        std::vector<Traco> tracos;
        const float d = Distancia(de, ate);
        if (d <= 1e-3f) return tracos;
        for (float s = 0.0f; s < d; s += kTraco + kVao) {
            tracos.push_back({Entre(de, ate, s / d), Entre(de, ate, std::min(d, s + kTraco) / d), true});
        }
        return tracos;
    }
}
