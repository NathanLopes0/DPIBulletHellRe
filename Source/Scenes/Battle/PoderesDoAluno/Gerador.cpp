//
// O gerador (INF 340, o Luizinho) valendo na luta: com o foco segurado, a cada segundo um yield devolve o
// proximo termo da sequencia de Fibonacci, em Duvidas no professor. Solto o foco, ele lembra onde parou.
//

#include "FocoEmCampo.h"

#include <string>

#include "../../../Actors/Player/Player.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF340.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::Gerador;

    /// A sequencia no andar dela em cima do aluno, uma coluna por termo, da altura dele: o vao entre as colunas,
    /// a largura, e a altura de cada Duvida (px).
    constexpr float kEntreColunas = 10.0f;
    constexpr float kColuna = 7.0f;
    constexpr float kPorDuvida = 2.5f;
    constexpr float kAltura = 8.0f * kPorDuvida;

    class Gerador final : public PoderDoFoco {
    public:
        explicit Gerador(Campo& campo)
            : PoderDoFoco(campo),
              mLugar(campo.Reservar(Campo::Lado::EmCima, kEntreColunas * static_cast<float>(kTermos), kAltura + 5.0f, Campo::Vez::Sempre)) {}

        void Desenhar(Campo& campo) override {
            const std::optional<Vector2> lugar = campo.Onde(mLugar);
            if (!Segurando() || !lugar) return;
            DrawLinhasComponent& l = campo.Linhas();
            const Vector2 c = *lugar - Vector2(0.5f * kEntreColunas * static_cast<float>(kTermos - 1), 0.0f);
            const int daVez = mTermo % kTermos;
            for (int k = 0; k < kTermos; ++k) {
                const float altura = kPorDuvida * static_cast<float>(Termo(k));
                const Vector2 pe = c + Vector2(kEntreColunas * static_cast<float>(k), 0.0f);
                const Vector2 de = pe - Vector2(0.5f * kColuna, altura), ate = pe + Vector2(0.5f * kColuna, 0.0f);
                if (k < daVez) l.Preencher(de, ate, campo.Cor(200));
                else if (k == daVez) l.Preencher(pe - Vector2(0.5f * kColuna, altura * mConta.Fracao()), ate, campo.Cor(230));
                Retangulo(l, de, ate, campo.Cor(k == daVez ? 200 : 90));
            }
        }

        /// Puxado por uma conexao, list(g): a sequencia inteira, um termo atras do outro.
        void AgirAgora(Campo& campo) override {
            mLista = 0;
            mProximo = 0.0f;
            Carimbar(campo, "list(g)");
            Agiu();
        }

        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            if (mLista < kTermos) return {true, 1.0f - static_cast<float>(mLista) / static_cast<float>(kTermos)};
            return {false, mConta.Fracao()};
        }

    private:
        void NoFoco(Campo& campo, const float segundos) override {
            mConta.Andar(segundos);
            if (!mConta.Cheia()) return;
            mConta.Esvaziar();
            const int n = Termo(mTermo++);
            Devolver(campo, n);
            Carimbar(campo, "yield " + std::to_string(n));
            Agiu();
        }

        void Andar(Campo& campo, const float deltaTime) override {
            if (mLista >= kTermos) return;
            mProximo -= deltaTime;
            while (mLista < kTermos && mProximo <= 0.0f) {
                mProximo += kEntreTermos;
                Devolver(campo, Termo(mLista++));
            }
        }

        /// 'n' Duvidas em leque, no rumo do professor.
        void Devolver(Campo& campo, const int n) {
            const Vector2 de = campo.Centro();
            const Vector2 rumo = campo.RumoAoProfessor(de);
            for (int k = 0; k < n; ++k) {
                const float graus = kGraus * (static_cast<float>(k) - 0.5f * static_cast<float>(n - 1));
                const float s = Math::Sin(Math::ToRadians(graus)), co = Math::Cos(Math::ToRadians(graus));
                campo.aluno.DispararExtra(de, Vector2(rumo.x * co - rumo.y * s, rumo.x * s + rumo.y * co));
            }
            campo.Tocar("toque.wav", 30);
        }

        Campo::Reserva mLugar;
        Aprendizados::Foco::Conta mConta{kEntre};
        /// O proximo termo.
        int mTermo = 0;
        /// O list(g) de uma conexao: o termo da vez (kTermos, nenhum), e em quanto tempo ele sai (s).
        int mLista = kTermos;
        float mProximo = 0.0f;
    };
}

    std::unique_ptr<Poder> CriarGerador(Campo& campo) { return std::make_unique<Gerador>(campo); }
}
