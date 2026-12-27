//
// O quadro da prova final do semestre, bem grande no meio da tela, e a animacao em que ele chega.
//

#pragma once

#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include <SDL_pixels.h>

#include "../Motor/AudioSystem.h"
#include "../Motor/Math.h"

class Actor;
class DrawAnimatedComponent;
class DrawLinhasComponent;
class DrawTextComponent;
class Font;
class Scene;

/// A prova final (requisitos-semestre.md, D21) na tela do semestre: no tom do quadro da INF 216 na selecao de fases
/// (QuadroGamer), com o professor, a dificuldade e o que ela vale. A chegada dele e a de Interface/ProvaGamerAbre.h, que
/// a cena mostra uma vez so por semestre; depois, o quadro ja esta la.
/// Os cartoes das provas de antes sao da cena, que os entrega para quebrar, com o titulo e a linha de baixo dele.
class AberturaDaProvaFinal {
public:
    /// Um cartao da tela que vai quebrar: o meio dele, os atores que o desenham e a cor dos cacos.
    struct Cartao {
        Vector2 meio;
        std::vector<Actor*> atores;
        SDL_Color moldura;
        SDL_Color fundo;
    };
    /// De onde a cena comeca: da animacao inteira, da chegada curta da substitutiva dela, ou com tudo no lugar.
    enum class Comeco { Inteira, Substitutiva, Pronta };
    struct Pedido {
        Comeco comeco = Comeco::Inteira;
        int materia = -1;
        int horas = 0;                         ///< quanto passar rende
        std::optional<float> notaDeAntes;      ///< na substitutiva: a nota da primeira tentativa
        bool substitutiva = false;
    };

    /// 'titulo' e 'subtitulo': os da tela, que falham com ela. O titulo do quadro chega no lugar do primeiro.
    AberturaDaProvaFinal(Scene& cena, Font* fonte, const Pedido& pedido, std::vector<Cartao> cartoes, const Vector2& tamanhoDoCartao,
                         DrawTextComponent* titulo, DrawTextComponent* subtitulo);

    void Atualizar(float deltaTime);
    /// O quadro ainda esta chegando: a frase e os botoes esperam.
    [[nodiscard]] bool Chegando() const;
    /// O botao ja pode pular o que falta.
    [[nodiscard]] bool PodePular() const;
    void Pular();

private:
    struct Texto {
        DrawTextComponent* desenho = nullptr;
        Vector2 lugar;
        float quando = 0.0f;       ///< aparece neste instante
        float pisca = 0.0f;        ///< de quantos em quantos segundos ele pisca; zero, parado
    };

    void CriarQuadro(const Pedido& pedido);
    Texto& NovoTexto(const std::string& conteudo, const Vector2& onde, int letra, float largura, const Vector3& cor, float quando);
    DrawLinhasComponent* NovasLinhas(int ordem);
    void TocarOsSons(float antes, float agora);
    void DesenharOsCartoes(float t, const Vector2& tremor);
    void DesenharOChao(float t);
    void DesenharOQuadro(float t, const Vector2& tremor);
    void DesenharAsEstrelas(float t, const Vector2& tremor);
    void DesenharOImpacto(float t);
    void DesenharAFalha(float t);
    void EscreverOTitulo(float t, const Vector2& tremor);

    Scene& mCena;
    Font* mFonte;
    std::vector<Cartao> mCartoes;
    /// O lugar de cada ator dos cartoes, na ordem deles.
    std::vector<std::vector<Vector2>> mLugares;
    Vector2 mTamanhoDoCartao;
    DrawTextComponent* mTitulo;
    DrawTextComponent* mSubtitulo;
    Vector2 mLugarDoTitulo;
    std::string mTituloDeAntes;
    std::string mTituloDoQuadro;
    std::string mTituloEscrito;
    DrawTextComponent* mSombrasDoTitulo[2] = {nullptr, nullptr};

    DrawLinhasComponent* mVeu = nullptr;       ///< atras dos cartoes: o escuro e o chao de neon
    DrawLinhasComponent* mCacos = nullptr;
    DrawLinhasComponent* mFundo = nullptr;     ///< o do quadro, atras do professor
    DrawLinhasComponent* mNeon = nullptr;      ///< a moldura e as estrelas
    DrawLinhasComponent* mTubo = nullptr;      ///< a varredura e o glitch, por cima de tudo do quadro
    DrawLinhasComponent* mClarao = nullptr;
    DrawTextComponent* mTerminal = nullptr;
    std::string mLinhaDoTerminal;
    std::string mEscritoNoTerminal;

    DrawAnimatedComponent* mProfessor = nullptr;
    Vector2 mLugarDoProfessor;
    std::vector<Texto> mTextos;
    /// O nome da materia, e as sombras dele: a de um lado e a do outro.
    std::size_t mNome = 0;

    float mTempo = 0.0f;
    /// A musica da chegada, que para se ela e pulada.
    SoundHandle mSom;
};
