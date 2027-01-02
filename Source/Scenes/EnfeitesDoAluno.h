//
// Os cosmeticos que um aluno usa, desenhados em volta dele.
//

#pragma once

#include <optional>
#include <string>
#include <vector>

#include <SDL_render.h>

#include "../Aluno/Cosmeticos.h"
#include "../Interface/Enfeites.h"
#include "../Motor/Math.h"

class Actor;
class DrawCaixaComponent;
class DrawFigurinhasComponent;
class DrawSpriteComponent;
class DrawTextComponent;
class Font;
class Scene;

/// Poe o chapeu dos cosmeticos (nulo, tira) num desenho do aluno, de qualquer tamanho e girado como for: a
/// conta e a do gorro de Natal.
void PorOChapeu(DrawSpriteComponent& desenho, const Cosmeticos::Item* chapeu);

/// O chapeu, o mascote, o rastro e a fala de um aluno, na luta (CosmeticosEmCampo) e no provador da loja
/// (ListaDeCosmeticos). A duvida nao e daqui: quem a veste e o tiro. A moldura e a barra tambem nao: sao da tela
/// (CosmeticosDaTela). O movimento e do Enfeites.h.
class EnfeitesDoAluno {
public:
    /// 'aluno': o ator com o desenho dele. Tudo fica entre as ordens 'ordem' e 'ordem' + 3.
    EnfeitesDoAluno(Scene& cena, Font* fonte, Actor& aluno, int ordem);

    /// Troca o que ele usa. O lugar que nao vem fica vazio, e o que ja estava la continua de onde estava.
    void Vestir(const std::vector<const Cosmeticos::Item*>& itens);

    void Atualizar(float deltaTime);
    /// O professor o acertou.
    void FoiAcertado();
    /// Uma frase agora, se ele tem fala: a amostra da loja.
    void Falar();

    /// Se 'onde' esta atras do chapeu (falso, sem um), e o chapeu translucido enquanto ha o que ver ali: ele
    /// passa da cabeca, e nao pode esconder um tiro.
    [[nodiscard]] bool AtrasDoChapeu(Vector2 onde) const;
    void MostrarAtrasDoChapeu(bool mostrar);

private:
    [[nodiscard]] SDL_Texture* Textura(const Cosmeticos::Item& item) const;
    /// Um ponto do desenho do aluno (px a partir do meio dele), girado com ele.
    [[nodiscard]] Vector2 NoAluno(Vector2 desvio) const;
    /// O contrario: um ponto da tela, medido do meio dele e no giro dele.
    [[nodiscard]] Vector2 DoAluno(Vector2 onde) const;
    void MedirOChapeu();
    void DesenharORastro();
    void DesenharABola();
    void DesenharOMascote();
    void MostrarAFala();

    Scene& mCena;
    Actor& mAluno;
    const Cosmeticos::Item* mUsa[Cosmeticos::kLugares.size()]{};
    float mPeDoChapeu = 0.0f;     ///< do meio do aluno para cima (px)
    float mTopoDoChapeu = 0.0f;   ///< o mesmo; zero, sem chapeu

    DrawFigurinhasComponent* mFigurinhas = nullptr;
    DrawCaixaComponent* mBalao = nullptr;
    DrawTextComponent* mTexto = nullptr;
    DrawFigurinhasComponent* mEmote = nullptr;   ///< no fim da frase, por cima do balao

    std::optional<Enfeites::Mascote> mMascote;
    /// No lugar do rastro, um ou o outro (Cosmeticos::Rastro::bola).
    std::optional<Enfeites::Rastro> mRastro;
    std::optional<Enfeites::Bola> mBola;
    std::optional<Enfeites::Fala> mFala;
};
