//
// O rodape das telas: a faixa reservada dele e a imagem de cada botao, com o que ele faz.
//

#include "DrawRodapeComponent.h"

#include <algorithm>
#include <cmath>
#include <utility>

#include "Pincel.h"
#include "Pixels.h"
#include "../../Actors/Actor.h"
#include "../../Motor/EscalaDaTela.h"
#include "../../Motor/Font.h"

namespace {
    using Forma = Painel::Figura::Forma;

    /// O pixel dos botoes: metade do dos menus (Pixels.h), que num botao de 30 px ficaria grosso.
    constexpr int kPixel = 2;

    constexpr SDL_Color kFundo{9, 13, 30, 232};
    constexpr SDL_Color kFio{78, 100, 156, 255};
    constexpr SDL_Color kTinta{20, 26, 52, 255};
    /// A tecla: a face, o brilho de cima e a beira de baixo.
    constexpr SDL_Color kFace{232, 236, 246, 255};
    constexpr SDL_Color kBrilho{255, 255, 255, 255};
    constexpr SDL_Color kBeira{146, 156, 186, 255};
    /// O botao do gabinete: o dourado dos menus, com a beira escura.
    constexpr SDL_Color kDisco{255, 214, 90, 255};
    constexpr SDL_Color kBrilhoDoDisco{255, 238, 168, 255};
    constexpr SDL_Color kBeiraDoDisco{176, 118, 24, 255};
    /// O START e o SELECT.
    constexpr SDL_Color kCapsula{74, 86, 124, 255};
    constexpr SDL_Color kBeiraDaCapsula{44, 52, 82, 255};
    /// O manche: a bola vermelha do tutorial (Generico.cpp), a haste e a base.
    constexpr SDL_Color kBola{230, 70, 70, 255};
    constexpr SDL_Color kBrilhoDaBola{255, 160, 150, 255};
    constexpr SDL_Color kHaste{206, 212, 230, 255};
    constexpr SDL_Color kSeta{255, 214, 90, 255};

    /// Uma caixa de canto cortado, em pixels de kPixel.
    void Caixa(SDL_Renderer* r, const int x, const int y, const int w, const int h, const int degraus, const SDL_Color cor) {
        Pincel::Cor(r, cor);
        for (int k = 0; k < degraus; ++k) {
            const int recuo = (degraus - k) * kPixel;
            Pixels::Retangulo(r, x + recuo, y + k * kPixel, w - 2 * recuo, kPixel);
            Pixels::Retangulo(r, x + recuo, y + h - (k + 1) * kPixel, w - 2 * recuo, kPixel);
        }
        Pixels::Retangulo(r, x, y + degraus * kPixel, w, h - 2 * degraus * kPixel);
    }

    /// Uma elipse cheia em (cx, cy), em linhas de kPixel.
    void Elipse(SDL_Renderer* r, const float cx, const float cy, const float rx, const float ry, const SDL_Color cor) {
        Pincel::Cor(r, cor);
        const int linhas = std::max(1, static_cast<int>(std::lround(ry)));
        for (int k = 0; k < linhas; ++k) {
            const float dy = static_cast<float>(k * kPixel) - ry + 1.0f;
            const float u = dy / ry;
            const float meia = std::round(rx * std::sqrt(std::max(0.0f, 1.0f - u * u)) / kPixel) * kPixel;
            Pixels::Retangulo(r, static_cast<int>(std::lround(cx - meia)), static_cast<int>(std::lround(cy + dy - 1.0f)),
                              static_cast<int>(2.0f * meia), kPixel);
        }
    }

    /// Uma seta cheia em (cx, cy) apontando para (dx, dy), com 'passos' linhas de kPixel.
    void Seta(SDL_Renderer* r, const float cx, const float cy, const int dx, const int dy, const int passos, const SDL_Color cor) {
        Pincel::Cor(r, cor);
        for (int k = 0; k < passos; ++k) {
            // Da ponta para a base: cada linha um pixel mais larga de cada lado.
            const int meia = (k + 1) * kPixel;
            const int recuo = k * kPixel - passos * kPixel / 2;
            const int x = static_cast<int>(std::lround(cx)), y = static_cast<int>(std::lround(cy));
            if (dx == 0) Pixels::Retangulo(r, x - meia, dy < 0 ? y + recuo : y - recuo - kPixel, 2 * meia, kPixel);
            else Pixels::Retangulo(r, dx < 0 ? x + recuo : x - recuo - kPixel, y - meia, kPixel, 2 * meia);
        }
    }
}

DrawRodapeComponent::DrawRodapeComponent(Actor* owner, Font* font, const Painel::Jeito jeito, const int largura,
                                         const bool naFaixa, const int letra, const int drawOrder)
    : DrawComponent(owner, drawOrder), mFont(font), mJeito(jeito), mLargura(largura), mNaFaixa(naFaixa), mLetra(letra) {}

DrawRodapeComponent::~DrawRodapeComponent() { SoltarTextos(); }

void DrawRodapeComponent::SetAcoes(std::vector<Painel::Acao> acoes) {
    mAcoes = std::move(acoes);
    Montar();
}

void DrawRodapeComponent::SetDono(const std::string& rotulo, const SDL_Color cor) {
    mRotulo = rotulo;
    mCorDoDono = cor;
    Montar();
}

void DrawRodapeComponent::SetCorDoTexto(const SDL_Color cor) { mCorDoTexto = cor; }

void DrawRodapeComponent::Montar() {
    SoltarTextos();
    const int folga = mNaFaixa ? 2 * Rodape::kFolga : 0;
    mMontagem = Rodape::Montar(mAcoes, mJeito, mAcoes.empty() ? std::string() : mRotulo, mLetra,
                               static_cast<float>(mLargura - folga), [this](const std::string& texto, const int letra) {
                                   return static_cast<float>(mFont->LarguraDe(texto, letra));
                               });
}

void DrawRodapeComponent::SoltarTextos() {
    for (const auto& [chave, textura] : mTextos) SDL_DestroyTexture(textura);
    mTextos.clear();
}

void DrawRodapeComponent::Escrever(SDL_Renderer* renderer, const std::string& texto, const int letra, const SDL_Color cor,
                                   const float x, const float y) {
    if (texto.empty()) return;
    const std::string chave = std::to_string(letra) + '/' + std::to_string(cor.r) + ',' + std::to_string(cor.g) + ',' +
                              std::to_string(cor.b) + '/' + texto;
    auto it = mTextos.find(chave);
    if (it == mTextos.end()) {
        const Vector3 c(static_cast<float>(cor.r) / 255.0f, static_cast<float>(cor.g) / 255.0f, static_cast<float>(cor.b) / 255.0f);
        it = mTextos.emplace(chave, mFont->RenderText(renderer, texto, c, letra, 2000, mEscala)).first;
    }
    int w = 0, h = 0;
    if (!it->second || SDL_QueryTexture(it->second, nullptr, nullptr, &w, &h) != 0) return;
    const float largura = static_cast<float>(w) / mEscala, altura = static_cast<float>(h) / mEscala;
    // O canto num pixel inteiro da tela, como no DrawTextComponent.
    const auto noPixel = [this](const float v) { return std::round(v * mEscala) / mEscala; };
    const SDL_FRect onde{noPixel(x - largura / 2.0f), noPixel(y - altura / 2.0f), largura, altura};
    SDL_RenderCopyF(renderer, it->second, nullptr, &onde);
}

void DrawRodapeComponent::DesenharFaixa(SDL_Renderer* renderer) const {
    const Vector2 meio = mOwner->GetPosition();
    const int x = static_cast<int>(std::lround(meio.x)) - mLargura / 2;
    const int y = static_cast<int>(std::lround(meio.y)) - Rodape::kAltura / 2;
    Pincel::Cor(renderer, kFundo);
    Pixels::Retangulo(renderer, x, y, mLargura, Rodape::kAltura);
    Pincel::Cor(renderer, mRotulo.empty() ? kFio : mCorDoDono);
    Pixels::Retangulo(renderer, x, y, mLargura, kPixel);
}

Vector2 DrawRodapeComponent::DesenharTecla(SDL_Renderer* renderer, const int x, const int y, const int largura, const int altura) const {
    // O contorno, a beira de baixo e a face por cima dela, com um fio de brilho.
    const int beira = altura >= 24 ? 2 * kPixel : kPixel;
    Caixa(renderer, x, y, largura, altura, 1, Pixels::kMarinho);
    Pincel::Cor(renderer, kBeira);
    Pixels::Retangulo(renderer, x + kPixel, y + kPixel, largura - 2 * kPixel, altura - 2 * kPixel);
    const int daFace = altura - 2 * kPixel - beira;
    Pincel::Cor(renderer, kFace);
    Pixels::Retangulo(renderer, x + kPixel, y + kPixel, largura - 2 * kPixel, daFace);
    Pincel::Cor(renderer, kBrilho);
    Pixels::Retangulo(renderer, x + kPixel, y + kPixel, largura - 2 * kPixel, kPixel);
    return Vector2(static_cast<float>(x) + static_cast<float>(largura) / 2.0f,
                   static_cast<float>(y + kPixel) + static_cast<float>(daFace) / 2.0f);
}

void DrawRodapeComponent::DesenharDirecoes(SDL_Renderer* renderer, const Painel::Figura& figura, const int x, const int y,
                                           const int largura, const int altura) {
    const Painel::Lados& l = figura.lados;
    const int lado = static_cast<int>(Rodape::LadoDaTeclinha(mMontagem.letra));
    const bool deitado = l.esquerda || l.direita;
    // Um lado so: a tecla inteira.
    const bool uma = altura > lado && largura < 2 * lado && !(l.cima && l.baixo);
    const int tamanho = uma ? largura : lado;
    const int meio = x + (largura - tamanho) / 2;
    const int embaixo = y + altura - tamanho;
    const auto tecla = [&](const bool vale, const int tx, const int ty, const int dx, const int dy, const std::size_t letra) {
        if (!vale) return;
        const Vector2 c = DesenharTecla(renderer, tx, ty, tamanho, tamanho);
        if (letra < figura.texto.size()) {
            Escrever(renderer, figura.texto.substr(letra, 1), Rodape::LetraDaFigura(figura, mMontagem.letra), kTinta, c.x, c.y);
        } else {
            Seta(renderer, c.x, c.y, dx, dy, uma ? 5 : tamanho >= 16 ? 3 : 2, kTinta);
        }
    };
    tecla(l.cima, meio, y, 0, -1, 0);
    tecla(l.baixo, meio, embaixo, 0, 1, 1);
    tecla(l.esquerda && deitado, x, embaixo, -1, 0, 2);
    tecla(l.direita && deitado, x + largura - tamanho, embaixo, 1, 0, 3);
}

void DrawRodapeComponent::DesenharManche(SDL_Renderer* renderer, const Painel::Lados& lados, const float x, const float y,
                                         const float lado) const {
    const float u = lado / 40.0f;   // o manche foi desenhado com 40 px
    const float cx = x + lado / 2.0f;
    // A base, a haste e a bola.
    Elipse(renderer, cx, y + 29.0f * u, 11.0f * u, 5.0f * u, Pixels::kMarinho);
    Elipse(renderer, cx, y + 28.0f * u, 9.0f * u, 3.0f * u, kCapsula);
    Pincel::Cor(renderer, kHaste);
    Pixels::Retangulo(renderer, static_cast<int>(std::lround(cx - 2.0f * u)), static_cast<int>(std::lround(y + 17.0f * u)),
                      std::max(2, static_cast<int>(std::lround(4.0f * u))), static_cast<int>(std::lround(11.0f * u)));
    Elipse(renderer, cx, y + 14.0f * u, 8.0f * u, 8.0f * u, Pixels::kMarinho);
    Elipse(renderer, cx, y + 14.0f * u, 6.0f * u, 6.0f * u, kBola);
    Pincel::Cor(renderer, kBrilhoDaBola);
    Pixels::Retangulo(renderer, static_cast<int>(std::lround(cx - 4.0f * u)), static_cast<int>(std::lround(y + 10.0f * u)), kPixel,
                      kPixel);
    // Uma seta em cada lado que vale.
    const int passos = u >= 0.8f ? 3 : 2;
    const float meio = y + 19.0f * u;
    if (lados.cima) Seta(renderer, cx, y + 2.0f * u, 0, -1, passos, kSeta);
    if (lados.baixo) Seta(renderer, cx, y + 38.0f * u, 0, 1, passos, kSeta);
    if (lados.esquerda) Seta(renderer, x + 4.0f * u, meio, -1, 0, passos, kSeta);
    if (lados.direita) Seta(renderer, x + 36.0f * u, meio, 1, 0, passos, kSeta);
}

void DrawRodapeComponent::DesenharFigura(SDL_Renderer* renderer, const Rodape::Pedaco& pedaco, const float x, const float y) {
    const Rodape::Tamanho t = Rodape::DaFigura(pedaco.figura, mMontagem.letra, [&](const std::string&, int) { return 0.0f; });
    const int px = static_cast<int>(std::lround(x)), w = static_cast<int>(std::lround(pedaco.largura));
    const int h = static_cast<int>(std::lround(t.altura));
    const int py = static_cast<int>(std::lround(y - t.altura / 2.0f));
    const int letra = Rodape::LetraDaFigura(pedaco.figura, mMontagem.letra);
    const float cx = static_cast<float>(px) + static_cast<float>(w) / 2.0f, raio = static_cast<float>(h) / 2.0f;

    switch (pedaco.figura.forma) {
        case Forma::Tecla: {
            const Vector2 c = DesenharTecla(renderer, px, py, w, h);
            Escrever(renderer, pedaco.figura.texto, letra, kTinta, c.x, c.y);
            break;
        }
        case Forma::Direcoes:
            DesenharDirecoes(renderer, pedaco.figura, px, py, w, h);
            break;
        case Forma::Disco:
            Elipse(renderer, cx, y, raio, raio, Pixels::kMarinho);
            Elipse(renderer, cx, y + 1.0f, raio - 2.0f, raio - 3.0f, kBeiraDoDisco);
            Elipse(renderer, cx, y - 1.0f, raio - 2.0f, raio - 3.0f, kBrilhoDoDisco);
            Elipse(renderer, cx, y, raio - 2.0f, raio - 4.0f, kDisco);
            Escrever(renderer, pedaco.figura.texto, letra, kTinta, cx, y);
            break;
        case Forma::Capsula:
            Caixa(renderer, px, py, w, h, 3, Pixels::kMarinho);
            Caixa(renderer, px + kPixel, py + kPixel, w - 2 * kPixel, h - 2 * kPixel, 3, kBeiraDaCapsula);
            Caixa(renderer, px + kPixel, py + kPixel, w - 2 * kPixel, h - 3 * kPixel, 3, kCapsula);
            Escrever(renderer, pedaco.figura.texto, letra, kBrilho, cx, y - 1.0f);
            break;
        case Forma::Manche:
            DesenharManche(renderer, pedaco.figura.lados, static_cast<float>(px), static_cast<float>(py), t.altura);
            break;
    }
}

void DrawRodapeComponent::Draw(SDL_Renderer* renderer) {
    if (!IsVisible()) return;

    // A tela mudou de tamanho: os textos sao desenhados de novo, nitidos no tamanho novo.
    const float escala = EscalaDaTela(renderer);
    if (std::fabs(escala - mEscala) > 0.001f) {
        mEscala = escala;
        SoltarTextos();
    }

    const Pincel::Misturando misturando(renderer);
    if (mNaFaixa) DesenharFaixa(renderer);
    const Vector2 meio = mOwner->GetPosition();
    for (const Rodape::Pedaco& p : mMontagem.pedacos) {
        const float x = meio.x + p.x;
        if (p.eFigura) DesenharFigura(renderer, p, x, meio.y);
        else Escrever(renderer, p.texto, mMontagem.letra, p.eRotulo ? mCorDoDono : mCorDoTexto, x + p.largura / 2.0f, meio.y);
    }
}
