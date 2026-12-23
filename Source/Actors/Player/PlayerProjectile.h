//
// Created by nslop on 19/11/2024.
//

#ifndef DPIBULLETHELLRE_PLAYERPROJECTILE_H
#define DPIBULLETHELLRE_PLAYERPROJECTILE_H

#include <cstdint>
#include <string>
#include <unordered_set>

#include <SDL_pixels.h>

#include "../Projectile.h"

class CircleColliderComponent;

class PlayerProjectile : public Projectile {

    friend class Player;
    friend class Orientador;

public:
    /// O dono e quem atira: o aluno, ou o orientador que luta do lado dele no
    /// TCC. O tiro nasce onde o dono esta, e paga a nota do mesmo jeito.
    PlayerProjectile(class Scene* scene, class Actor* owner);

    /// A duvida de um aluno: o balao com o "?" na cor dele (0 o primeiro, 1 o segundo -
    /// Ferramentas/gerar_duvida.py). 'daTurma': a Duvida dos dois juntos, de perto (Juntos.h) - o
    /// balao da turma, maior, que vale Juntos::kFatorDaTurma.
    PlayerProjectile(class Scene* scene, class Actor* owner, size_t quem, bool daTurma = false);

    /// O tiro com outra cara: o quadro 'quadro' da folha 'folha' (caminho em Assets, sem extensao),
    /// na 'escala', com o contorno 'contorno'.
    PlayerProjectile(class Scene* scene, class Actor* owner, const std::string& folha, int quadro,
                     float escala, SDL_Color contorno);

    /// A promessa: abaixo desta altura (px) ela volta; a esta distancia de quem
    /// a lancou, chegou; e volta pelo menos a esta rapidez (px/s).
    static constexpr float kAltoDaVolta = 24.0f;
    static constexpr float kChegou = 28.0f;
    static constexpr float kRapidezMinimaDaVolta = 520.0f;

    /// O raio do tiro de sempre: metade dos 24 px do sprite dele.
    static constexpr float kRaioDoTiro = 12.0f;

    /// A velocidade da duvida do aluno, para cima: acima do teto padrao do corpo rigido, que ela
    /// troca pelo dela.
    static constexpr float kVelocidade = 1600.0f;

    /// Se o tiro acertou 'alvo' em algum ponto do caminho deste quadro, e nao so onde parou.
    [[nodiscard]] bool Alcanca(const CircleColliderComponent& alvo) const;
    /// O mesmo, contra um circulo que nao e de ator nenhum: o cadeado duplo.
    [[nodiscard]] bool AlcancaCirculo(Vector2 centro, float raio) const;
    /// A pergunta foi gasta numa coisa que nao e ator (a marca do cadeado): some, como quando acerta
    /// o professor.
    void Gastar() { DeactivateProjectile(); }
    void OnUpdate(float deltaTime) override;
    [[nodiscard]] bool IsOffScreen() const override;
    void OnCollision(Actor* other) override;

    /// Um numero que nenhum outro tiro da partida tem.
    [[nodiscard]] std::uint64_t Id() const { return mId; }

    /// A Duvida da turma (requisitos-coop-2.md, D21): os dois perguntaram juntos, de perto.
    [[nodiscard]] bool DaTurma() const { return mDaTurma; }

    /// Quem atirou: um Player, ou o Orientador. O registro da tentativa
    /// (Tentativas.h) separa os acertos de cada um por aqui.
    [[nodiscard]] Actor* Dono() const { return mOwner; }

    /// O tiro extra de um poder do semestre (Player::DispararExtra), e nao o do gatilho: a divisao e o
    /// CSS so multiplicam os do gatilho, para um nao multiplicar o que o outro soltou.
    [[nodiscard]] bool Extra() const { return mExtra; }

    /// A Duvida carregada (Aprendizados::Impulso::Carga): vale 'peso' acertos na nota, e sai maior.
    void Carregar(float peso);
    /// Quantas vezes um acerto de sempre ela vale.
    [[nodiscard]] float Peso() const { return mPeso; }

    /// O tiro posto em outro lugar de uma vez (o RPC do semestre): o caminho recomeca dali, e o salto nao
    /// varre o que ficou no meio (Alcanca).
    void Saltar(const Vector2& onde) {
        SetPosition(onde);
        mDe = onde;
        mFimDoQuadro = onde;
        mTemCaminho = true;
    }

    /// O escudo barrou a pergunta: o balao para, fica cinza, murcha em Hud::kMurcha e some.
    /// Enquanto isso nao acerta mais nada.
    void Murchar();
    [[nodiscard]] bool Murchando() const { return mMurcha >= 0.0f; }

    // ---- A promessa (o Promise.all() do Lucas, no TCC) ----

    void FazerPromessa() { mPromessa = true; }
    [[nodiscard]] bool Promessa() const { return mPromessa; }
    [[nodiscard]] bool Voltando() const { return mVoltando; }
    /// A promessa resolveu (acertou o Hugo, ou chegou ao alto do campo): daqui ate sumir, ela
    /// persegue quem a lancou.
    void Voltar();
    /// Se esta promessa ainda nao desfez 'tiro' - e anota que desfez. Um tiro resistente leva um
    /// golpe por promessa, e nao um por quadro.
    bool DesfazPelaPrimeiraVez(const void* tiro) { return mDesfeitos.insert(tiro).second; }

private:
    bool mDaTurma = false;
    bool mExtra = false;
    float mPeso = 1.0f;

    Actor* mOwner;
    std::uint64_t mId;
    float mMurcha = -1.0f;        ///< segundos murchando; negativo = inteiro
    float mEscalaInteira = 1.0f;
    bool mPromessa = false;
    bool mVoltando = false;
    float mRapidezDaVolta = 0.0f;

    /// O caminho deste quadro: de onde o tiro estava no fim do anterior ate agora. Antes do
    /// primeiro quadro nao ha caminho - o orientador posiciona o tiro depois de ativa-lo.
    Vector2 mDe;
    Vector2 mFimDoQuadro;
    bool mTemCaminho = false;
    std::unordered_set<const void*> mDesfeitos;

    void ActivateProjectile();
    void DeactivateProjectile();

};

#endif // DPIBULLETHELLRE_PLAYERPROJECTILE_H.
