//
// O desenho da barra da nota.
//

#include "DrawBarraDaNotaComponent.h"

#include <algorithm>
#include <cmath>
#include <optional>

#include "../../Actors/Actor.h"
#include "../../Interface/Conforto.h"
#include "../../Interface/Destaque.h"
#include "Pincel.h"
#include "Recortando.h"

namespace {
    /// O raio das pontas, em pixels. Nunca mais que meia altura.
    constexpr int kRaio = 8;
    /// A moldura em volta do sulco.
    constexpr int kMoldura = 3;
    /// O reflexo que atravessa o preenchimento: a cada tanto, a esta rapidez.
    constexpr float kEntreReflexos = 3.2f;
    constexpr float kRapidezDoReflexo = 900.0f;
    constexpr int kLarguraDoReflexo = 46;

    constexpr SDL_Color kAmbar{255, 190, 70, 255};
    constexpr SDL_Color kVerdeDaAprovacao{120, 235, 150, 255};
    constexpr SDL_Color kVermelhoDoPerigo{255, 60, 60, 255};
    constexpr SDL_Color kOuro{255, 215, 80, 255};
}

// As primitivas sao as da HUD inteira (Pincel.h).
using namespace Pincel;

DrawBarraDaNotaComponent::DrawBarraDaNotaComponent(Actor* owner, const int largura, const int altura, const int drawOrder)
    : DrawComponent(owner, drawOrder), mLargura(largura), mAltura(altura), mLarguraDoRodape(largura) {
}

DrawBarraDaNotaComponent::~DrawBarraDaNotaComponent() {
    if (mTextura) SDL_DestroyTexture(mTextura);
}

void DrawBarraDaNotaComponent::DefinirPose(const int largura, const float angulo, const bool espelhada) {
    mPosada = true;
    mLargura = std::max(2 * kRaio + 2, largura);
    mAngulo = angulo;
    mEspelhada = espelhada;
}

void DrawBarraDaNotaComponent::TirarPose() {
    mPosada = false;
    mLargura = mLarguraDoRodape;
    mAngulo = 0.0f;
    mEspelhada = false;
}

void DrawBarraDaNotaComponent::Comecar(const float nota) {
    mEstado = BarraDaNota::Comecar(nota);
    mNota = nota;
}

void DrawBarraDaNotaComponent::SetNota(const float nota, const SDL_Color cor, const bool perigo, const bool cheia) {
    mNota = nota;
    mCor = cor;
    mPerigo = perigo;
    mCheia = cheia;
}

void DrawBarraDaNotaComponent::Update(const float deltaTime) {
    mTempo += deltaTime;
    BarraDaNota::Avancar(mEstado, mNota, deltaTime);
}

void DrawBarraDaNotaComponent::Draw(SDL_Renderer* renderer) {
    if (!mIsVisible) return;

    // O sacolejo do acerto: dois pixels, e so na vertical - a barra nao pode fugir do lugar.
    const int tremor = static_cast<int>(std::lround(std::sin(mTempo * 55.0f) * Conforto::Tremor(2.0f * mEstado.tremor)));
    const Vector2 dono = mOwner->GetPosition();
    const bool girada = mPosada && (std::fabs(mAngulo) > 0.01f || mEspelhada);
    if (!girada || !SDL_RenderTargetSupported(renderer)) {
        Desenhar(renderer, static_cast<int>(dono.x), static_cast<int>(dono.y) + tremor);
        return;
    }

    // Girada: desenha deitada numa textura, com folga para o halo e as marcas, e gira a textura em
    // volta do centro da barra.
    constexpr int kFolga = 18;
    const int tw = mLargura + 2 * kFolga, th = mAltura + 2 * kFolga;
    if (!mTextura || tw != mLarguraDaTextura || th != mAlturaDaTextura) {
        if (mTextura) SDL_DestroyTexture(mTextura);
        mTextura = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_TARGET, tw, th);
        mLarguraDaTextura = tw;
        mAlturaDaTextura = th;
        if (!mTextura) {
            Desenhar(renderer, static_cast<int>(dono.x), static_cast<int>(dono.y) + tremor);
            return;
        }
        SDL_SetTextureBlendMode(mTextura, SDL_BLENDMODE_BLEND);
    }
    SDL_Texture* antes = SDL_GetRenderTarget(renderer);
    float escalaX = 1.0f, escalaY = 1.0f;
    SDL_RenderGetScale(renderer, &escalaX, &escalaY);
    SDL_SetRenderTarget(renderer, mTextura);
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 0);
    SDL_RenderClear(renderer);
    Desenhar(renderer, kFolga, kFolga + tremor);
    SDL_SetRenderTarget(renderer, antes);
    // Numa textura (DrawTelaInclinadaComponent), a escala dela se perdeu na troca; na janela, o SDL a devolve sozinho.
    if (antes) SDL_RenderSetScale(renderer, escalaX, escalaY);
    const SDL_FRect destino{dono.x - static_cast<float>(kFolga), dono.y - static_cast<float>(kFolga),
                            static_cast<float>(tw), static_cast<float>(th)};
    SDL_RenderCopyExF(renderer, mTextura, nullptr, &destino, mAngulo, nullptr,
                      mEspelhada ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE);
}

void DrawBarraDaNotaComponent::Desenhar(SDL_Renderer* renderer, const int x, const int y) const {
    if (mRoupas[0].textura == mRoupas[1].textura) {
        DesenharCom(renderer, mRoupas[0], x, y);
        return;
    }
    // Uma barra inteira em cada metade; a emenda fica atras do numero. A folga e a do halo e das marcas.
    constexpr int kEmVolta = 40;
    const int meio = mLargura / 2;
    for (int lado = 0; lado < 2; ++lado) {
        const Recortando metade(renderer, {lado == 0 ? x - kEmVolta : x + meio, y - kEmVolta,
                                           (lado == 0 ? meio : mLargura - meio) + kEmVolta, mAltura + 2 * kEmVolta});
        DesenharCom(renderer, mRoupas[static_cast<std::size_t>(lado)], x, y);
    }
}

void DrawBarraDaNotaComponent::Ladrilhar(SDL_Renderer* renderer, const Roupa& roupa, const int peca, const int x, const int y,
                                         const int de, const int ate, const int ancora) {
    using namespace EnfeitesDaTela;
    const int passo = roupa.pecas.ladrilho * kEscala;
    if (!roupa.textura || passo <= 0 || ate <= de) return;
    const Recortando recorte(renderer, {x + de, y - kFolga * kEscala, ate - de, kAlturaDaBarra * kEscala});
    const SDL_Rect src{peca * roupa.pecas.ladrilho, 0, roupa.pecas.ladrilho, kAlturaDaBarra};
    // O primeiro que ainda aparece: a ancora pode estar no meio.
    const int antes = (ancora - de) % passo;
    for (int t = de + (antes > 0 ? antes - passo : antes); t < ate; t += passo) {
        const SDL_Rect destino{x + t, y - kFolga * kEscala, passo, kAlturaDaBarra * kEscala};
        SDL_RenderCopy(renderer, roupa.textura, &src, &destino);
    }
}

void DrawBarraDaNotaComponent::DesenharAPonta(SDL_Renderer* renderer, const Roupa& roupa, const int x, const int y,
                                              const int xNota) const {
    using namespace EnfeitesDaTela;
    if (!roupa.textura || roupa.pecas.ponta <= 0) return;
    const int quadro = roupa.pecas.quadros > 1 ? Destaque::QuadroEm(mTempo, roupa.porSegundo, roupa.pecas.quadros) : 0;
    const SDL_Rect src{2 * roupa.pecas.ladrilho + quadro * roupa.pecas.ponta, 0, roupa.pecas.ponta, kAlturaDaBarra};
    const int largura = roupa.pecas.ponta * kEscala;
    // Pelo mesmo motivo, no golpe nada passa da nota: nem a ponta inteira, quando o cheio e menor que ela.
    const int alem = mPosada ? 0 : roupa.alem * kEscala;
    std::optional<Recortando> noCheio;
    if (mPosada) noCheio.emplace(renderer, SDL_Rect{x, y - kFolga * kEscala, xNota, kAlturaDaBarra * kEscala});
    const SDL_Rect destino{x + Ponta(xNota, mLargura, largura, alem), y - kFolga * kEscala, largura,
                           kAlturaDaBarra * kEscala};
    SDL_RenderCopy(renderer, roupa.textura, &src, &destino);
}

void DrawBarraDaNotaComponent::DesenharCom(SDL_Renderer* renderer, const Roupa& roupa, const int x, const int y) const {
    const Misturando misturando(renderer);
    const int w = mLargura, h = mAltura;
    // O ladrilho comeca um pouco para dentro, por causa das pontas redondas.
    constexpr int kDentro = 2;
    if (roupa.textura) Daltonizar::Tinto(roupa.textura, 255, 255, 255);

    // 1.
    if (mPerigo || mCheia) {
        const float pulso = 0.5f + 0.5f * std::sin(mTempo * (mPerigo ? 7.0f : 3.0f));
        const SDL_Color halo = mPerigo ? kVermelhoDoPerigo : kOuro;
        for (int k = 3; k >= 1; --k) {
            const float alfa = (0.10f + 0.22f * pulso) * static_cast<float>(4 - k) / 3.0f;
            const int o = kMoldura + 2 * k;
            Caixa(renderer, x - o, y - o, w + 2 * o, h + 2 * o, kRaio + o,
                  [&](float) { SDL_Color c = halo; c.a = static_cast<Uint8>(255.0f * alfa); return c; });
        }
    }

    // 2.
    Caixa(renderer, x - kMoldura, y - kMoldura, w + 2 * kMoldura, h + 2 * kMoldura, kRaio + kMoldura,
          [&](const float t) { return Misturar(roupa.metal[0], roupa.metal[1], t); });
    Caixa(renderer, x, y, w, h, kRaio,
          [](const float t) { return Misturar({8, 9, 15, 255}, {30, 33, 48, 255}, t); });
    // Fora do rodape ela e um golpe do Ferreira, e o aluno passa pelo pedaco vazio: la o vazio e o de sempre.
    if (!mPosada) Ladrilhar(renderer, roupa, 1, x, y, kDentro, w - kDentro, 0);

    // 3.
    for (const float n : BarraDaNota::kMarcasFinas) {
        const int mx = x + static_cast<int>(BarraDaNota::X(n, w));
        Cor(renderer, {255, 255, 255, 26});
        SDL_RenderDrawLine(renderer, mx, y + 4, mx, y + h - 5);
    }

    // 4.
    const int xNota = static_cast<int>(BarraDaNota::X(mEstado.mostrada, w));
    const int xRastro = static_cast<int>(BarraDaNota::X(mEstado.rastro, w));
    const float vidaDoRastro = mEstado.rastroParado > 0.0f ? 1.0f : 0.75f;
    for (int i = 0; i < h; ++i) {
        const int recuo = Recuo(i, h, kRaio);
        const int de = std::max(x + xNota, x + recuo);
        const int ate = std::min(x + xRastro, x + w - 1 - recuo);
        if (ate <= de) continue;
        Cor(renderer, Misturar({255, 235, 230, 255}, {255, 120, 110, 255}, static_cast<float>(i) / static_cast<float>(h)),
            0.85f * vidaDoRastro);
        SDL_RenderDrawLine(renderer, de, y + i, ate, y + i);
    }

    // 5.
    if (xNota > 0) {
        const SDL_Color base = Clarear(mCor, 0.45f * mEstado.brilho);
        const SDL_Color topo = Clarear(base, 0.50f);
        const SDL_Color fundo = Escurecer(base, 0.35f);
        for (int i = 0; i < h; ++i) {
            const int recuo = Recuo(i, h, kRaio);
            const int de = x + recuo;
            const int ate = std::min(x + xNota, x + w - 1 - recuo);
            if (ate < de) continue;
            const float t = static_cast<float>(i) / static_cast<float>(std::max(1, h - 1));
            Cor(renderer, t < 0.4f ? Misturar(topo, base, t / 0.4f) : Misturar(base, fundo, (t - 0.4f) / 0.6f));
            SDL_RenderDrawLine(renderer, de, y + i, ate, y + i);
            // O reflexo que passa, de tempos em tempos.
            const float fase = std::fmod(mTempo, kEntreReflexos) * kRapidezDoReflexo - static_cast<float>(kLarguraDoReflexo);
            const int r0 = std::max(de, x + static_cast<int>(fase) + i / 2);
            const int r1 = std::min(ate, r0 + kLarguraDoReflexo / 2);
            if (r1 > r0 && t < 0.75f) {
                Cor(renderer, {255, 255, 255, 255}, 0.22f * (1.0f - t));
                SDL_RenderDrawLine(renderer, r0, y + i, r1, y + i);
            }
        }
        // O brilho de cima, uma faixa so.
        const int recuo = Recuo(2, h, kRaio);
        if (x + xNota - 1 > x + recuo) {
            Cor(renderer, {255, 255, 255, 255}, 0.35f);
            SDL_RenderDrawLine(renderer, x + recuo + 1, y + 2, std::min(x + xNota - 2, x + w - 2 - recuo), y + 2);
        }
        Ladrilhar(renderer, roupa, 0, x, y, kDentro, std::min(xNota, w - kDentro), roupa.anda ? xNota : 0);
        // A ponta acesa, onde o olho procura a nota.
        if (xNota > 3 && xNota < w - 2) {
            Cor(renderer, Clarear(base, 0.85f));
            SDL_Rect ponta{x + xNota - 2, y + 1, 2, h - 2};
            SDL_RenderFillRect(renderer, &ponta);
        }
    }

    // 6.
    const auto marca = [&](const float n, const SDL_Color c) {
        const int mx = x + static_cast<int>(BarraDaNota::X(n, w));
        const bool passou = mEstado.mostrada >= n;
        Cor(renderer, c, passou ? 0.55f : 0.9f);
        SDL_Rect linha{mx - 1, y + 1, 2, h - 2};
        SDL_RenderFillRect(renderer, &linha);
        Cor(renderer, c);
        for (int k = 0; k < 5; ++k) {
            SDL_RenderDrawLine(renderer, mx - 4 + k, y - kMoldura - 5 + k, mx + 4 - k, y - kMoldura - 5 + k);
            SDL_RenderDrawLine(renderer, mx - 4 + k, y + h + kMoldura + 4 - k, mx + 4 - k, y + h + kMoldura + 4 - k);
        }
    };
    marca(BarraDaNota::kMarcaDoExame, kAmbar);
    marca(BarraDaNota::kMarcaDaAprovacao, kVerdeDaAprovacao);

    DesenharAPonta(renderer, roupa, x, y, xNota);
    DesenharODourado(renderer, x, y, xNota);

    // 7.
    if (mCheia) DesenharOsRaios(renderer, x, y);
}

void DrawBarraDaNotaComponent::DesenharODourado(SDL_Renderer* renderer, const int x, const int y, const int xNota) const {
    // Na nota cheia a barra ja e dourada; e fora do rodape ela e o golpe do Ferreira.
    const float luz = Conforto::Clarao(mEstado.dourado);
    if (luz <= 0.0f || mCheia || mPosada) return;
    constexpr int kCamadas = 5;
    for (int k = kCamadas; k >= 1; --k) {
        const int lado = 3 + 7 * k;                     // para os lados
        const int sobra = kMoldura + 2 * k;             // para cima e para baixo da barra
        Caixa(renderer, x + xNota - lado, y - sobra, 2 * lado, mAltura + 2 * sobra, kRaio + sobra,
              [&](float) { SDL_Color c = kOuro; c.a = static_cast<Uint8>(255.0f * 0.27f * luz); return c; });
    }
    Cor(renderer, {255, 250, 215, 255}, luz);
    const SDL_Rect ponta{x + xNota - 3, y - 2, 5, mAltura + 4};
    SDL_RenderFillRect(renderer, &ponta);
}

void DrawBarraDaNotaComponent::DesenharOsRaios(SDL_Renderer* renderer, const int x, const int y) const {
    for (int r = 0; r < BarraDaNota::kRaios; ++r) {
        const auto pontos = BarraDaNota::Raio(r, mTempo, mLargura, mAltura);
        // O halo ambar por baixo, para o miolo branco aparecer em cima do dourado.
        for (const bool halo : {true, false}) {
            Cor(renderer, halo ? SDL_Color{190, 95, 0, 170} : SDL_Color{255, 255, 245, 255});
            const int grossura = halo ? 2 : 1;
            for (std::size_t i = 1; i < pontos.size(); ++i) {
                const auto& a = pontos[i - 1];
                const auto& b = pontos[i];
                if (a.x < 0.0f || b.x > static_cast<float>(mLargura)) continue;
                for (int d = -grossura; d <= grossura - (halo ? 0 : 1); ++d) {
                    SDL_RenderDrawLine(renderer, x + static_cast<int>(a.x) + d, y + static_cast<int>(a.y),
                                       x + static_cast<int>(b.x) + d, y + static_cast<int>(b.y));
                }
            }
        }
    }
}
