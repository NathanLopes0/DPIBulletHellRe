//
// As zonas da arena valendo na luta. Ver ZonasEmCampo.h.
//

#include "ZonasEmCampo.h"

#include <algorithm>
#include <cmath>

#include "AgravanteEmCampo.h"
#include "../Battle.h"
#include "../PoderesDoAluno/Campo.h"
#include "../../../Actors/Player/Player.h"
#include "../../../Actors/Teachers/Boss.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/DrawComponents/DrawTextComponent.h"
#include "../../../Interface/Devolutiva.h"

namespace {

    using Agravantes::Caixa;
    using Agravantes::Zona;

    /// A cor do perigo: nenhum poder nem professor a usa cheia assim.
    constexpr SDL_Color kPerigo{255, 92, 64, 255};
    constexpr SDL_Color kNome{255, 214, 200, 255};
    /// Depois de valer, a zona some da tela em tanto (s).
    constexpr float kApaga = 0.25f;
    /// O vao entre os riscos da hachura (px), e a rapidez com que eles andam valendo (px/s).
    constexpr float kEntreRiscos = 28.0f;
    constexpr float kAnda = 46.0f;
    /// O nome fica tanto (px) abaixo do alto da caixa. Quantas zonas de uma vez tem nome.
    constexpr float kDoAlto = 96.0f;
    constexpr std::size_t kRotulos = 4;
    /// Um passo maior que isto (px) num quadro e um salto, e da tanto (s) de graca nas zonas.
    constexpr float kSalto = 50.0f;
    constexpr float kGraca = 0.6f;

    /// Riscos a 45 graus dentro do retangulo.
    void Hachura(DrawLinhasComponent& l, const Vector2 de, const Vector2 ate, const float fase, const SDL_Color cor) {
        const float altura = ate.y - de.y;
        if (altura <= 1.0f || ate.x - de.x <= 1.0f) return;
        // Presa na grade do campo, e nao na caixa: caixas vizinhas continuam o mesmo risco.
        const float comeco = std::floor((de.x - altura) / kEntreRiscos) * kEntreRiscos + std::fmod(fase, kEntreRiscos);
        for (float s = comeco; s < ate.x; s += kEntreRiscos) {
            const float t0 = std::clamp(de.x - s, 0.0f, altura);
            const float t1 = std::clamp(ate.x - s, 0.0f, altura);
            if (t1 - t0 < 1.0f) continue;
            l.Acrescentar(Vector2(s + t0, ate.y - t0), Vector2(s + t1, ate.y - t1), cor);
        }
    }
}

ZonasEmCampo::ZonasEmCampo(PoderesDoAluno::Campo& campo, std::vector<Player*> alunos, const Agravantes::Id id,
                           const int nivel)
    : mAlunos(std::move(alunos)), mId(id), mNivel(nivel), mPeriodo(Agravantes::Zonas::Periodo(id)),
      mNome(Agravantes::Zonas::Nome(id)), mOndeEstavam(mAlunos.size()), mGraca(mAlunos.size(), 0.0f) {
    const SDL_FRect f = campo.batalha.GetPlayfieldBounds();
    mCanto = Vector2(f.x, f.y);
    mTamanho = Vector2(f.w, f.h);
    for (std::size_t k = 0; k < mAlunos.size(); ++k) {
        if (mAlunos[k]) mOndeEstavam[k] = PoderesDoAluno::CentroDoAluno(*mAlunos[k]);
    }
    for (std::size_t k = 0; k < kRotulos; ++k) {
        DrawTextComponent* t = campo.Texto(20, 260);
        t->SetText(mNome);
        t->SetColor(PoderesDoAluno::ParaVector3(kNome));
        mRotulos.push_back(t);
    }
}

Vector2 ZonasEmCampo::EmPx(const float x, const float y) const {
    return Vector2(mCanto.x + x * mTamanho.x, mCanto.y + y * mTamanho.y);
}

Vector2 ZonasEmCampo::EmFracao(const Vector2 onde) const {
    return Vector2((onde.x - mCanto.x) / mTamanho.x, (onde.y - mCanto.y) / mTamanho.y);
}

void ZonasEmCampo::Atualizar(PoderesDoAluno::Campo& campo, Agravantes::Agravante& dono, const float deltaTime) {
    for (float& g : mGraca) g = std::max(0.0f, g - deltaTime);
    for (std::size_t k = 0; k < mAlunos.size(); ++k) {
        if (!mAlunos[k]) continue;
        const Vector2 agora = PoderesDoAluno::CentroDoAluno(*mAlunos[k]);
        if ((agora - mOndeEstavam[k]).LengthSq() > kSalto * kSalto) mGraca[k] = kGraca;
        mOndeEstavam[k] = agora;
    }
    // O professor parado para a arena com ele.
    const Boss* chefe = campo.batalha.Chefe();
    if (chefe && chefe->Congelado()) return;
    mRelogio += deltaTime;
    if (mRelogio >= mProximaEm) {
        mZonas = dono.ZonasDaVez(campo, mVez, Agravantes::Zonas::DaVez(mId, mNivel, mVez));
        ++mVez;
        mValeu.assign(mZonas.size(), false);
        mLevaram.clear();
        mDesde = mProximaEm;
        mProximaEm += mPeriodo;
        if (!mZonas.empty()) campo.Tocar("sinal.wav", 22);
    }
    const float t = mRelogio - mDesde;
    for (std::size_t k = 0; k < mZonas.size(); ++k) {
        if (mValeu[k] || t < mZonas[k].vale) continue;
        mValeu[k] = true;
        campo.Tocar("cadeado.wav", 30);
        dono.AoValer(campo, mZonas[k]);
    }
}

void ZonasEmCampo::Golpear(Battle& batalha) {
    const float t = mRelogio - mDesde;
    for (std::size_t k = 0; k < mZonas.size(); ++k) {
        if (!mZonas[k].Valendo(t)) continue;
        for (std::size_t quem = 0; quem < mAlunos.size(); ++quem) {
            Player* aluno = mAlunos[quem];
            if (!aluno || aluno->GetState() != ActorState::Active || mGraca[quem] > 0.0f) continue;
            if (mLevaram.count({k, quem}) > 0) continue;
            // O centro do colisor: encostar na beira nao conta.
            if (!mZonas[k].Contem(EmFracao(PoderesDoAluno::CentroDoAluno(*aluno)))) continue;
            if (batalha.AcertarOAluno(*aluno, Devolutiva::kZona + mNome)) mLevaram.insert({k, quem});
        }
    }
}

void ZonasEmCampo::AoTrocarDeFase() {
    mZonas.clear();
    mValeu.clear();
    mProximaEm = std::max(mProximaEm, mRelogio + Agravantes::Zonas::kDepoisDaFase);
}

bool ZonasEmCampo::Perigosa(const Vector2 onde, const float em) const {
    const float t = mRelogio - mDesde;
    const Vector2 p = EmFracao(onde);
    return std::any_of(mZonas.begin(), mZonas.end(), [&](const Zona& z) {
        return t < z.some && t + em >= z.vale && z.Contem(p);
    });
}

std::vector<ZonasEmCampo::Vista> ZonasEmCampo::Vistas(const float reacao) const {
    const float t = mRelogio - mDesde;
    std::vector<Vista> vistas;
    for (const Zona& z : mZonas) {
        if (t < z.avisa + reacao || t >= z.some) continue;
        for (const Caixa& c : z.caixas) vistas.push_back({EmPx(c.x0, c.y0), EmPx(c.x1, c.y1), z.vale - t, z.some - t});
    }
    return vistas;
}

void ZonasEmCampo::DesenharUma(PoderesDoAluno::Campo& campo, const Zona& z) const {
    using PoderesDoAluno::ComAlfa;
    DrawLinhasComponent& l = campo.Linhas();
    const float t = mRelogio - mDesde;
    for (const Caixa& c : z.caixas) {
        const Vector2 de = EmPx(c.x0, c.y0);
        const Vector2 ate = EmPx(c.x1, c.y1);
        if (t < z.vale) {
            // Avisando: o contorno inteiro ja no lugar, e a hachura subindo. Quando chega ao alto, vale.
            const float u = std::clamp((t - z.avisa) / (z.vale - z.avisa), 0.0f, 1.0f);
            const Vector2 topo(de.x, ate.y - (ate.y - de.y) * u);
            l.Preencher(de, ate, ComAlfa(kPerigo, 0.05f));
            l.Preencher(topo, ate, ComAlfa(kPerigo, 0.09f));
            Hachura(l, topo, ate, 0.0f, ComAlfa(kPerigo, 0.28f));
            PoderesDoAluno::Grossa(l, topo, Vector2(ate.x, topo.y), 3.0f, ComAlfa(kPerigo, 0.8f));
            // No ultimo terco, o contorno pisca.
            const float pisca = u > 0.66f ? 0.55f + 0.45f * std::cos((t - z.avisa) * 26.0f) : 0.6f;
            PoderesDoAluno::Retangulo(l, de, ate, ComAlfa(kPerigo, pisca));
            continue;
        }
        // Valendo: cheia, com os riscos andando; depois, apaga depressa.
        const float alfa = t < z.some ? 1.0f : std::clamp(1.0f - (t - z.some) / kApaga, 0.0f, 1.0f);
        l.Preencher(de, ate, ComAlfa(kPerigo, 0.24f * alfa));
        Hachura(l, de, ate, t * kAnda, ComAlfa(kPerigo, 0.55f * alfa));
        const Vector2 b(ate.x, de.y);
        const Vector2 d(de.x, ate.y);
        for (const auto& [p, q] : {std::pair{de, b}, std::pair{b, ate}, std::pair{ate, d}, std::pair{d, de}}) {
            PoderesDoAluno::Grossa(l, p, q, 4.0f, ComAlfa(kPerigo, alfa));
        }
    }
}

void ZonasEmCampo::Desenhar(PoderesDoAluno::Campo& campo) {
    const float t = mRelogio - mDesde;
    std::size_t rotulo = 0;
    for (const Zona& z : mZonas) {
        if (t < z.avisa || t >= z.some + kApaga || z.caixas.empty()) continue;
        DesenharUma(campo, z);
        if (rotulo >= mRotulos.size() || t >= z.some) continue;
        // O nome, na primeira caixa.
        const Caixa& c = z.caixas.front();
        const Vector2 alto = EmPx((c.x0 + c.x1) / 2.0f, c.y0);
        const float meio = (EmPx(0.0f, c.y1).y - alto.y) / 2.0f;
        mRotulos[rotulo]->GetOwner()->SetPosition(alto + Vector2(0.0f, std::min(kDoAlto, meio)));
        mRotulos[rotulo]->SetIsVisible(true);
        ++rotulo;
    }
    for (; rotulo < mRotulos.size(); ++rotulo) mRotulos[rotulo]->SetIsVisible(false);
}
