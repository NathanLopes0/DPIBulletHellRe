//
// O que um aluno tem no semestre, na tela dos poderes.
//

#pragma once

#include <array>
#include <cstddef>
#include <string>
#include <utility>
#include <vector>

#include <SDL_pixels.h>
#include <SDL_stdinc.h>

#include "PreviaDoPoder.h"
#include "../Curso/Semestre.h"
#include "../Entrada/Repeticao.h"
#include "../Interface/QuadroDosPoderes.h"
#include "../Motor/Math.h"

class Actor;
class DrawCartaoComponent;
class DrawComponent;
class DrawLinhasComponent;
class DrawTextComponent;
class Font;
class Game;
class Scene;

/// O lado de um aluno na tela dos poderes (TelaDosPoderes): a esquerda, a lista dos poderes, dos combos e das conexoes
/// dele, em que o manche anda; a direita, o detalhe do que esta no cursor, com a previa animada. A lista comprida rola.
/// Sozinho, a tela inteira; em dupla, metade dela para cada um.
/// Na escolha livre (EscolhaLivre), os que ele ainda nao tem, com o que cada um fecha: para os lados, o manche pula de
/// uma parte da lista para a outra.
class PainelDosPoderes {
public:
    enum class Quais { OsDele, Livres };
    struct Lugar {
        float x = 0.0f;         ///< a beira esquerda (px)
        float largura = 0.0f;
        bool metade = false;    ///< em dupla
        int ordem = 0;          ///< soma na ordem de desenho: por cima de outra coisa da cena
    };
    struct Letras {
        Font* texto = nullptr;
        Font* rotulo = nullptr;   ///< a dos rotulos das previas (Fontes::kPlacar)
    };

    PainelDosPoderes(Scene& cena, const Letras& letras, std::size_t quem, const Lugar& lugar, Quais quais = Quais::OsDele);

    void ProcessarInput(const Uint8* keyState);
    void Atualizar(float deltaTime);
    /// O item do cursor; nulo na lista vazia.
    [[nodiscard]] const QuadroDosPoderes::Item* NoCursor() const { return mItens.empty() ? nullptr : &mItens[static_cast<std::size_t>(mCursor)]; }
    /// A linha do cursor pisca, clara (Confirmacao::Clarao).
    void PiscarNoCursor(bool claro);
    /// Tira da cena tudo o que ele desenha. Depois disto, so resta destrui-lo.
    void Fechar();

private:
    /// Uma linha da lista: os desenhos dela, e onde cada ator fica a partir do meio dela.
    struct LinhaNaTela {
        std::vector<DrawComponent*> desenhos;
        std::vector<std::pair<Actor*, Vector2>> atores;
    };
    /// Uma previa do detalhe: a de um poder, ou a de cada um de uma classe, um depois do outro (o combo).
    struct PreviaNaTela {
        PreviaDoPoder previa;
        Vector2 canto;
        Vector2 tamanho;
        std::vector<Aprendizados::Id> poderes;
        DrawTextComponent* nome = nullptr;
        std::size_t mostrando = 0;
    };

    [[nodiscard]] int Ordem(const int dela) const { return mLugar.ordem + dela; }
    void CriarQuadro(const Vector2& meio, float largura);
    /// Um texto numa linha so, que encolhe se nao couber.
    DrawTextComponent* Texto(const std::string& conteudo, const Vector2& onde, int letra, float largura, const Vector3& cor);
    Actor* NovoAtor(const Vector2& onde);
    void CriarLista();
    void CriarLinha(const QuadroDosPoderes::Linha& linha);
    /// As linhas nos lugares delas, com a lista rolada, e o cursor na do item.
    void ArrumarLista();
    /// Refaz o lado direito para o item do cursor.
    void CriarDetalhe();
    void CriarPrevias(const QuadroDosPoderes::Item& item);
    [[nodiscard]] SDL_Color CorDo(const QuadroDosPoderes::Item& item) const;
    /// O detalhe do item, como a lista pede.
    [[nodiscard]] QuadroDosPoderes::Detalhe DetalheDo(const Semestre::Andamento& a, const QuadroDosPoderes::Item& item) const;

    Scene& mCena;
    Game* mGame;
    Letras mLetras;
    std::size_t mQuem;
    Lugar mLugar;
    Quais mQuais;
    float mLarguraDaLista;
    /// O meio e a largura do detalhe.
    float mMeioDoDetalhe;
    float mLarguraDoDetalhe;

    std::vector<QuadroDosPoderes::Item> mItens;
    std::vector<QuadroDosPoderes::Linha> mLinhas;
    std::vector<LinhaNaTela> mNaTela;
    /// Os atores que ficam ate o painel fechar: os quadros e a lista.
    std::vector<Actor*> mFixos;
    int mCursor = 0;
    int mTopo = 0;
    DrawCartaoComponent* mFoco = nullptr;
    /// As setas de que ha mais para cima e para baixo.
    DrawLinhasComponent* mSetas = nullptr;

    /// Os atores do detalhe, que saem quando o cursor muda.
    std::vector<Actor*> mDetalhe;
    std::vector<PreviaNaTela> mPrevias;
    float mTempo = 0.0f;
    /// Segundos desde que o cursor chegou ao item: a previa comeca do comeco.
    float mNoItem = 0.0f;

    Repeticao mCima{true};
    Repeticao mBaixo{true};
    Repeticao mEsquerda{true};
    Repeticao mDireita{true};
};
