//
// As previas dos poderes da INF 110, o Andre: o return, o ponteiro, o goto, o breakpoint e o erro de
// compilacao. As regras deles estao em Poderes/INF110.h.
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
            q.legenda = t < kAcerta  ? "a cada seis Dúvidas, uma chamada"
                        : t < kPega  ? "o retorno cai no meio do campo"
                                     : "pegá-lo chama de novo, mais rápido";
            return q;
        }

        Quadro PreviaDoPonteiro(const float t) {
            Quadro q;
            // O professor anda de um lado para o outro; o ponteiro vai atras dele.
            const float profX = 0.5f + 0.32f * std::sin(t * 1.6f);
            constexpr float kProfY = 0.14f;
            q.pontos.push_back({Marca::Professor, profX, kProfY});
            constexpr float kX = 0.5f;
            constexpr float kY = 0.86f;
            q.pontos.push_back({Marca::Aluno, kX, kY});
            // A Duvida comum sobe reta.
            const float s = std::fmod(t, 1.2f);
            NoCampo(q, Marca::Duvida, kX, kY - 0.08f - 0.7f * s);
            // O ponteiro: curva ate onde o professor esta agora.
            const float u = Fase(t, 0.4f, 2.2f);
            if (u > 0.0f && u < 1.0f) {
                const float x = kX + (profX - kX) * u * u;
                const float y = kY - 0.08f - (kY - 0.08f - kProfY - 0.05f) * u;
                q.pontos.push_back({Marca::Duvida, x, y});
                // A seta tracejada dele ao professor.
                const float dx = profX - x;
                const float dy = kProfY + 0.05f - y;
                for (int k = 0; k < 4; ++k) {
                    const float a = 0.15f + 0.2f * static_cast<float>(k);
                    Tracar(q, Marca::Apagado, x + dx * a, y + dy * a, x + dx * (a + 0.1f), y + dy * (a + 0.1f));
                }
                q.rotulos.push_back({"*p", x + 0.06f, y});
            }
            q.legenda = t < 0.4f ? "uma Dúvida em cada cinco é um ponteiro" : "ela sabe onde o professor está";
            return q;
        }

        Quadro PreviaDoGoto(const float t) {
            Quadro q;
            q.pontos.push_back({Marca::Professor, 0.5f, 0.12f});
            constexpr float kY = 0.84f;
            constexpr float kSalta = 1.4f;
            constexpr float kL1 = 0.3f;
            constexpr float kL2 = 0.62f;
            // O tiro que vinha no caminho.
            NoCampo(q, Marca::TiroDoProfessor, 0.44f, 0.3f + 0.45f * t);
            const float x = t < kSalta ? 0.18f + (kL1 - 0.18f) * Fase(t, 0.0f, kSalta) : kL2 + 0.04f * Fase(t, kSalta, 3.2f);
            if (t < kSalta) {
                // Armado: o ':' pisca ao lado do aluno.
                if (std::fmod(t, 0.5f) < 0.25f) q.rotulos.push_back({":", x + 0.05f, kY - 0.06f});
            } else {
                q.rotulos.push_back({"L1:", kL1, kY - 0.1f});
                q.rotulos.push_back({"L2:", kL2, kY - 0.1f});
                // A seta tracejada do rotulo de antes ao novo.
                for (float a = kL1 + 0.02f; a < kL2 - 0.04f; a += 0.05f) Tracar(q, Marca::Efeito, a, kY, a + 0.025f, kY);
                Seta(q, Marca::Efeito, kL2 - 0.06f, kY, kL2 - 0.03f, kY);
                q.pontos.push_back({Marca::Apagado, kL1, kY});
            }
            q.pontos.push_back({Marca::Aluno, x, kY});
            q.legenda = t < kSalta ? "a cada 8 s, o goto fica armado" : "goto L2; - o salto para o rótulo à frente";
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
            q.legenda = t < kPara    ? "um tiro chega a menos de 60 px"
                        : t < kSegue ? "ele para ali por 1,5 s, como num depurador"
                                     : "e segue depois: você já saiu do caminho";
            return q;
        }

        Quadro PreviaDoErro(const float t) {
            Quadro q;
            constexpr float kProfY = 0.16f;
            constexpr float kTrava = 1.0f;
            constexpr float kSolta = kTrava + ErroDeCompilacao::kRitmo.duracao;
            const bool travado = t >= kTrava && t < kSolta;
            // O professor anda e atira; travado, para - e o tiro que ja saiu segue.
            float profX = 0.3f + 0.4f * Fase(t, 0.0f, kTrava);
            if (t >= kSolta) profX = 0.7f - 0.3f * Fase(t, kSolta, 3.2f);
            q.pontos.push_back({Marca::Professor, profX, kProfY});
            NoCampo(q, Marca::TiroDoProfessor, 0.5f, 0.28f + 0.5f * t);
            if (!travado) {
                for (int k = 0; k < 2; ++k) {
                    const float s = std::fmod(t + 0.4f * static_cast<float>(k), 0.8f);
                    NoCampo(q, Marca::TiroDoProfessor, profX, kProfY + 0.08f + 0.6f * s);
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
            q.legenda = t < kTrava    ? "a cada 14 s, o professor esquece um ;"
                        : travado     ? "ele trava por 1,5 s: não anda nem atira"
                                      : "os tiros que já saíram seguem";
            return q;
        }
    }
}
