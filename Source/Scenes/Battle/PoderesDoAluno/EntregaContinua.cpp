//
// A entrega continua (INF 221, a Maria Lucia) valendo na luta: build, test e deploy andam sozinhos enquanto o
// aluno nao leva tiro; aos 20 s, uma estrela e entregue ao lado dele. Levar tiro quebra o build, e o pipeline
// recomeca. Gastar e um hotfix: limpa em volta dele.
//

#include "Campo.h"

#include <algorithm>

#include "../Battle.h"
#include "../../../Actors/Actor.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/DrawComponents/DrawTextComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF221.h"

namespace PoderesDoAluno {
namespace {

    namespace E = Aprendizados::EntregaContinua;

    /// O pipeline em cima do aluno: as etapas em fila, com o nome da que anda em cima delas (px).
    constexpr float kAltura = 35.0f;
    constexpr float kLargura = 22.0f;
    constexpr float kVao = 8.0f;
    constexpr float kMeiaAltura = 4.0f;
    constexpr float kInteiro = static_cast<float>(E::kEtapas) * kLargura + static_cast<float>(E::kEtapas - 1) * kVao;
    /// A estrela do fim dele: quanto depois da ultima etapa, e o raio dela (px).
    constexpr float kEstrela = 12.0f;
    constexpr float kRaioDaEstrela = 7.0f;
    /// O build quebrado fica em vermelho por tanto (s).
    constexpr float kQuebrado = 0.8f;
    constexpr SDL_Color kVermelho{230, 90, 90, 255};

    class EntregaContinua final : public Poder {
    public:
        explicit EntregaContinua(Campo& campo)
            : mCarimbo(campo), mEtapa(campo.Texto(16, 80)),
              mLugar(campo.Reservar(Campo::Lado::EmCima, kInteiro + 2.0f * (kEstrela + kRaioDaEstrela), kAltura, Campo::Vez::Sempre)) {
            mEtapa->SetColor(ParaVector3(campo.Cor()));
        }

        void Atualizar(Campo& campo, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            mVermelho = std::max(0.0f, mVermelho - deltaTime);
            // O pipeline anda no relogio do poder.
            const float t = Agora();
            mSem += std::max(0.0f, t - mUltimo);
            mUltimo = t;
            if (mSem < E::kEntre) return;
            mSem = 0.0f;
            const SDL_FRect f = campo.batalha.GetPlayfieldBounds();
            campo.batalha.SoltarPontoExtra(E::Lugar(campo.Centro(), f.x, f.x + f.w));
            mCarimbo.Bater("entregue!", campo.LugarDoCarimbo(), kBranco);
            campo.Tocar("powerup.wav", 80);
            Agiu();
        }

        void AoGastarPontoExtra(Campo& campo) override {
            campo.AlargarAOnda(E::kAlcance);
            mCarimbo.Bater("hotfix", campo.LugarDoCarimbo(), campo.Cor());
            Agiu();
        }

        void AoSerAcertado(Campo& campo) override {
            if (mSem > 1.0f) mCarimbo.Bater("build quebrou", campo.LugarDoCarimbo(), kVermelho);
            mVermelho = kQuebrado;
            mSem = 0.0f;
        }

        void Desenhar(Campo& campo) override {
            DrawLinhasComponent& l = campo.Linhas();
            const int agora = E::EtapaEm(mSem);
            if (agora != mEscrita) {
                mEscrita = agora;
                mEtapa->SetText(E::Etapa(agora));
            }
            const std::optional<Vector2> lugar = campo.Onde(mLugar);
            mEtapa->SetIsVisible(lugar.has_value());
            if (!lugar) return;
            const Vector2 canto = *lugar + Vector2(-0.5f * kInteiro, -kMeiaAltura - 4.0f);
            const SDL_Color cor = mVermelho > 0.0f ? kVermelho : campo.Cor();
            const float porEtapa = E::kEntre / static_cast<float>(E::kEtapas);
            for (int k = 0; k < E::kEtapas; ++k) {
                const Vector2 meio = canto + Vector2(static_cast<float>(k) * (kLargura + kVao), 0.0f);
                const float feito = std::clamp(mSem / porEtapa - static_cast<float>(k), 0.0f, 1.0f);
                l.Preencher(meio + Vector2(0.0f, -kMeiaAltura), meio + Vector2(kLargura * feito, kMeiaAltura), ComAlfa(cor, 0.75f));
                Retangulo(l, meio + Vector2(0.0f, -kMeiaAltura), meio + Vector2(kLargura, kMeiaAltura), ComAlfa(cor, k <= agora ? 0.8f : 0.35f));
                if (k + 1 < E::kEtapas) l.Acrescentar(meio + Vector2(kLargura, 0.0f), meio + Vector2(kLargura + kVao, 0.0f), ComAlfa(cor, 0.5f));
            }
            // A estrela do fim do pipeline, em contorno ate sair.
            Estrela(l, canto + Vector2(kInteiro + kEstrela, 0.0f), kRaioDaEstrela, ComAlfa(kAmareloDaEstrela, 0.5f), false);
            mEtapa->GetOwner()->SetPosition(canto + Vector2((static_cast<float>(agora) + 0.5f) * kLargura + static_cast<float>(agora) * kVao, -14.0f));
        }

        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            return {false, std::min(1.0f, mSem / E::kEntre)};
        }

    private:
        Carimbo mCarimbo;
        DrawTextComponent* mEtapa = nullptr;
        Campo::Reserva mLugar;
        /// Ha quanto tempo o aluno nao leva tiro nem recebe uma estrela (s), e o relogio do poder no quadro anterior.
        float mSem = 0.0f;
        float mUltimo = 0.0f;
        float mVermelho = 0.0f;
        int mEscrita = -1;
    };
}

    std::unique_ptr<Poder> CriarEntregaContinua(Campo& campo) { return std::make_unique<EntregaContinua>(campo); }
}
