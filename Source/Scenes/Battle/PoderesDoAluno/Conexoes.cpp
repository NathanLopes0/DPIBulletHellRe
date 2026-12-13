//
// As conexoes valendo na luta (Aprendizados::Conexoes): cada uma le os avisos do Campo - o que as
// duas pecas fizeram no quadro - e age sobre eles, dentro dos limites dela.
//

#include "Campo.h"

#include <algorithm>
#include <cmath>
#include <vector>

#include "../../../Actors/Player/Player.h"
#include "../../../Actors/Teachers/Boss.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF420.h"

namespace PoderesDoAluno {
namespace {

    namespace C = Aprendizados::Conexoes;

    /// O dourado das conexoes: o mesmo da etiqueta na carta, para o aluno ligar uma coisa a outra.
    constexpr SDL_Color kDourado{255, 214, 0, 255};
    /// O nome da conexao aparece em cima do aluno logo que a luta comeca (s de luta).
    constexpr float kAnuncioEm = 0.6f;

    /// O rumo de 'de' ao professor mais perto; sem professor, para cima.
    Vector2 RumoAoProfessor(const Campo& campo, const Vector2 de) {
        const Boss* alvo = campo.ProfessorMaisPerto(de);
        Vector2 rumo = alvo ? alvo->GetPosition() - de : Vector2(0.0f, -1.0f);
        if (rumo.LengthSq() < 1.0f) rumo = Vector2(0.0f, -1.0f);
        rumo.Normalize();
        return rumo;
    }

    /// O molde das duas: o anuncio do nome no comeco da luta, e nenhuma barra na grade - a conexao
    /// nao esta no caderno.
    class ConexaoEmCampo : public Poder {
    public:
        ConexaoEmCampo(Campo& campo, const Aprendizados::Conexao id) : mId(id), mAnuncio(campo) {}

        void Atualizar(Campo& campo, const float deltaTime) override {
            mAnuncio.Andar(deltaTime);
            if (!mAnunciada && campo.Relogio() >= kAnuncioEm) {
                mAnunciada = true;
                // Uma linha por conexao, para duas nao se cobrirem.
                const float linha = 22.0f * static_cast<float>(mId);
                mAnuncio.Bater("conexão: " + C::Da(mId).nome, campo.Centro() + Vector2(0.0f, -92.0f - linha), kDourado);
            }
            Ler(campo, deltaTime);
        }

        void AntesDasColisoes(Campo& campo) override { Ler(campo, 0.0f); }

        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override { return {}; }

    protected:
        /// Le os avisos do quadro: chamado nas duas fases, e o Campo os esquece depois de cada uma.
        virtual void Ler(Campo& campo, float deltaTime) = 0;

    private:
        Aprendizados::Conexao mId;
        Carimbo mAnuncio;
        bool mAnunciada = false;
    };

    // ---- O desvio 301: o tiro barrado pela grade volta como Duvida no professor ----

    class Desvio final : public ConexaoEmCampo {
    public:
        explicit Desvio(Campo& campo)
            : ConexaoEmCampo(campo, Aprendizados::Conexao::Desvio), mCarimbo(campo),
              mCota(C::Desvio::kMaximo, C::Desvio::kJanela) {}

        void Desenhar(Campo& campo) override {
            // A seta do 301 em cada tiro desviado: de onde ele foi barrado para o professor.
            DrawLinhasComponent& l = campo.Linhas();
            for (const Seta& s : mSetas) {
                const float alfa = std::clamp(1.0f - s.idade / kVidaDaSeta, 0.0f, 1.0f);
                const SDL_Color cor = ComAlfa(kDourado, alfa);
                const Vector2 ponta = s.onde + s.rumo * kSeta;
                const Vector2 lado(-s.rumo.y, s.rumo.x);
                l.Acrescentar(s.onde, ponta, cor);
                l.Acrescentar(s.onde + lado, ponta + lado, cor);
                l.Acrescentar(ponta, ponta - s.rumo * 6.0f + lado * 4.0f, cor);
                l.Acrescentar(ponta, ponta - s.rumo * 6.0f - lado * 4.0f, cor);
            }
        }

    private:
        static constexpr float kSeta = 30.0f;
        static constexpr float kVidaDaSeta = 0.5f;

        void Ler(Campo& campo, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            for (Seta& s : mSetas) s.idade += deltaTime;
            mSetas.erase(std::remove_if(mSetas.begin(), mSetas.end(), [](const Seta& s) { return s.idade > kVidaDaSeta; }),
                         mSetas.end());
            for (const Campo::Aviso& a : campo.Avisos()) {
                if (a.feito != Campo::Feito::Barrou || !mCota.Gastar(campo.Relogio())) continue;
                const Vector2 rumo = RumoAoProfessor(campo, a.onde);
                campo.aluno.DispararExtra(a.onde, rumo);
                mSetas.push_back({a.onde, rumo, 0.0f});
                // Ao lado da seta: em cima dela ficam o "bloqueado" da grade e o carimbo do automato.
                mCarimbo.Bater("301", a.onde + rumo * (0.5f * kSeta) + Vector2(-rumo.y, rumo.x) * 30.0f, kDourado);
                Agiu();
            }
        }

        Carimbo mCarimbo;
        C::Cota mCota;
        struct Seta {
            Vector2 onde;
            Vector2 rumo;
            float idade = 0.0f;
        };
        std::vector<Seta> mSetas;
    };

    // ---- Os dados de treino: o que o automato rejeita reforca o proximo backward() ----

    class DadosDeTreino final : public ConexaoEmCampo {
    public:
        explicit DadosDeTreino(Campo& campo)
            : ConexaoEmCampo(campo, Aprendizados::Conexao::DadosDeTreino), mCarimbo(campo) {}

        void Desenhar(Campo& campo) override {
            // Os dados guardados: um quadradinho cada, numa coluna a esquerda do aluno, como pontos de
            // um conjunto de treino.
            if (mDados <= 0) return;
            DrawLinhasComponent& l = campo.Linhas();
            const Vector2 base = campo.Centro() + Vector2(-38.0f, 10.0f);
            for (int k = 0; k < mDados; ++k) {
                const Vector2 p = base + Vector2(0.0f, -12.0f * static_cast<float>(k));
                Retangulo(l, p - Vector2(3.0f, 3.0f), p + Vector2(3.0f, 3.0f), kDourado);
            }
        }

    private:
        void Ler(Campo& campo, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            for (const Campo::Aviso& a : campo.Avisos()) {
                if (a.feito == Campo::Feito::Rejeitou) {
                    mDados = C::DadosDeTreino::Guardar(mDados, 1);
                } else if (a.feito == Campo::Feito::Retropropagou && mDados > 0) {
                    // As Duvidas a mais saem depois das da retropropagacao, no mesmo passo.
                    mFaltam += mDados;
                    mProxima = Aprendizados::Retropropagacao::kEntreDuvidas *
                               static_cast<float>(Aprendizados::Retropropagacao::kDuvidas);
                    mCarimbo.Bater("+" + std::to_string(mDados) + " treino", campo.Centro() + Vector2(0.0f, -72.0f),
                                   kDourado);
                    mDados = 0;
                    Agiu();
                }
            }
            if (mFaltam <= 0 || deltaTime <= 0.0f) return;
            mProxima -= deltaTime;
            while (mFaltam > 0 && mProxima <= 0.0f) {
                mProxima += Aprendizados::Retropropagacao::kEntreDuvidas;
                --mFaltam;
                const Vector2 de = campo.Centro();
                campo.aluno.DispararExtra(de, RumoAoProfessor(campo, de));
            }
        }

        Carimbo mCarimbo;
        /// Os dados guardados (ate o teto), e as Duvidas a mais que ainda nao sairam.
        int mDados = 0;
        int mFaltam = 0;
        float mProxima = 0.0f;
    };
}

    std::unique_ptr<Poder> CriarConexao(const Aprendizados::Conexao id, Campo& campo) {
        switch (id) {
            case Aprendizados::Conexao::Desvio:        return std::make_unique<Desvio>(campo);
            case Aprendizados::Conexao::DadosDeTreino: return std::make_unique<DadosDeTreino>(campo);
        }
        return nullptr;
    }
}
