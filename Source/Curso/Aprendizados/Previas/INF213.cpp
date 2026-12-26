//
// As previas dos poderes da INF 213 (o Salles): a arvore de busca, a arvore AVL, a lista
// encadeada, a heap e a pilha. As regras deles estao em Poderes/INF213.h.
//

#include "PreviasDosPoderes.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <string>
#include <utility>

#include "../../../Motor/Math.h"
#include "../Poderes/INF213.h"
#include "Desenho.h"

namespace Aprendizados {
    namespace Previas {
        namespace {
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
            return q;
        }

        Quadro PreviaDaAvl(const float t) {
            Quadro q;
            constexpr float kX = 0.5f;
            constexpr float kY = 0.62f;
            constexpr float kFecha = 0.95f;
            constexpr float kGiro = 1.0f;
            constexpr float kPx = 600.0f;   // a largura do campo na luta: a rotacao conta em px
            q.pontos.push_back({Marca::Professor, 0.5f, 0.1f});
            const int passaram = Raspar(q, kX, kY, {{0.35f, 1.0f}, {0.85f, 1.0f}}, t);
            // Os tiros em volta: na rotacao, cada um da meia-volta no aluno e sai para longe.
            const std::pair<float, float> kTiros[] = {{-0.16f, -0.12f}, {0.05f, -0.22f}, {0.20f, -0.10f}, {0.24f, 0.10f}};
            const float u = Fase(t, kFecha, kFecha + kGiro);
            const float foge = std::max(0.0f, t - kFecha - kGiro) * 0.9f;
            for (const auto& [dx, dy] : kTiros) {
                const Vector2 d = Avl::Girar(Vector2(dx, dy) * kPx, -1, u) * ((1.0f + foge) / kPx);
                const float x = kX + d.x;
                const float y = kY + d.y * kAspecto + (t < kFecha ? 0.04f * (t - kFecha) : 0.0f);
                NoCampo(q, Marca::TiroDoProfessor, x, y);
                if (u > 0.0f && u < 1.0f) Tracar(q, Marca::Efeito, kX, kY, x, y);
            }
            // O peso dos raspoes de um lado so.
            for (int k = 0; k < passaram && u <= 0.0f; ++k) Circulo(q, Marca::Efeito, kX + 0.1f + 0.035f * static_cast<float>(k), kY, 0.012f, 8);
            if (u > 0.0f && u < 1.0f) q.rotulos.push_back({"rotação à esquerda", 0.5f, 0.9f});
            return q;
        }

        Quadro PreviaDaLista(const float t) {
            Quadro q;
            q.pontos.push_back({Marca::Professor, 0.5f, 0.12f});
            constexpr float kX = 0.5f;
            constexpr float kY = 0.84f;
            constexpr float kFree = 1.0f;
            constexpr float kMalloc = 2.1f;
            constexpr float kAnda = 0.3f;
            // O lugar de cada no na previa: o da luta, em px, no campo de 244 por 176.
            const auto lugar = [&](const int k, const int n) {
                const Vector2 l = Lista::Lugar(k, n);
                return std::pair<float, float>{kX + l.x / 244.0f, kY + l.y / 176.0f};
            };
            // Os nos: quatro; o do meio-direita (o 2) cai no free(); um novo chega no malloc().
            std::vector<std::pair<float, float>> nos;
            if (t < kFree) {
                for (int k = 0; k < Lista::kNos; ++k) nos.push_back(lugar(k, Lista::kNos));
            } else if (t < kMalloc) {
                const float u = Fase(t, kFree + 0.15f, kFree + 0.15f + kAnda);
                const int de[3] = {0, 1, 3};
                for (int k = 0; k < 3; ++k) {
                    const auto a = lugar(de[k], Lista::kNos);
                    const auto b = lugar(k, 3);
                    nos.emplace_back(a.first + (b.first - a.first) * u, a.second + (b.second - a.second) * u);
                }
            } else {
                const float u = Fase(t, kMalloc, kMalloc + kAnda);
                for (int k = 0; k < 3; ++k) {
                    const auto a = lugar(k, 3);
                    const auto b = lugar(k, Lista::kNos);
                    nos.emplace_back(a.first + (b.first - a.first) * u, a.second + (b.second - a.second) * u);
                }
                nos.push_back(lugar(3, Lista::kNos));
            }
            const float raio = 0.028f;
            for (size_t k = 0; k < nos.size(); ++k) {
                const bool novo = t >= kMalloc && k + 1 == nos.size();
                const float r = novo ? raio * Fase(t, kMalloc, kMalloc + 0.25f) : raio;
                if (r > 0.002f) Circulo(q, Marca::Efeito, nos[k].first, nos[k].second, r, 10);
                if (k + 1 < nos.size()) {
                    const float dx = nos[k + 1].first - nos[k].first;
                    const float dy = nos[k + 1].second - nos[k].second;
                    const float d = std::hypot(dx, dy / kAspecto);
                    if (d > 2.0f * raio) {
                        const float f = raio / d;
                        Seta(q, Marca::Efeito, nos[k].first + dx * f, nos[k].second + dy * f, nos[k + 1].first - dx * f,
                             nos[k + 1].second - dy * f);
                    }
                }
            }
            // O tiro que encosta no no 2, e o no que ele leva junto.
            const auto alvo = lugar(2, Lista::kNos);
            if (t < kFree) NoCampo(q, Marca::TiroDoProfessor, alvo.first, 0.18f + (alvo.second - 0.18f) * (t / kFree));
            if (t >= kFree && t < kFree + 0.35f) Xis(q, Marca::Efeito, alvo.first, alvo.second, 0.022f);
            // Os outros tiros passam longe.
            NoCampo(q, Marca::TiroDoProfessor, 0.15f, 0.3f + t * 0.15f);
            NoCampo(q, Marca::TiroDoProfessor, 0.86f, 0.45f + t * 0.12f);

            if (t >= kFree && t < kFree + 0.8f) q.rotulos.push_back({"free()", alvo.first + 0.13f, alvo.second - 0.08f});
            if (t >= kMalloc && t < kMalloc + 0.8f) q.rotulos.push_back({"malloc()", nos.back().first + 0.13f, nos.back().second - 0.08f});

            q.pontos.push_back({Marca::Aluno, kX, kY});
            return q;
        }

        Quadro PreviaDaHeap(const float t) {
            Quadro q;
            q.pontos.push_back({Marca::Professor, 0.5f, 0.1f});
            constexpr float kX = 0.5f;
            constexpr float kY = 0.84f;
            constexpr float kForma = 0.5f;
            constexpr float kExtracoes[Heap::kExtrai] = {1.1f, 1.5f, 1.9f};
            const std::vector<std::pair<float, float>> de = {
                {0.38f, 0.6f}, {0.64f, 0.58f}, {0.5f, 0.5f}, {0.3f, 0.72f}, {0.72f, 0.74f},
                {0.42f, 0.42f}, {0.62f, 0.4f}, {0.18f, 0.5f}, {0.84f, 0.48f}};
            // Os tiros chegam devagar; os extraidos, um por vez, o mais perto primeiro.
            std::vector<std::pair<float, float>> tiros;
            for (const auto& [x, y] : de) {
                tiros.emplace_back(x + (kX - x) * 0.05f * t, y + (kY - y) * 0.05f * t);
            }
            std::vector<bool> fora(tiros.size(), false);
            std::size_t ultimo = tiros.size();
            float desdeUltimo = -1.0f;
            const auto montar = [&]() {
                std::vector<Vector2> emPx;
                std::vector<std::size_t> qual;
                for (std::size_t i = 0; i < tiros.size(); ++i) {
                    if (fora[i]) continue;
                    emPx.emplace_back(tiros[i].first * 244.0f, tiros[i].second * 176.0f);
                    qual.push_back(i);
                }
                std::vector<std::size_t> heap;
                for (const std::size_t k : Heap::Montar(Vector2(kX * 244.0f, kY * 176.0f), emPx)) heap.push_back(qual[k]);
                return heap;
            };
            for (const float e : kExtracoes) {
                if (t < e) break;
                const std::vector<std::size_t> heap = montar();
                if (heap.empty()) break;
                fora[heap.front()] = true;
                ultimo = heap.front();
                desdeUltimo = t - e;
            }
            for (std::size_t i = 0; i < tiros.size(); ++i) {
                if (!fora[i]) q.pontos.push_back({Marca::TiroDoProfessor, tiros[i].first, tiros[i].second});
            }
            if (t >= kForma) {
                const std::vector<std::size_t> heap = montar();
                for (std::size_t k = 1; k < heap.size(); ++k) {
                    const std::size_t pai = heap[static_cast<std::size_t>(Heap::Pai(static_cast<int>(k)))];
                    Tracar(q, Marca::Apagado, tiros[heap[k]].first, tiros[heap[k]].second, tiros[pai].first, tiros[pai].second);
                }
                if (!heap.empty()) {
                    Circulo(q, Marca::Efeito, tiros[heap.front()].first, tiros[heap.front()].second, 0.03f, 10);
                    if (t < kExtracoes[0]) q.rotulos.push_back({"min", tiros[heap.front()].first + 0.07f, tiros[heap.front()].second});
                }
            }
            if (ultimo < tiros.size() && desdeUltimo >= 0.0f && desdeUltimo < 0.3f) {
                Xis(q, Marca::Efeito, tiros[ultimo].first, tiros[ultimo].second, 0.02f);
                q.rotulos.push_back({"extractMin()", 0.5f, 0.24f});
            }

            q.pontos.push_back({Marca::Aluno, kX, kY});
            return q;
        }

        Quadro PreviaDaPilha(const float t) {
            Quadro q;
            constexpr float kProfX = 0.5f;
            constexpr float kProfY = 0.12f;
            q.pontos.push_back({Marca::Professor, kProfX, kProfY});
            constexpr float kY = 0.68f;
            constexpr float kChegam[5] = {0.35f, 0.65f, 0.95f, 1.25f, 1.55f};
            constexpr float kPop = 1.95f;
            constexpr float kEntrePops = 0.18f;
            constexpr float kVoo = 0.45f;
            const float x = 0.5f + 0.1f * std::sin(Math::TwoPi * t / kCicloDaPrevia);
            // A capivara, embaixo dele: o corpo, a cabeca e as patas.
            const float cx = x;
            const float cy = kY + 0.17f;
            Retangulo(q, Marca::Efeito, cx - 0.06f, cy - 0.035f, cx + 0.05f, cy + 0.03f);
            Retangulo(q, Marca::Efeito, cx + 0.05f, cy - 0.05f, cx + 0.085f, cy);
            for (const float px : {-0.04f, 0.03f}) Tracar(q, Marca::Efeito, cx + px, cy + 0.03f, cx + px, cy + 0.06f);

            // Os tiros encostam nela e viram a pilha, nas costas dela.
            int naPilha = 0;
            for (int n = 0; n < 5; ++n) {
                if (t < kChegam[n]) {
                    const float y = cy - 0.05f - (kChegam[n] - t) * 0.7f;
                    NoCampo(q, Marca::TiroDoProfessor, cx - 0.035f + 0.02f * static_cast<float>(n % 2), y);
                    continue;
                }
                ++naPilha;
            }
            int saiu = 0;
            for (int n = 0; n < naPilha; ++n) {
                const float sai = kPop + kEntrePops * static_cast<float>(n);
                if (t >= sai) ++saiu;
                // O pop(): o de cima primeiro, em Duvida, no professor.
                if (t >= sai && t < sai + kVoo) {
                    const float u = (t - sai) / kVoo;
                    const int k = naPilha - 1 - n;
                    const float y0 = cy - 0.06f - 0.045f * static_cast<float>(k);
                    q.pontos.push_back({Marca::Duvida, cx - 0.01f + (kProfX - cx) * u, y0 + (kProfY + 0.04f - y0) * u});
                }
            }
            for (int k = 0; k < naPilha - saiu; ++k) {
                const float y = cy - 0.04f - 0.045f * static_cast<float>(k);
                Retangulo(q, Marca::Efeito, cx - 0.045f, y - 0.035f, cx + 0.025f, y);
            }
            if (naPilha > saiu && t < kPop) q.rotulos.push_back({"push()", cx - 0.17f, cy - 0.04f - 0.045f * static_cast<float>(naPilha - 1)});
            if (t >= kPop && saiu < naPilha + 2) q.rotulos.push_back({"pop()", cx - 0.17f, cy - 0.06f});

            q.pontos.push_back({Marca::Aluno, x, kY});
            return q;
        }

        Quadro PreviaDoVetorDinamico(const float t) {
            Quadro q;
            constexpr float kX = 0.5f;
            constexpr float kY = 0.82f;
            constexpr float kChega = 1.2f;
            constexpr float kNova = 2.3f;
            q.pontos.push_back({Marca::Professor, 0.5f, 0.12f});
            const int estrelas = t < kChega ? 3 : t < kNova ? 4 : 5;
            const int casas = VetorDinamico::Casas(VetorDinamico::kCapacidade, estrelas);
            constexpr float kLado = 0.075f;
            constexpr float kFundo = 0.56f;
            const auto vetor = [&](const Marca cor, const int quantas, const float y) {
                const float x0 = kX - 0.5f * kLado * static_cast<float>(quantas);
                for (int k = 0; k < quantas; ++k) {
                    const float x = x0 + kLado * static_cast<float>(k);
                    Retangulo(q, cor, x, y, x + kLado, y + kLado * kAspecto);
                }
                return x0;
            };
            const float x0 = vetor(Marca::Efeito, casas, kFundo);
            for (int k = 0; k < estrelas; ++k) {
                q.pontos.push_back({Marca::Estrela, x0 + kLado * (0.5f + static_cast<float>(k)), kFundo + 0.5f * kLado * kAspecto});
            }
            // O vetor velho some depois da copia.
            if (t >= kChega && t < kChega + 0.6f) {
                vetor(Marca::Apagado, VetorDinamico::kCapacidade, kFundo - 0.13f);
                q.rotulos.push_back({"realloc()", kX + 0.3f, kFundo - 0.08f});
            }
            // As que chegam, do professor para a casa delas; a quarta ainda nao tem a dela.
            const float cai = t < kChega ? Fase(t, 0.3f, kChega) : Fase(t, kChega + 0.3f, kNova);
            if (t < kNova && cai > 0.0f) {
                const float ate = x0 + kLado * (0.5f + static_cast<float>(estrelas));
                q.pontos.push_back({Marca::Estrela, 0.5f + (ate - 0.5f) * cai, 0.16f + (kFundo + 0.5f * kLado * kAspecto - 0.16f) * cai});
            }
            q.pontos.push_back({Marca::Aluno, kX, kY});
            return q;
        }

        Quadro PreviaDaRecursao(const float t) {
            Quadro q;
            constexpr float kX = 0.5f;
            constexpr float kY = 0.80f;
            constexpr float kSolta = 1.9f;
            constexpr float kEntre = 0.34f;
            q.pontos.push_back({Marca::Professor, 0.5f, 0.12f});
            // No foco, uma chamada espera dentro da outra: um anel a mais por vez. Ao soltar, elas retornam, de
            // dentro para fora, e cada retorno e uma onda.
            const int chamadas = std::min(Recursao::kMaximo, static_cast<int>(t / kEntre));
            float limpo = 0.0f;
            for (int k = 0; k < Recursao::kMaximo; ++k) {
                const float raio = kPorPixel * Recursao::Onda(k);
                const float volta = kSolta + 0.14f * static_cast<float>(k);
                if (t < volta) {
                    if (k < chamadas) Onda(q, kX, kY, raio, Marca::Apagado);
                    continue;
                }
                const float u = Fase(t, volta, volta + 0.25f);
                limpo = std::max(limpo, raio * u);
                if (u < 1.0f) Onda(q, kX, kY, raio * u, Marca::Efeito);
            }
            ForaDaOnda(q, CampoCheio(), kX, kY, limpo);
            if (t < kSolta && chamadas > 0) {
                q.rotulos.push_back({"f(" + std::to_string(Recursao::kMaximo - chamadas) + ")", kX + 0.14f, kY});
            } else if (t >= kSolta && t < kSolta + 0.9f) {
                q.rotulos.push_back({"return", kX + 0.14f, kY});
            }
            Focar(q, kX, kY, t < kSolta);
            return q;
        }
    }
}
