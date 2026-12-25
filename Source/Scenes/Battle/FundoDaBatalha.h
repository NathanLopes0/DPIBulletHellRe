//
// O fundo da batalha muda com a luta: o desenho da materia entre as fases e a cor da prova final.
//

#pragma once

#include "OuvinteDaBatalha.h"
#include "../../Interface/AparicaoDoFundo.h"

class DrawFundoDoCampoComponent;

/// Ouve a batalha (OuvinteDaBatalha) e diz ao fundo (DrawFundoDoCampoComponent) o que mostrar. A regra e
/// a de AparicaoDoFundo.
class FundoDaBatalha : public OuvinteDaBatalha {
public:
    explicit FundoDaBatalha(DrawFundoDoCampoComponent& fundo) : mFundo(fundo) {}

    void AoTrocarDeFase(Battle& b, const std::string& fase, const std::string& anuncio) override;
    void AoPassarOTempo(Battle& b, float deltaTime, bool emPausa) override;

private:
    DrawFundoDoCampoComponent& mFundo;
    AparicaoDoFundo mAparicao;
    float mTempo = 0.0f;
};
