//
// O cache (o combo de movimento, S12) valendo na luta: os poderes de movimento andam o relogio 30% mais
// depressa fora da vez (Aprendizados::RelogioDoPoder::naEspera), e o aluno guarda os lugares por onde
// passou sem ser acertado - um a cada 0,5 s, ate oito. Armado, o acerto vira cache hit: o aluno volta ao
// lugar guardado mais livre, e o acerto nao conta. Desarmado, levar tiro invalida o cache.
//

#include "Campo.h"

#include <vector>

#include "../../../Actors/Player/Player.h"
#include "../../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../../Components/ColliderComponents/CircleColliderComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/RigidBodyComponent.h"
#include "../../../Curso/Aprendizados/Poderes/CombosEmCampo.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::Cache;

    /// O lugar guardado na tela: um quadradinho deste meio lado (px).
    constexpr float kQuadrado = 4.0f;
    /// O traco do salto fica na tela este tempo (s).
    constexpr float kVidaDoSalto = 0.4f;
    /// O acerto que virou cache hit: a protecao curta, como a do ECC - o tiro que encostou nao acerta
    /// de novo no quadro seguinte (s).
    constexpr float kProtecao = 0.5f;

    class Cache final : public Poder {
    public:
        explicit Cache(Campo& campo) : mCarimbo(campo) {}

        void Reger(Campo& /*campo*/, const std::vector<Poder*>& classe) override {
            for (Poder* p : classe) p->Relogio().naEspera = kNaEspera;
        }

        void Atualizar(Campo& campo, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            if (mSalto >= 0.0f && (mSalto += deltaTime) > kVidaDoSalto) mSalto = -1.0f;
            mDesde += deltaTime;
            if (mDesde < kEntreLugares) return;
            mDesde = 0.0f;
            mLugares.push_back(campo.aluno.GetPosition());
            if (static_cast<int>(mLugares.size()) > kLugares) mLugares.erase(mLugares.begin());
        }

        /// Armado, o acerto vira cache hit: o aluno volta ao lugar guardado mais livre, longe de onde o
        /// tiro pegou (Aprendizados::Cache::Destino), e o acerto nao conta.
        bool DesfazerOAcerto(Campo& campo) override {
            if (mLugares.empty() || !Armado(Agora(), mUltimo)) return false;
            const Vector2 c = campo.Centro();
            // Os lugares guardados sao a posicao do aluno; a conta e com o centro dele, como a dos tiros.
            const Vector2 aoCentro = c - campo.aluno.GetPosition();
            std::vector<Vector2> centros;
            centros.reserve(mLugares.size());
            for (const Vector2& lugar : mLugares) centros.push_back(lugar + aoCentro);
            std::vector<Vector2> tiros;
            for (const BossProjectile* p : campo.Perigos()) {
                const auto* colisor = p->GetComponent<CircleColliderComponent>();
                tiros.push_back(colisor ? colisor->GetCenter() : p->GetPosition());
            }
            // O lugar numa zona da arena e como o que tem um tiro em cima.
            for (const Vector2& centro : centros) {
                if (campo.EmZona(centro)) tiros.push_back(centro);
            }
            const int destino = Destino(centros, c, tiros);
            if (destino < 0) return false;
            const auto k = static_cast<size_t>(destino);
            mDe = c;
            mPara = centros[k];
            mSalto = 0.0f;
            mUltimo = Agora();
            campo.aluno.SetPosition(mLugares[k]);
            if (auto* corpo = campo.aluno.GetComponent<RigidBodyComponent>()) corpo->SetVelocity(Vector2::Zero);
            // O acerto nao houve: sem o pisca de quem apanhou (Colisoes ja o ligou), so a protecao curta.
            campo.aluno.DefinirInvencivel(false);
            campo.aluno.Proteger(kProtecao);
            mCarimbo.Bater("cache hit", mPara + Vector2(0.0f, -50.0f), campo.Cor());
            campo.Tocar("toque.wav", 50);
            return true;
        }

        /// Levar tiro sem cache hit invalida o cache: os lugares guardados se vao.
        void AoSerAcertado(Campo& /*campo*/) override {
            mLugares.clear();
            mDesde = 0.0f;
        }

        void Desenhar(Campo& campo) override {
            DrawLinhasComponent& l = campo.Linhas();
            const Vector2 aoCentro = campo.Centro() - campo.aluno.GetPosition();
            const bool armado = Armado(Agora(), mUltimo);
            // As linhas do cache: um quadradinho por lugar guardado, o mais novo mais claro, e todos
            // mais claros armado.
            const auto n = static_cast<float>(mLugares.size());
            for (size_t k = 0; k < mLugares.size(); ++k) {
                const Vector2 m = mLugares[k] + aoCentro;
                const float u = static_cast<float>(k + 1) / n;
                const SDL_Color cor = ComAlfa(campo.Cor(), (armado ? 0.35f : 0.15f) + 0.45f * u);
                Retangulo(l, m - Vector2(kQuadrado, kQuadrado), m + Vector2(kQuadrado, kQuadrado), cor);
            }
            // O salto: um traco de onde estava ate o lugar, sumindo.
            if (mSalto >= 0.0f) {
                const float u = 1.0f - mSalto / kVidaDoSalto;
                l.Acrescentar(mDe, mPara, ComAlfa(kBranco, 0.8f * u));
                Circulo(l, mPara, 18.0f + 10.0f * (1.0f - u), ComAlfa(campo.Cor(), u), 16);
            }
        }

        /// Cheia armado; enchendo ate armar.
        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            return EmT(Agora(), mUltimo);
        }

    private:
        Carimbo mCarimbo;
        /// Os lugares guardados (a posicao do aluno), do mais velho ao mais novo.
        std::vector<Vector2> mLugares;
        float mDesde = 0.0f;
        /// O ultimo cache hit (s do relogio do poder); negativo antes do primeiro.
        float mUltimo = -1.0f;
        /// O salto na tela: de onde, para onde (centros), e ha quanto tempo (s); negativo sem salto.
        Vector2 mDe;
        Vector2 mPara;
        float mSalto = -1.0f;
    };
}

    std::unique_ptr<Poder> CriarCache(Campo& campo) { return std::make_unique<Cache>(campo); }
}
