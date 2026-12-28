//
// O que acontece na tela em perspectiva da Fase Final (PalcoEm3D.h).
//

#include "PalcoEm3D.h"

#include <algorithm>
#include <cmath>

namespace PalcoEm3D {

    namespace {
        constexpr float kForaDoCampo = 60.0f;

        // A cunha: para em kParaACunha da altura do campo, balanca, e mergulha.
        constexpr float kChegaACunha = 1.1f;
        constexpr float kFicaACunha = 1.3f;
        constexpr float kMergulha = 1.3f;
        constexpr float kLadoDaCunha = 110.0f;
        constexpr float kFundoDaCunha = 62.0f;
        constexpr float kParaACunha = 0.42f;
        // A helice: duas a duas, cada par de um lado e do outro do eixo.
        constexpr float kEntrePares = 0.5f;
        constexpr float kAndaAHelice = 230.0f;
        constexpr float kLargaAHelice = 230.0f;
        constexpr float kGiraAHelice = 2.4f;
        // A roda.
        constexpr float kChegaARoda = 1.3f;
        constexpr float kFicaARoda = 2.2f;
        constexpr float kAbreARoda = 1.2f;
        constexpr float kRaioDaRoda = 170.0f;
        constexpr float kGiraARoda = 1.9f;

        float Suave(const float u) {
            const float s = std::clamp(u, 0.0f, 1.0f);
            return s * s * (3.0f - 2.0f * s);
        }
    }

    float VelocidadeDoChao(const Coisa c) {
        switch (c) {
            case Coisa::Parede: return 235.0f;
            case Coisa::Cunha:
            case Coisa::Helice:
            case Coisa::Roda:   return 430.0f;
            case Coisa::Torres:
            case Coisa::Queda:
            case Coisa::Rolo:   break;
        }
        return 0.0f;
    }

    // ---- Os cubos de ouro das paredes ----

    std::vector<std::size_t> CubosDeOuro(Variacao::Sorteio& s, const std::vector<Vector2>& cubos, const float vao) {
        constexpr float kLongeDoVao = 190.0f;
        std::vector<std::size_t> quais;
        for (std::size_t k = 0; k + 1 < cubos.size(); ++k) {
            if (std::min(std::fabs(cubos[k].x - vao), std::fabs(cubos[k + 1].x - vao)) >= kLongeDoVao) quais.push_back(k);
        }
        if (quais.empty()) return {};
        const std::size_t k = quais[static_cast<std::size_t>(s.Inteiro(0, static_cast<int>(quais.size()) - 1))];
        return {k, k + 1};
    }

    // ---- As naves ----

    int QuantasNaves(const Coisa f) { return f == Coisa::Cunha ? 5 : f == Coisa::Helice ? 8 : f == Coisa::Roda ? 6 : 0; }

    float DuracaoDas(const Coisa f) {
        if (f == Coisa::Cunha) return kChegaACunha + kFicaACunha + kMergulha;
        // A ultima da helice ainda atravessa o campo depois de todas entrarem.
        if (f == Coisa::Helice) return 5.2f;
        return f == Coisa::Roda ? kChegaARoda + kFicaARoda + kAbreARoda : 0.0f;
    }

    float EixoDas(const Coisa f, const float aluno, const Campo& c) {
        const float meia = f == Coisa::Cunha ? 2.0f * kLadoDaCunha + 80.0f : f == Coisa::Helice ? kLargaAHelice + 40.0f : kRaioDaRoda + 40.0f;
        return std::clamp(aluno, c.x + meia, c.x + c.w - meia);
    }

    Vector2 MeioDasNaves(const Coisa f, const float s, const float eixo, const Campo& c) {
        const float alto = c.y - kRaioDaRoda - kForaDoCampo;
        return Vector2(eixo, f == Coisa::Roda ? alto + (0.40f * c.h + kRaioDaRoda + kForaDoCampo) * Suave(s / kChegaARoda) : alto);
    }

    Vector2 OndeANave(const Coisa f, const int k, const float s, const float eixo, const Campo& c) {
        const Vector2 fora(eixo, c.y - kForaDoCampo);
        if (k < 0 || k >= QuantasNaves(f) || s < 0.0f) return fora;
        if (f == Coisa::Cunha) {
            // 0 no bico; 1 e 2 atras dele, uma de cada lado; 3 e 4, mais atras.
            const float fila = static_cast<float>((k + 1) / 2), lado = k == 0 ? 0.0f : k % 2 == 1 ? -1.0f : 1.0f;
            const float para = c.y + kParaACunha * c.h - kFundoDaCunha * fila;
            const float de = c.y - kForaDoCampo;
            float y = de + (para - de) * Suave(s / kChegaACunha);
            const float mergulho = std::max(0.0f, s - kChegaACunha - kFicaACunha) / kMergulha;
            y += (c.h + 4.0f * kForaDoCampo) * mergulho * mergulho;
            return Vector2(eixo + lado * fila * kLadoDaCunha + 46.0f * Math::Sin(2.6f * s) * (1.0f - Suave(3.0f * mergulho)), y);
        }
        if (f == Coisa::Helice) {
            const float ha = s - kEntrePares * static_cast<float>(k / 2);
            if (ha < 0.0f) return fora;
            const float lado = k % 2 == 0 ? 1.0f : -1.0f;
            return Vector2(eixo + lado * kLargaAHelice * Math::Cos(kGiraAHelice * ha), c.y - kForaDoCampo + kAndaAHelice * ha);
        }
        const float abre = std::max(0.0f, s - kChegaARoda - kFicaARoda) / kAbreARoda;
        const Vector2 meio = MeioDasNaves(f, s, eixo, c);
        const float raio = kRaioDaRoda + 1200.0f * abre * abre;
        const float a = kGiraARoda * s + Math::TwoPi * static_cast<float>(k) / static_cast<float>(QuantasNaves(f));
        return meio + Vector2(Math::Cos(a), Math::Sin(a)) * raio;
    }

    float EntreTirosDas(const Coisa f) {
        if (f == Coisa::Cunha) return kMeioCompasso / 2.0f;
        return f == Coisa::Helice ? 0.2f : kMeioCompasso / 4.0f;
    }

    Vector2 TiroDaNave(const Coisa f, const Vector2 onde, const Vector2 meio, const Vector2 aluno) {
        const Vector2 d = f == Coisa::Roda ? onde - meio : aluno - onde;
        return d * ((f == Coisa::Roda ? kTiroDaRoda : kTiroDaNave) / std::max(1.0f, d.Length()));
    }

    // ---- As torres ----

    std::vector<Torre> Derrubar(const int qual, const Vector2 aluno, const Campo& c) {
        const float baixo = c.y + c.h - kMeiaTorre, alto = c.y + 0.25f * c.h;
        const float dele = std::clamp(aluno.x, c.x + kMeiaTorre, c.x + c.w - kMeiaTorre);
        const bool aDireita = aluno.x > c.x + c.w / 2.0f;
        const auto deLado = [&](const bool daDireita, const float y) {
            return Torre{Vector2(daDireita ? c.x + c.w - kMeiaTorre : c.x + kMeiaTorre, std::clamp(y, alto, baixo)),
                         Vector2(daDireita ? -1.0f : 1.0f, 0.0f), 0.62f * c.w, 0.0f};
        };
        const auto doFundo = [&](const float x, const float atraso) {
            return Torre{Vector2(x, c.y + kMeiaTorre), Vector2(0.0f, 1.0f), c.h, atraso};
        };
        const auto cabe = [&](const float x) { return x >= c.x + kMeiaTorre && x <= c.x + c.w - kMeiaTorre; };
        std::vector<Torre> t;
        switch (qual) {
            case 0:
            case 3: {
                // A outra, para onde couber.
                const float y = std::clamp(aluno.y, alto, baixo), acima = y - kEntreTorres, abaixo = y + kEntreTorres;
                t.push_back(deLado(aDireita, y));
                t.push_back(deLado(!aDireita, (qual == 0 ? acima >= alto : abaixo > baixo) ? acima : abaixo));
                break;
            }
            case 1:
                for (const float lado : {0.0f, -1.0f, 1.0f}) {
                    const float x = dele + lado * kEntreColunasDeTorres;
                    if (cabe(x)) t.push_back(doFundo(x, 0.0f));
                }
                break;
            case 2:
                t.push_back(doFundo(dele, 0.0f));
                t.push_back(deLado(aDireita, aluno.y));
                break;
            default: {
                // Uma delas passa por quem joga.
                const float passo = c.w / 5.0f;
                float x = c.x + std::fmod(dele - c.x, passo);
                for (int k = 0; x < c.x + c.w; x += passo) {
                    if (cabe(x)) t.push_back(doFundo(x, kEntreDominos * static_cast<float>(k++)));
                }
                break;
            }
        }
        return t;
    }

    Caixa ChaoDa(const Torre& t) {
        const Vector2 lado(std::fabs(t.rumo.y) * kMeiaTorre, std::fabs(t.rumo.x) * kMeiaTorre);
        const Vector2 a = t.pe - t.rumo * kMeiaTorre, b = a + t.rumo * t.altura;
        return Caixa{Vector2(std::min(a.x, b.x), std::min(a.y, b.y)) - lado, Vector2(std::max(a.x, b.x), std::max(a.y, b.y)) + lado};
    }

    Vector2 PeDaTorre(const Torre& t, const float graus) { return t.pe - t.rumo * (2.0f * kMeiaTorre * graus / 90.0f); }

    float GrausDaTorre(const float s) {
        const float u = std::clamp((s - kAvisaATorre) / kTombaATorre, 0.0f, 1.0f);
        return 90.0f * u * u;
    }

    float QuantoDaTorre(const float s) {
        const float some = (s - kAvisaATorre - kTombaATorre - kFicaDeitada) / kAfunda;
        return Suave(s / kSobeATorre) * (1.0f - Suave(some));
    }

    bool TorreMachuca(const float s) {
        const float caiu = kAvisaATorre + kTombaATorre;
        return s >= caiu && s < caiu + kFicaDeitada;
    }

    bool TorreAcabou(const float s) { return s >= kAvisaATorre + kTombaATorre + kFicaDeitada + kAfunda; }

    // ---- Os cubos que caem ----

    std::vector<Vector2> OndeCaem(Variacao::Sorteio& s, const int quantos, const Vector2 aluno, const Campo& c) {
        const float folga = kMeiaQueda + 8.0f;
        const auto dentro = [&](const Vector2 p) {
            return Vector2(std::clamp(p.x, c.x + folga, c.x + c.w - folga), std::clamp(p.y, c.y + 0.30f * c.h, c.y + c.h - folga));
        };
        std::vector<Vector2> onde;
        if (quantos > 0) onde.push_back(dentro(aluno));
        for (int k = 1; k < quantos; ++k) {
            for (int tenta = 0; tenta < 12; ++tenta) {
                const Vector2 p = dentro(aluno + Vector2(s.Real(-420.0f, 420.0f), s.Real(-260.0f, 260.0f)));
                if (std::any_of(onde.begin(), onde.end(), [&](const Vector2 o) { return (o - p).Length() < kEntreQuedas; })) continue;
                onde.push_back(p);
                break;
            }
        }
        return onde;
    }

    float AlturaDaQueda(const float s) {
        const float u = std::clamp((s - kCaiEm + kQuedaLivre) / kQuedaLivre, 0.0f, 1.0f);
        return kDeQueAltura * (1.0f - u * u);
    }

    bool QuedaMachuca(const float s) { return s >= kCaiEm && s < kCaiEm + kFicaNoChao; }

    bool QuedaAcabou(const float s) { return s >= kCaiEm + kFicaNoChao; }

    // ---- O cubo que rola ----

    Rolo RoloNovo(const float x, const Campo& c) {
        Rolo r;
        r.centro = Vector2(std::clamp(x, c.x + kMeioRolo, c.x + c.w - kMeioRolo), c.y - kMeioRolo);
        return r;
    }

    void Rolar(Rolo& r, const Vector2 aluno, const Campo& c) {
        r.centro += r.rumo * (2.0f * kMeioRolo);
        const float dx = aluno.x - r.centro.x, para = r.centro.x + (dx > 0.0f ? 2.0f : -2.0f) * kMeioRolo;
        const bool cabe = para >= c.x + kMeioRolo && para <= c.x + c.w - kMeioRolo;
        // Quem ja passou dele nao o faz mais virar: ele segue para baixo.
        const bool abaixo = aluno.y > r.centro.y - kMeioRolo;
        if (cabe && abaixo && r.centro.y > c.y && std::fabs(dx) > 1.2f * kMeioRolo && r.lados < kLadosSeguidos) {
            r.rumo = Vector2(dx > 0.0f ? 1.0f : -1.0f, 0.0f);
            ++r.lados;
            return;
        }
        r.rumo = Vector2(0.0f, 1.0f);
        r.lados = 0;
    }

    float GrausDoRolo(const float ha) {
        const float u = std::clamp(ha / kRola, 0.0f, 1.0f);
        return 90.0f * u * std::sqrt(u);
    }

    Vector2 OndeORolo(const Rolo& r, const float ha) { return r.centro + r.rumo * (2.0f * kMeioRolo * GrausDoRolo(ha) / 90.0f); }

    bool RoloSaiu(const Rolo& r, const Campo& c) { return r.centro.y - kMeioRolo >= c.y + c.h; }
}
