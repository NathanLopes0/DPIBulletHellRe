//
// Os momentos da dupla na tela.
//

#include "MomentosDaDupla.h"

#include <algorithm>
#include <cmath>
#include <memory>

#include "../Scene.h"
#include "../../Actors/Actor.h"
#include "../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../Interface/Botoes.h"
#include "../../Interface/Hud.h"

namespace {
    constexpr SDL_Color kBranco{255, 255, 255, 230};
    constexpr SDL_Color kOuro{232, 168, 20, 255};
    constexpr SDL_Color kEscuro{18, 20, 30, 235};

    SDL_Color Cor(const Hud::Rgb c, const Uint8 alfa) { return SDL_Color{c.r, c.g, c.b, alfa}; }
}

MomentosDaDupla::MomentosDaDupla(Scene& cena, const int larguraDaTela, const bool sorteia)
    : mCena(cena), mLargura(static_cast<float>(larguraDaTela)), mSorteia(sorteia) {}

void MomentosDaDupla::TrocarDeFase(const std::uint32_t semente, const std::string& estado) {
    mCadeado.Cancelar();
    mCerco.Cancelar();
    mTempoNaFase = 0.0f;
    const int ordem = Momentos::Ordem(estado);
    const int vez = ordem >= 1 && ordem <= 3 ? mVezes[static_cast<std::size_t>(ordem)]++ : 0;
    mPlano = mSorteia ? Momentos::DaFase(semente, ordem, vez) : Momentos::Plano{};
    mComecou = mPlano.tipo == Momentos::Tipo::Nenhum;
}

void MomentosDaDupla::Avancar(const float deltaTime) {
    mTempoNaFase += deltaTime;
    mSemResposta = std::max(0.0f, mSemResposta - deltaTime);
}

Momentos::Tipo MomentosDaDupla::Hora(const bool pode) {
    if (mComecou || mTempoNaFase < mPlano.quando || !pode) return Momentos::Tipo::Nenhum;
    mComecou = true;
    return mPlano.tipo;
}

void MomentosDaDupla::Encerrar() {
    mCadeado.Cancelar();
    mCerco.Cancelar();
    mSemResposta = 0.0f;
    mComecou = true;
    // Depois da luta ninguem mais desenha: o ultimo quadro nao fica por cima do resultado.
    if (mLinhas) mLinhas->Limpar();
}

bool MomentosDaDupla::Piscando() const {
    return std::fmod(mPulso, 0.16f) < 0.08f;
}

void MomentosDaDupla::Arco(const Vector2 centro, const float raio, const float de, const float ate, const SDL_Color cor,
                           const int lados) {
    const int n = std::max(1, lados);
    Vector2 antes = centro + Vector2(Math::Cos(de), Math::Sin(de)) * raio;
    for (int k = 1; k <= n; ++k) {
        const float a = de + (ate - de) * static_cast<float>(k) / static_cast<float>(n);
        const Vector2 agora = centro + Vector2(Math::Cos(a), Math::Sin(a)) * raio;
        mLinhas->Acrescentar(antes, agora, cor);
        antes = agora;
    }
}

void MomentosDaDupla::Desenhar(const float deltaTime, const Vector2 professor, const float raioDoCadeado,
                               const std::vector<Player*>& alunos) {
    if (alunos.size() < 2) return;
    const bool algo = mCadeado.Fechado() || mCerco.Ativo() || SemResposta();
    // Sem nada na tela, nem nasce: a luta sem momentos fica igual a de antes deles.
    if (!mLinhas && !algo) return;
    if (!mLinhas) {
        auto ator = std::make_unique<Actor>(&mCena);
        mLinhas = ator->AddComponent<DrawLinhasComponent>(kOrdem);
        mCena.AddActor(std::move(ator));
    }
    mLinhas->Limpar();
    mPulso += deltaTime;
    if (mCadeado.Fechado()) DesenharOCadeado(professor, raioDoCadeado);
    if (mCerco.Ativo()) DesenharOCerco();
    if (SemResposta()) DesenharSemResposta(professor, raioDoCadeado);
}

void MomentosDaDupla::DesenharOCadeado(const Vector2 professor, const float raio) {
    const float pi = Math::Pi;
    if (mCadeado.EmAviso()) {
        if (Piscando()) for (float r = raio - 1.0f; r <= raio + 1.0f; r += 1.0f) Arco(professor, r, 0.0f, Math::TwoPi, kBranco, 48);
        return;
    }
    // As duas metades, de baixo (pi/2) ate em cima: a esquerda pelo lado esquerdo, a direita pelo
    // direito. A metade toda acesa pulsa: a parte daquele aluno esta feita, falta a do outro.
    const float pulso = 0.5f + 0.5f * Math::Sin(mPulso * 10.0f);
    for (std::size_t metade = 0; metade < 2; ++metade) {
        const Hud::Rgb c = Hud::CorDoAluno(metade);
        const bool cheia = mCadeado.Cheia(metade);
        const auto alfa = static_cast<Uint8>(cheia ? 170.0f + 85.0f * pulso : 230.0f);
        const float de = pi / 2.0f, ate = metade == 0 ? 3.0f * pi / 2.0f : -pi / 2.0f;
        for (float r = raio - 1.0f; r <= raio + 1.0f; r += 1.0f) Arco(professor, r, de, ate, Cor(c, alfa), 24);
        // As marcas: um risco para fora por marca, aceso ou apagado.
        const int marcas = mCadeado.Marcas();
        for (int k = 0; k < marcas; ++k) {
            const float u = (static_cast<float>(k) + 0.5f) / static_cast<float>(marcas);
            const float a = de + (ate - de) * u;
            const Vector2 rumo(Math::Cos(a), Math::Sin(a));
            const bool acesa = k < mCadeado.Acesas(metade);
            const SDL_Color cor = acesa ? Cor(c, 255) : Cor(c, 70);
            mLinhas->Acrescentar(professor + rumo * (raio + 4.0f), professor + rumo * (raio + 11.0f), cor);
            if (acesa) mLinhas->Acrescentar(professor + rumo * (raio + 5.0f), professor + rumo * (raio + 10.0f), kBranco);
        }
    }
    // O tempo que falta, por dentro: um arco fino que se esvazia, de cima no sentido do relogio.
    Arco(professor, raio - 6.0f, -pi / 2.0f, -pi / 2.0f + Math::TwoPi * mCadeado.Resto(), SDL_Color{255, 255, 255, 150}, 40);
    // O cadeado em cima: o corpo dourado, o buraco da chave e a alca - sem sair da tela.
    const Vector2 c(professor.x, std::max(14.0f, professor.y - raio - 20.0f));
    mLinhas->Preencher(c + Vector2(-9.0f, -5.0f), c + Vector2(9.0f, 8.0f), kOuro);
    mLinhas->Preencher(c + Vector2(-1.5f, -1.0f), c + Vector2(1.5f, 4.0f), kEscuro);
    for (float r = 5.0f; r <= 7.0f; r += 1.0f) Arco(c + Vector2(0.0f, -5.0f), r, pi, Math::TwoPi, kOuro, 10);
}

void MomentosDaDupla::DesenharOCerco() {
    const Hud::Rgb c = Hud::CorDoAluno(mVisado);
    const float lado = Cerco::kRaioDaPeca - 1.0f;
    if (mCerco.EmAviso()) {
        if (!Piscando()) return;
        for (int i = 0; i < Cerco::kPecas; ++i) {
            const Vector2 p = mCerco.Peca(i);
            mLinhas->Preencher(p - Vector2(lado, lado), p + Vector2(lado, lado), kBranco);
        }
        return;
    }
    const auto brilho = static_cast<Uint8>(150.0f + 105.0f * (0.5f + 0.5f * Math::Sin(mPulso * 14.0f)));
    for (int i = 0; i < Cerco::kPecas; ++i) {
        const Vector2 p = mCerco.Peca(i);
        if (mCerco.Inteira(i)) {
            // A peca: cheia na cor do visado, com a borda escura para se ver em cima de qualquer fundo.
            mLinhas->Preencher(p - Vector2(lado, lado), p + Vector2(lado, lado), Cor(c, 235));
            const Vector2 a = p - Vector2(lado, lado), b = p + Vector2(lado, lado);
            mLinhas->Acrescentar(a, Vector2(b.x, a.y), kEscuro);
            mLinhas->Acrescentar(Vector2(b.x, a.y), b, kEscuro);
            mLinhas->Acrescentar(b, Vector2(a.x, b.y), kEscuro);
            mLinhas->Acrescentar(Vector2(a.x, b.y), a, kEscuro);
        } else {
            // A brecha: um ponto branco piscando onde a peca estava - e por ali que se sai.
            mLinhas->Preencher(p - Vector2(3.0f, 3.0f), p + Vector2(3.0f, 3.0f), SDL_Color{255, 255, 255, brilho});
        }
    }
}

void MomentosDaDupla::DesenharSemResposta(const Vector2 professor, const float raio) {
    // O anel dourado pulsando, e o que falta dele por fora.
    const float r = raio + 6.0f + 2.0f * Math::Sin(mPulso * 8.0f);
    const float resto = mSemResposta / Momentos::kSemResposta;
    Arco(professor, r, -Math::Pi / 2.0f, -Math::Pi / 2.0f + Math::TwoPi * resto, kOuro, 40);
    Arco(professor, r + 1.0f, -Math::Pi / 2.0f, -Math::Pi / 2.0f + Math::TwoPi * resto, kOuro, 40);
    // "x2" ao lado do anel, do lado com mais espaco: o x em dois tracos, o 2 em sete segmentos.
    const bool aEsquerda = mLargura <= 0.0f || professor.x > mLargura / 2.0f;
    const Vector2 c = professor + Vector2(aEsquerda ? -(raio + 30.0f) : raio + 34.0f, 0.0f);
    for (float d = -1.0f; d <= 1.0f; d += 1.0f) {
        mLinhas->Acrescentar(c + Vector2(-16.0f + d, -5.0f), c + Vector2(-6.0f + d, 5.0f), kOuro);
        mLinhas->Acrescentar(c + Vector2(-16.0f + d, 5.0f), c + Vector2(-6.0f + d, -5.0f), kOuro);
    }
    for (const auto& [a, b] : Botoes::Algarismo('2', c + Vector2(7.0f, 0.0f), 18.0f)) mLinhas->Acrescentar(a, b, kOuro);
}
