//
// Onde as festas do ano se desenham numa cena: as camadas, as folhas e o canto de baixo.
//

#pragma once

#include <string>
#include <vector>

#include <SDL_pixels.h>
#include <SDL_rect.h>
#include <SDL_render.h>

#include "../../Motor/Math.h"
#include "../../Regras/DatasDoAno.h"

class Actor;
class DrawFigurinhasComponent;
class DrawLinhasComponent;
class Font;
class Game;
class Scene;

/// O que um enfeite (EnfeiteDeFesta.h) recebe para se desenhar. Sao tres camadas, todas por baixo dos textos e
/// dos botoes da cena: o fundo (as luzes, o confete), as figuras (os desenhos de Assets/Festas) e a
/// frente (o que passa por cima delas). Os textos, como o da lousa, ficam acima das tres.
class Palco {
public:
    /// Em que tela: no menu cabe tudo; na atracao, o canto menor; na selecao de fases, a grade e os cartoes
    /// ocupam os cantos, e fica so o que cai, voa ou se pendura.
    enum class Tela { Menu, Atracao, Selecao };

    /// 'ordem': a do veu, embaixo das camadas; o palco usa as quatro seguintes tambem.
    Palco(Scene& cena, Font* fonte, Tela tela, int ordem, const DatasDoAno::Dia& hoje);

    /// As camadas vazias, para o quadro seguinte.
    void Limpar();

    /// Uma folha de Assets, com os quadros do JSON dela.
    struct Folha {
        SDL_Texture* textura = nullptr;
        std::vector<SDL_Rect> quadros;
    };
    /// "Festas/Ufv" abre Assets/Festas/Ufv.png e .json.
    [[nodiscard]] Folha Abrir(const std::string& nome) const;
    /// So a imagem, com os quadros ditos aqui: uma arte de outro lugar do jogo, que nao tem JSON.
    [[nodiscard]] Folha Abrir(const std::string& nome, std::vector<SDL_Rect> quadros) const;

    /// O quadro 'qual' da folha, com o meio do pe em 'pe', 'escala' vezes maior: inteira, para o pixel
    /// continuar quadrado.
    void Figura(const Folha& folha, int qual, const Vector2& pe, int escala, float luz = 1.0f, bool espelhada = false);

    /// Um texto parado, centrado em 'onde'; encolhe se passar de 'largura'.
    /// 'acima' e a camada dele, contada da primeira do palco.
    void Texto(const std::string& texto, const Vector2& onde, int tamanho, int largura, const SDL_Color& cor,
               int acima = 4);

    /// Um veu sobre a foto do corredor, no menu, para as festas de noite: fica ate a cena acabar. Nas outras
    /// telas a foto ja e escura. Com duas festas, vale o da primeira.
    void Anoitecer(const SDL_Color& cor);

    [[nodiscard]] DrawLinhasComponent& Fundo() const { return *mFundo; }
    [[nodiscard]] DrawLinhasComponent& Frente() const { return *mFrente; }
    [[nodiscard]] Tela Qual() const { return mTela; }
    [[nodiscard]] float Largura() const { return mLargura; }
    [[nodiscard]] float Altura() const { return mAltura; }
    [[nodiscard]] const DatasDoAno::Dia& Hoje() const { return mHoje; }

    // ---- O canto de baixo, a esquerda: cabe um desenho so ----

    /// Pede o canto; falso se ele nao existe nesta tela ou se outra festa, mais importante hoje, ja o tem.
    bool PedirOCanto();
    /// O meio do canto, no chao. O Turing, que poe uma fita no pe da tela, o muda de lugar.
    [[nodiscard]] const Vector2& Canto() const { return mCanto; }
    void MudarOCanto(const Vector2& onde) { mCanto = onde; }
    /// O tamanho do pixel dos desenhos dele.
    [[nodiscard]] int EscalaDoCanto() const { return mTela == Tela::Menu ? 4 : 3; }

    /// O chao onde anda quem anda: o pe da tela, ou o alto do rodape.
    [[nodiscard]] float Chao() const;

    /// A metade da largura do canto do menu: depois dela comeca a placa das opcoes.
    static constexpr float kMeiaLarguraDoCanto = 166.0f;

private:
    Scene& mCena;
    Game* mGame;
    Font* mFonte;
    Tela mTela;
    DatasDoAno::Dia mHoje;
    float mLargura;
    float mAltura;
    int mOrdem;
    bool mCantoLivre;
    Vector2 mCanto;

    DrawLinhasComponent* mVeu = nullptr;
    DrawLinhasComponent* mFundo = nullptr;
    DrawFigurinhasComponent* mFiguras = nullptr;
    DrawLinhasComponent* mFrente = nullptr;
};
