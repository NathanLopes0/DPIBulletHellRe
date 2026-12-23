//
// As previas dos poderes da INF 220 (o Thiago): o SELECT, o indice, o ROLLBACK, o DISTINCT e o
// LIMIT. As regras deles estao em Poderes/INF220.h.
//

#include "PreviasDosPoderes.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <string>
#include <utility>
#include <vector>

#include "../../../Motor/Math.h"
#include "../Poderes/INF220.h"
#include "Desenho.h"

namespace Aprendizados {
    namespace Previas {
        Quadro PreviaDoSelect(const float t) {
            Quadro q;
            constexpr float kX = 0.5f;
            constexpr float kAlunoY = 0.78f;
            constexpr float kProfY = 0.14f;
            constexpr float kEntre = 0.15f;
            constexpr float kPrimeira = 0.1f;
            constexpr float kConsulta = kPrimeira + kEntre * static_cast<float>(Select::kCasas);
            constexpr float kColuna = 0.8f;
            // O professor passa pela coluna do aluno bem na hora da consulta.
            const float profX = kX + 0.3f * std::sin(Math::TwoPi * (t - kConsulta) / kCicloDaPrevia);
            q.pontos.push_back({Marca::Professor, profX, kProfY});

            // As oito Duvidas de sempre sobem; cada uma enche uma casa da consulta.
            int saiu = 0;
            for (int n = 0; n <= Select::kCasas; ++n) {
                const float sai = kPrimeira + kEntre * static_cast<float>(n);
                if (t < sai) break;
                ++saiu;
                if (Select::Consulta(n)) continue;
                NoCampo(q, Marca::Duvida, kX, kAlunoY - 0.06f - (t - sai) * 1.1f);
            }

            // Os tiros do professor: um na coluna, derrubavel, e um fora dela.
            const float desce = std::max(0.0f, t - 0.3f) * 0.12f;
            if (t < kConsulta) NoCampo(q, Marca::TiroDoProfessor, kX + 0.01f, 0.36f + desce);
            NoCampo(q, Marca::TiroDoProfessor, kX + 0.24f, 0.3f + desce);

            // A consulta: a coluna inteira acende, com a linha do cabecalho, e apaga de cima para baixo.
            const float u = Fase(t, kConsulta, kConsulta + kColuna);
            if (t >= kConsulta && u < 1.0f) {
                constexpr float kMeia = 0.07f;
                constexpr float kBaixo = kAlunoY - 0.06f;
                const float topo = 0.04f + (kBaixo - 0.04f) * u;
                Tracar(q, Marca::Efeito, kX - kMeia, topo, kX - kMeia, kBaixo);
                Tracar(q, Marca::Efeito, kX + kMeia, topo, kX + kMeia, kBaixo);
                for (float y = 0.04f; y <= kBaixo; y += 0.08f) {
                    if (y >= topo) Tracar(q, Marca::Efeito, kX - kMeia, y, kX + kMeia, y);
                }
                if (u < 0.5f) q.rotulos.push_back({"SELECT", kX, 0.04f + 0.035f});
                // O professor, na coluna, leva na hora; o tiro derrubavel do caminho cai.
                if (u < 0.4f) {
                    Circulo(q, Marca::Efeito, profX, kProfY, 0.03f + 0.08f * u, 12);
                    Xis(q, Marca::Efeito, kX + 0.01f, 0.36f + std::max(0.0f, kConsulta - 0.3f) * 0.12f, 0.02f);
                }
            }

            // As casas da consulta embaixo do aluno, e quantas estao cheias.
            const int cheias = Select::Cheias(saiu);
            constexpr float kCasa = 0.028f;
            const float x0 = kX - kCasa * static_cast<float>(Select::kCasas) / 2.0f;
            for (int k = 0; k < Select::kCasas; ++k) {
                const float xa = x0 + kCasa * static_cast<float>(k);
                const Marca cor = k < cheias ? Marca::Efeito : Marca::Apagado;
                Retangulo(q, cor, xa + 0.003f, 0.9f, xa + kCasa - 0.003f, 0.94f);
                if (k < cheias) Tracar(q, cor, xa + 0.008f, 0.92f, xa + kCasa - 0.008f, 0.92f);
            }
            q.rotulos.push_back({std::to_string(cheias) + "/" + std::to_string(Select::kCasas), x0 - 0.07f, 0.92f});

            q.pontos.push_back({Marca::Aluno, kX, kAlunoY});
            q.legenda = t < kConsulta            ? "oito Dúvidas enchem a consulta"
                        : t < kConsulta + kColuna ? "a nona é um SELECT na sua coluna"
                                                  : "acerta na hora, sem tempo de voo";
            return q;
        }

        Quadro PreviaDoIndice(const float t) {
            Quadro q;
            q.pontos.push_back({Marca::Professor, 0.5f, 0.14f});
            constexpr float kY = 0.72f;
            // Ele vai devagar ate a direita e volta depressa pelas colunas que ja estao no indice.
            constexpr float kVira = 1.9f;
            constexpr float kDevagar = 0.36f;
            constexpr float kDe = 0.14f;
            const bool voltando = t >= kVira;
            const float x = voltando ? std::max(kDe, kDe + kDevagar * kVira - kDevagar * Indice::kFator * (t - kVira))
                                     : kDe + kDevagar * t;

            // Os tiros caem atras dele.
            for (int k = 0; k < 3; ++k) {
                const float y = 0.2f + std::fmod(t * 0.3f + 0.27f * static_cast<float>(k), 0.62f);
                NoCampo(q, Marca::TiroDoProfessor, 0.86f + 0.05f * static_cast<float>(k), y);
            }

            // As folhas do indice no chao, uma por coluna: cheias, as que ele ja deixou.
            constexpr float kEntre = 1.0f / static_cast<float>(Indice::kColunas);
            const int dele = Indice::Coluna(x, 0.0f, 1.0f);
            const int maisLonge = Indice::Coluna(kDe + kDevagar * std::min(t, kVira), 0.0f, 1.0f);
            for (int k = 0; k < Indice::kColunas; ++k) {
                const float de = kEntre * static_cast<float>(k) + 0.015f;
                const float ate = kEntre * static_cast<float>(k + 1) - 0.015f;
                const bool gravada = k < dele && k >= Indice::Coluna(kDe, 0.0f, 1.0f) && k < maisLonge;
                Retangulo(q, gravada ? Marca::Efeito : Marca::Apagado, de, kY + 0.14f, ate, kY + 0.18f);
                if (gravada) Tracar(q, Marca::Efeito, de, kY + 0.16f, ate, kY + 0.16f);
            }
            if (voltando && x > kDe) {
                // O rastro da corrida.
                for (int k = 0; k < 3; ++k) {
                    const float y = kY - 0.03f + 0.03f * static_cast<float>(k);
                    Tracar(q, Marca::Efeito, x + 0.025f, y, x + 0.05f + 0.02f * static_cast<float>(k % 2), y);
                }
                q.rotulos.push_back({"1,5x", x, kY - 0.1f});
            }
            q.pontos.push_back({Marca::Aluno, x, kY});
            q.legenda = voltando ? "voltar a uma indexada é 1,5 vez mais rápido" : "a coluna que você deixa entra no índice";
            return q;
        }

        Quadro PreviaDoRollback(const float t) {
            Quadro q;
            constexpr float kX = 0.5f;
            constexpr float kY = 0.74f;
            q.pontos.push_back({Marca::Professor, kX, 0.14f});
            constexpr float kBegin = 0.3f;
            constexpr float kAcerto = 1.2f;
            constexpr float kFim = 2.3f;

            // O tiro que acerta, dentro da transacao.
            if (t >= 0.4f && t < kAcerto) NoCampo(q, Marca::TiroDoProfessor, kX, 0.2f + (t - 0.4f) / (kAcerto - 0.4f) * (kY - 0.2f));
            if (t >= kAcerto && t < kAcerto + 0.3f) Circulo(q, Marca::TiroDoProfessor, kX, kY, 0.03f + 0.1f * (t - kAcerto), 10);

            // A moldura tracejada da transacao, que encolhe ate o fim.
            if (t >= kBegin && t < kFim) {
                const float resta = 1.0f - Fase(t, kBegin, kFim);
                const float meia = 0.075f + 0.06f * resta;
                Tracejado(q, Marca::Efeito, kX - meia, kY - meia * kAspecto, kX + meia, kY + meia * kAspecto, 0.018f);
            }
            if (t >= kFim && t < kFim + 0.35f) {
                const float u = Fase(t, kFim, kFim + 0.35f);
                Circulo(q, Marca::Efeito, kX, kY, 0.08f + 0.12f * u, 16);
            }

            // A nota cai no acerto e volta no ROLLBACK.
            const bool caiu = t >= kAcerto && t < kFim;
            q.rotulos.push_back({caiu ? "nota 72" : "nota 80", kX + 0.27f, kY});
            if (t >= kBegin && t < kBegin + 0.6f) q.rotulos.push_back({"BEGIN", kX, kY - 0.27f});
            else if (t >= kFim && t < kFim + 0.8f) q.rotulos.push_back({"ROLLBACK", kX, kY - 0.27f});

            q.pontos.push_back({Marca::Aluno, kX, kY});
            q.legenda = t < kAcerto ? "BEGIN: a transação se abre em volta"
                        : t < kFim  ? "o acerto tira nota, dentro dela"
                                    : "no fim, ROLLBACK: a nota volta";
            return q;
        }

        Quadro PreviaDoDistinct(const float t) {
            Quadro q;
            q.pontos.push_back({Marca::Professor, 0.5f, 0.1f});
            constexpr float kDistinct = 1.2f;
            constexpr float kSome = 0.5f;
            // Os tiros: dois pares e um trio colados, e tres sozinhos; descem juntos.
            const std::vector<std::pair<float, float>> tiros = {
                {0.3f, 0.3f}, {0.34f, 0.33f}, {0.62f, 0.36f}, {0.65f, 0.4f}, {0.6f, 0.42f},
                {0.45f, 0.52f}, {0.48f, 0.55f}, {0.2f, 0.5f}, {0.75f, 0.55f}, {0.5f, 0.22f}};
            const float desce = t * 0.07f;
            // A conta e a da luta, em px: o campo da previa tem uns 244 por 176.
            std::vector<Vector2> emPx;
            for (const auto& [x, y] : tiros) emPx.emplace_back(x * 244.0f, y * 176.0f);
            const std::vector<Distinct::Par> repetidos = Distinct::Repetidos(emPx);
            std::vector<bool> sai(tiros.size(), false);
            for (const Distinct::Par& p : repetidos) sai[p.sai] = true;

            int ficam = 0;
            for (size_t i = 0; i < tiros.size(); ++i) {
                const float x = tiros[i].first;
                const float y = tiros[i].second + desce;
                if (sai[i] && t >= kDistinct + kSome) continue;
                ++ficam;
                q.pontos.push_back({Marca::TiroDoProfessor, x, y});
                if (sai[i] && t >= kDistinct) Xis(q, Marca::Efeito, x, y, 0.018f);
            }
            if (t >= kDistinct && t < kDistinct + kSome) {
                for (const Distinct::Par& p : repetidos) {
                    Tracar(q, Marca::Efeito, tiros[p.fica].first, tiros[p.fica].second + desce, tiros[p.sai].first,
                           tiros[p.sai].second + desce);
                }
            }
            if (t >= kDistinct && t < kDistinct + 0.9f) q.rotulos.push_back({"DISTINCT", 0.5f, 0.2f});
            q.rotulos.push_back({std::to_string(ficam) + " tiros", 0.84f, 0.1f});

            q.pontos.push_back({Marca::Aluno, 0.5f, 0.88f});
            q.legenda = t < kDistinct          ? "tiros colados, em pares e grupos"
                        : t < kDistinct + 0.9f ? "DISTINCT: de cada grupo, fica um"
                                               : "e de novo a cada 8 s";
            return q;
        }

        Quadro PreviaDoLimit(const float t) {
            Quadro q;
            constexpr float kProfX = 0.5f;
            constexpr float kProfY = 0.12f;
            q.pontos.push_back({Marca::Professor, kProfX, kProfY});
            constexpr float kComeca = 0.9f;
            constexpr float kAcaba = 2.2f;
            constexpr float kEntre = 0.075f;
            constexpr float kRapidez = 0.28f;
            constexpr float kPasso = 0.025f;
            constexpr size_t kTiros = 42;
            struct Tiro {
                float andou = 0.07f;
                bool espera = false;
            };
            const auto onde = [&](const size_t n, const float andou) {
                const float a = Math::Pi / 2.0f + 1.1f * std::sin(static_cast<float>(n) * 1.7f);
                return std::pair<float, float>{kProfX + std::cos(a) * andou, kProfY + std::sin(a) * andou * kAspecto};
            };
            const auto dentro = [](const std::pair<float, float>& p) {
                return p.first > 0.02f && p.first < 0.98f && p.second > 0.02f && p.second < 0.98f;
            };
            // A luta ate 't': na vez do LIMIT, quem nasce a mais espera onde nasceu ate abrir vaga; depois dela,
            // a fila sai aos poucos.
            std::vector<Tiro> tiros;
            Limit::Vazao vazao;
            const auto contar = [&](const bool espera) {
                int quantos = 0;
                for (size_t n = 0; n < tiros.size(); ++n) {
                    if (tiros[n].espera == espera && dentro(onde(n, tiros[n].andou))) ++quantos;
                }
                return quantos;
            };
            for (float s = 0.0f; s <= t; s += kPasso) {
                const bool agindo = s >= kComeca && s < kAcaba;
                for (Tiro& tiro : tiros) {
                    if (!tiro.espera) tiro.andou += kRapidez * kPasso;
                }
                while (tiros.size() < kTiros && kEntre * static_cast<float>(tiros.size()) <= s) {
                    tiros.push_back({Tiro{}.andou, agindo});
                }
                if (agindo) vazao.Comecar(contar(true));
                int saem = agindo ? Limit::Passam(contar(false), contar(true)) : vazao.Andar(kPasso);
                for (Tiro& tiro : tiros) {
                    if (saem <= 0) break;
                    if (!tiro.espera) continue;
                    tiro.espera = false;
                    --saem;
                }
            }
            for (size_t n = 0; n < tiros.size(); ++n) {
                const auto p = onde(n, tiros[n].andou);
                if (!dentro(p)) continue;
                q.pontos.push_back({Marca::TiroDoProfessor, p.first, p.second});
                if (tiros[n].espera) Circulo(q, Marca::Efeito, p.first, p.second, 0.02f, 8);
            }
            const bool agindo = t >= kComeca && t < kAcaba;
            if (agindo) q.rotulos.push_back({"LIMIT 16", 0.18f, 0.08f});
            q.rotulos.push_back({std::to_string(contar(false)) + " andando", 0.82f, 0.08f});

            q.pontos.push_back({Marca::Aluno, 0.5f + 0.25f * std::sin(Math::TwoPi * t / kCicloDaPrevia), 0.9f});
            q.legenda = t < kComeca ? "o professor enche o campo de tiros"
                        : agindo    ? "LIMIT 16: o tiro a mais espera a vez parado"
                                    : "no fim, a fila sai aos poucos";
            return q;
        }

        Quadro PreviaDoTrigger(const float t) {
            Quadro q;
            constexpr float kX = 0.5f;
            constexpr float kY = 0.7f;
            constexpr float kPega = 1.3f;
            q.pontos.push_back({Marca::Professor, 0.5f, 0.12f});
            const float cai = Fase(t, 0.2f, kPega);
            const float raio = 0.24f * Fase(t, kPega, kPega + 0.45f);
            ForaDaOnda(q, CampoCheio(), kX, kY, raio);
            if (t >= kPega && t < kPega + 0.6f) Onda(q, kX, kY, raio);
            if (t < kPega) q.pontos.push_back({Marca::Estrela, kX, 0.16f + (kY - 0.16f) * cai});
            // A linha que entrou na tabela.
            if (t >= kPega) {
                const float vem = 0.12f * (1.0f - Fase(t, kPega, kPega + 0.3f));
                for (int k = 0; k < 3; ++k) {
                    const float x = kX - 0.09f + vem + 0.06f * static_cast<float>(k);
                    Retangulo(q, Marca::Efeito, x, kY - 0.19f, x + 0.06f, kY - 0.12f);
                }
                q.pontos.push_back({Marca::Estrela, kX - 0.06f + vem, kY - 0.155f});
                q.rotulos.push_back({"AFTER INSERT", kX, kY + 0.17f});
            }
            q.pontos.push_back({Marca::Aluno, kX, kY});
            q.legenda = t < kPega ? "a estrela cai do professor" : "entrou no bolso: a onda limpa em volta";
            return q;
        }
    }
}
