//
// As melhorias de um aluno na tela das horas complementares.
//

#pragma once

#include <array>
#include <cstddef>
#include <vector>

#include <SDL_stdinc.h>

#include "BotaoDasHoras.h"
#include "../Aluno/HorasDoSemestre.h"
#include "../Entrada/Borda.h"
#include "../Interface/QuadroDasMelhorias.h"
#include "../Motor/Math.h"

class DrawCaixaComponent;
class DrawCartaoComponent;
class DrawLinhasComponent;
class DrawTextComponent;
class EntradaEmFila;
class Font;
class Game;
class Scene;

/// O lado de um aluno na tela das melhorias (TelaDasMelhorias): o saldo dele no alto e uma linha por
/// melhoria - o icone, o nome, o que ela muda, como e hoje e como fica com a compra, os niveis que ele tem e o preco. O manche anda pela
/// lista e, no fim dela, pelo botao da vitrine dos cosmeticos. O Botao 1 compra: as moedas saem do saldo e o nivel acende (DesenhoDaFesta.h), sem segurar o
/// botao. Sozinho, ela ocupa o meio da tela; em dupla, cada um tem metade, com o proprio controle.
class ListaDeMelhorias {
public:
    /// Onde a lista fica: o meio dela na horizontal, a largura, e se e uma metade da tela.
    struct Lugar {
        float meio = 0.0f;
        float largura = 0.0f;
        bool metade = false;
    };

    /// A do aluno 'quem' (0 ou 1). As linhas entram com a 'entrada' da cena.
    ListaDeMelhorias(Scene& cena, Font* fonte, std::size_t quem, const Lugar& lugar, EntradaEmFila& entrada);

    void ProcessarInput(const Uint8* keyState);
    void Atualizar(float deltaTime);

private:
    /// Uma melhoria na tela.
    struct NaTela {
        Vector2 icone;   ///< onde ele esta: e la que a festa da compra acontece
        DrawCartaoComponent* caixa = nullptr;
        DrawTextComponent* antesEDepois = nullptr;
        DrawTextComponent* preco = nullptr;
        std::array<DrawCaixaComponent*, HorasDoSemestre::kNiveis> niveis{};
        float foco = 0.0f;
    };

    [[nodiscard]] const HorasDoSemestre::Carteira& Carteira() const;
    void CriarLinha(std::size_t k, EntradaEmFila& entrada);
    /// O que a carteira do aluno diz agora: o saldo, os precos, os niveis e o recado.
    void Escrever();
    void Comprar();
    [[nodiscard]] bool NaVitrine() const { return mCursor == QuadroDasMelhorias::kNaVitrine; }
    /// O foco de cada linha, a festa e o pisca de quem nao tem horas, como estao agora.
    void Mostrar(float deltaTime);

    Scene& mCena;
    Game* mGame;
    Font* mFonte;
    std::size_t mQuem;
    Lugar mLugar;

    std::vector<NaTela> mLinhas;
    DrawTextComponent* mSaldo = nullptr;
    DrawTextComponent* mRecado = nullptr;
    BotaoDasHoras mVitrine;
    int mCursor = 0;
    float mTempo = 0.0f;

    /// A festa da ultima compra: ha quanto tempo comecou (negativo: nenhuma), em que linha e com quantas moedas.
    DrawLinhasComponent* mFesta = nullptr;
    float mTempoDaFesta = -1.0f;
    std::size_t mNaFesta = 0;
    int mMoedas = 0;
    /// Quanto falta do pisca do preco que as horas nao pagam (s).
    float mNegado = 0.0f;

    Borda mBordaCima{true};
    Borda mBordaBaixo{true};
    Borda mBordaComprar{true};
};
