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
#include "../../Interface/Idioma.h"
#include "../../Motor/EscalaDaTela.h"
#include "../../Motor/Font.h"
#include "../../Motor/Game.h"
#include "../../Scenes/Scene.h"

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
    /// O controle: o plastico escuro do botao, a beira dele e o que esta impresso em branco.
    constexpr SDL_Color kPlastico{46, 52, 74, 255};
    constexpr SDL_Color kBeiraDoPlastico{112, 124, 160, 255};
    constexpr SDL_Color kImpresso{240, 244, 255, 255};
    constexpr SDL_Color kBracoApagado{92, 102, 136, 255};

    /// A cor do que esta impresso no botao do controle: os simbolos da PlayStation e as letras do Xbox tem
    /// cada um a sua.
    SDL_Color CorDoImpresso(const char icone, const Painel::Jeito controle) {
        const bool xbox = controle == Painel::Jeito::Xbox360 || controle == Painel::Jeito::Xbox;
        switch (icone) {
            case 'x': return {134, 170, 255, 255};
            case 'o': return {255, 106, 106, 255};
            case 'q': return {244, 146, 220, 255};
            case 't': return {82, 220, 170, 255};
            case 'A': return xbox ? SDL_Color{124, 222, 90, 255} : kImpresso;
            case 'B': return xbox ? SDL_Color{255, 106, 96, 255} : kImpresso;
            case 'X': return xbox ? SDL_Color{102, 176, 255, 255} : kImpresso;
            case 'Y': return xbox ? SDL_Color{255, 212, 72, 255} : kImpresso;
            default:  return kImpresso;
        }
    }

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

DrawRodapeComponent::DrawRodapeComponent(Actor* owner, Font* font, const int largura,
                                         const bool naFaixa, const int letra, const int drawOrder)
    : DrawComponent(owner, drawOrder), mFont(font), mJeitos(owner->GetScene()->GetGame()->JeitosDosBotoes()), mLargura(largura), mNaFaixa(naFaixa), mLetra(letra), mIdioma(Idioma::Versao()) {}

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
    mMontagem = Rodape::Montar(mAcoes, mJeitos, mAcoes.empty() ? std::string() : mRotulo, mLetra,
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

void DrawRodapeComponent::DesenharFace(SDL_Renderer* renderer, const Painel::Figura& figura, const float x, const float y,
                                       const float raio, const int letra) {
    Elipse(renderer, x, y, raio, raio, Pixels::kMarinho);
    Elipse(renderer, x, y, raio - 1.0f, raio - 1.0f, kBeiraDoPlastico);
    Elipse(renderer, x, y, raio - 3.0f, raio - 3.0f, kPlastico);

    const SDL_Color cor = CorDoImpresso(figura.icone, figura.controle);
    Pincel::Cor(renderer, cor);
    const int cx = static_cast<int>(std::lround(x)), cy = static_cast<int>(std::lround(y));
    // Metade do lado do simbolo, em pixels de kPixel.
    const int m = std::max(2, static_cast<int>(std::lround(raio * 0.5f / kPixel)));
    const auto bloco = [&](const int px, const int py, const int w, const int h) {
        Pixels::Retangulo(renderer, cx + px * kPixel, cy + py * kPixel, w * kPixel, h * kPixel);
    };
    switch (figura.icone) {
        case 'x':
            for (int k = -m; k < m; ++k) {
                bloco(std::min(k, m - 2), k, 2, 1);
                bloco(std::max(-k - 2, -m), k, 2, 1);
            }
            break;
        case 'o':
            Elipse(renderer, x, y, raio * 0.6f, raio * 0.6f, cor);
            Elipse(renderer, x, y, raio * 0.6f - 2.5f, raio * 0.6f - 2.5f, kPlastico);
            break;
        case 'q':
            bloco(-m, -m, 2 * m, 1);
            bloco(-m, m - 1, 2 * m, 1);
            bloco(-m, -m, 1, 2 * m);
            bloco(m - 1, -m, 1, 2 * m);
            break;
        case 't': {
            // Da ponta para a base, um degrau a cada duas linhas.
            const int linhas = 2 * m - 1;
            for (int k = 0; k < linhas; ++k) {
                const int meia = 1 + k * m / linhas;
                bloco(-meia, k - m, 1, 1);
                bloco(meia - 1, k - m, 1, 1);
            }
            bloco(-m - 1, m - 1, 2 * m + 2, 1);
            break;
        }
        case '=':
            for (int k = -1; k <= 1; ++k) bloco(-m, 2 * k, 2 * m, 1);
            break;
        case '#': {
            // Duas janelas, uma na frente da outra.
            const auto janela = [&](const int px, const int py) {
                Pincel::Cor(renderer, cor);
                bloco(px, py, m + 2, m + 1);
                Pincel::Cor(renderer, kPlastico);
                bloco(px + 1, py + 1, m, m - 1);
            };
            janela(-m, -m + 1);
            janela(-m + 2, -m + 3);
            break;
        }
        case '+':
            bloco(-1, -m, 2, 2 * m);
            bloco(-m, -1, 2 * m, 2);
            break;
        case '-':
            bloco(-m, -1, 2 * m, 2);
            break;
        default:
            Escrever(renderer, std::string(1, figura.icone), letra, cor, x, y);
            break;
    }
}

void DrawRodapeComponent::DesenharDirecional(SDL_Renderer* renderer, const Painel::Lados& lados, const float x, const float y,
                                             const float lado) const {
    // A cruz em tres tercos: cada braco que vale fica aceso, com a seta.
    const int px = static_cast<int>(std::lround(x)), py = static_cast<int>(std::lround(y));
    const int terco = static_cast<int>(std::lround(lado / 3.0f / kPixel)) * kPixel;
    const int inteiro = 3 * terco;
    const auto cruz = [&](const int folga, const SDL_Color cor) {
        Pincel::Cor(renderer, cor);
        Pixels::Retangulo(renderer, px + terco - folga, py - folga, terco + 2 * folga, inteiro + 2 * folga);
        Pixels::Retangulo(renderer, px - folga, py + terco - folga, inteiro + 2 * folga, terco + 2 * folga);
    };
    cruz(kPixel, Pixels::kMarinho);
    cruz(0, kBeiraDoPlastico);
    cruz(-kPixel, kPlastico);
    const int passos = terco >= 10 ? 3 : 2;
    const auto braco = [&](const bool vale, const int dx, const int dy) {
        const float cx = static_cast<float>(px) + static_cast<float>(inteiro) / 2.0f + static_cast<float>(dx * (terco - 1));
        const float cy = static_cast<float>(py) + static_cast<float>(inteiro) / 2.0f + static_cast<float>(dy * (terco - 1));
        Seta(renderer, cx, cy, dx, dy, passos, vale ? kSeta : kBracoApagado);
    };
    braco(lados.cima, 0, -1);
    braco(lados.baixo, 0, 1);
    braco(lados.esquerda, -1, 0);
    braco(lados.direita, 1, 0);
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
        case Forma::Face:
            DesenharFace(renderer, pedaco.figura, cx, y, raio, letra);
            break;
        case Forma::Direcional:
            DesenharDirecional(renderer, pedaco.figura.lados, static_cast<float>(px), static_cast<float>(py), t.altura);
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

    // Alguem ligou um controle, ou voltou para o teclado: as imagens trocam na hora.
    // O idioma trocado nas opcoes tambem muda a largura de cada texto.
    if (const Painel::Jeitos agora = mOwner->GetScene()->GetGame()->JeitosDosBotoes();
        agora != mJeitos || mIdioma != Idioma::Versao()) {
        mJeitos = agora;
        mIdioma = Idioma::Versao();
        Montar();
    }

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
