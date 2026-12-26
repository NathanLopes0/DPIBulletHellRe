//
// Os cosmeticos dos alunos na luta.
//

#include "CosmeticosEmCampo.h"

#include <algorithm>
#include <memory>
#include <utility>

#include "Battle.h"
#include "FaixaDaNota.h"
#include "ProjectileManager.h"
#include "../CosmeticosDaTela.h"
#include "../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../Actors/Player/Player.h"
#include "../../Aluno/CosmeticosArquivo.h"
#include "../../Motor/Game.h"

namespace {
    /// Na frente do fundo e atras dos poderes do semestre (30), dos tiros e do aluno: nada daqui esconde um
    /// projetil.
    constexpr int kOrdem = 26;
    /// Logo acima da moldura do campo (40), que ela enfeita, e atras de tudo o que se mexe.
    constexpr int kOrdemDaMoldura = 41;
    /// Em quanto tempo ela acende do lado de fora do jogo quando a luta comeca (s), e a luz que sobra dela na
    /// pausa: a do campo embaixo do veu (PainelDeMenu).
    constexpr float kAcendeLaFora = 0.5f;
    constexpr float kLuzNaPausa = 0.35f;

    std::vector<const Cosmeticos::Item*> DoAluno(const Battle& batalha, const std::size_t quem) {
        return Cosmeticos::Usando(Cosmeticos::Carregados(), batalha.GetGame()->ArmarioDe(quem));
    }
}

bool CosmeticosEmCampo::Ha(const Battle& batalha) {
    for (std::size_t quem = 0; quem < batalha.Jogadores().size(); ++quem) {
        if (!DoAluno(batalha, quem).empty()) return true;
    }
    return false;
}

CosmeticosEmCampo::CosmeticosEmCampo(Battle& batalha) {
    for (std::size_t quem = 0; quem < batalha.Jogadores().size(); ++quem) {
        mAlunos.push_back(nullptr);
        const auto usa = DoAluno(batalha, quem);
        if (usa.empty() || !batalha.Jogadores()[quem]) continue;
        mAlunos.back() = std::make_unique<EnfeitesDoAluno>(batalha, batalha.FonteDoPlacar(), *batalha.Jogadores()[quem], kOrdem);
        mAlunos.back()->Vestir(usa);
    }
    VestirATela(batalha);
}

void CosmeticosEmCampo::VestirATela(Battle& batalha) {
    Game& jogo = *batalha.GetGame();
    const bool dupla = batalha.Jogadores().size() > 1;
    const auto dosDois = [&](const Cosmeticos::Lugar lugar) {
        return Cosmeticos::PorLado(jogo.CosmeticoDe(0, lugar), dupla ? jogo.CosmeticoDe(1, lugar) : nullptr);
    };
    if (const auto m = dosDois(Cosmeticos::Lugar::Moldura); m[0]) {
        auto ator = std::make_unique<Actor>(&batalha);
        mMoldura = ator->AddComponent<DrawMolduraEnfeitadaComponent>(kOrdemDaMoldura);
        mMoldura->Vestir(CosmeticosDaTela::Moldura(jogo, m[0]), CosmeticosDaTela::Moldura(jogo, m[1]));
        // Na tela de carregamento ela ainda nao aparece la fora.
        IluminarLaFora(0.0f);
        batalha.AddActor(std::move(ator));
    }
    const auto b = dosDois(Cosmeticos::Lugar::Barra);
    if (FaixaDaNota* faixa = batalha.Faixa(); faixa && b[0]) {
        faixa->Vestir(CosmeticosDaTela::Barra(jogo, b[0]), CosmeticosDaTela::Barra(jogo, b[1]));
    }
}

void CosmeticosEmCampo::IluminarLaFora(const float luz) {
    mLuzDeFora = luz;
    if (mMoldura) mMoldura->SetLuzDeFora(luz);
}

void CosmeticosEmCampo::AoPassarOTempo(Battle& b, const float deltaTime, const bool emPausa) {
    IluminarLaFora(emPausa ? kLuzNaPausa : std::min(1.0f, mLuzDeFora + deltaTime / kAcendeLaFora));
    if (emPausa) return;
    auto* projeteis = b.GerenteDeProjeteis();
    for (const auto& aluno : mAlunos) {
        if (!aluno) continue;
        aluno->Atualizar(deltaTime);
        if (!projeteis) continue;
        const auto& tiros = projeteis->GetBossProjectiles();
        aluno->MostrarAtrasDoChapeu(std::any_of(tiros.begin(), tiros.end(), [&](const auto& t) {
            return t && t->GetState() == ActorState::Active && aluno->AtrasDoChapeu(t->GetPosition());
        }));
    }
}

void CosmeticosEmCampo::AoDecidir(Battle& /*b*/, const bool /*aprovado*/) {
    IluminarLaFora(0.0f);
    for (const auto& aluno : mAlunos) {
        if (aluno) aluno->MostrarAtrasDoChapeu(false);
    }
}

void CosmeticosEmCampo::AoSerAcertado(Battle& /*b*/, const Player& aluno, const bool /*porUmTiro*/) {
    if (aluno.Quem() < mAlunos.size() && mAlunos[aluno.Quem()]) mAlunos[aluno.Quem()]->FoiAcertado();
}
