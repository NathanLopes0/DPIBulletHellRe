//
// A camera da selecao de fases: as paginas da grade e o que anda com elas.
//

#pragma once

#include <vector>

#include "../../Curso/MapaDaGrade.h"
#include "../../Motor/Math.h"

class Actor;
class Font;
class Game;
class Scene;

/// O mapa: as paginas das obrigatorias, e depois delas as das optativas (MapaDaGrade.h). Quem poe um ator
/// na grade o entrega aqui, e ele desliza com a camera.
class CameraDaGrade {
public:
    CameraDaGrade(Scene& cena, Font* fonte);

    void DefinirColunas(std::vector<MapaDaGrade::Coluna> colunas);
    [[nodiscard]] const std::vector<MapaDaGrade::Coluna>& Colunas() const { return mColunas; }
    [[nodiscard]] int Paginas() const { return mPaginas; }
    /// A pagina para onde ela vai, ou em que ja esta.
    [[nodiscard]] int Pagina() const { return mPagina; }
    /// Se ela esta (ou vai) na ala das optativas.
    [[nodiscard]] bool NasOptativas() const { return EhDasOptativas(mPagina); }

    /// Quanto ela ja andou para o lado (px, negativo): quem desenha direto na tela soma isto ao lugar da grade.
    [[nodiscard]] float Deslocamento() const { return mDeslocamento; }

    /// 'ator' passa a andar com a camera. O lugar dele e o da camera na primeira pagina.
    void Levar(Actor* ator);
    /// Onde a grade poe 'ator' agora, sem contar o que ele se mexe por conta propria (o pulo da festa).
    [[nodiscard]] Vector2 LugarDe(const Actor& ator) const;

    /// Ir ate a pagina: deslizando, ou de uma vez.
    void IrPara(int pagina, bool deUmaVez);
    void Atualizar(float deltaTime);

private:
    /// Um ator da grade e onde ele fica com a camera na primeira pagina.
    struct No {
        Actor* ator = nullptr;
        Vector2 base;
    };
    void Reposicionar();
    [[nodiscard]] bool EhDasOptativas(int pagina) const;
    /// As setas que dizem que ha outra pagina de cada lado.
    void AtualizarDicas();

    Scene& mCena;
    Game* mGame;
    Font* mFonte;
    std::vector<No> mNos;
    std::vector<MapaDaGrade::Coluna> mColunas;
    int mPaginas = 1;
    int mPagina = 0;
    float mDeslocamento = 0.0f;
    Actor* mDicaDireita = nullptr;
    Actor* mDicaEsquerda = nullptr;
};
