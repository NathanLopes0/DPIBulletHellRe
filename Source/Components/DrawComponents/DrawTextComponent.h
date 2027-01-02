//
// Created by nslop on 04/06/2024.
//

#pragma once

#include "DrawComponent.h"
#include <string>
#include <SDL_pixels.h>
#include "../../Motor/Math.h"

/// A cor 'c' como o DrawTextComponent a pede (SetColor): cada canal de 0 a 1.
[[nodiscard]] inline Vector3 ParaVector3(const SDL_Color& c) {
    return Vector3(static_cast<float>(c.r) / 255.0f, static_cast<float>(c.g) / 255.0f, static_cast<float>(c.b) / 255.0f);
}

class DrawTextComponent : public DrawComponent {

public:

    DrawTextComponent(class Actor* owner, const std::string &text, class Font* font,
                        int width, int height, int fontSize = 24, int drawOrder = 100);
    ~DrawTextComponent();

    void SetText(const std::string &text);

    /// Desenhar no tamanho natural da textura, em vez de esticar na caixa. O desenho sempre esticou
    /// o texto para preencher a largura e a altura declaradas.
    void SetAjustarAoTexto(const bool ajustar) { mAjustarAoTexto = ajustar; }

    /// Encostar o texto no lado esquerdo da caixa, em vez de centra-lo nela: as colunas de uma tabela
    /// comecam todas no mesmo x.
    void SetAEsquerda(const bool aEsquerda) { mAEsquerda = aEsquerda; }

    /// Em que largura o texto quebra linha.
    void SetLarguraDeQuebra(unsigned largura);

    /// A caixa em que o texto cabe: maior que ele, o texto fica no tamanho natural; menor, encolhe.
    void SetTamanho(const int largura, const int altura) { mWidth = largura; mHeight = altura; }

    /// A cor do texto.
    void SetColor(const Vector3& cor);

    /// A largura do texto de agora no tamanho natural, em pixels do jogo: para uma caixa em volta dele.
    [[nodiscard]] float LarguraNatural() const;

    /// A largura e a altura com que o texto aparece, em pixels do jogo.
    [[nodiscard]] Vector2 Ocupa() const;

    void Draw(SDL_Renderer* renderer) override;

protected:
    void Redesenhar();

    SDL_Texture* mTextSurface;
    class Font* mFont;

    int mSize;
    int mWidth;
    int mHeight;

    bool mAjustarAoTexto = false;
    bool mAEsquerda = false;

    unsigned mLarguraDeQuebra = 500;

    Vector3 mCor = Color::White;

    /// Os pixels da tela por pixel do jogo com que a textura foi desenhada (EscalaDaTela). Quando a
    /// tela muda (janela, tela cheia), o texto e redesenhado no tamanho novo.
    float mEscala = 1.0f;

    /// O Idioma::Versao com que a textura foi desenhada.
    int mIdioma;

    /// O texto em exibicao: e com ele que SetText sabe que nada mudou, e que a
    /// cor e a quebra redesenham sem que quem chama precise repeti-lo.
    std::string mTexto;
};
