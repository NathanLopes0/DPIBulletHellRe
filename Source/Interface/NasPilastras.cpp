//
// A formatura nas Quatro Pilastras.
//

#include "NasPilastras.h"

#include <algorithm>
#include <cmath>

#include "Destaque.h"
#include "../Aluno/Progresso.h"
#include "../Curso/FestaDaMatricula.h"
#include "../Curso/Materias.h"

namespace {

    float NaGrade(const float x) {
        constexpr auto kLado = static_cast<float>(NasPilastras::kPixel);
        return std::round(x / kLado) * kLado;
    }

    // ---- As pilastras: duas de cada lado da avenida (px do meio da tela) ----
    constexpr float kDeDentro = 200.0f;
    constexpr float kDeFora = 470.0f;
    constexpr float kDuraOClarao = 0.16f;

    // ---- O aluno ----
    constexpr float kDeOndeVem = 900.0f;     ///< embaixo da tela
    constexpr float kOndePara = 520.0f;      ///< ja do outro lado
    constexpr float kEntreOsDois = 104.0f;
    constexpr float kPuloDoAluno = 20.0f;

    // ---- Os arremessos ----
    constexpr float kVooDoArremesso = 2.0f * NasPilastras::kBatida;
    constexpr float kArco = 90.0f;           ///< acima do mais alto dos dois pontos

    // ---- Os professores ----
    constexpr float kDaAvenida = 122.0f;     ///< os que entregam, do meio
    constexpr float kChaoDaFrente = 462.0f;
    constexpr float kChaoDeTras = 404.0f;
    constexpr float kEntreOsPulos = 2.0f * NasPilastras::kBatida;
    /// Quanto o ultimo a perceber a festa demora.
    constexpr float kDemoraDaFesta = 0.3f;
    /// Os que acenam comecam um depois do outro.
    constexpr float kPrimeiroAceno = 0.9f;
    constexpr float kEntreAcenos = 0.12f;

    /// Metade dos lugares, do meio para a beirada: a distancia do meio e a fila. A outra metade e o espelho.
    constexpr struct { float x; bool atras; } kLados[] = {
        {46.0f, true}, {298.0f, false}, {333.0f, true}, {368.0f, false}, {276.0f, true},
        {390.0f, true}, {566.0f, false}, {570.0f, true},
    };
    static_assert(2 * std::size(kLados) == NasPilastras::kOutros);

    /// Quantos segundos o professor 'k' demora para perceber a festa.
    float Demora(const int k) { return kDemoraDaFesta * Math::RuidoFixo(k, 1); }

    /// Um pulo depois do outro, de 'alto' px, 'desde' segundos depois do primeiro.
    float Pulando(const float desde, const float alto) {
        if (desde < 0.0f) return 0.0f;
        const float u = std::fmod(desde, kEntreOsPulos) / kEntreOsPulos;
        return NaGrade(alto * 4.0f * u * (1.0f - u));
    }

    NasPilastras::Arremesso Voar(const float t, const float chega, const Vector2& de, const Vector2& para) {
        NasPilastras::Arremesso a;
        const float u = (t - (chega - kVooDoArremesso)) / kVooDoArremesso;
        a.chegou = u >= 1.0f;
        a.voando = u >= 0.0f && !a.chegou;
        const Vector2 onde = FestaDaMatricula::NoArco(de, para, kArco, u);
        a.onde = Vector2(NaGrade(onde.x), NaGrade(onde.y));
        return a;
    }
}

namespace NasPilastras {

    float Cobertura(const float t) {
        if (t < Transicao::kParaCobrir) return std::max(0.0f, t / Transicao::kParaCobrir);
        return std::max(0.0f, 1.0f - (t - Transicao::kParaCobrir) / Transicao::kParaRevelar);
    }

    bool NaAvenida(const float t) { return t >= Transicao::kParaCobrir; }

    float XDaPilastra(const int k) {
        const float lado = k < kPilastras / 2 ? -1.0f : 1.0f;
        const bool deFora = k == 0 || k == kPilastras - 1;
        return kMeioDaTela + lado * (deFora ? kDeFora : kDeDentro);
    }

    float Acende(const int k) { return kMarcha + 2.0f * kBatida * static_cast<float>(k); }

    Luminaria LuminariaDe(const int k, const float t) {
        if (t < Acende(k)) return Luminaria::Apagada;
        return t < Acende(k) + kDuraOClarao ? Luminaria::Clarao : Luminaria::Acesa;
    }

    Vector2 PesDoAluno(const int quem, const int quantos, const float t) {
        const float x = kMeioDaTela + kEntreOsDois * (static_cast<float>(quem) - 0.5f * static_cast<float>(quantos - 1));
        const float u = std::clamp((t - Transicao::kParaCobrir) / (kChega - Transicao::kParaCobrir), 0.0f, 1.0f);
        return Vector2(x, NaGrade(kDeOndeVem + (kOndePara - kDeOndeVem) * u));
    }

    float PuloDoAluno(const float t) { return Pulando(t - kDiploma, kPuloDoAluno); }

    Arremesso CapeloEm(const float t, const Vector2& mao, const Vector2& cabeca) {
        return Voar(t, kCapelo, mao, cabeca);
    }
    Arremesso DiplomaEm(const float t, const Vector2& mao, const Vector2& erguido) {
        return Voar(t, kDiploma, mao, erguido);
    }

    Convidados Convidar(const Materias::Lista& materias, const std::vector<const Progresso*>& alunos, const int tcc,
                        const int orientador) {
        Convidados c;
        c.capelo = tcc;
        if (materias.Por(orientador) && orientador != tcc) c.diploma = orientador;
        for (int i = 0; i < materias.Quantas(); ++i) {
            const Materias::Materia& m = *materias.Por(i);
            if (i == c.capelo || i == c.diploma || m.chefe.empty() || !materias.DoCurso(i)) continue;
            const auto passou = [i](const Progresso* p) { return p && p->Aprovado(i); };
            const bool vem = m.secreta ? std::all_of(alunos.begin(), alunos.end(), passou)
                                       : std::any_of(alunos.begin(), alunos.end(), passou);
            if (!vem) continue;
            if (c.diploma < 0) c.diploma = i;
            else c.outros.push_back(i);
        }
        if (c.diploma < 0) c.diploma = tcc;
        return c;
    }

    Lugar LugarDoCapelo() { return {Vector2(kMeioDaTela - kDaAvenida, kChaoDaFrente), false}; }
    Lugar LugarDoDiploma() { return {Vector2(kMeioDaTela + kDaAvenida, kChaoDaFrente), false}; }

    Lugar LugarDoConvidado(const int k) {
        const auto& l = kLados[std::clamp(k, 0, kOutros - 1) / 2];
        const float lado = k % 2 == 0 ? -1.0f : 1.0f;
        return {Vector2(kMeioDaTela + lado * l.x, l.atras ? kChaoDeTras : kChaoDaFrente), l.atras};
    }

    Gesto GestoDoConvidado(const int k, const float t) {
        if (t >= kDiploma + Demora(k)) return Gesto::Comemorando;
        // Um em cada dois acena enquanto o aluno vem.
        const bool acena = (k / 2 + k) % 2 == 0;
        return acena && t >= kPrimeiroAceno + kEntreAcenos * static_cast<float>(k) ? Gesto::Acenando : Gesto::Esperando;
    }

    // Quem joga levanta os bracos com a coisa no ar.
    Gesto GestoDoCapelo(const float t, const bool osDois) {
        const bool jogando = t >= kCapelo - kVooDoArremesso && (t < kCapelo || osDois);
        return jogando || t >= kDiploma ? Gesto::Comemorando : Gesto::Esperando;
    }
    Gesto GestoDoDiploma(const float t) {
        return t >= kDiploma - kVooDoArremesso ? Gesto::Comemorando : Gesto::Esperando;
    }

    float PuloDoProfessor(const int k, const float t) {
        const float alto = kMaiorPulo * (0.5f + 0.5f * Math::RuidoFixo(k, 2));
        return Pulando(t - kDiploma - Demora(k), alto);
    }

    std::vector<Papel> PapelPicado(const float t, const float largura, const float altura) {
        std::vector<Papel> papeis;
        if (t < kDiploma) return papeis;
        papeis.reserve(static_cast<std::size_t>(kPapeis));
        for (int k = 0; k < kPapeis; ++k) {
            // Cada um entra por cima na hora dele, e volta para cima quando sai por baixo.
            const float desde = t - kDiploma - 0.8f * Math::RuidoFixo(k, 3);
            if (desde < 0.0f) continue;
            constexpr float kFora = 16.0f;
            const float rapidez = 280.0f + 260.0f * Math::RuidoFixo(k, 4);
            const float volta = altura + 2.0f * kFora;
            const float y = std::fmod(rapidez * desde, volta) - kFora;
            const float fase = Math::TwoPi * Math::RuidoFixo(k, 5);
            const float x = largura * Math::RuidoFixo(k, 6) + 26.0f * std::sin(2.6f * desde + fase);
            Papel p;
            p.onde = Vector2(NaGrade(x), NaGrade(y));
            p.deLado = Destaque::QuadroEm(desde + fase, 7.0f, 2) == 1;
            p.cor = k % kCoresDoPapel;
            papeis.push_back(p);
        }
        return papeis;
    }
}
