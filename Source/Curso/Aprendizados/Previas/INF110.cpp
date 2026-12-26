//
// As previas dos poderes da INF 110, o Andre: o return, o ponteiro, o malloc sem free, o breakpoint e o
// erro de compilacao. As regras deles estao em Poderes/INF110.h.
//

#include "PreviasDosPoderes.h"

#include <algorithm>
#include <cmath>
#include <string>

#include "../../../Motor/Math.h"
#include "../Poderes/INF110.h"
#include "Desenho.h"

namespace Aprendizados {
    namespace Previas {

        Quadro PreviaDoReturn(const float t) {
            Quadro q;
            constexpr float kProfX = 0.5f;
            constexpr float kProfY = 0.12f;
            q.pontos.push_back({Marca::Professor, kProfX, kProfY});
            constexpr float kAlunoX = 0.32f;
            constexpr float kY = 0.86f;
            constexpr float kMeio = 0.5f;
            // A chamada sobe num arco ate o professor, acerta, e o retorno cai ate o meio do campo.
            constexpr float kSai = 0.3f;
            constexpr float kAcerta = 1.1f;
            constexpr float kNoMeio = 1.7f;
            constexpr float kPega = 2.4f;
            float alunoX = kAlunoX;
            if (t >= kSai && t < kAcerta) {
                const float u = Fase(t, kSai, kAcerta);
                const float x = kAlunoX + (kProfX - kAlunoX) * u + 0.12f * std::sin(u * Math::Pi);
                const float y = kY - 0.08f - (kY - 0.08f - kProfY - 0.06f) * u;
                Retangulo(q, Marca::Efeito, x - 0.035f, y - 0.035f * kAspecto, x + 0.035f, y + 0.035f * kAspecto);
                q.rotulos.push_back({"f(x)", x, y});
            }
            if (t >= kAcerta && t < kPega) {
                // O retorno: cai do professor ate o meio, e espera.
                const float u = Fase(t, kAcerta, kNoMeio);
                const float y = kProfY + 0.08f + (kMeio - kProfY - 0.08f) * u;
                Retangulo(q, Marca::Efeito, kProfX - 0.05f, y - 0.03f * kAspecto, kProfX + 0.05f, y + 0.03f * kAspecto);
                q.rotulos.push_back({"return 1", kProfX, y});
                // Um tiro do professor no caminho, derrubado.
                if (y < 0.33f) q.pontos.push_back({Marca::TiroDoProfessor, kProfX, 0.34f});
                else Xis(q, Marca::Apagado, kProfX, 0.34f, 0.02f);
            }
            if (t >= kNoMeio) alunoX = kAlunoX + (kProfX - kAlunoX) * Fase(t, kNoMeio, kPega);
            const float alunoY = t >= kNoMeio ? kY - (kY - kMeio - 0.05f) * Fase(t, kNoMeio, kPega) : kY;
            if (t >= kPega) {
                // Pego: a chamada de novo, mais rapida.
                const float u = Fase(t, kPega, kPega + 0.35f);
                const float y = kMeio - (kMeio - kProfY - 0.06f) * u;
                Retangulo(q, Marca::Efeito, kProfX - 0.035f, y - 0.035f * kAspecto, kProfX + 0.035f, y + 0.035f * kAspecto);
                q.rotulos.push_back({"{ f(x) }", kProfX + 0.12f, kMeio});
            }
            q.pontos.push_back({Marca::Aluno, alunoX, alunoY});
            return q;
        }

        Quadro PreviaDoPonteiro(const float t) {
            Quadro q;
            // Primeiro o ultimo acerto foi no professor, e o ponteiro vai atras dele; depois, num derrubavel, e
            // ele vai no vizinho do que caiu.
            constexpr float kTroca = 1.6f;
            const bool seguinte = t >= kTroca;
            const float s = seguinte ? t - kTroca : t;
            const float profX = 0.5f + 0.3f * std::sin(t * 1.6f);
            constexpr float kProfY = 0.14f;
            q.pontos.push_back({Marca::Professor, profX, kProfY});
            constexpr float kX = 0.5f;
            constexpr float kY = 0.86f;
            q.pontos.push_back({Marca::Aluno, kX, kY});
            constexpr float kCaiX = 0.3f;
            constexpr float kVizinhoX = 0.2f;
            constexpr float kDosDois = 0.44f;
            constexpr float kChega = 1.2f;
            if (seguinte) {
                if (s < 0.3f) Xis(q, Marca::Efeito, kCaiX, kDosDois, 0.02f);
                if (s < kChega) q.pontos.push_back({Marca::TiroDoProfessor, kVizinhoX, kDosDois + 0.06f});
                else Xis(q, Marca::Efeito, kVizinhoX, kDosDois + 0.06f, 0.02f);
            }
            const float u = Fase(s, 0.3f, kChega);
            const float alvoX = seguinte ? kVizinhoX : profX;
            const float alvoY = seguinte ? kDosDois + 0.06f : kProfY + 0.05f;
            if (u > 0.0f && u < 1.0f) {
                const float x = kX + (alvoX - kX) * (seguinte ? u : u * u);
                const float y = kY - 0.08f - (kY - 0.08f - alvoY) * u;
                q.pontos.push_back({Marca::Duvida, x, y});
                // A seta tracejada dele ao alvo.
                const float dx = alvoX - x;
                const float dy = alvoY - y;
                for (int k = 0; k < 4; ++k) {
                    const float a = 0.15f + 0.2f * static_cast<float>(k);
                    Tracar(q, Marca::Apagado, x + dx * a, y + dy * a, x + dx * (a + 0.1f), y + dy * (a + 0.1f));
                }
                q.rotulos.push_back({seguinte ? "*p++" : "*p", x + 0.07f, y});
            }
            return q;
        }

        Quadro PreviaDoMalloc(const float t) {
            Quadro q;
            constexpr float kX = 0.5f;
            constexpr float kY = 0.76f;
            constexpr float kFecha = 1.05f;
            constexpr float kProfY = 0.16f;
            q.pontos.push_back({Marca::Professor, kX, kProfY});
            const int passaram = Raspar(q, kX, kY, {{0.15f, 1.0f}, {0.45f, -1.0f}, {0.75f, -1.0f}, {kFecha, 1.0f}}, t);
            // A memoria do professor: quatro blocos, e o primeiro pinga.
            constexpr float kLado = 0.022f;
            constexpr float kMemoriaY = kProfY + 0.13f;
            for (int k = 0; k < Malloc::kCabem; ++k) {
                const float x = kX + 0.055f * (static_cast<float>(k) - 1.5f);
                const bool vaza = t >= kFecha && k == 0;
                Retangulo(q, vaza ? Marca::Efeito : Marca::Apagado, x - kLado, kMemoriaY - kLado * kAspecto, x + kLado, kMemoriaY + kLado * kAspecto);
                if (!vaza) continue;
                Tracar(q, Marca::Efeito, x - kLado, kMemoriaY, x + kLado, kMemoriaY);
                const float cai = std::fmod((t - kFecha) * 1.6f, 1.0f);
                const float y = kMemoriaY + 0.04f + 0.16f * cai * cai;
                Tracar(q, Marca::Efeito, x, y, x, y + 0.03f);
            }
            // Um acerto de tempos em tempos.
            if (t >= kFecha) {
                q.rotulos.push_back({"malloc()", 0.76f, kMemoriaY});
                const float batida = std::fmod(t - kFecha, 0.7f);
                if (t > kFecha + 0.7f && batida < 0.25f) Circulo(q, Marca::Efeito, kX, kProfY, 0.045f + 0.12f * batida, 14);
            }
            Contar(q, kX, kY, passaram, Malloc::kRaspoes);
            return q;
        }

        Quadro PreviaDoBreakpoint(const float t) {
            Quadro q;
            q.pontos.push_back({Marca::Professor, 0.5f, 0.12f});
            constexpr float kX = 0.5f;
            constexpr float kY = 0.86f;
            constexpr float kPara = 0.9f;
            constexpr float kSegue = kPara + Breakpoint::kParada;
            constexpr float kParadoY = 0.66f;
            // O tiro desce ate o breakpoint, para, e depois segue; o aluno sai do caminho com calma.
            float y = 0.2f + (kParadoY - 0.2f) * Fase(t, 0.0f, kPara);
            if (t >= kSegue) y = kParadoY + 0.5f * (t - kSegue);
            NoCampo(q, Marca::TiroDoProfessor, kX, y);
            if (t >= kPara && t < kSegue) {
                // O circulo na margem e a linha realcada, como no editor.
                Circulo(q, Marca::Efeito, kX - 0.09f, kParadoY, 0.025f, 12);
                Retangulo(q, Marca::Apagado, kX - 0.09f, kParadoY - 0.05f, kX + 0.4f, kParadoY + 0.05f);
                q.rotulos.push_back({"pausa · linha 42", kX + 0.22f, kParadoY});
            }
            const float alunoX = kX + 0.22f * Fase(t, kPara + 0.2f, kSegue);
            q.pontos.push_back({Marca::Aluno, alunoX, kY});
            return q;
        }

        Quadro PreviaDoErro(const float t) {
            Quadro q;
            constexpr float kProfY = 0.16f;
            constexpr float kTrava = 1.4f;
            constexpr float kSolta = kTrava + 1.1f;
            const bool travado = t >= kTrava && t < kSolta;
            // O professor anda e atira; travado, para - e o tiro que ja saiu segue.
            float profX = 0.3f + 0.4f * Fase(t, 0.0f, kTrava);
            if (t >= kSolta) profX = 0.7f - 0.2f * Fase(t, kSolta, 3.2f);
            q.pontos.push_back({Marca::Professor, profX, kProfY});
            NoCampo(q, Marca::TiroDoProfessor, 0.3f, 0.28f + 0.2f * t);
            if (!travado) {
                for (int k = 0; k < 2; ++k) {
                    const float s = std::fmod(t + 0.4f * static_cast<float>(k), 0.8f);
                    NoCampo(q, Marca::TiroDoProfessor, profX + 0.08f, kProfY + 0.08f + 0.6f * s);
                }
                // As Duvidas chegam nele, e cada erro e um X; o terceiro trava.
                NoCampo(q, Marca::Duvida, profX, kProfY + 0.1f + 0.5f * (1.0f - std::fmod(t, 0.35f) / 0.35f));
                const int erros = t < kTrava ? static_cast<int>(3.0f * t / kTrava) : 0;
                for (int k = 0; k < erros; ++k) {
                    Xis(q, Marca::Efeito, profX - 0.04f + 0.04f * static_cast<float>(k), kProfY - 0.08f, 0.012f);
                }
            } else {
                // O sublinhado ondulado do editor e o '^'.
                for (int k = 0; k < 6; ++k) {
                    const float x0 = profX - 0.09f + 0.03f * static_cast<float>(k);
                    const float y0 = kProfY + 0.085f + ((k % 2) ? 0.012f : 0.0f);
                    const float y1 = kProfY + 0.085f + ((k % 2) ? 0.0f : 0.012f);
                    Tracar(q, Marca::Efeito, x0, y0, x0 + 0.03f, y1);
                }
                q.rotulos.push_back({"expected ';'", profX, kProfY - 0.08f});
                q.rotulos.push_back({"^", profX, kProfY + 0.13f});
            }
            q.pontos.push_back({Marca::Aluno, 0.5f, 0.86f});
            return q;
        }

        Quadro PreviaDoAcumulador(const float t) {
            Quadro q;
            constexpr float kX = 0.36f;
            constexpr float kY = 0.74f;
            constexpr float kGasta[3] = {0.4f, 1.3f, 2.2f};
            q.pontos.push_back({Marca::Professor, 0.5f, 0.12f});
            q.pontos.push_back({Marca::Aluno, kX, kY});
            int gastos = 0;
            for (const float g : kGasta) {
                if (t >= g) ++gastos;
                if (t >= g && t < g + 0.45f) Onda(q, kX, kY, 0.0012f * Acumulador::Onda(gastos - 1) * Fase(t, g, g + 0.3f));
            }
            // Cada gasto, uma barra mais alta.
            constexpr float kSobrecarga = 12.0f;
            for (int k = 0; k < gastos; ++k) {
                const float vale = kSobrecarga + 3.0f * static_cast<float>(Acumulador::AMais(k));
                const float alto = 0.013f * vale * Fase(t, kGasta[k], kGasta[k] + 0.3f);
                const float x = 0.66f + 0.075f * static_cast<float>(k);
                Retangulo(q, k + 1 == gastos ? Marca::Estrela : Marca::Efeito, x, 0.84f - alto, x + 0.05f, 0.84f);
            }
            Tracar(q, Marca::Efeito, 0.64f, 0.84f, 0.88f, 0.84f);
            if (gastos > 0) {
                const int n = 12 + Acumulador::AMais(gastos - 1);
                q.rotulos.push_back({"soma += " + std::to_string(n), 0.76f, 0.92f});
            }
            // Os que ainda ha para gastar.
            for (int k = gastos; k < 3; ++k) q.pontos.push_back({Marca::Estrela, kX - 0.07f + 0.07f * static_cast<float>(k), kY + 0.13f});
            return q;
        }

        Quadro PreviaDoWhile(const float t) {
            Quadro q;
            constexpr float kX = 0.5f;
            constexpr float kY = 0.72f;
            constexpr float kProfY = 0.12f;
            constexpr float kEntre = 0.4f;
            constexpr float kBate = 1.9f;
            constexpr float kSolta = 2.4f;
            constexpr float kGira = 0.085f / While::kRaio;
            q.pontos.push_back({Marca::Professor, 0.5f, kProfY});
            // Uma Duvida a mais por volta; a que barra o tiro some com ele, e as outras vao no professor no break.
            const int entraram = std::min(While::kMaximo, static_cast<int>(std::min(t, kBate) / kEntre));
            const int giram = t < kBate ? entraram : While::kMaximo - 1;
            if (t < kSolta) {
                for (int k = 0; k < giram; ++k) {
                    const Vector2 lugar = While::Lugar(k, giram, 0.8f * t) * kGira;
                    q.pontos.push_back({Marca::Duvida, kX + lugar.x, kY + lugar.y * kAspecto});
                }
            } else {
                const float u = Fase(t, kSolta, kSolta + 0.55f);
                for (int k = 0; k < giram && u < 1.0f; ++k) {
                    const Vector2 lugar = While::Lugar(k, giram, 0.8f * kSolta) * kGira;
                    const float x = kX + lugar.x, y = kY + lugar.y * kAspecto;
                    q.pontos.push_back({Marca::Duvida, x + (0.5f - x) * u, y + (kProfY + 0.05f - y) * u});
                }
            }
            constexpr float kParaX = 0.62f;
            constexpr float kParaY = 0.60f;
            if (t < kBate) NoCampo(q, Marca::TiroDoProfessor, kParaX + 0.1f * (kBate - t), kParaY - 0.2f * (kBate - t));
            else if (t < kBate + 0.35f) Xis(q, Marca::Efeito, kParaX, kParaY, 0.018f);
            q.rotulos.push_back({t < kSolta ? "while" : "break;", kX, kY + 0.2f});
            Focar(q, kX, kY, t < kSolta);
            return q;
        }
    }
}
