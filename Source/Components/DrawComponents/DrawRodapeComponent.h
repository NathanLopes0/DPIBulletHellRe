//
// O rodape das telas: a faixa reservada dele e a imagem de cada botao, com o que ele faz.
//

#pragma once

#include <string>
#include <unordered_map>
#include <vector>

#include "DrawComponent.h"
#include "../../Interface/Rodape.h"
#include "../../Motor/Math.h"

/// Desenha o que cada botao faz, com a imagem dele: a tecla no computador, o botao do gabinete la,
/// e o botao do controle de quem joga com um (Painel::Jeito); se ele troca de aparelho, a imagem troca. Centrado no ator. Na faixa, ela ocupa a largura toda e Rodape::kAltura; sem, so os
/// botoes, para uma dica no meio da tela. As contas estao em Interface/Rodape.h.
class DrawRodapeComponent : public DrawComponent {
public:
    DrawRodapeComponent(class Actor* owner, class Font* font, int largura, bool naFaixa,
                        int letra = Rodape::kLetra, int drawOrder = 255);
    ~DrawRodapeComponent() override;

    /// O que mostrar. Nenhuma acao: so a faixa.
    void SetAcoes(std::vector<Painel::Acao> acoes);
    /// De quem e o rodape, na cor dele: "J1", e o fio da faixa nessa cor.
    void SetDono(const std::string& rotulo, SDL_Color cor);
    /// A cor do que cada botao faz (branco).
    void SetCorDoTexto(SDL_Color cor);

    void Draw(SDL_Renderer* renderer) override;

private:
    void Montar();
    void DesenharFaixa(SDL_Renderer* renderer) const;
    void DesenharFigura(SDL_Renderer* renderer, const Rodape::Pedaco& pedaco, float x, float y);
    void DesenharDirecoes(SDL_Renderer* renderer, const Painel::Figura& figura, int x, int y, int largura, int altura);
    void DesenharManche(SDL_Renderer* renderer, const Painel::Lados& lados, float x, float y, float lado) const;
    void DesenharFace(SDL_Renderer* renderer, const Painel::Figura& figura, float x, float y, float raio, int letra);
    void DesenharDirecional(SDL_Renderer* renderer, const Painel::Lados& lados, float x, float y, float lado) const;
    /// Uma tecla de computador, com a face mais clara que a beira de baixo. Devolve o meio da face.
    Vector2 DesenharTecla(SDL_Renderer* renderer, int x, int y, int largura, int altura) const;
    /// 'texto' centrado em (x, y).
    void Escrever(SDL_Renderer* renderer, const std::string& texto, int letra, SDL_Color cor, float x, float y);
    void SoltarTextos();

    class Font* mFont;
    Painel::Jeitos mJeitos;   ///< os da ultima montagem
    int mLargura;
    bool mNaFaixa;
    int mLetra;
    int mIdioma;   ///< o Idioma::Versao da ultima montagem
    std::vector<Painel::Acao> mAcoes;
    std::string mRotulo;
    SDL_Color mCorDoDono{255, 255, 255, 255};
    SDL_Color mCorDoTexto{255, 255, 255, 255};
    Rodape::Montagem mMontagem;

    /// As texturas dos textos, pela letra, pela cor e pelo texto; refeitas quando o rodape ou a tela muda.
    std::unordered_map<std::string, SDL_Texture*> mTextos;
    float mEscala = 0.0f;
};
