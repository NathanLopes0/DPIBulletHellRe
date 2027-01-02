//
// O desenho da barra da nota.
//

#pragma once

#include <array>

#include <SDL_pixels.h>
#include <SDL_render.h>

#include "DrawComponent.h"
#include "../../Interface/BarraDaNota.h"
#include "../../Interface/EnfeitesDaTela.h"

/// A barra da nota na faixa de baixo da batalha.
class DrawBarraDaNotaComponent : public DrawComponent {
public:
    DrawBarraDaNotaComponent(class Actor* owner, int largura, int altura, int drawOrder = 200);
    ~DrawBarraDaNotaComponent() override;

    void Update(float deltaTime) override;
    void Draw(SDL_Renderer* renderer) override;

    /// A barra parada em 'nota', sem animacao: o comeco da batalha.
    void Comecar(float nota);

    /// O cosmetico da barra (Cosmeticos::Barra): um desenho por cima do cheio e do vazio, outro na ponta, e a
    /// cor do contorno. O que se le nela fica: a cor da nota, as marcas, o rastro e o dourado do 100. Sem
    /// textura, a barra de sempre.
    struct Roupa {
        SDL_Texture* textura = nullptr;
        EnfeitesDaTela::Pecas pecas;
        float porSegundo = 0.0f;
        int alem = 0;                  ///< px da arte
        bool anda = false;
        std::array<SDL_Color, 2> metal{SDL_Color{96, 104, 136, 255}, SDL_Color{40, 44, 62, 255}};
    };
    /// A da metade esquerda e a da direita: em dupla, a de cada aluno.
    void Vestir(const Roupa& esquerda, const Roupa& direita) { mRoupas = {esquerda, direita}; }

    /// A nota deste quadro e a cor dela (Battle escolhe a cor da faixa). 'perigo' acende a moldura
    /// vermelha; 'cheia', a dourada, com os raios que atravessam a barra (BarraDaNota::Raio).
    void SetNota(float nota, SDL_Color cor, bool perigo, bool cheia);
    /// Um acerto de perto: a ponta do cheio acende em dourado, e se apaga sozinha.
    void Dourar() { BarraDaNota::Dourar(mEstado); }
    /// A cor do cheio agora (a da nota): a dos cacos, quando a barra se quebra (FaixaDaNota::Quebrar).
    [[nodiscard]] SDL_Color GetCor() const { return mCor; }

    /// A barra fora do rodape (o Lucas Ferreira a usa de golpe): 'largura' de comprimento, girada
    /// 'angulo' graus (horario, como o SDL) em volta do proprio centro, e espelhada - enche do outro
    /// fim. O dono continua no canto de cima da barra deitada. Girada, ela e desenhada numa textura
    /// que gira; sem textura de alvo no renderizador, sai deitada.
    void DefinirPose(int largura, float angulo, bool espelhada);
    /// O desenho de sempre, no tamanho do rodape.
    void TirarPose();
    /// A nota que a barra mostra agora (a que persegue a de verdade): e o que se ve - e o que machuca.
    [[nodiscard]] float Mostrada() const { return mEstado.mostrada; }

private:
    void Desenhar(SDL_Renderer* renderer, int x, int y) const;
    void DesenharCom(SDL_Renderer* renderer, const Roupa& roupa, int x, int y) const;
    /// O ladrilho 'peca' da roupa (0, o do cheio; 1, o do vazio), de 'de' ate 'ate', com um deles comecando em
    /// 'ancora'. Tudo em px a partir do comeco da barra.
    static void Ladrilhar(SDL_Renderer* renderer, const Roupa& roupa, int peca, int x, int y, int de, int ate, int ancora);
    void DesenharAPonta(SDL_Renderer* renderer, const Roupa& roupa, int x, int y, int xNota) const;
    /// A luz dourada do acerto de perto, em volta da ponta do cheio.
    void DesenharODourado(SDL_Renderer* renderer, int x, int y, int xNota) const;
    void DesenharOsRaios(SDL_Renderer* renderer, int x, int y) const;

    int mLargura;
    int mAltura;
    int mLarguraDoRodape;
    bool mPosada = false;
    float mAngulo = 0.0f;
    bool mEspelhada = false;
    SDL_Texture* mTextura = nullptr;
    int mLarguraDaTextura = 0;
    int mAlturaDaTextura = 0;
    BarraDaNota::Estado mEstado;
    float mNota = 0.0f;
    SDL_Color mCor{200, 150, 0, 255};
    bool mPerigo = false;
    bool mCheia = false;
    float mTempo = 0.0f;
    std::array<Roupa, 2> mRoupas{};
};
