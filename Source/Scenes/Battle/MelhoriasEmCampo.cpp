//
// As melhorias das horas complementares valendo na luta.
//

#include "MelhoriasEmCampo.h"

#include <string>

#include "AprendizadosEmCampo.h"
#include "Battle.h"
#include "../TextoDeCena.h"
#include "../../Components/DrawComponents/DrawTextComponent.h"

namespace {
    /// O verde do que protege, o mesmo do snapshot e do ECC (PoderesDoAluno::kVerde).
    constexpr SDL_Color kDoAtestado = PoderesDoAluno::kVerde;
    /// O carimbo nasce acima da cabeca do aluno (px).
    constexpr float kAcimaDoAluno = 34.0f;

    /// O texto do carimbo, na camada dos textos dos poderes: por baixo dos tiros do professor (V4).
    DrawTextComponent* TextoDoCarimbo(Battle& batalha) {
        DrawTextComponent* t = CriarTexto(batalha, batalha.FonteDoPlacar(), " ", Vector2::Zero, 18, 200, 26,
                                          AprendizadosEmCampo::kOrdem + 2);
        t->SetIsVisible(false);
        return t;
    }
}

MelhoriasEmCampo::MelhoriasEmCampo(Battle& batalha, std::vector<HorasDoSemestre::Efeitos> deCadaUm) : mBatalha(batalha) {
    for (const HorasDoSemestre::Efeitos& e : deCadaUm) {
        mAlunos.push_back(DoAluno{e, 0, PoderesDoAluno::Carimbo(TextoDoCarimbo(batalha))});
    }
}

float MelhoriasEmCampo::Ganho(const int quem) const {
    return Existe(quem) ? mAlunos[static_cast<size_t>(quem)].efeitos.Ganho() : 1.0f;
}

bool MelhoriasEmCampo::Perdoar(const int quem, const Vector2& onde) {
    if (!Existe(quem)) return false;
    DoAluno& a = mAlunos[static_cast<size_t>(quem)];
    if (a.perdoados >= a.efeitos.perdoados) return false;
    ++a.perdoados;
    // Com mais de um, o carimbo diz quantos ja foram.
    const std::string quantos = a.efeitos.perdoados > 1
        ? " " + std::to_string(a.perdoados) + "/" + std::to_string(a.efeitos.perdoados) : "";
    a.carimbo.Bater("atestado" + quantos, onde - Vector2(0.0f, kAcimaDoAluno), kDoAtestado);
    mBatalha.GetGame()->GetAudio()->PlaySound("destrancou.wav", false);
    return true;
}

void MelhoriasEmCampo::AoPassarOTempo(Battle& /*b*/, const float deltaTime, const bool emPausa) {
    if (emPausa) return;
    for (DoAluno& a : mAlunos) a.carimbo.Andar(deltaTime);
}
