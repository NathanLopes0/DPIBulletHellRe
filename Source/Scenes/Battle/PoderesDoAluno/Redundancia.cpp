//
// A redundancia (o combo de defesa, S12) valendo na luta: o RAID 1, o disco espelhado. Quando um poder
// de defesa e util (Poder::Uteis), o mais vazio dos outros enche metade da recarga (Poder::Encher) - o que
// um disco escreve, o espelho tambem tem -, no maximo um a cada 3 s; e o primeiro acerto da prova e desfeito,
// e depois mais um a cada 20 s.
//

#include "Campo.h"

#include <algorithm>
#include <vector>

#include "../Battle.h"
#include "../../../Actors/Player/Player.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Curso/Aprendizados/Poderes/CombosEmCampo.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::Redundancia;

    /// Quanto o espelho pisca depois de encher os outros (s).
    constexpr float kPisca = 0.5f;
    /// O acerto desfeito: a protecao curta, como a do ECC - o tiro que encostou nao acerta de novo
    /// no quadro seguinte (s).
    constexpr float kProtecao = 0.5f;
    /// Os dois discos, a esquerda do aluno, na altura das pernas: o tamanho, o vao entre eles, e quanto
    /// abaixo do centro dele ficam (px). Embaixo dos pes nao cabem: o aluno anda no chao do campo.
    constexpr float kLargura = 9.0f;
    constexpr float kAltura = 11.0f;
    constexpr float kVao = 4.0f;
    constexpr float kMeioPar = kLargura + kVao / 2.0f;
    constexpr float kAbaixo = 6.0f;

    /// O meio, em cima, do par de discos: na coluna deles, ou, perto da parede, do lado direito,
    /// depois de tudo o que ha la.
    Vector2 OndeOsDiscos(const Campo& campo, const int coluna) {
        const Vector2 c = campo.Centro();
        const SDL_FRect f = campo.batalha.GetPlayfieldBounds();
        const float daEsquerda = campo.aEsquerda.Pe(coluna) + kMeioPar;
        const bool cabe = c.x - daEsquerda - kMeioPar >= f.x;
        return Vector2(cabe ? c.x - daEsquerda : c.x + campo.aDireita.Topo() + kMeioPar, c.y + kAbaixo);
    }

    class Redundancia final : public Poder {
    public:
        explicit Redundancia(Campo& campo) : mCarimbo(campo), mColuna(campo.aEsquerda.Reservar(2.0f * kMeioPar + 5.0f, true)) {}

        void Reger(Campo& /*campo*/, const std::vector<Poder*>& classe) override {
            mClasse = classe;
            mVezes.clear();
            for (const Poder* p : mClasse) mVezes.push_back(p->Uteis());
        }

        void Atualizar(Campo& campo, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            if (mEspelhou >= 0.0f && (mEspelhou += deltaTime) > kPisca) mEspelhou = -1.0f;
            // Quem foi util desde o quadro passado: o mais vazio dos outros enche metade da recarga.
            for (size_t k = 0; k < mClasse.size(); ++k) {
                const int vezes = mClasse[k]->Uteis();
                if (vezes <= mVezes[k]) continue;
                mVezes[k] = vezes;
                if (campo.Relogio() < mProximo) continue;
                std::vector<Aprendizados::Recarga> recargas;
                for (const Poder* p : mClasse) recargas.push_back(p->Recarga(campo));
                const int vazio = MaisVazio(recargas, static_cast<int>(k));
                if (vazio < 0) continue;
                mClasse[static_cast<size_t>(vazio)]->Encher(campo, kEncher);
                mProximo = campo.Relogio() + kEntre;
                if (mEspelhou < 0.0f) mCarimbo.Bater("espelho", OndeOsDiscos(campo, mColuna) + Vector2(0.0f, -14.0f), campo.Cor());
                mEspelhou = 0.0f;
            }
        }

        /// O espelho tinha a copia: o acerto e desfeito, e ela volta kVolta s depois.
        bool DesfazerOAcerto(Campo& campo) override {
            if (!TemACopia(campo)) return false;
            mVolta = campo.Relogio() + kVolta;
            mEspelhou = 0.0f;
            campo.aluno.DefinirInvencivel(false);
            campo.aluno.Proteger(kProtecao);
            mCarimbo.Bater("RAID 1", campo.LugarDoCarimbo(), kBranco);
            campo.Tocar("destrancou.wav");
            return true;
        }

        void Desenhar(Campo& campo) override {
            // Os dois discos espelhados ao lado do aluno: inteiros enquanto o espelho tem a copia, e
            // acesos quando espelham.
            if (!TemACopia(campo) && mEspelhou < 0.0f) return;
            DrawLinhasComponent& l = campo.Linhas();
            const Vector2 c = OndeOsDiscos(campo, mColuna);
            const SDL_Color cor = mEspelhou >= 0.0f ? kBranco : campo.Cor(200);
            for (const float lado : {-1.0f, 1.0f}) {
                const float x0 = c.x + lado * (kVao / 2.0f) - (lado < 0.0f ? kLargura : 0.0f);
                Retangulo(l, Vector2(x0, c.y), Vector2(x0 + kLargura, c.y + kAltura), cor);
                l.Acrescentar(Vector2(x0, c.y + 3.0f), Vector2(x0 + kLargura, c.y + 3.0f), cor);
            }
        }

        /// Enchendo ate o espelho ter a copia de novo; acesa quando espelha.
        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& campo) const override {
            if (mEspelhou >= 0.0f) return {true, 1.0f - mEspelhou / kPisca};
            return {false, std::clamp(1.0f - (mVolta - campo.Relogio()) / kVolta, 0.0f, 1.0f)};
        }

    private:
        [[nodiscard]] bool TemACopia(const Campo& campo) const { return campo.Relogio() >= mVolta; }

        Carimbo mCarimbo;
        int mColuna = 0;
        std::vector<Poder*> mClasse;
        /// As vezes uteis de cada um no quadro passado.
        std::vector<int> mVezes;
        /// Quando o espelho pode encher outro (o relogio da luta).
        float mProximo = 0.0f;
        /// Quando o espelho tem a copia de novo (o relogio da luta): o primeiro acerto ja encontra uma.
        float mVolta = 0.0f;
        float mEspelhou = -1.0f;
    };
}

    std::unique_ptr<Poder> CriarRedundancia(Campo& campo) { return std::make_unique<Redundancia>(campo); }
}
