//
// Created by nslop on 16/04/2024.
//

#pragma once

#include "DrawComponent.h"
#include "../../Regras/Natal.h"
#include <optional>
#include <string>

class DrawSpriteComponent : public DrawComponent {

public:
    DrawSpriteComponent(Actor* owner, const std::string &texturePath, int width, int height, int drawOrder = 100);
    DrawSpriteComponent(Actor* owner, const std::string &texturePath, int drawOrder = 100);

    void Draw(SDL_Renderer* renderer) override;
    [[nodiscard]] int GetSpriteWidth() const { return mWidth; }
    [[nodiscard]] int GetSpriteHeight() const { return mHeight; }

    void SetColor(Uint8 red, Uint8 green, Uint8 blue);

    /// Uma escala so deste desenho, multiplicada pela do ator: uma arte feita no dobro do tamanho
    /// desenha em 0.5, e o resto do ator (o texto) nao muda.
    void SetEscalaPropria(const float escala) { mEscalaPropria = escala; }

    /// O chapeu de uma data do ano neste desenho, no lugar 'gorro' (em pixels da imagem): o do D do titulo
    /// (TituloDeCena). As folhas de professor ganham o delas sozinhas (PrepararGorro).
    void DefinirGorro(const Natal::Gorro& gorro, const Natal::Chapeu& chapeu);
    /// O mesmo com outra coisa na cabeca: 'arte' (em Assets), com as medidas do gorro (Natal::kAbaDe e
    /// kAbaAte). E o chapeu dos cosmeticos do aluno.
    void DefinirGorro(const Natal::Gorro& gorro, const std::string& arte);
    /// Tira o de DefinirGorro.
    void TirarGorro() { mGorroDefinido.reset(); }
    /// Quanto do gorro se ve, de 0 a 1, sobre a transparencia do desenho.
    void DefinirLuzDoGorro(const float luz) { mLuzDoGorro = luz; }

protected:
    /// Uma folha nova: com o jogo em festa e a folha de um professor (Natal::FolhaDeProfessor), o lugar
    /// do chapeu da data sai do desenho de cada quadro (NatalArquivo::DoProfessor).
    void PrepararGorro(const std::string& caminho);

    /// O gorro por cima do desenho que acabou de sair: o quadro 'quadro' da folha, desenhado em
    /// 'destino', girado 'angulo' graus em volta do meio e talvez espelhado. Sem gorro, nada.
    void DesenharGorro(SDL_Renderer* renderer, const SDL_Rect& quadro, const SDL_FRect& destino, double angulo,
                       bool espelhado);

    // Aplica o color mod deste componente na textura, imediatamente antes de desenhar.
    void ApplyColorMod() const;

    SDL_Texture* mSpriteSheetSurface;

    int mWidth;
    int mHeight;

    Uint8 mColorR = 255;
    Uint8 mColorG = 255;
    Uint8 mColorB = 255;

    float mEscalaPropria = 1.0f;

    // ---- O gorro de Natal, e os chapeus das outras datas ----
    std::string mFolhaDoGorro;                     ///< a folha do professor; vazia, sem gorro sozinho
    std::optional<Natal::Gorro> mGorroDefinido;    ///< o de DefinirGorro, que vale em qualquer quadro
    /// O gorro do ultimo quadro desenhado, para nao perguntar a cada quadro.
    SDL_Rect mQuadroDoGorro{-1, -1, 0, 0};
    std::optional<Natal::Gorro> mGorroDoQuadro;
    std::string mArteDoGorro = Natal::kFolhaDoGorro;
    Natal::Chapeu mMedidasDoGorro;   ///< as da arte; o caminho dela e mArteDoGorro
    float mLuzDoGorro = 1.0f;
    SDL_Texture* mTexturaDoGorro = nullptr;
    void VestirGorro(const std::string& arte, const Natal::Chapeu& medidas);
};
