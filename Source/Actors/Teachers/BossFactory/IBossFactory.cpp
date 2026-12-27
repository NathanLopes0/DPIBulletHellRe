//
// Created by gensh on 19/10/2025.
//

#include "IBossFactory.h"

#include <SDL_log.h>
#include <fstream>

#include "../Boss.h"
#include "../PosesDaFolha.h"
#include "../../../Attacks/FasesDeAtaqueArquivo.h"
#include "../../../Attacks/ProjeteisDeChefeArquivo.h"
#include "../../../Components/AIComponents/FSMComponent.h"
#include "../../../Components/ColliderComponents/CircleColliderComponent.h"
#include "../../../Components/DrawComponents/DrawAnimatedComponent.h"
#include "../../../Motor/CaminhosArquivo.h"
#include "../../../Motor/Game.h"
#include "../../../Regras/PoseDoProfessor.h"

IBossFactory::IBossFactory(Game* game) : mGame(game) {
}

std::unique_ptr<Boss> IBossFactory::CreateBoss(Scene *scene) {

    auto boss = InstantiateBoss(scene);
    if (!boss) {
        // Sem chefe nao ha o que montar.
        SDL_Log("FABRICA: o chefe \"%s\" nao pode ser criado.", Pasta().c_str());
        return nullptr;
    }

    ConfigureComponents(boss.get());
    ConfigureAttacksAndFSM(boss.get());
    return boss;
}

void IBossFactory::ConfigureComponents(Boss* boss) {

    // O desenho: a folha animada do professor, quando ele tem uma (Ferramentas/animar_professores.py) -
    // parado, andando, atacando e ouvindo as perguntas, escolhidos por PoseDoProfessor.h -; sem ela, o cartao
    // parado no primeiro quadro. O retrato de sempre continua sendo o dos menus.
    const std::string animada = Caminhos::Asset(Retrato() + "Animado.json");
    const bool temAnimacao = std::ifstream(animada).good();
    auto drawComp = boss->AddComponent<DrawAnimatedComponent>(
        Caminhos::Asset(Retrato() + (temAnimacao ? "Animado.png" : ".png")),
        temAnimacao ? animada : Caminhos::Asset(Retrato() + ".json"));
    if (temAnimacao) {
        PosesDaFolha::Registrar(*drawComp, animada);
        drawComp->SetAnimFPS(PoseDoProfessor::Ritmo(PoseDoProfessor::Animacao::Parado,
                                                    drawComp->QuadrosDe(PoseDoProfessor::Nome(PoseDoProfessor::Animacao::Parado))));
        boss->LigarPoses(drawComp->QuadrosDe(PoseDoProfessor::Nome(PoseDoProfessor::Animacao::Atacando)));
    } else {
        drawComp->AddAnimation("Idle", {0});
    }
    drawComp->SetAnimation("Idle");

    // O colisor, do tamanho do desenho.
    const float colliderRadius = static_cast<float>(drawComp->GetSpriteWidth()) / 2.2f;
    const auto collider = boss->AddComponent<CircleColliderComponent>(colliderRadius);
    collider->SetTag(ColliderTag::Boss);

    // Os projeteis vem de Assets/Attacks/<pasta>/projeteis.json.
    if (!RegistrarProjeteisDeArquivo(boss, Pasta())) {
        SDL_Log("ERRO CRITICO: o chefe \"%s\" ficou sem projetil. As linhas "
                "PROJETEIS: acima dizem o motivo.", Pasta().c_str());
    }
}

void IBossFactory::ConfigureAttacksAndFSM(Boss* boss) {

    auto fsm = boss->GetComponent<FSMComponent>();
    if (!fsm) {
        SDL_Log("ERRO CRITICO: o chefe \"%s\" nao tem FSMComponent.", Pasta().c_str());
        return;
    }

    // As fases que a prova do semestre pede: as extras (requisitos-semestre.md, D4), ou as da prova final (D21).
    // Fora dele, as de sempre.
    const Game* game = boss->GetScene() ? boss->GetScene()->GetGame() : nullptr;
    const Semestre::Prova* prova = game && game->EmSemestre() ? game->SemestreEmCurso()->Atual() : nullptr;

    // Nao ha configuracao de reserva em c++.
    const FasesDaProva fases = prova ? FasesDaProva{prova->fasesExtras, prova->aFinal} : FasesDaProva{};
    if (!ConfigurarFasesDeArquivo(boss, fsm, Pasta(), fases)) {
        SDL_Log("ERRO CRITICO: o chefe \"%s\" nao pode ser montado a partir de "
                "Assets/Attacks/%s/fases.json e ficara sem ataque. As linhas "
                "FASES: acima dizem o motivo.", Pasta().c_str(), Pasta().c_str());
    }

    // A simulacao pode comecar numa fase dada (--estado): mede ou fotografa uma fase sozinha.
    const std::string& estado = game ? game->ConfiguracaoDaSimulacao().estado : std::string();
    boss->SetInitialState(estado.empty() ? "StateOne" : estado);
}
