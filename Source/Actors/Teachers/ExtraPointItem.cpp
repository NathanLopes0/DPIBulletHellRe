//
// Created by gensh on 24/11/2025.
//

#include "ExtraPointItem.h"

#include <string>

#include "../../Components/DrawComponents/DrawAnimatedComponent.h"
#include "../../Components/DrawComponents/DrawBolhaDaEstrelaComponent.h"
#include "../../Components/ColliderComponents/CentroDe.h"
#include "../../Components/ColliderComponents/CircleColliderComponent.h"
#include "../../Components/RigidBodyComponent.h"
#include "../../Motor/Game.h"
#include "../../Regras/PontoExtra.h"
#include "../../Scenes/Battle/Battle.h"
#include "../Player/Player.h"

#include "../../Motor/CaminhosArquivo.h"

ExtraPointItem::ExtraPointItem(Scene* scene, const char* folha) : Actor(scene) {

    SetScale(2.0f);
    // Visual.
    const std::string desenho = folha ? folha : "Icons/DPIBHPowerIcon";
    auto dc = AddComponent<DrawAnimatedComponent>(
        Caminhos::Asset(desenho + ".png"),
        Caminhos::Asset(desenho + ".json")
    );
    dc->AddAnimation("Idle", {0,1,2,3,4,5,6,7,8});
    dc->SetAnimation("Idle");
    // A bolha em volta: o convite para pegar.
    mBolha = AddComponent<DrawBolhaDaEstrelaComponent>();

    // Um empurrãozinho pra cima quando ele nasce, pra ficar bonitinho.
    auto rb = AddComponent<RigidBodyComponent>();
    rb->SetVelocity(Vector2(0.0f, -PontoExtra::kPuloDaEstrela)); // Pula pra cima inicial

    // Colisor (Para o Player pegar)
    auto radius = static_cast<float>(dc->GetSpriteWidth());
    AddComponent<CircleColliderComponent>(radius * GetScale());
}

void ExtraPointItem::DefinirChao(const std::optional<Plataforma::Lado> lado, const float margem) {
    mMargem = margem;
    if (lado == mChao) return;
    mChao = lado;
    // O pulinho de quando nasce, para longe do chao novo (sem lado, o de sempre: para cima).
    const Vector2 pulo = Plataforma::Direcao(lado.value_or(Plataforma::Lado::Baixo)) * -PontoExtra::kPuloDaEstrela;
    if (mParada) {
        mVelocidadeAntes = pulo;
        return;
    }
    if (auto* rb = GetComponent<RigidBodyComponent>()) rb->SetVelocity(pulo);
}

void ExtraPointItem::Congelar(const bool parada) {
    if (parada == mParada) return;
    mParada = parada;
    if (mBolha) mBolha->Parar(parada);
    auto* rb = GetComponent<RigidBodyComponent>();
    if (!rb) return;
    if (parada) {
        mVelocidadeAntes = rb->GetVelocity();
        rb->SetVelocity(Vector2::Zero);
    } else {
        rb->SetVelocity(mVelocidadeAntes);
    }
}

void ExtraPointItem::CairNoChao(const float deltaTime) {
    auto* rb = GetComponent<RigidBodyComponent>();
    if (!rb || !mScene) return;
    // O chao: ate onde o centro do aluno vai, do lado da gravidade (Player::AndarNaPlataforma).
    const SDL_FRect campo = mScene->GetPlayfieldBounds();
    const Vector2 g = Plataforma::Direcao(*mChao);
    const Vector2 borda(g.x < 0.0f ? campo.x + mMargem : campo.x + campo.w - mMargem,
                        g.y < 0.0f ? campo.y + mMargem : campo.y + campo.h - mMargem);
    const PontoExtra::Estrela agora =
        PontoExtra::CairAteOChao({GetPosition(), rb->GetVelocity()}, g, Vector2::Dot(borda, g), deltaTime);
    SetPosition(agora.posicao);
    rb->SetVelocity(agora.velocidade);
}

std::optional<Vector2> ExtraPointItem::QuemPega() const {
    const auto* batalha = dynamic_cast<Battle*>(mScene);
    if (!batalha) return std::nullopt;
    std::optional<Vector2> perto;
    for (const Player* aluno : batalha->Jogadores()) {
        // Com o bolso cheio, ou sem ele (o Modo Semestre), a estrela se perderia: ela fica para o parceiro.
        if (!aluno || aluno->PontosExtras() >= aluno->CabemNoBolso()) continue;
        const Vector2 onde = CentroDe(*aluno);
        if (!perto || (onde - GetPosition()).LengthSq() < (*perto - GetPosition()).LengthSq()) perto = onde;
    }
    return perto;
}

void ExtraPointItem::IrAte(const Vector2 aluno, const float deltaTime) {
    Vector2 passo = PontoExtra::Puxao(GetPosition(), aluno, deltaTime);
    // No jogo de plataforma, a queda e o chao sao da gravidade: ela so desliza para o lado dele.
    if (mChao) {
        const Vector2 g = Plataforma::Direcao(*mChao);
        passo = passo - g * Vector2::Dot(passo, g);
    }
    SetPosition(GetPosition() + passo);
}

void ExtraPointItem::OnUpdate(float deltaTime) {
    const std::optional<Vector2> aluno = QuemPega();
    if (mBolha) mBolha->Chamar(aluno);
    // Pausada, nao cai: o corpo ja esta parado (Congelar).
    if (mParada) return;
    if (aluno) IrAte(*aluno, deltaTime);
    // No jogo de plataforma, cai para o chao de agora e fica nele.
    if (mChao) {
        CairNoChao(deltaTime);
        return;
    }

    // Decidi fazer manualmente.

    auto rb = GetComponent<RigidBodyComponent>();
    Vector2 currentVel = rb->GetVelocity();

    // Acelera para baixo até atingir a velocidade terminal (PontoExtra::kQuedaDaEstrela)
    if (currentVel.y < PontoExtra::kQuedaDaEstrela) {
        currentVel.y += PontoExtra::kGravidadeDaEstrela * deltaTime; // Gravidade
    }
    rb->SetVelocity(currentVel);

    // Destroi se sair da tela (Memory Management)
    if (GetPosition().y > mScene->GetGame()->GetWindowHeight() + 50) {
        SetState(ActorState::Destroy);
    }
}
