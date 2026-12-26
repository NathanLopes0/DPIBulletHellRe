//
// A medida da luta do semestre (MedidaDoSemestre.h).
//

#include "MedidaDoSemestre.h"

#include <algorithm>
#include <cstdio>

#include "Battle.h"
#include "ProjectileManager.h"
#include "../../Actors/Player/Player.h"
#include "../../Actors/Player/PlayerProjectile.h"
#include "../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"

namespace {
    void Escrever(const char* nome, const std::map<std::string, int>& contas) {
        std::printf(" %s=", nome);
        bool primeiro = true;
        for (const auto& [quem, quantos] : contas) {
            // Sem espaco nos nomes ("fita paga", "zona: page fault"): cada campo da linha e uma palavra.
            std::string nome = quem;
            std::replace(nome.begin(), nome.end(), ' ', '-');
            std::printf("%s%s:%d", primeiro ? "" : ",", nome.c_str(), quantos);
            primeiro = false;
        }
    }
}

MedidaDoSemestre::Contagem MedidaDoSemestre::Contar(const Battle& b) {
    Contagem c;
    ProjectileManager* gerente = b.GerenteDeProjeteis();
    if (!gerente) return c;
    for (const auto& p : gerente->GetBossProjectiles()) {
        if (p && p->GetState() == ActorState::Active) ++c.tiros;
    }
    for (const auto& d : gerente->GetPlayerProjectiles()) {
        if (d && d->GetState() == ActorState::Active) ++c.duvidas;
    }
    return c;
}

void MedidaDoSemestre::Agiu(const Battle& b, const std::string& quem, const Contagem antes) {
    const Contagem agora = Contar(b);
    if (agora.tiros < antes.tiros) mApagou[quem] += antes.tiros - agora.tiros;
    if (agora.duvidas > antes.duvidas) mDuvidas[quem] += agora.duvidas - antes.duvidas;
}

void MedidaDoSemestre::AoPassarOTempo(Battle& /*b*/, const float deltaTime, const bool emPausa) {
    if (!emPausa) mSegundos += deltaTime;
}

void MedidaDoSemestre::AoAntesDasColisoes(Battle& b) {
    ProjectileManager* gerente = b.GerenteDeProjeteis();
    const Player* aluno = b.JogadorEm(0);
    if (!gerente || !aluno) return;
    ++mQuadros;
    int perto = 0;
    for (const auto& p : gerente->GetBossProjectiles()) {
        if (!p || p->GetState() != ActorState::Active || p->Enfeite() || p->Abrigo() || p->Falso()) continue;
        ++mVivos;
        if ((p->GetPosition() - aluno->GetPosition()).LengthSq() < kPerto * kPerto) ++perto;
    }
    if (perto >= 2) ++mSobPressao;
}

void MedidaDoSemestre::AoPerderNota(Battle& /*b*/, const Player& /*aluno*/, const std::string& causa,
                                    const float /*perda*/) {
    ++mCausas[causa];
}

void MedidaDoSemestre::AoPegarPontoExtra(Battle& /*b*/, const Player& /*aluno*/, const bool coube) {
    Estrela(coube ? "pegou" : "sobrou");
}

void MedidaDoSemestre::AoUsarPontoExtra(Battle& /*b*/, const Player& /*aluno*/) { Estrela("gastou"); }

void MedidaDoSemestre::AoDecidir(Battle& /*b*/, const bool /*aprovado*/) {
    const double quadros = mQuadros > 0 ? static_cast<double>(mQuadros) : 1.0;
    std::printf("MEDIDA seg=%.0f pressao=%.3f vivos=%.1f raspoes=%d", static_cast<double>(mSegundos),
                static_cast<double>(mSobPressao) / quadros, static_cast<double>(mVivos) / quadros, mRaspoes);
    Escrever("serviu", mServiu);
    Escrever("apagou", mApagou);
    Escrever("desfez", mDesfez);
    Escrever("duvidas", mDuvidas);
    Escrever("causas", mCausas);
    Escrever("estrelas", mEstrelas);
    std::printf("\n");
    std::fflush(stdout);
}
