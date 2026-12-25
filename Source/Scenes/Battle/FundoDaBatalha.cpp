//
// O fundo da batalha muda com a luta.
//

#include "FundoDaBatalha.h"

#include "../../Components/DrawComponents/DrawFundoDoCampoComponent.h"

void FundoDaBatalha::AoTrocarDeFase(Battle&, const std::string& fase, const std::string&) {
    mAparicao.TrocarDeFase(fase);
}

void FundoDaBatalha::AoPassarOTempo(Battle&, const float deltaTime, const bool emPausa) {
    if (emPausa) return;
    mTempo += deltaTime;
    mAparicao.Passar(deltaTime);
    mFundo.Mostrar(mAparicao.Desenho(), mAparicao.Perigo(), mTempo);
}
