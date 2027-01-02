//
// O movimento dos cosmeticos do aluno.
//

#include "Enfeites.h"

#include <algorithm>
#include <cmath>
#include <numeric>

namespace Enfeites {

namespace {
    /// Quao depressa o mascote tira a distancia que sobra (por segundo).
    constexpr float kPressa = 7.0f;
    /// Abaixo disto ele esta parado (px/s), e o desenho nao fica trocando de pe.
    constexpr float kParado = 12.0f;
    constexpr float kPassosPorSegundo = 7.0f;
    /// A parte da vida de um pedaco em que ele ainda esta inteiro.
    constexpr float kInteiro = 0.55f;

    // O balao da fala: do meio do aluno ao meio dele, sem chapeu, e a folga entre ele e um chapeu (px).
    constexpr float kAcimaDoCabelo = 54.0f;
    constexpr float kFolgaDoChapeu = 4.0f;

    // O chapeu: a arte tem 32 px de largura, e cada um vale dois na tela.
    constexpr float kMeiaLarguraDoChapeu = 32.0f;
    /// A de um tiro pequeno, e a do chapeu que pende com o corpo de quem anda (Balanco.h).
    constexpr float kFolgaDoTiro = 14.0f;

    // A bola.
    constexpr float kPressaDaBola = 9.0f;
    constexpr float kEmbaixadinha = 0.62f;          ///< quanto dura uma (s)
    constexpr float kGomosPorEmbaixadinha = 3.0f;
    constexpr float kGomosPorVolta = 5.0f;
}

void Mascote::Por(const Vector2 pe) {
    mOnde = pe - Vector2(kPerto, 0.0f);
    mParaADireita = true;
    mAndando = false;
}

void Mascote::Andar(const float deltaTime, const Vector2 pe) {
    if (deltaTime <= 0.0f) return;
    const Vector2 falta = pe - mOnde;
    const float distancia = falta.Length();
    const float sobra = distancia - kPerto;
    mAndando = false;
    if (sobra <= 0.0f) return;
    const Vector2 passo = falta * (sobra * (1.0f - std::exp(-kPressa * deltaTime)) / distancia);
    mOnde = mOnde + passo;
    mAndando = passo.Length() / deltaTime > kParado;
    if (!mAndando) return;
    mPassos += deltaTime * kPassosPorSegundo;
    // Subindo reto ele nao fica virando de um lado para o outro.
    if (std::fabs(passo.x) > 0.2f * std::fabs(passo.y)) mParaADireita = passo.x > 0.0f;
}

int Mascote::Quadro() const { return mAndando ? static_cast<int>(mPassos) % 2 : 0; }

void Bola::Andar(const float deltaTime, const Vector2 pe) {
    if (!mComecou) {
        mComecou = true;
        mPe = pe;
        return;
    }
    if (deltaTime <= 0.0f) return;
    const Vector2 passo = pe - mPe;
    mPe = pe;
    const bool andando = passo.Length() / deltaTime > kParado;
    if (std::fabs(passo.x) / deltaTime > kParado) mLado = passo.x > 0.0f ? 1.0f : -1.0f;
    const float ajuste = (mLado * kAFrente - mDesvio) * (1.0f - std::exp(-kPressaDaBola * deltaTime));
    mDesvio += ajuste;
    mGiro += (passo.x + ajuste) / (Math::TwoPi * kRaio) * kGomosPorVolta;

    // Quem sai andando deixa a bola cair antes: ela nao some do ar.
    if (andando && mNoAr <= 0.0f) return;
    mNoAr += deltaTime / kEmbaixadinha;
    mGiro += mLado * kGomosPorEmbaixadinha * deltaTime / kEmbaixadinha;
    if (mNoAr >= 1.0f) mNoAr = andando ? 0.0f : mNoAr - std::floor(mNoAr);
    mAlto = kAltura * 4.0f * mNoAr * (1.0f - mNoAr);
}

int Bola::Quadro(const int quantos) const {
    const float gomo = mGiro - std::floor(mGiro);
    return std::min(quantos - 1, static_cast<int>(gomo * static_cast<float>(quantos)));
}

Rastro::Rastro(const Cosmeticos::Rastro& como, const int quadros) : mComo(como), mQuadros(std::max(1, quadros)) {}

void Rastro::Soltar(const Vector2 onde) {
    mPedacos.push_back(Pedaco{onde, mProximo, 0.0f});
    mProximo = (mProximo + 1) % mQuadros;
}

void Rastro::Andar(const float deltaTime, const Vector2 deOnde) {
    for (Pedaco& p : mPedacos) {
        p.idade += deltaTime;
        p.onde.y -= mComo.sobe * deltaTime;
    }
    mPedacos.erase(std::remove_if(mPedacos.begin(), mPedacos.end(),
                                  [this](const Pedaco& p) { return p.idade >= mComo.vida; }), mPedacos.end());
    if (!mComecou) {
        mComecou = true;
        mUltimo = deOnde;
        mAntes = deOnde;
    }
    if (mComo.passo > 0.0f) {
        Vector2 falta = deOnde - mUltimo;
        // Um salto (o blink, a troca de lugar) nao risca o campo inteiro.
        constexpr float kSalto = 90.0f;
        if ((deOnde - mAntes).Length() > kSalto) {
            mUltimo = deOnde;
        } else {
            while (falta.Length() >= mComo.passo) {
                mUltimo = mUltimo + falta * (mComo.passo / falta.Length());
                Soltar(mUltimo);
                falta = deOnde - mUltimo;
            }
        }
    }
    mAntes = deOnde;
    if (mComo.aCada > 0.0f) {
        mEspera += deltaTime;
        if (mEspera >= mComo.aCada) {
            mEspera = 0.0f;
            Soltar(deOnde);
        }
    }
}

float Rastro::Luz(const Pedaco& p) const {
    const float u = p.idade / mComo.vida;
    return u <= kInteiro ? 1.0f : std::clamp((1.0f - u) / (1.0f - kInteiro), 0.0f, 1.0f);
}

float AlturaDaFala(const float topoDoChapeu, const float alturaDoBalao) {
    return std::max(kAcimaDoCabelo, topoDoChapeu + kFolgaDoChapeu + alturaDoBalao / 2.0f);
}

bool AtrasDoChapeu(const Vector2 onde, const float pe, const float topo) {
    return std::fabs(onde.x) < kMeiaLarguraDoChapeu + kFolgaDoTiro && -onde.y > pe - kFolgaDoTiro &&
           -onde.y < topo + kFolgaDoTiro;
}

FraseComEmote SepararOEmote(const std::string& frase) {
    const std::size_t abre = frase.rfind('{');
    if (abre == std::string::npos || frase.back() != '}') return {frase, ""};
    const std::size_t fim = frase.find_last_not_of(' ', abre == 0 ? 0 : abre - 1);
    return {abre == 0 || fim == std::string::npos ? "" : frase.substr(0, fim + 1),
            frase.substr(abre + 1, frase.size() - abre - 2)};
}

Fala::Fala(const int quantas, const bool aoSerAcertado, const unsigned comeco)
    : mQuantas(std::max(1, quantas)), mAoSerAcertado(aoSerAcertado),
      mFrase(static_cast<int>(comeco % static_cast<unsigned>(mQuantas))), mSalto(mQuantas / 2 + 1) {
    while (std::gcd(mSalto, mQuantas) != 1) ++mSalto;
}

void Fala::Falar() {
    mFrase = (mFrase + mSalto) % mQuantas;
    mResta = kDura;
}

void Fala::FoiAcertado() {
    if (mAoSerAcertado) Falar();
}

void Fala::Andar(const float deltaTime) {
    mResta = std::max(0.0f, mResta - deltaTime);
    if (mAoSerAcertado) return;
    mEspera -= deltaTime;
    if (mEspera > 0.0f) return;
    mEspera += kEntreFrases;
    Falar();
}

}
