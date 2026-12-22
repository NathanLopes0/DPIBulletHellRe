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

    /// O clarao da letra lida: quanto dura (s) e ate onde abre (px); o do arranque abre mais.
    constexpr float kVidaDoClarao = 0.3f;
    constexpr float kClaraoDaLetra = 20.0f;
    constexpr float kClaraoDoArranque = 56.0f;

    /// Um 'a' em traco, como em letra de codigo: o bojo e a haste.
    void LetraA(DrawLinhasComponent& l, const Vector2 onde, const SDL_Color cor) {
        Circulo(l, onde + Vector2(-1.5f, 1.0f), 5.5f, cor, 10);
        Grossa(l, onde + Vector2(4.5f, -5.5f), onde + Vector2(4.5f, 6.5f), 2.5f, cor);
    }

    class Kleene final : public Poder {
    public:
        explicit Kleene(Campo& campo) : mFecho(campo.Texto(22, 50)) {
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
            mDesdeALetra += deltaTime;
            mDesdeOArranque += deltaTime;
            while (static_cast<int>(mLetras.size()) < mPalavra.letras) {
                mLetras.push_back(campo.Centro());
                mDesdeALetra = 0.0f;
            }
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
            if (mArrancando && !antes) {
                Agiu();
                mDesdeOArranque = 0.0f;
            }
        }

        void Desenhar(Campo& campo) override {
            DrawLinhasComponent& l = campo.Linhas();
            const SDL_Color cor = mArrancando ? kBranco : Campo::Cor(220);
            // A palavra: as letras ligadas, na ordem em que foram lidas, e a ultima ligada ao aluno.
            for (std::size_t k = 0; k < mLetras.size(); ++k) {
                const Vector2 ate = k + 1 < mLetras.size() ? mLetras[k + 1] : campo.Centro();
                l.Acrescentar(mLetras[k], ate, Campo::Cor(110));
                LetraA(l, mLetras[k], cor);
            }
            if (!mLetras.empty()) Clarao(l, mLetras.back(), kClaraoDaLetra, mDesdeALetra / kVidaDoClarao, Campo::Cor());
            Clarao(l, campo.Centro(), kClaraoDoArranque, mDesdeOArranque / kVidaDoClarao, kBranco);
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
        /// Onde cada letra da palavra foi lida, e ha quanto tempo (s) veio a ultima e o arranque.
        std::vector<Vector2> mLetras;
        float mDesdeALetra = kVidaDoClarao;
        float mDesdeOArranque = kVidaDoClarao;
        struct Apagando {
            Vector2 onde;
            float idade = 0.0f;
        };
        std::vector<Apagando> mApagando;
    };
}

    std::unique_ptr<Poder> CriarKleene(Campo& campo) { return std::make_unique<Kleene>(campo); }
}
