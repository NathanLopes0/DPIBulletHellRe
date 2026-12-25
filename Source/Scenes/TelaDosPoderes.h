//
// Os poderes, os combos e as conexoes que o aluno tem no semestre, em detalhe.
//

#pragma once

#include <memory>
#include <vector>

#include "PainelDosPoderes.h"
#include "Scene.h"
#include "../Entrada/Borda.h"

class Font;

/// A tela que se abre da do semestre, entre as provas (TelaDoSemestre), pela opcao dela ou pelo Botao 3, e volta para
/// ela com o Botao 2 ou o 3. Em dupla, cada um tem o painel dele e anda nele com o proprio manche, e qualquer um dos
/// dois volta.
class TelaDosPoderes : public Scene {
public:
    explicit TelaDosPoderes(Game* game);
    ~TelaDosPoderes() override = default;

    void Load() override;
    void OnProcessInput(const Uint8* keyState) override;
    void OnUpdate(float deltaTime) override;

private:
    std::unique_ptr<Font> mFonte;
    std::unique_ptr<Font> mFonteDosRotulos;
    std::vector<std::unique_ptr<PainelDosPoderes>> mPaineis;
    /// Comeca em true: o botao que trouxe ate aqui nao vale nesta tela.
    Borda mBordaVoltar{true};
};
