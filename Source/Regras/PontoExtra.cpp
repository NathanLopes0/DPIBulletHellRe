//
// O Ponto Extra (PontoExtra.h).
//

#include "PontoExtra.h"

#include <algorithm>

namespace PontoExtra {

    bool NoEscudo(const Vector2 centro, const Vector2 projetil, const float raio) {
        const float alcance = kRaioDoEscudo + std::max(raio, 0.0f);
        return (projetil - centro).LengthSq() <= alcance * alcance;
    }

    std::vector<std::pair<Vector2, Vector2>> Anel(const Vector2 centro, const float raio, const int lados) {
        std::vector<std::pair<Vector2, Vector2>> segmentos;
        const int n = std::max(lados, 3);
        segmentos.reserve(static_cast<size_t>(n));
        auto ponto = [&](const int k) {
            const float a = Math::TwoPi * static_cast<float>(k) / static_cast<float>(n);
            return centro + Vector2(Math::Cos(a), Math::Sin(a)) * raio;
        };
        for (int k = 0; k < n; ++k) segmentos.emplace_back(ponto(k), ponto(k + 1));
        return segmentos;
    }

    Feixe FeixeEm(const Vector2 de, const Vector2 ate, const float t) {
        Feixe f;
        if (t < 0.0f || !FeixeAceso(t)) return f;
        if (t < kViagemDoFeixe) {
            const float u = t / kViagemDoFeixe;
            f.cabeca = true;
            f.cabecaDe = Vector2::Lerp(de, ate, std::max(0.0f, u - kTamanhoDoFeixe));
            f.cabecaAte = Vector2::Lerp(de, ate, u);
            f.rastro = 1.0f;
        } else {
            f.rastro = 1.0f - (t - kViagemDoFeixe) / kRastroDoFeixe;
        }
        return f;
    }

    bool FeixeAceso(const float t) {
        return t < kViagemDoFeixe + kRastroDoFeixe;
    }

    bool EmSincronia(const float agora, const float doParceiro, const float janela) {
        return doParceiro > kNuncaGastou && agora - doParceiro <= janela;
    }

    float RestoDoConvite(const float agora, const float deQuem, const float janela) {
        if (deQuem <= kNuncaGastou || janela <= 0.0f) return 0.0f;
        return std::clamp(1.0f - (agora - deQuem) / janela, 0.0f, 1.0f);
    }

    int MaisUm(const Bolso& bolso, const int tem) {
        return tem < bolso.cabem ? tem + 1 : tem;
    }

    float RaioDaOnda(const float t, const float alcance) {
        return alcance <= kTelaToda ? RaioDaOnda(t) : std::min(alcance, t * kRapidezDaCurta);
    }

    float DuracaoDaOnda(const float alcance) {
        return alcance <= kTelaToda ? kDuracaoDaOnda : alcance / kRapidezDaCurta + kCurtaSeApaga;
    }

    float BrilhoDaOnda(const float t, const float alcance) {
        if (alcance <= kTelaToda) return 1.0f - t / kDuracaoDaOnda;
        return std::clamp((DuracaoDaOnda(alcance) - t) / kCurtaSeApaga, 0.0f, 1.0f);
    }

    int TirosNaSobrecarga(const float sobrecarga, const float entreTiros) {
        if (entreTiros <= 0.0f || sobrecarga <= 0.0f) return 0;
        return static_cast<int>(sobrecarga / entreTiros + 1e-4f);
    }

    float NotaDepois(float nota, const int acertosSofridos, const float porAcerto, const int tiros) {
        for (int i = 0; i < tiros; ++i) nota = Nota::Somar(nota, porAcerto, acertosSofridos);
        return nota;
    }

    Vector2 Puxao(const Vector2 estrela, const Vector2 aluno, const float dt) {
        const Vector2 falta = aluno - estrela;
        const float distancia = falta.Length();
        if (distancia >= kPuxaDe || distancia <= 0.0f || dt <= 0.0f) return Vector2::Zero;
        const float rapidez = kPuxaDePerto + (kPuxaDeLonge - kPuxaDePerto) * distancia / kPuxaDe;
        return falta * std::min(1.0f, rapidez * dt / distancia);
    }

    Estrela CairAteOChao(Estrela e, const Vector2 g, const float chao, const float dt) {
        const float fundo = Vector2::Dot(e.posicao, g);
        // Meio pixel de folga, como a do aluno (Player::AndarNaPlataforma): a que ja esta no chao nao
        // volta a cair por um erro de arredondamento.
        if (fundo >= chao - 0.5f) {
            // Chegou (ou passou neste quadro): fica no chao, parada, onde o aluno anda.
            e.posicao = e.posicao - g * (fundo - chao);
            e.velocidade = Vector2::Zero;
            return e;
        }
        // Caindo: so ao longo da gravidade. A conta e a da queda de sempre (ExtraPointItem), so que
        // na direcao do chao de agora.
        float queda = Vector2::Dot(e.velocidade, g);
        if (queda < kQuedaDaEstrela) queda += kGravidadeDaEstrela * dt;
        e.velocidade = g * queda;
        return e;
    }
}
