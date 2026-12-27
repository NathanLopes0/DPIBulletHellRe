//
// A Fase Final da prova final do semestre (INF 216): as contas do motor do jogo.
//

#include "MotorDoJogo.h"

#include <algorithm>
#include <cmath>

#include "../Regras/Nota.h"

namespace MotorDoJogo {

    // ---- As fases ----

    float DuracaoDa(const std::string& fase) {
        if (fase == kFaseDosCreditos) return kDuracaoDosCreditos;
        if (fase == kFaseDaQueda) return kDuracaoDaQueda;
        if (fase == kFaseDoLaco) return kDuracaoDoLaco;
        if (AtoDa(fase) != Ato::Nenhum) return kDuracaoDoAto;
        return JogosDigitais::DuracaoDa(fase);
    }

    Ato AtoDa(const std::string& fase) {
        if (fase == kFaseDaEntrada) return Ato::Entrada;
        if (fase == kFaseDaAtualizacao) return Ato::Atualizacao;
        if (fase == kFaseDoDesenho) return Ato::Desenho;
        if (fase == kFaseDoLaco) return Ato::Laco;
        return Ato::Nenhum;
    }

    const char* NomeDo(const Ato a) {
        switch (a) {
            case Ato::Entrada:     return "processarEntrada()";
            case Ato::Atualizacao: return "atualizar(dt)";
            case Ato::Desenho:     return "desenhar()";
            case Ato::Laco:        return "while (jogando)";
            case Ato::Nenhum:      break;
        }
        return "";
    }

    int LinhaDo(const Ato a) {
        switch (a) {
            case Ato::Entrada:     return 1;
            case Ato::Atualizacao: return 2;
            case Ato::Desenho:     return 3;
            case Ato::Laco:        return 0;
            case Ato::Nenhum:      break;
        }
        return -1;
    }

    float NotaMinimaNoFimDe(const std::string& fase) {
        if (fase == TresPoderes::kFase) return Nota::kNotaDeExame;
        if (fase == kFaseDosCreditos) return Nota::kNotaAprovacao;
        return 0.0f;
    }

    float FatorDoGanhoDa(const std::string& fase) {
        return AtoDa(fase) != Ato::Nenhum ? kFatorDoGanho : JogosDigitais::FatorDoGanhoDa(fase);
    }

    float FatorDaFaseLimpaDa(const std::string& fase) {
        // Na queda nada machuca; os creditos, aqui, machucam.
        if (fase == kFaseDaQueda) return 0.0f;
        return AtoDa(fase) != Ato::Nenhum ? kFatorDaFaseLimpa : JogosDigitais::kFatorDaFaseLimpa;
    }

    // ---- A queda do jogo ----

    int LetrasNoTerminal(const int linha, const int quantas, const float te) {
        const float ha = te - kPrimeiraLinha - kEntreLinhasDoTerminal * static_cast<float>(linha);
        if (ha <= 0.0f) return 0;
        // A linha inteira cabe em tres quartos do intervalo ate a seguinte.
        const float u = std::min(1.0f, ha / (kEntreLinhasDoTerminal * 0.75f));
        return static_cast<int>(std::lround(u * static_cast<float>(quantas)));
    }

    float Montado(const float te) {
        return std::clamp((te - kAcende) / kMontagem, 0.0f, 1.0f);
    }

    // ---- A integridade ----

    float IntegridadeDo(const Ato a, const std::size_t alunos) {
        float sozinho = 0.0f;
        switch (a) {
            case Ato::Entrada:     sozinho = 210.0f; break;
            case Ato::Atualizacao: sozinho = 210.0f; break;
            case Ato::Desenho:     sozinho = 210.0f; break;
            case Ato::Laco:        sozinho = 230.0f; break;
            case Ato::Nenhum:      break;
        }
        return alunos > 1 ? sozinho * kNaDupla : sozinho;
    }

    float PisoEm(const float te, const float duracao) {
        const float minimo = kMinimoDoAto * duracao;
        return minimo > 0.0f ? std::clamp(1.0f - te / minimo, 0.0f, 1.0f) : 0.0f;
    }

    // ---- Ato 1: processarEntrada() ----

    bool Dentro(const Caixa& c, const Vector2 p, const float folga) {
        return p.x >= c.de.x - folga && p.x <= c.ate.x + folga && p.y >= c.de.y - folga && p.y <= c.ate.y + folga;
    }

    Caixa SelecaoEm(Variacao::Sorteio& s, const Vector2 aluno, const Campo& c) {
        const Vector2 meia(kMeiaLargura, kMeiaAltura);
        const Vector2 querido = aluno + Vector2(s.Real(-0.4f, 0.4f) * meia.x, s.Real(-0.4f, 0.4f) * meia.y);
        const Vector2 centro = JogosDigitais::Prender(querido, c, meia.x + 4.0f, meia.y + 4.0f);
        Caixa caixa{centro - meia, centro + meia};
        const float longe = (Saida(caixa, aluno, c, kFolgaDaSaida) - aluno).Length();
        if (longe > kSaidaMaxima) {
            // O lado de cima desce ate a saida por ele ficar perto; com quem esta no alto do campo, o de baixo sobe.
            if (aluno.y > c.y + c.h / 2.0f) caixa.de.y = aluno.y + kFolgaDaSaida - kSaidaMaxima;
            else caixa.ate.y = aluno.y - kFolgaDaSaida + kSaidaMaxima;
        }
        return caixa;
    }

    Caixa Arrastada(const Caixa& c, const float s) {
        // Devagar no comeco e no fim, como a mao.
        const float u = Math::Suave(std::clamp(s / kArrasta, 0.0f, 1.0f));
        return Caixa{c.de, c.de + (c.ate - c.de) * u};
    }

    std::array<Vector2, 8> Alcas(const Caixa& c) {
        const Vector2 m = c.Centro();
        return {c.de, Vector2(m.x, c.de.y), Vector2(c.ate.x, c.de.y), Vector2(c.ate.x, m.y),
                c.ate, Vector2(m.x, c.ate.y), Vector2(c.de.x, c.ate.y), Vector2(c.de.x, m.y)};
    }

    Vector2 Saida(const Caixa& c, const Vector2 p, const Campo& campo, const float folga) {
        if (!Dentro(c, p, folga)) return p;
        const std::array<Vector2, 4> saidas = {Vector2(c.de.x - folga, p.y), Vector2(c.ate.x + folga, p.y),
                                               Vector2(p.x, c.de.y - folga), Vector2(p.x, c.ate.y + folga)};
        // Onde o centro do aluno chega.
        constexpr float kBorda = 34.0f;
        Vector2 melhor = p;
        float perto = 1e9f;
        for (const Vector2& q : saidas) {
            if (q.x < campo.x + kBorda || q.x > campo.x + campo.w - kBorda) continue;
            if (q.y < campo.y + kBorda || q.y > campo.y + campo.h - kBorda) continue;
            const float d = (q - p).Length();
            if (d < perto) {
                perto = d;
                melhor = q;
            }
        }
        return melhor;
    }

    Vector2 RumoDa(const Seta s) {
        switch (s) {
            case Seta::Cima:     return Vector2(0.0f, -1.0f);
            case Seta::Baixo:    return Vector2(0.0f, 1.0f);
            case Seta::Esquerda: return Vector2(-1.0f, 0.0f);
            case Seta::Direita:  return Vector2(1.0f, 0.0f);
        }
        return Vector2(0.0f, 1.0f);
    }

    bool NaVertical(const Seta s) {
        return s == Seta::Cima || s == Seta::Baixo;
    }

    Sequencia Digitar(Variacao::Sorteio& s, const int quantas, const Vector2 aluno, const Campo& c) {
        Sequencia r;
        // O ponto seguro: na metade de baixo do campo, longe das bordas, e perto o bastante para se chegar nele
        // enquanto o direcional ainda mostra as setas.
        const float de = c.x + 150.0f, ate = c.x + c.w - 150.0f;
        const float x = aluno.x + s.Real(-280.0f, 280.0f);
        r.seguro = Vector2(std::clamp(x, de, ate), s.Real(c.y + c.h * 0.55f, c.y + c.h - 130.0f));
        Vector2 vao = r.seguro;
        int antes = -1;
        for (int k = 0; k < quantas; ++k) {
            // Nunca a mesma tecla duas vezes seguidas; a primeira desce, como quem le.
            int qual = k == 0 ? static_cast<int>(Seta::Baixo) : s.Inteiro(0, 3);
            if (qual == antes) qual = (qual + 1 + s.Inteiro(0, 2)) % 4;
            antes = qual;
            Tecla t;
            t.seta = static_cast<Seta>(qual);
            // Os vaos ficam em volta do ponto, e nao em volta do anterior: ele serve para todos.
            vao = r.seguro + Vector2(s.Real(-kPassoDoSeguro, kPassoDoSeguro), s.Real(-kPassoDoSeguro, kPassoDoSeguro));
            t.vao = NaVertical(t.seta) ? vao.x : vao.y;
            r.teclas.push_back(t);
        }
        return r;
    }

    float QuandoAperta(const int k, const int quantas) {
        return kMostraCadaSeta * static_cast<float>(quantas) + kRespiroDaSequencia + kEntreTeclas * static_cast<float>(k);
    }

    std::vector<Vector2> ParedeDa(const Tecla& t, const Campo& c) {
        std::vector<Vector2> pixels;
        const bool vertical = NaVertical(t.seta);
        const float de = vertical ? c.x : c.y, tamanho = vertical ? c.w : c.h;
        const float fixo = t.seta == Seta::Baixo      ? c.y + 6.0f
                         : t.seta == Seta::Cima       ? c.y + c.h - 6.0f
                         : t.seta == Seta::Direita    ? c.x + 6.0f
                                                      : c.x + c.w - 6.0f;
        // A partir do vao, para os dois lados: as beiradas dele ficam onde se le.
        for (const float lado : {-1.0f, 1.0f}) {
            for (float p = t.vao + lado * (kVaoDaTecla / 2.0f + 10.0f); p > de && p < de + tamanho; p += lado * kEntrePixels) {
                pixels.push_back(vertical ? Vector2(p, fixo) : Vector2(fixo, p));
            }
        }
        return pixels;
    }

    // ---- Ato 2: atualizar() ----

    int Colunas(const Campo& c) {
        return std::max(1, static_cast<int>(c.w / kCasa));
    }

    int Linhas(const Campo& c) {
        return std::max(1, static_cast<int>(c.h / kCasa));
    }

    Vector2 CentroDa(const Casa k, const Campo& c) {
        return Vector2(c.x + (static_cast<float>(k.coluna) + 0.5f) * kCasa, c.y + (static_cast<float>(k.linha) + 0.5f) * kCasa);
    }

    Casa CasaDe(const Vector2 p, const Campo& c) {
        return Casa{std::clamp(static_cast<int>(std::floor((p.x - c.x) / kCasa)), 0, Colunas(c) - 1),
                    std::clamp(static_cast<int>(std::floor((p.y - c.y) / kCasa)), 0, Linhas(c) - 1)};
    }

    Casa Depois(const Andante& a, const int passos) {
        return Casa{a.onde.coluna + a.dc * passos, a.onde.linha + a.dl * passos};
    }

    bool NoCampo(const Casa k, const Campo& c, const int folga) {
        return k.coluna >= -folga && k.coluna < Colunas(c) + folga && k.linha >= -folga && k.linha < Linhas(c) + folga;
    }

    float EntrePassos(const float te, const float duracao) {
        const float u = duracao > 0.0f ? std::clamp(te / duracao, 0.0f, 1.0f) : 1.0f;
        return kPassoLento + (kPassoRapido - kPassoLento) * u;
    }

    int PicosAte(const float te) {
        return static_cast<int>(std::count_if(kPicos.begin(), kPicos.end(), [te](const float p) { return te >= p; }));
    }

    bool EhVao(const int coluna, const int comeco) {
        constexpr int kPeriodo = kCheias + kVazias;
        const int resto = ((coluna - comeco) % kPeriodo + kPeriodo) % kPeriodo;
        return resto >= kCheias;
    }

    std::vector<Andante> Fileira(const int comeco, const Campo& c) {
        std::vector<Andante> f;
        for (int k = 0; k < Colunas(c); ++k) {
            if (!EhVao(k, comeco)) f.push_back(Andante{Casa{k, 0}, 0, 1});
        }
        return f;
    }

    int ProximoComeco(Variacao::Sorteio& s, const int comeco) {
        const int desvio = s.Inteiro(1, kDesvioDaFileira) * (s.Chance(0.5f) ? 1 : -1);
        constexpr int kPeriodo = kCheias + kVazias;
        return ((comeco + desvio) % kPeriodo + kPeriodo) % kPeriodo;
    }

    std::vector<Andante> AnelNaGrade(const Casa centro) {
        constexpr std::array<std::array<int, 2>, 12> kRumos = {{{0, 1}, {1, 2}, {1, 1}, {2, 1}, {1, 0}, {2, 2},
                                                                {-1, 2}, {-1, 1}, {-2, 1}, {-1, 0}, {-2, 2}, {0, 2}}};
        std::vector<Andante> anel;
        for (const auto& r : kRumos) anel.push_back(Andante{centro, r[0], r[1]});
        return anel;
    }

    std::vector<Andante> Trem(const int linha, const bool daDireita, const Campo& c) {
        std::vector<Andante> trem;
        const int ultima = Colunas(c) - 1;
        for (int k = 0; k < kVagoes; ++k) {
            trem.push_back(Andante{Casa{daDireita ? ultima + k : -k, linha}, daDireita ? -2 : 2, 0});
        }
        return trem;
    }

    // ---- Ato 3: desenhar() ----

    float LinhaDeVarredura(const float te, const Campo& c) {
        // Ela sai do campo antes de recomecar: o rastro termina de passar.
        const float u = std::fmod(std::max(0.0f, te), kVarredura) / kVarredura;
        return c.y + (c.h + kRastro) * u;
    }

    float LuzDaVarredura(const float y, const float linha) {
        const float atras = linha - y;
        if (atras < 0.0f || atras > kRastro) return 0.0f;
        return 1.0f - atras / kRastro;
    }

    float EntreRaiosEm(const float te, const float duracao) {
        const float u = duracao > 0.0f ? std::clamp(te / duracao, 0.0f, 1.0f) : 1.0f;
        return 2.9f - 0.9f * u;
    }

    std::vector<float> Raios(const float centro, const int quantos) {
        std::vector<float> graus;
        for (int k = 0; k < quantos; ++k) {
            graus.push_back(centro + kEntreRaios * (static_cast<float>(k) - static_cast<float>(quantos - 1) / 2.0f));
        }
        return graus;
    }

    float DistanciaAoRaio(const Vector2 p, const Vector2 de, const float graus) {
        const float a = Math::ToRadians(graus);
        const Vector2 rumo(Math::Cos(a), Math::Sin(a)), d = p - de;
        const float adiante = d.x * rumo.x + d.y * rumo.y;
        if (adiante <= 0.0f) return d.Length();
        return std::fabs(d.x * rumo.y - d.y * rumo.x);
    }

    // ---- Ato 4: while (jogando) ----

    NoLaco LacoEm(const float te) {
        constexpr std::array<Ato, 3> kAtos = {Ato::Entrada, Ato::Atualizacao, Ato::Desenho};
        NoLaco r;
        float inicio = 0.0f;
        for (std::size_t v = 0; v < kVoltas.size(); ++v) {
            const float cada = kVoltas[v] / static_cast<float>(kAtos.size());
            for (std::size_t a = 0; a < kAtos.size(); ++a) {
                if (te < inicio + cada) {
                    r.volta = static_cast<int>(v);
                    r.ato = kAtos[a];
                    r.ha = std::max(0.0f, te - inicio);
                    r.dura = cada;
                    return r;
                }
                inicio += cada;
            }
        }
        r.volta = static_cast<int>(kVoltas.size());
        r.ato = Ato::Nenhum;
        r.ha = te - inicio;
        r.dura = kDuracaoDoLaco - kFimDoLaco;
        return r;
    }
}
