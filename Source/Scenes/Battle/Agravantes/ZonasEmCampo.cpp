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
#include "../../../Interface/Conforto.h"
#include "../../../Interface/Devolutiva.h"
#include "../../TextoDeCena.h"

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
    /// Quantas zonas de uma vez tem nome, e a ordem dele no desenho: por cima do que o professor risca no campo
    /// (80 a 85), por baixo dos tiros.
    constexpr std::size_t kRotulos = 4;
    constexpr int kOrdemDoNome = 87;
    constexpr int kLetra = 20;
    /// O nome so vai em caixa com esta largura (px), se ha uma; na maior que kComprida, a um lado dela.
    constexpr float kCabeONome = 110.0f;
    constexpr float kComprida = 500.0f;
    /// Entre dois sons de zona fechando, pelo menos tanto (s).
    constexpr float kEntreSons = 1.0f;
    /// Um passo maior que isto (px) num quadro e um salto, e da tanto (s) de graca nas zonas. A corrente do Vitor
    /// da a mesma, contada de quando solta.
    constexpr float kSalto = 50.0f;
    constexpr float kGraca = 0.8f;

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
        DrawTextComponent* t = CriarTexto(campo.batalha, campo.batalha.FonteDoPlacar(), mNome, Vector2::Zero, kLetra, 260,
                                          kLetra + 8, kOrdemDoNome);
        t->SetIsVisible(false);
        t->SetColor(ParaVector3(kNome));
        mRotulos.push_back(t);
        mEscritos.push_back(mNome);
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
        const bool saltou = (agora - mOndeEstavam[k]).LengthSq() > kSalto * kSalto;
        if (saltou || mAlunos[k]->EstaAcorrentado()) mGraca[k] = kGraca;
        mOndeEstavam[k] = agora;
    }
    // O professor parado para a arena com ele.
    const Boss* chefe = campo.batalha.Chefe();
    if (chefe && chefe->Congelado()) return;
    mRelogio += deltaTime;
    if (chefe && chefe->ZonasDescansam()) {
        Recomecar();
        return;
    }
    if (mRelogio >= mProximaEm) {
        mZonas = dono.ZonasDaVez(campo, mVez, Agravantes::Zonas::DaVez(mId, mNivel, mVez));
        ++mVez;
        mValeu.assign(mZonas.size(), false);
        mNomeEm.assign(mZonas.size(), std::nullopt);
        mLevaram.clear();
        mDesde = mProximaEm;
        mProximaEm += mPeriodo;
        if (!mZonas.empty()) campo.Tocar("sinal.wav", 22);
    }
    const float t = mRelogio - mDesde;
    for (std::size_t k = 0; k < mZonas.size(); ++k) {
        if (mValeu[k] || t < mZonas[k].vale) continue;
        mValeu[k] = true;
        if (mBateu < 0.0f || mRelogio - mBateu >= kEntreSons) {
            mBateu = mRelogio;
            campo.Tocar("cadeado.wav", 30);
        }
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

void ZonasEmCampo::Recomecar() {
    mZonas.clear();
    mValeu.clear();
    mNomeEm.clear();
    mProximaEm = mRelogio + Agravantes::Zonas::kDepoisDaFase;
}

void ZonasEmCampo::AoTrocarDeFase() {
    // A vez cortada no meio recomeca com a fase nova; a que ja tinha acabado so espera a sua.
    const float t = mRelogio - mDesde;
    const bool cortada = std::any_of(mZonas.begin(), mZonas.end(), [t](const Zona& z) { return t < z.some; });
    const float proxima = mProximaEm;
    Recomecar();
    if (!cortada) mProximaEm = std::max(mProximaEm, proxima);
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
            const float pisca = u > 0.66f ? 0.55f + 0.45f * std::cos((t - z.avisa) * Conforto::Pulso(26.0f)) : 0.6f;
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

Vector2 ZonasEmCampo::LugarDoNome(const Zona& z) const {
    const Vector2 aluno = mOndeEstavam.empty() ? EmPx(0.5f, 0.8f) : mOndeEstavam.front();
    const Caixa* melhor = nullptr;
    float menor = 0.0f;
    for (const Caixa& c : z.caixas) {
        const Vector2 de = EmPx(c.x0, c.y0);
        const Vector2 ate = EmPx(c.x1, c.y1);
        // A distancia dele ate a caixa; a estreita, so se todas forem.
        const Vector2 perto(std::clamp(aluno.x, de.x, ate.x), std::clamp(aluno.y, de.y, ate.y));
        const float custo = (perto - aluno).Length() + (ate.x - de.x < kCabeONome ? 5000.0f : 0.0f);
        if (melhor && custo >= menor) continue;
        melhor = &c;
        menor = custo;
    }
    if (!melhor) return aluno;
    const Vector2 de = EmPx(melhor->x0, melhor->y0);
    const Vector2 ate = EmPx(melhor->x1, melhor->y1);
    const float x = ate.x - de.x > kComprida ? de.x + kCabeONome : (de.x + ate.x) / 2.0f;
    const float margem = kCabeONome / 2.0f + 8.0f;
    return Vector2(std::clamp(x, mCanto.x + margem, mCanto.x + mTamanho.x - margem), (de.y + ate.y) / 2.0f);
}

void ZonasEmCampo::Desenhar(PoderesDoAluno::Campo& campo) {
    const float t = mRelogio - mDesde;
    std::size_t rotulo = 0;
    for (std::size_t k = 0; k < mZonas.size(); ++k) {
        const Zona& z = mZonas[k];
        if (t < z.avisa || t >= z.some + kApaga || z.caixas.empty()) continue;
        DesenharUma(campo, z);
        if (rotulo >= mRotulos.size() || t >= z.some) continue;
        if (!mNomeEm[k]) mNomeEm[k] = LugarDoNome(z);
        const std::string& texto = z.rotulo.empty() ? mNome : z.rotulo;
        if (mEscritos[rotulo] != texto) {
            mEscritos[rotulo] = texto;
            mRotulos[rotulo]->SetText(texto);
        }
        mRotulos[rotulo]->GetOwner()->SetPosition(*mNomeEm[k]);
        mRotulos[rotulo]->SetIsVisible(true);
        ++rotulo;
    }
    for (; rotulo < mRotulos.size(); ++rotulo) mRotulos[rotulo]->SetIsVisible(false);
}
