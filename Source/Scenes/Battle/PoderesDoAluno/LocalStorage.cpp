//
// O localStorage (INF 321) valendo na luta: as estrelas que sobraram da prova anterior ja vem no bolso, e
// gastar e um clear() em volta do aluno. Quem as guarda e o andamento do semestre (Semestre::Andamento::BolsoDe): aqui, o getItem() do comeco.
//

#include "Campo.h"

#include <algorithm>
#include <string>

#include "../../../Actors/Player/Player.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/DrawComponents/DrawTextComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF321.h"

namespace PoderesDoAluno {
namespace {

    namespace L = Aprendizados::LocalStorage;

    /// A gaveta do navegador, em cima do aluno e dos desenhos dos outros poderes: a meia largura e a meia altura
    /// dela, e a altura por onde as estrelas descem (px).
    const Vector2 kGaveta(58.0f, 13.0f);
    constexpr float kDesce = 24.0f;

    class LocalStorage final : public Poder {
    public:
        explicit LocalStorage(Campo& campo)
            : mCarimbo(campo), mTexto(campo.Texto(16, 120)),
              mLugar(campo.Reservar(Campo::Lado::EmCima, 2.0f * kGaveta.x, 2.0f * kGaveta.y + kDesce, Campo::Vez::SoAoAgir)),
              mLidas(std::max(0, campo.aluno.PontosExtras())) {
            // A fonte do placar tem as chaves; o par e o do que se guardou.
            mTexto->SetText("estrelas: " + std::to_string(mLidas));
            mTexto->SetColor(ParaVector3(campo.Cor()));
        }

        void Atualizar(Campo& campo, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            if (mIdade < 0.0f) return;
            if (mIdade == 0.0f) {
                mCarimbo.Bater("getItem()", campo.LugarDoCarimbo(), kBranco);
                Agiu();
            }
            if ((mIdade += deltaTime) >= L::kMostra) mIdade = -1.0f;
        }

        void AoGastarPontoExtra(Campo& campo) override {
            campo.AlargarAOnda(L::kAlcance);
            mCarimbo.Bater("clear()", campo.LugarDoCarimbo(), campo.Cor());
            Agiu();
        }

        void Desenhar(Campo& campo) override {
            const std::optional<Vector2> lugar = campo.Onde(mLugar);
            mTexto->SetIsVisible(mIdade >= 0.0f && lugar);
            if (mIdade < 0.0f || !lugar) return;
            DrawLinhasComponent& l = campo.Linhas();
            const Vector2 meio = Gaveta(*lugar);
            const float alfa = std::min(1.0f, 3.0f * (1.0f - mIdade / L::kMostra));
            l.Preencher(meio - kGaveta, meio + kGaveta, ComAlfa(campo.Cor(60), alfa));
            Retangulo(l, meio - kGaveta, meio + kGaveta, ComAlfa(campo.Cor(220), alfa));
            // As lidas descem da gaveta para o bolso.
            for (int k = 0; k < mLidas; ++k) {
                const float x = (static_cast<float>(k) - 0.5f * static_cast<float>(mLidas - 1)) * 18.0f;
                const float desce = std::min(1.0f, mIdade / 0.5f);
                Estrela(l, meio + Vector2(x, kGaveta.y + 8.0f + 14.0f * desce), 6.0f, ComAlfa(kAmareloDaEstrela, alfa));
            }
            mTexto->GetOwner()->SetPosition(meio);
        }

        /// Acesa lendo; depois, o que ha para guardar: quanto do bolso esta cheio.
        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& campo) const override {
            if (mIdade >= 0.0f) return {true, 1.0f - mIdade / L::kMostra};
            const float cabem = static_cast<float>(std::max(1, campo.aluno.CabemNoBolso()));
            return {false, std::clamp(static_cast<float>(campo.aluno.PontosExtras()) / cabem, 0.0f, 1.0f)};
        }

    private:
        /// O meio da gaveta, no lugar dela.
        static Vector2 Gaveta(const Vector2 lugar) {
            return lugar - Vector2(0.0f, kDesce + kGaveta.y);
        }

        Carimbo mCarimbo;
        DrawTextComponent* mTexto = nullptr;
        Campo::Reserva mLugar;
        int mLidas = 0;
        /// Ha quanto tempo a prova comecou (s); negativo depois da leitura.
        float mIdade = 0.0f;
    };
}

    std::unique_ptr<Poder> CriarLocalStorage(Campo& campo) { return std::make_unique<LocalStorage>(campo); }
}
