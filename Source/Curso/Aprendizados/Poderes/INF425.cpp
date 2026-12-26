//
// As regras puras dos poderes da INF 425 (o Daniel). Ver INF425.h.
//

#include "INF425.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace Aprendizados {

    bool Regressao::Modelo::Acertou() {
        erros = 0;
        if (cadaQuantas <= 1) return false;
        if (++acertos < kEpoca) return false;
        acertos = 0;
        --cadaQuantas;
        return true;
    }

    bool Regressao::Modelo::Errou() {
        if (++erros < kErros) return false;
        const bool perdeu = cadaQuantas < kDe || acertos > 0;
        *this = {};
        return perdeu;
    }

    bool Regressao::Modelo::Mira(const int n) const { return n >= 0 && n % cadaQuantas == cadaQuantas - 1; }

    float Regressao::Modelo::Aprendeu() const {
        const int epocas = kDe - cadaQuantas;
        return static_cast<float>(epocas * kEpoca + acertos) / static_cast<float>((kDe - 1) * kEpoca);
    }

    std::optional<Regressao::Reta> Regressao::Ajustar(const std::vector<std::pair<float, Vector2>>& pontos,
                                                      const float agora) {
        if (pontos.size() < 2) return std::nullopt;
        // Os minimos quadrados de x(t) e de y(t), cada um uma reta, em volta da media do tempo.
        double mt = 0.0;
        double mx = 0.0;
        double my = 0.0;
        for (const auto& [t, p] : pontos) {
            mt += t;
            mx += p.x;
            my += p.y;
        }
        const double n = static_cast<double>(pontos.size());
        mt /= n;
        mx /= n;
        my /= n;
        double stt = 0.0;
        double stx = 0.0;
        double sty = 0.0;
        for (const auto& [t, p] : pontos) {
            const double dt = t - mt;
            stt += dt * dt;
            stx += dt * (p.x - mx);
            sty += dt * (p.y - my);
        }
        if (stt <= 1e-9) return std::nullopt;
        const Vector2 velocidade(static_cast<float>(stx / stt), static_cast<float>(sty / stt));
        const float daqui = static_cast<float>(agora - mt);
        const Vector2 em(static_cast<float>(mx) + velocidade.x * daqui, static_cast<float>(my) + velocidade.y * daqui);
        return Reta{em, velocidade};
    }

    Vector2 Outlier::Desviar(const Vector2 tiro, const Vector2 velocidade, const Vector2 aluno, const float dt) {
        const float rapidez = velocidade.Length();
        Vector2 longe = tiro - aluno;
        if (rapidez <= 0.0f || longe.LengthSq() <= 0.0f || dt <= 0.0f) return velocidade;
        longe.Normalize();
        // O angulo de agora ate o rumo de longe, virando no maximo kGiro * dt.
        const float agoraAng = std::atan2(velocidade.y, velocidade.x);
        const float alvoAng = std::atan2(longe.y, longe.x);
        float diferenca = alvoAng - agoraAng;
        while (diferenca > Math::Pi) diferenca -= Math::TwoPi;
        while (diferenca < -Math::Pi) diferenca += Math::TwoPi;
        const float maximo = Math::ToRadians(kGiro) * dt;
        const float vira = std::clamp(diferenca, -maximo, maximo);
        const float novo = agoraAng + vira;
        return Vector2(std::cos(novo) * rapidez, std::sin(novo) * rapidez);
    }

    KMedias::Agrupamento KMedias::Agrupar(const std::vector<Vector2>& pontos, const int k) {
        Agrupamento a;
        if (pontos.empty() || k <= 0) return a;
        const std::size_t n = pontos.size();
        if (n <= static_cast<std::size_t>(k)) {
            for (std::size_t i = 0; i < n; ++i) {
                a.grupo.push_back(static_cast<int>(i));
                a.centros.push_back(pontos[i]);
            }
            return a;
        }
        // Os centros comecam no primeiro e, depois, no mais longe dos ja escolhidos.
        a.centros.push_back(pontos.front());
        while (static_cast<int>(a.centros.size()) < k) {
            std::size_t melhor = 0;
            float longe = -1.0f;
            for (std::size_t i = 0; i < n; ++i) {
                float perto = std::numeric_limits<float>::max();
                for (const Vector2& c : a.centros) perto = std::min(perto, (pontos[i] - c).LengthSq());
                if (perto > longe) {
                    longe = perto;
                    melhor = i;
                }
            }
            a.centros.push_back(pontos[melhor]);
        }
        a.grupo.assign(n, 0);
        for (int volta = 0; volta < kVoltas; ++volta) {
            for (std::size_t i = 0; i < n; ++i) {
                int melhor = 0;
                for (int g = 1; g < k; ++g) {
                    if ((pontos[i] - a.centros[static_cast<std::size_t>(g)]).LengthSq() <
                        (pontos[i] - a.centros[static_cast<std::size_t>(melhor)]).LengthSq()) {
                        melhor = g;
                    }
                }
                a.grupo[i] = melhor;
            }
            for (int g = 0; g < k; ++g) {
                Vector2 soma = Vector2::Zero;
                int quantos = 0;
                for (std::size_t i = 0; i < n; ++i) {
                    if (a.grupo[i] != g) continue;
                    soma += pontos[i];
                    ++quantos;
                }
                if (quantos > 0) a.centros[static_cast<std::size_t>(g)] = soma * (1.0f / static_cast<float>(quantos));
            }
        }
        return a;
    }

    float Correlacao::R(const Vector2 a, const Vector2 b) {
        const float tamanhos = a.Length() * b.Length();
        return tamanhos > 1.0f ? Vector2::Dot(a, b) / tamanhos : 0.0f;
    }

    std::vector<std::size_t> Correlacao::Correlacionados(const Vector2 rente, const std::vector<Vector2>& velocidades) {
        std::vector<std::size_t> fortes;
        for (std::size_t k = 0; k < velocidades.size(); ++k) {
            if (R(rente, velocidades[k]) >= kForte) fortes.push_back(k);
        }
        std::stable_sort(fortes.begin(), fortes.end(), [&](const std::size_t a, const std::size_t b) {
            return R(rente, velocidades[a]) > R(rente, velocidades[b]);
        });
        if (fortes.size() > static_cast<std::size_t>(kMaximo)) fortes.resize(static_cast<std::size_t>(kMaximo));
        return fortes;
    }

    int Histograma::Coluna(const float x, const float esquerda, const float direita) {
        const float largura = direita - esquerda;
        if (largura <= 0.0f) return 0;
        const int c = static_cast<int>(std::floor((x - esquerda) / largura * static_cast<float>(kColunas)));
        return std::clamp(c, 0, kColunas - 1);
    }

    std::vector<int> Histograma::Contar(const std::vector<float>& tiros, const float esquerda, const float direita) {
        std::vector<int> contas(kColunas, 0);
        for (const float x : tiros) contas[static_cast<std::size_t>(Coluna(x, esquerda, direita))] += 1;
        return contas;
    }

    std::optional<int> Histograma::MaisCheia(const std::vector<int>& contas, const int perto) {
        std::optional<int> melhor;
        for (int c = 0; c < static_cast<int>(contas.size()); ++c) {
            const int n = contas[static_cast<std::size_t>(c)];
            if (n <= 0) continue;
            if (!melhor) {
                melhor = c;
                continue;
            }
            const int m = contas[static_cast<std::size_t>(*melhor)];
            if (n > m || (n == m && std::abs(c - perto) < std::abs(*melhor - perto))) melhor = c;
        }
        return melhor;
    }

    bool Histograma::Andar(Marca& marca, const std::vector<int>& contas, const int doAluno, const float dt) {
        marca.desde += dt;
        const int dela = marca.coluna ? contas[static_cast<std::size_t>(*marca.coluna)] : 0;
        if (dela > 0 && *marca.coluna == doAluno) {
            marca.dentro += dt;
            return marca.dentro >= kDentro;
        }
        marca.dentro = 0.0f;
        if (dela > 0 && marca.desde < kFica) return false;
        const std::optional<int> cheia = MaisCheia(contas, doAluno);
        marca.desde = 0.0f;
        marca.coluna.reset();
        if (cheia && contas[static_cast<std::size_t>(*cheia)] >= kMinimo) marca.coluna = cheia;
        return false;
    }

    Recarga Histograma::EmT(const float t, const float ultimo) {
        if (ultimo < 0.0f) return Enchendo(0.0f, kPrimeiro, t);
        if (t - ultimo < kBarras) return {true, 1.0f - (t - ultimo) / kBarras};
        return Enchendo(ultimo + kBarras, ultimo + kEspera, t);
    }

    bool Bootstrap::NaAmostra(const std::size_t i) { return i % 2 == 0; }

    bool Bootstrap::Volta(const int n) { return n >= 0 && n % kACada == 0; }
}
