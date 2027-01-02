//
// Created by nslop on 27/08/2024.
//

#pragma once

#include "DrawSpriteComponent.h"
#include "../../Motor/Math.h"
#include <optional>
#include <unordered_map>

class DrawAnimatedComponent : public DrawSpriteComponent {

public:
    DrawAnimatedComponent(Actor* owner, const std::string& spriteSheetPath, const std::string& spriteSheetData, int drawOrder = 100);
    ~DrawAnimatedComponent() override;

    void Draw(SDL_Renderer* renderer) override;
    void Update(float deltaTime) override;

    // Change the FPS of the animation.
    void SetAnimFPS(float fps) { mAnimFPS = fps; }

    // Set the current active animation.
    void SetAnimation(const std::string& name);

    /// Nome da animacao em curso. Existe para que Projectile::Reset possa devolver a animacao que a
    /// fabrica escolheu.
    [[nodiscard]] const std::string& GetAnimation() const { return mAnimName; }

    // Use to pause/unpause the animation.
    void SetIsPaused(bool pause) { mIsPaused = pause; }

    void AddAnimation(const std::string& name, const std::vector<int>& images);
    /// Se a folha tem uma animacao com esse nome (AddAnimation).
    [[nodiscard]] bool TemAnimacao(const std::string& name) const { return mAnimations.count(name) > 0; }
    /// Quantos quadros ela tem; 0 se a folha nao a tem.
    [[nodiscard]] int QuadrosDe(const std::string& name) const {
        const auto it = mAnimations.find(name);
        return it == mAnimations.end() ? 0 : static_cast<int>(it->second.size());
    }

    /// Troca a folha de sprites desta componente.
    void LoadSpriteSheet(const std::string& texturePath, const std::string& dataPath);

    /// E o padrao de todo projetil que o tiro do aluno destroi (Destrutivel.h); quem liga e
    /// BossProjectile::OnUpdate.
    /// 'destacado': um anel solto do desenho, com um vao escuro no meio, que se reconhece pela forma e nao
    /// pela cor (o modo daltonismo).
    void DefinirContorno(bool ligado, SDL_Color cor, bool destacado = false);

    /// Um brilho na cor 'cor', por fora do contorno, ate 'alcance' pixels de tela alem do desenho:
    /// na dupla, o do projetil que vai num aluno (Battle::MarcarOCaminhoDosAlunos).
    void DefinirBrilho(bool ligado, SDL_Color cor = SDL_Color{0, 0, 0, 0}, int alcance = 0);

    /// Quanto deste desenho se ve, de 0 a 1. Abaixo de 1 ele e um fantasma: no lugar do contorno e do brilho de
    /// sempre, leva um contorno fino na cor 'contorno'. E o tiro falso da alucinacao, no semestre
    /// (PoderesDoAluno/Alucinacao.cpp).
    void DefinirFantasma(const float opacidade, const SDL_Color contorno) {
        mOpacidade = opacidade;
        mContornoDoFantasma = contorno;
    }
    void TirarFantasma() { mOpacidade = 1.0f; }

    /// O corpo deste desenho em volta do ator, que nao sai do lugar (Balanco.h): inclinado 'inclinacao'
    /// graus para a direita, 'recuo' px para os pes e 'respiro' px mais alto, com os pes no chao.
    void DefinirBalanco(float inclinacao, float recuo, float respiro);

    /// O rastro do modo deus (Poder::Tipo::ModoDeus): a cada kEntreEcos uma copia do desenho fica para
    /// tras, tingida da cor seguinte do arco-iris (Hud::ArcoIris), e some em kVidaDoEco. Desligado, as
    /// copias que ja estao no campo terminam de sumir.
    void DefinirRastro(bool ligado);

    /// Um rastro mais calmo, de uma cor so (o do Elixir do Lucas, Player::Reforcar): a copia fica
    /// para tras a cada kPassoDoRastro pixels que o desenho anda - parado, ele nao deixa nada -, com
    /// no maximo a luz 'cor.a' e sem o brilho dobrado do comeco. Com o do modo deus ligado junto, o
    /// arco-iris passa na frente; quando ele desliga, este volta.
    void DefinirRastroDeCor(bool ligado, SDL_Color cor);

protected:
    /// O quadro da folha e o retangulo na tela do desenho de agora; false sem desenho.
    bool QuadroAtual(SDL_Rect& quadro, SDL_Rect& destino) const;
    /// A silhueta da folha (Game::LoadSilhueta), carregada so na primeira vez que alguem a usa.
    SDL_Texture* Silhueta();

private:
    /// Os graus do desenho, no sentido do SDL (horario): o giro do ator mais a inclinacao do corpo.
    [[nodiscard]] double Angulo() const;

    float mInclinacao = 0.0f;
    float mRecuo = 0.0f;
    float mRespiro = 0.0f;
    float mOpacidade = 1.0f;
    SDL_Color mContornoDoFantasma{0, 0, 0, 0};

    void DesenharEcos(SDL_Renderer* renderer);

    /// Cada copia guarda a cor e a luz com que nasceu: a do arco-iris, feita da folha, ou a do rastro
    /// de cor, feita da silhueta (a cor inteira, e nao as do desenho tingidas).
    struct Eco {
        SDL_Rect quadro;
        SDL_Rect destino;
        double angulo = 0.0;
        float idade = 0.0f;
        SDL_Color cor{255, 255, 255, 230};
        bool deCor = false;
    };
    static constexpr float kEntreEcos = 0.035f;
    static constexpr float kVidaDoEco = 0.32f;
    static constexpr Uint8 kLuzDoEco = 230;
    static constexpr float kPassoDoRastro = 12.0f;
    std::vector<Eco> mEcos;
    bool mRastro = false;
    float mProximoEco = 0.0f;
    float mMatiz = 0.0f;
    /// O rastro de cor: a cor (sem ela, desligado) e onde a ultima copia dele ficou.
    std::optional<SDL_Color> mCorDoRastro;
    std::optional<Vector2> mOndeFicouOEco;

    /// A silhueta da folha deslocada 'distancia' pixels nas oito direcoes, na cor 'cor': e do que o
    /// contorno e o brilho sao feitos.
    void DesenharSilhueta(SDL_Renderer* renderer, const SDL_Rect& quadro, const SDL_FRect& destino,
                          double angulo, SDL_RendererFlip flip, int distancia, SDL_Color cor);
    /// A folha, para a silhueta ser carregada so quando o contorno liga.
    std::string mCaminhoDaFolha;
    bool mContorno = false;
    bool mContornoDestacado = false;
    SDL_Color mCorDoContorno{255, 255, 255, 255};
    bool mBrilho = false;
    SDL_Color mCorDoBrilho{0, 0, 0, 0};
    int mAlcanceDoBrilho = 0;
    SDL_Texture* mSilhueta = nullptr;
    bool mSilhuetaTentada = false;

    // Vector of sprites.
    std::vector<SDL_Rect> mSpriteSheetData;

    // Map of animation names -> vector of textures corresponding to the animation.
    std::unordered_map<std::string,std::vector<int>> mAnimations;

    // Name of the current animation.
    std::string mAnimName;

    // True quando a sprite sheet nao pode ser lida e caimos no frame unico.
    bool mUsingFallbackSheet = false;

    // Current elapsed time in animation.
    float mAnimTimer = 0.0f;

    // The frames per second the animation should run at.
    float mAnimFPS = 10.0f;

    // Whether the animation is paused (defaults to false)
    bool mIsPaused = false;

};
