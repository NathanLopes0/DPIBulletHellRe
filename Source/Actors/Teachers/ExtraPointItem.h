//
// Created by gensh on 24/11/2025.
//

#pragma once
#include <optional>

#include "../Actor.h"
#include "../../Regras/Plataforma.h"

class ExtraPointItem : public Actor {
public:
    /// 'folha': o desenho dele, sem extensao (Boss::FolhaDoPontoExtra); nula, a estrela.
    explicit ExtraPointItem(Scene* scene, const char* folha = nullptr);

    void OnUpdate(float deltaTime) override;

    /// O jogo de plataforma do Lucas Ferreira (INF 216): com 'lado', a estrela cai para o lado da
    /// gravidade, como o aluno, e para no chao - com o centro a 'margem' da borda, onde fica o centro
    /// do aluno em pe (Player::AndarNaPlataforma) -, em vez de sair do campo. Sem lado, ela volta a
    /// cair para baixo. A cada troca de lado, ela da o pulinho de quando nasce, para longe do chao novo.
    void DefinirChao(std::optional<Plataforma::Lado> lado, float margem);

    /// O jogo pausado por dentro (o menu da camera do Lucas Ferreira): parada, ela nao cai, e volta
    /// com a velocidade que tinha.
    void Congelar(bool parada);

private:
    /// O centro do aluno mais perto dos que tem lugar no bolso; vazio, sem nenhum.
    [[nodiscard]] std::optional<Vector2> QuemPega() const;
    /// Anda para 'aluno', se ele esta perto (PontoExtra::Puxao); no jogo de plataforma, so ao longo do chao.
    void IrAte(Vector2 aluno, float deltaTime);

    /// A queda no jogo de plataforma (PontoExtra::CairAteOChao).
    void CairNoChao(float deltaTime);

    class DrawBolhaDaEstrelaComponent* mBolha = nullptr;
    std::optional<Plataforma::Lado> mChao;
    float mMargem = 0.0f;
    bool mParada = false;
    Vector2 mVelocidadeAntes = Vector2::Zero;
};
