//
// Created by gensh on 19/10/2025.
//

#include "IBossFactory.h"

#include <SDL_log.h>
#include <fstream>
#include <sstream>

#include "../Boss.h"
#include "../../../Attacks/FasesDeAtaqueArquivo.h"
#include "../../../Attacks/ProjeteisDeChefeArquivo.h"
#include "../../../Components/AIComponents/FSMComponent.h"
#include "../../../Components/ColliderComponents/CircleColliderComponent.h"
#include "../../../Components/DrawComponents/DrawAnimatedComponent.h"
#include "../../../Motor/CaminhosArquivo.h"
#include "../../../Motor/Game.h"
#include "../../../Motor/JsonDeDados.h"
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
        for (const auto a : {PoseDoProfessor::Animacao::Parado, PoseDoProfessor::Animacao::Andando, PoseDoProfessor::Animacao::Atacando,
                             PoseDoProfessor::Animacao::Perguntado}) {
            std::vector<int> quadros;
            static const int de[4] = {0, 24, 32, 42}, n[4] = {24, 8, 10, 8}; const int k = static_cast<int>(a); if (Pasta() == "ferreira") { for (int i = 0; i < PoseDoProfessor::kQuadros; ++i) quadros.push_back(PoseDoProfessor::PrimeiroQuadro(a) + i); } else for (int i = 0; i < n[k]; ++i) quadros.push_back(de[k] + i);
            drawComp->AddAnimation(PoseDoProfessor::Nome(a), quadros);
        }
        // As animacoes a mais da folha - as do Ferreira, uma por comando (Ferramentas/desenhar_ferreira.py):
        // toda frameTag que nao e uma das quatro vira uma animacao com o nome dela.
        std::stringstream texto;
        texto << std::ifstream(animada).rdbuf();
        try {
            const auto folha = LerJsonDeDados(texto.str());
            if (folha.contains("meta") && folha["meta"].contains("frameTags")) {
                for (const auto& tag : folha["meta"]["frameTags"]) {
                    const std::string nome = tag.value("name", std::string());
                    const int de = tag.value("from", 0), ate = tag.value("to", -1);
                    if (nome.empty() || ate < de || drawComp->TemAnimacao(nome)) continue;
                    std::vector<int> quadros;
                    for (int i = de; i <= ate; ++i) quadros.push_back(i);
                    drawComp->AddAnimation(nome, quadros);
                }
            }
        } catch (const std::exception& e) {
            SDL_Log("FABRICA: as animacoes de \"%s\" nao foram lidas: %s", animada.c_str(), e.what());
        }
        drawComp->SetAnimFPS(PoseDoProfessor::Ritmo(PoseDoProfessor::Animacao::Parado));
        boss->LigarPoses();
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

    // As fases a mais que a prova do semestre pede (requisitos-semestre.md, D4); fora dele, nenhuma.
    const Game* game = boss->GetScene() ? boss->GetScene()->GetGame() : nullptr;
    const Semestre::Prova* prova = game && game->EmSemestre() ? game->SemestreEmCurso()->Atual() : nullptr;

    // Nao ha configuracao de reserva em c++.
    if (!ConfigurarFasesDeArquivo(boss, fsm, Pasta(), prova ? prova->fasesExtras : 0)) {
        SDL_Log("ERRO CRITICO: o chefe \"%s\" nao pode ser montado a partir de "
                "Assets/Attacks/%s/fases.json e ficara sem ataque. As linhas "
                "FASES: acima dizem o motivo.", Pasta().c_str(), Pasta().c_str());
    }

    // A simulacao pode comecar numa fase dada (--estado): mede ou fotografa uma fase sozinha.
    const std::string& estado = game ? game->ConfiguracaoDaSimulacao().estado : std::string();
    boss->SetInitialState(estado.empty() ? "StateOne" : estado);
}
