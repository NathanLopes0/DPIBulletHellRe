//
// O fecho de Kleene (INF 331, o Vladimir) valendo na luta: andando para o mesmo lado, a palavra cresce
// - a, aa, aaa -, uma letra a cada 0,4 s, e com quatro o aluno arranca, ate virar ou parar. Virar ou
// parar zera a palavra.
//

#include "Campo.h"

#include <algorithm>
#include <vector>

#include "../../../Actors/Player/Player.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/DrawComponents/DrawTextComponent.h"
#include "../../../Components/RigidBodyComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF331.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::Kleene;

    /// O arranque e renovado a cada quadro por este tempo (s): virar ou parar o acaba logo.
    constexpr float kRenovar = 0.05f;
    /// Quando a palavra zera, as letras do rastro somem neste tempo (s).
    constexpr float kVidaDaLetra = 0.35f;

    /// Um 'a' em traco, como em letra de codigo: o bojo e a haste.
    void LetraA(DrawLinhasComponent& l, const Vector2 onde, const SDL_Color cor) {
        Circulo(l, onde + Vector2(-1.0f, 0.5f), 3.0f, cor, 8);
        l.Acrescentar(onde + Vector2(2.5f, -3.0f), onde + Vector2(2.5f, 3.5f), cor);
    }

    class Kleene final : public Poder {
    public:
        explicit Kleene(Campo& campo) : mFecho(campo.Texto(14, 40)) {
            mFecho->SetText("a*");
            mFecho->SetColor(ParaVector3(kBranco));
        }

        void Atualizar(Campo& campo, const float deltaTime) override {
            for (Apagando& a : mApagando) a.idade += deltaTime;
            mApagando.erase(std::remove_if(mApagando.begin(), mApagando.end(),
                                           [](const Apagando& a) { return a.idade > kVidaDaLetra; }),
                            mApagando.end());
            // A palavra cresce no relogio do poder: com o cache (S12), mais depressa.
            const float t = Agora();
            const float dt = std::max(0.0f, t - mAntes);
            mAntes = t;
            const auto* corpo = campo.aluno.GetComponent<RigidBodyComponent>();
            mPalavra = Ler(mPalavra, corpo ? Direcao(corpo->GetVelocity()) : 0, dt);
            // Zerou: as letras do rastro se apagam; cada letra nova fica onde foi lida.
            if (mPalavra.letras < static_cast<int>(mLetras.size())) {
                for (const Vector2& onde : mLetras) mApagando.push_back({onde, 0.0f});
                mLetras.clear();
            }
            while (static_cast<int>(mLetras.size()) < mPalavra.letras) mLetras.push_back(campo.Centro());
            // O arranque nao soma com outro impulso (Player::Impulsionar): com o de outro valendo - o
            // indice, o overclock -, a palavra espera. Renovar o proprio nao mexe no de ninguem.
            const bool antes = mArrancando;
            mArrancando = false;
            if (Arranca(mPalavra)) {
                Player& aluno = campo.aluno;
                if (!aluno.Impulsionado() || aluno.FatorDoImpulso() == kFator) {
                    aluno.Impulsionar(kRenovar, kFator);
                    mArrancando = true;
                }
            }
            if (mArrancando && !antes) Agiu();
        }

        void Desenhar(Campo& campo) override {
            DrawLinhasComponent& l = campo.Linhas();
            const SDL_Color cor = mArrancando ? kBranco : Campo::Cor(220);
            for (const Vector2& onde : mLetras) LetraA(l, onde, cor);
            for (const Apagando& a : mApagando) LetraA(l, a.onde, ComAlfa(Campo::Cor(220), 1.0f - a.idade / kVidaDaLetra));
            // No arranque, o fecho acende em cima do aluno (acima da fita da maquina de Turing).
            mFecho->SetIsVisible(mArrancando);
            if (mArrancando) mFecho->GetOwner()->SetPosition(campo.Centro() + Vector2(0.0f, -78.0f));
        }

        /// A palavra crescendo ate arrancar; arrancando, acesa.
        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            const float cheia = static_cast<float>(mPalavra.letras) / static_cast<float>(kParaArrancar);
            return {mArrancando, std::min(1.0f, cheia)};
        }

    private:
        DrawTextComponent* mFecho = nullptr;
        Palavra mPalavra;
        float mAntes = 0.0f;
        bool mArrancando = false;
        /// Onde cada letra da palavra foi lida.
        std::vector<Vector2> mLetras;
        struct Apagando {
            Vector2 onde;
            float idade = 0.0f;
        };
        std::vector<Apagando> mApagando;
    };
}

    std::unique_ptr<Poder> CriarKleene(Campo& campo) { return std::make_unique<Kleene>(campo); }
}
