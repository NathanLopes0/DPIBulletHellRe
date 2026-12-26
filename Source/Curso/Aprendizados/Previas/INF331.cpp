//
// As previas dos poderes da INF 331 (o Vladimir): a maquina de Turing, o fecho de Kleene, o
// nao-determinismo, o automato que rejeita e o estado morto. As regras deles estao em
// Poderes/INF331.h.
//

#include "PreviasDosPoderes.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <string>
#include <vector>

#include "../../../Motor/Math.h"
#include "../Poderes/INF331.h"
#include "Desenho.h"

namespace Aprendizados {
    namespace Previas {
        Quadro PreviaDaTuring(const float t) {
            Quadro q;
            q.pontos.push_back({Marca::Professor, 0.5f, 0.12f});
            constexpr float kX = 0.5f;
            constexpr float kY = 0.88f;
            constexpr float kFitaY = 0.76f;
            constexpr float kCasaL = 0.07f;
            constexpr float kPassoP = 0.08f;
            constexpr float kSobe = 0.55f;
            const float x0 = kX - kCasaL * static_cast<float>(Turing::kCasas) / 2.0f;
            const auto centro = [&](const int casa) { return x0 + kCasaL * (static_cast<float>(casa) + 0.5f); };
            const int passo = static_cast<int>(t / kPassoP);
            // As Duvidas que ja sairam: cada 1 lido, subindo da casa.
            for (int n = 0; n <= passo; ++n) {
                const int casa = Turing::Cabeca(n);
                if (!Turing::Um(casa, Turing::Uns(n / Turing::kPassosPorVolta))) continue;
                NoCampo(q, Marca::Duvida, centro(casa), kFitaY - 0.04f - kSobe * (t - kPassoP * static_cast<float>(n)));
            }
            // A fita: as casas, os 1 cheios, a cabeca em cima da casa lida e o estado no fim da fita.
            const int uns = Turing::Uns(passo / Turing::kPassosPorVolta);
            for (int casa = 0; casa < Turing::kCasas; ++casa) {
                const float c = centro(casa);
                Retangulo(q, Marca::Efeito, c - kCasaL * 0.42f, kFitaY - 0.025f, c + kCasaL * 0.42f, kFitaY + 0.025f);
                if (Turing::Um(casa, uns)) q.pontos.push_back({Marca::Efeito, c, kFitaY});
            }
            const float cabeca = centro(Turing::Cabeca(passo));
            Tracar(q, Marca::Efeito, cabeca - 0.02f, kFitaY - 0.06f, cabeca + 0.02f, kFitaY - 0.06f);
            Tracar(q, Marca::Efeito, cabeca - 0.02f, kFitaY - 0.06f, cabeca, kFitaY - 0.035f);
            Tracar(q, Marca::Efeito, cabeca + 0.02f, kFitaY - 0.06f, cabeca, kFitaY - 0.035f);
            q.rotulos.push_back({"q" + std::to_string(Turing::Estado(passo)), centro(Turing::kCasas) + 0.03f, kFitaY});
            q.pontos.push_back({Marca::Aluno, kX, kY});
            return q;
        }

        Quadro PreviaDoKleene(const float t) {
            Quadro q;
            constexpr float kX = 0.5f;
            constexpr float kY = 0.74f;
            constexpr float kAcaba = 1.9f;
            constexpr float kVoo = 0.35f;
            q.pontos.push_back({Marca::Professor, 0.5f, 0.12f});
            const std::vector<Rente> kTiros = {{0.2f, -1.0f}, {0.5f, 1.0f}, {0.8f, 1.0f}, {1.05f, -1.0f}, {1.3f, 1.0f}};
            const int passaram = Raspar(q, kX, kY, kTiros, t);
            if (t < kAcaba) {
                Kleene::Palavra palavra;
                for (int k = 0; k < passaram; ++k) palavra.Ler(static_cast<int>(kTiros[static_cast<std::size_t>(k)].lado));
                if (!palavra.Letras().empty()) q.rotulos.push_back({palavra.Letras(), kX, kY - 0.14f});
            } else {
                // A palavra aceita: duas Duvidas por letra, uma atras da outra.
                const int duvidas = Kleene::Vale(static_cast<int>(kTiros.size()));
                for (int k = 0; k < duvidas; ++k) {
                    const float u = Fase(t, kAcaba + 0.07f * static_cast<float>(k), kAcaba + 0.07f * static_cast<float>(k) + kVoo);
                    if (u > 0.0f && u < 1.0f) NoCampo(q, Marca::Duvida, kX, kY - 0.06f - (kY - 0.2f) * u);
                }
                q.rotulos.push_back({"(a|b)*", 0.72f, 0.4f});
                if (t > kAcaba + kVoo && t < kAcaba + 1.1f) Circulo(q, Marca::Efeito, 0.5f, 0.12f, 0.06f, 12);
            }
            return q;
        }

        Quadro PreviaDoNaoDeterminismo(const float t) {
            Quadro q;
            q.pontos.push_back({Marca::Professor, 0.5f, 0.12f});
            constexpr float kY = 0.84f;
            constexpr float kAbre = 0.7f;
            constexpr float kAcerto = 2.0f;
            const float x = 0.3f + 0.08f * std::sin(Math::TwoPi * t / kCicloDaPrevia);
            const Vector2 espelho = NaoDeterminismo::Espelho(Vector2(x, kY), 0.0f, 1.0f);
            const bool ramo = t >= kAbre && t < kAcerto;
            // O tiro do professor que vem no aluno.
            const float tiroY = 0.2f + (kY - 0.2f) * Fase(t, kAcerto - 1.0f, kAcerto);
            if (t >= kAcerto - 1.0f && t < kAcerto) q.pontos.push_back({Marca::TiroDoProfessor, x, tiroY});
            // As Duvidas: do aluno sempre, e do espelho junto no ramo.
            for (int n = 0; n < 12; ++n) {
                const float sai = 0.25f * static_cast<float>(n);
                if (t < sai) break;
                const float y = kY - 0.06f - 0.7f * (t - sai);
                const float de = sai < kAcerto ? x : espelho.x;
                NoCampo(q, Marca::Duvida, de, y);
                if (sai >= kAbre && sai < kAcerto) NoCampo(q, Marca::Duvida, espelho.x, y);
            }
            if (ramo) {
                q.pontos.push_back({Marca::Apagado, espelho.x, kY});
                Tracejado(q, Marca::Efeito, x + 0.04f, kY, espelho.x - 0.04f, kY, 0.02f);
                q.rotulos.push_back({"ε", 0.5f, kY - 0.05f});
            }
            const bool depois = t >= kAcerto;
            if (depois && t < kAcerto + 0.5f) {
                Xis(q, Marca::Efeito, x, kY, 0.03f);
                Circulo(q, Marca::Efeito, espelho.x, kY, 0.05f);
                Circulo(q, Marca::Efeito, espelho.x, kY, 0.065f);
            }
            q.pontos.push_back({Marca::Aluno, depois ? espelho.x : x, kY});
            return q;
        }

        Quadro PreviaDoRejeita(const float t) {
            Quadro q;
            constexpr float kProfX = 0.5f;
            constexpr float kProfY = 0.12f;
            q.pontos.push_back({Marca::Professor, kProfX, kProfY});
            constexpr float kX = 0.5f;
            constexpr float kY = 0.84f;
            constexpr float kLe = 1.4f;
            constexpr float kVolta = 1.8f;
            // Seis tiros caindo em volta do aluno; na leitura, os perto viram X e voltam como Duvida.
            const float xs[6] = {0.3f, 0.42f, 0.55f, 0.66f, 0.2f, 0.8f};
            const float caem[6] = {0.0f, 0.15f, 0.3f, 0.1f, 0.25f, 0.05f};
            for (int k = 0; k < 6; ++k) {
                const float y = 0.2f + 0.28f * std::min(t, kLe) - caem[k] + 0.3f;
                const bool perto = std::fabs(xs[k] - kX) < 0.2f;
                if (!perto || t < kLe) {
                    NoCampo(q, Marca::TiroDoProfessor, xs[k], y);
                    continue;
                }
                if (t < kVolta) {
                    Tracar(q, Marca::Efeito, kX, kY - 0.05f, xs[k], y);
                    Xis(q, Marca::Efeito, xs[k], y, 0.018f);
                    continue;
                }
                const float u = Fase(t, kVolta, kVolta + 0.8f);
                NoCampo(q, Marca::Duvida, xs[k] + (kProfX - xs[k]) * u, y + (kProfY + 0.05f - y) * u);
            }
            if (t >= kLe - 0.2f && t < kVolta + 0.4f) {
                // O diagrama: tres estados em volta do aluno e as transicoes.
                for (int k = 0; k < 3; ++k) {
                    const float a = Math::Pi * (1.15f + 0.35f * static_cast<float>(k));
                    Circulo(q, Marca::Efeito, kX + 0.13f * std::cos(a), kY + 0.13f * std::sin(a), 0.022f, 8);
                }
                q.rotulos.push_back({"rejeita", kX, kY - 0.22f});
            }
            q.pontos.push_back({Marca::Aluno, kX, kY});
            return q;
        }

        Quadro PreviaDoEstadoMorto(const float t) {
            Quadro q;
            constexpr float kProfX = 0.5f;
            constexpr float kProfY = 0.12f;
            constexpr float kY = 0.86f;
            q.pontos.push_back({Marca::Professor, kProfX, kProfY});
            // O aluno anda em ziguezague: uma perna a cada kPerna, e cada virada, lida no meio da perna, e uma
            // letra. Com kPalavra, o professor cai.
            constexpr float kPerna = 0.34f;
            constexpr float kDe = 0.38f;
            constexpr float kAte = 0.62f;
            constexpr float kLe = 0.5f * kPerna;
            constexpr float kComeca = kPerna * static_cast<float>(EstadoMorto::kPalavra) + kLe;
            constexpr float kAcaba = 2.7f;
            constexpr float kEntre = 0.1f;
            const auto xEm = [&](const float s) {
                const float pernas = std::min(s, kPerna * static_cast<float>(EstadoMorto::kPalavra + 1)) / kPerna;
                const auto inteiras = static_cast<int>(pernas);
                const float u = pernas - static_cast<float>(inteiras);
                return inteiras % 2 == 0 ? kDe + (kAte - kDe) * u : kAte - (kAte - kDe) * u;
            };
            const bool morto = t >= kComeca && t < kAcaba;
            for (int n = 0; n < 32; ++n) {
                const float nasce = kEntre * static_cast<float>(n);
                if (t < nasce) break;
                const bool naoNasceu = nasce >= kComeca && nasce < kAcaba;
                if (naoNasceu) {
                    if (t - nasce < 0.25f) Xis(q, Marca::Efeito, kProfX, kProfY + 0.08f, 0.018f);
                    continue;
                }
                const float a = Math::Pi / 2.0f + 0.9f * std::sin(static_cast<float>(n) * 1.9f);
                const float d = (t - nasce) * 0.32f;
                NoCampo(q, Marca::TiroDoProfessor, kProfX + std::cos(a) * d, kProfY + 0.06f + std::sin(a) * d * kAspecto);
            }
            const float x = xEm(t);
            if (morto) {
                // O estado em volta dele, com a volta em si mesmo.
                Circulo(q, Marca::Efeito, kProfX, kProfY, 0.1f, 16);
                Circulo(q, Marca::Efeito, kProfX + 0.1f, kProfY - 0.07f, 0.035f, 10);
                q.rotulos.push_back({"sem saída", kProfX - 0.26f, kProfY});
                q.rotulos.push_back({"Σ", kProfX + 0.17f, kProfY - 0.1f});
            } else if (t < kComeca) {
                // Os estados em cima do aluno: um acende a cada letra. No chao, por onde ele virou.
                const int lidas = std::max(0, static_cast<int>((t - kLe) / kPerna));
                for (int k = 0; k < EstadoMorto::kPalavra; ++k) {
                    const float cx = x + 0.055f * static_cast<float>(k - 1);
                    Circulo(q, k < lidas ? Marca::Efeito : Marca::Apagado, cx, kY - 0.13f, 0.018f, 8);
                    if (k < lidas) q.pontos.push_back({Marca::Efeito, cx, kY - 0.13f});
                }
                Seta(q, Marca::Efeito, x, kY + 0.08f, x + (static_cast<int>(t / kPerna) % 2 == 0 ? 0.08f : -0.08f), kY + 0.08f);
            }
            q.pontos.push_back({Marca::Aluno, x, kY});
            return q;
        }

        Quadro PreviaDoBombeamento(const float t) {
            Quadro q;
            constexpr float kGasta = 0.6f;
            constexpr float kEntre = 0.85f;
            q.pontos.push_back({Marca::Professor, 0.5f, 0.12f});
            // Ele anda, e cada onda sai de onde ele esta.
            const float ax = 0.3f + 0.4f * Fase(t, kGasta, kCicloDaPrevia);
            constexpr float kY = 0.74f;
            const int sairam = t < kGasta ? 0 : 1 + std::min(Bombeamento::kVezes, static_cast<int>((t - kGasta) / kEntre));
            const float desde = t - kGasta - kEntre * static_cast<float>(sairam - 1);
            // As tres sao curtas, e o professor nao para de encher o campo.
            const float raio = sairam == 0 ? 0.0f : 0.3f * Fase(desde, 0.0f, 0.3f);
            const float volta = Fase(desde, 0.35f, 0.8f);
            for (std::size_t k = 0; k < CampoCheio().size(); ++k) {
                const auto& [x, y] = CampoCheio()[k];
                const bool apagado = sairam > 0 && std::hypot(x - ax, (y - kY) / kAspecto) <= raio;
                // Apagado, um novo desce ate o lugar dele.
                if (!apagado) q.pontos.push_back({Marca::TiroDoProfessor, x, y});
                else if (volta > 0.1f && k % 2 == 0) q.pontos.push_back({Marca::TiroDoProfessor, x, 0.2f + (y - 0.2f) * volta});
            }
            if (sairam > 0 && desde < 0.5f) Onda(q, ax, kY, raio);
            if (sairam > 0) q.rotulos.push_back({Bombeamento::Palavra(sairam), ax, kY + 0.15f});
            q.pontos.push_back({Marca::Aluno, ax, kY});
            return q;
        }

        Quadro PreviaDaPalavraVazia(const float t) {
            Quadro q;
            constexpr float kX = 0.5f;
            constexpr float kY = 0.72f;
            constexpr float kSegura = 0.5f;
            constexpr float kSolta = 2.8f;
            // O raio de sempre (px), e quanto um px dele ocupa na carta: maior que o de verdade, para se ver.
            constexpr float kHitbox = 6.4f;
            constexpr float kNaCarta = 0.062f / kHitbox;
            q.pontos.push_back({Marca::Professor, 0.5f, 0.12f});
            // Os tiros passam por onde a hitbox estava: encolhida, ela nao encosta em nenhum.
            for (int n = 0; n < 6; ++n) {
                const float lado = n % 2 == 0 ? -1.0f : 1.0f;
                const float y = kY + 0.5f * (t - 1.1f - 0.3f * static_cast<float>(n));
                if (y > 0.18f) NoCampo(q, Marca::TiroDoProfessor, kX + 0.046f * lado, y);
            }
            const float aberta = std::min(Fase(t, kSegura, kSegura + PalavraVazia::kAbre), 1.0f - Fase(t, kSolta, kSolta + PalavraVazia::kAbre));
            Onda(q, kX, kY, kNaCarta * PalavraVazia::Raio(kHitbox, aberta), Marca::Efeito);
            const bool foco = t >= kSegura && t < kSolta;
            if (foco) q.rotulos.push_back({"ε", kX + 0.12f, kY});
            Focar(q, kX, kY, foco);
            return q;
        }
    }
}
