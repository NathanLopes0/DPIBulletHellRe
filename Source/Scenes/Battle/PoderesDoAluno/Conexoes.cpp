//
// As conexoes valendo na luta (Aprendizados::Conexoes): cada uma le os avisos do Campo - o que as
// duas pecas fizeram no quadro - e age sobre eles, dentro dos limites dela.
//

#include "Campo.h"
#include "TirosDoProfessor.h"

#include <algorithm>
#include <cmath>
#include <optional>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

#include "../Battle.h"
#include "../ProjectileManager.h"
#include "../../../Actors/Player/Player.h"
#include "../../../Actors/Player/PlayerProjectile.h"
#include "../../../Actors/Teachers/Boss.h"
#include "../../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../../Components/ColliderComponents/CircleColliderComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/DrawComponents/DrawTextComponent.h"
#include "../../../Components/RigidBodyComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF220.h"
#include "../../../Curso/Aprendizados/Poderes/INF332.h"
#include "../../../Curso/Aprendizados/Poderes/INF420.h"
#include "../../../Interface/Hud.h"
#include "../../../Interface/QuadroDoSemestre.h"

namespace PoderesDoAluno {
namespace {

    namespace C = Aprendizados::Conexoes;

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

    Vector2 CentroDe(const Actor& quem) {
        const auto* colisor = quem.GetComponent<CircleColliderComponent>();
        return colisor ? colisor->GetCenter() : quem.GetPosition();
    }

    /// O molde de todas: o anuncio do nome no comeco da luta, e nenhuma barra na grade - a conexao
    /// nao esta no caderno.
    /// Na da dupla, uma peca e de cada aluno: ela vale no campo de quem responde, le tambem os avisos do outro, e
    /// uma linha liga os dois no anuncio e a cada vez que ela age.
    class ConexaoEmCampo : public Poder {
    public:
        ConexaoEmCampo(Campo& campo, const Aprendizados::Conexao id, const int linha)
            : mId(id), mLinha(linha), mAnuncio(TextoDoAnuncio(campo)) {}

        /// Uma peca e do outro aluno. Antes da luta.
        void SerDaDupla() { mDaDupla = true; }

        void Atualizar(Campo& campo, const float deltaTime) override {
            mAnuncio.Andar(deltaTime);
            mLigou += deltaTime;
            if (!mAnunciada && campo.Relogio() >= kAnuncioEm) {
                mAnunciada = true;
                // Uma linha por conexao, para duas nao se cobrirem.
                const float linha = 22.0f * static_cast<float>(mLinha);
                const std::string com =
                    mDaDupla ? "conexão com " + QuadroDoSemestre::NomeDoAluno(1 - campo.aluno.Quem()) + ": " : "conexão: ";
                mLigou = 0.0f;
                mAnuncio.Bater(com + C::Da(mId).nome, campo.Centro() + Vector2(0.0f, -92.0f - linha), kDouradoDaConexao);
            }
            LerEMarcar(campo, deltaTime);
        }

        void AntesDasColisoes(Campo& campo) final { LerEMarcar(campo, 0.0f); }

        void Desenhar(Campo& campo) final {
            // Da carta de um para a do outro.
            if (mDaDupla && campo.Parceiro() && mLigou < kVidaDaLinha) {
                Tracejado(campo.Linhas(), campo.Parceiro()->Centro(), campo.Centro(), 9.0f, campo.Relogio() * 160.0f, 3.0f,
                          ComAlfa(kDouradoDaConexao, 1.0f - mLigou / kVidaDaLinha));
            }
            Tracar(campo);
        }

        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override { return {}; }

    protected:
        /// Le os avisos do quadro: chamado nas duas fases, e o Campo os esquece depois de cada uma.
        virtual void Ler(Campo& campo, float deltaTime) = 0;
        /// O desenho dela, nas linhas do campo.
        virtual void Tracar(Campo& campo) = 0;

        [[nodiscard]] bool DaDupla() const { return mDaDupla; }
        /// Os avisos que ela le: os do aluno e, na da dupla, tambem os do outro.
        [[nodiscard]] std::vector<Campo::Aviso> Avisos(const Campo& campo) const {
            std::vector<Campo::Aviso> avisos = campo.Avisos();
            if (mDaDupla) avisos.insert(avisos.end(), campo.AvisosDoParceiro().begin(), campo.AvisosDoParceiro().end());
            return avisos;
        }

    private:
        static constexpr float kVidaDaLinha = 0.6f;

        /// Mais largo que o dos carimbos, e numa linha so: "conexão com J1: balanceamento de carga".
        static DrawTextComponent* TextoDoAnuncio(const Campo& campo) {
            DrawTextComponent* texto = campo.Texto(18, 360);
            texto->SetLarguraDeQuebra(720);
            return texto;
        }

        void LerEMarcar(Campo& campo, const float deltaTime) {
            const int antes = Uteis();
            Ler(campo, deltaTime);
            if (Uteis() != antes) mLigou = 0.0f;
        }

        bool mDaDupla = false;
        /// Ha quanto tempo ela agiu, ou foi anunciada (s).
        float mLigou = kVidaDaLinha;
        Aprendizados::Conexao mId;
        int mLinha;
        Carimbo mAnuncio;
        bool mAnunciada = false;
    };

    // ---- O desvio 301: o tiro barrado pela grade volta como Duvida no professor ----

    class Desvio final : public ConexaoEmCampo {
    public:
        Desvio(Campo& campo, const int linha)
            : ConexaoEmCampo(campo, Aprendizados::Conexao::Desvio, linha), mCarimbo(campo),
              mCota(C::Desvio::kMaximo, C::Desvio::kJanela) {}

        void Tracar(Campo& campo) override {
            // A seta do 301 em cada tiro desviado: de onde ele foi barrado para o professor.
            DrawLinhasComponent& l = campo.Linhas();
            for (const Seta& s : mSetas) {
                const float alfa = std::clamp(1.0f - s.idade / kVidaDaSeta, 0.0f, 1.0f);
                const SDL_Color cor = ComAlfa(kDouradoDaConexao, alfa);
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
            for (const Campo::Aviso& a : Avisos(campo)) {
                if (a.feito != Campo::Feito::Barrou || !mCota.Gastar(campo.Relogio())) continue;
                const Vector2 rumo = RumoAoProfessor(campo, a.onde);
                campo.aluno.DispararExtra(a.onde, rumo);
                mSetas.push_back({a.onde, rumo, 0.0f});
                // Ao lado da seta: em cima dela ficam o "bloqueado" da grade e o carimbo do automato.
                mCarimbo.Bater("301", a.onde + rumo * (0.5f * kSeta) + Vector2(-rumo.y, rumo.x) * 30.0f, kDouradoDaConexao);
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
        DadosDeTreino(Campo& campo, const int linha)
            : ConexaoEmCampo(campo, Aprendizados::Conexao::DadosDeTreino, linha), mCarimbo(campo) {}

        void Tracar(Campo& campo) override {
            // Os dados guardados: um quadradinho cada, numa coluna a esquerda do aluno, como pontos de
            // um conjunto de treino.
            if (mDados <= 0) return;
            DrawLinhasComponent& l = campo.Linhas();
            const Vector2 base = campo.Centro() + Vector2(-38.0f, 10.0f);
            for (int k = 0; k < mDados; ++k) {
                const Vector2 p = base + Vector2(0.0f, -12.0f * static_cast<float>(k));
                Retangulo(l, p - Vector2(3.0f, 3.0f), p + Vector2(3.0f, 3.0f), kDouradoDaConexao);
            }
        }

    private:
        void Ler(Campo& campo, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            for (const Campo::Aviso& a : Avisos(campo)) {
                if (a.feito == Campo::Feito::Rejeitou) {
                    mDados = C::DadosDeTreino::Guardar(mDados, 1);
                } else if (a.feito == Campo::Feito::Retropropagou && mDados > 0) {
                    // As Duvidas a mais saem depois das da retropropagacao, no mesmo passo.
                    mFaltam += mDados;
                    mProxima = Aprendizados::Retropropagacao::kEntreDuvidas *
                               static_cast<float>(Aprendizados::Retropropagacao::kDuvidas);
                    mCarimbo.Bater("+" + std::to_string(mDados) + " treino", campo.LugarDoNomeDaConexao(),
                                   kDouradoDaConexao);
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

    // ---- O await: as Duvidas atiradas no HLT esperam o clock, e resolvem juntas ----

    class Await final : public ConexaoEmCampo {
    public:
        Await(Campo& campo, const int linha)
            : ConexaoEmCampo(campo, Aprendizados::Conexao::Await, linha), mCarimbo(campo) {}

        void Tracar(Campo& campo) override {
            // As que esperam: um anel em cada, e a linha que as junta - uma espera so.
            DrawLinhasComponent& l = campo.Linhas();
            for (std::size_t k = 0; k < mOnde.size(); ++k) {
                Circulo(l, mOnde[k], 15.0f, kDouradoDaConexao, 14);
                if (k > 0) l.Acrescentar(mOnde[k - 1], mOnde[k], ComAlfa(kDouradoDaConexao, 0.45f));
            }
        }

    private:
        void Ler(Campo& campo, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            bool voltou = false;
            for (const Campo::Aviso& a : Avisos(campo)) {
                if (a.feito == Campo::Feito::ClockParou) {
                    mParado = true;
                    mCabem = C::Await::kMaximo;
                } else if (a.feito == Campo::Feito::ClockVoltou) {
                    mParado = false;
                    voltou = true;
                }
            }
            mOnde.clear();
            ProjectileManager* gerente = campo.batalha.GerenteDeProjeteis();
            if (!gerente) return;
            const float t = campo.Relogio();
            int resolvidas = 0;
            std::unordered_set<std::uint64_t> vivas;
            for (const auto& tiro : gerente->GetPlayerProjectiles()) {
                if (!tiro || tiro->GetState() != ActorState::Active || tiro->Dono() != &campo.aluno) continue;
                if (tiro->Murchando()) continue;
                const std::uint64_t id = tiro->Id();
                vivas.insert(id);
                // So as do gatilho, atiradas com o clock parado; a que outro poder ja segura fica com ele.
                const bool nova = mVistas.insert(id).second;
                if (nova && mParado && !tiro->Extra() && mCabem > 0 && campo.Prender(id)) {
                    --mCabem;
                    mEsperam[id] = t;
                }
                const auto it = mEsperam.find(id);
                if (it == mEsperam.end()) continue;
                auto* corpo = tiro->GetComponent<RigidBodyComponent>();
                if (!corpo) continue;
                if (!voltou) {
                    if (t - it->second < C::Await::kVoo) continue;
                    corpo->SetVelocity(Vector2::Zero);
                    mOnde.push_back(tiro->GetPosition());
                    continue;
                }
                const float rapidez = C::Await::kFator * PlayerProjectile::kVelocidade;
                corpo->DefinirVelocidadeMaxima(rapidez);
                corpo->SetVelocity(RumoAoProfessor(campo, tiro->GetPosition()) * rapidez);
                campo.Soltar(id);
                mEsperam.erase(it);
                ++resolvidas;
            }
            for (auto it = mVistas.begin(); it != mVistas.end();) {
                it = vivas.count(*it) ? std::next(it) : mVistas.erase(it);
            }
            for (auto it = mEsperam.begin(); it != mEsperam.end();) {
                if (vivas.count(it->first)) {
                    ++it;
                    continue;
                }
                campo.Soltar(it->first);
                it = mEsperam.erase(it);
            }
            if (resolvidas == 0) return;
            Agiu();
            mCarimbo.Bater("await ×" + std::to_string(resolvidas), campo.LugarDoNomeDaConexao(), kDouradoDaConexao);
        }

        Carimbo mCarimbo;
        bool mParado = false;
        /// Quantas ainda cabem na espera desta vez.
        int mCabem = 0;
        /// As Duvidas ja vistas, e as que esperam: desde quando (s de luta).
        std::unordered_set<std::uint64_t> mVistas;
        std::unordered_map<std::uint64_t, float> mEsperam;
        std::vector<Vector2> mOnde;
    };

    // ---- As que so pedem: um aviso de uma peca vira um pedido a outra ----

    class Pedinte final : public ConexaoEmCampo {
    public:
        /// 'quando' acontece, no maximo tantas vezes por janela, pede 'quanto' de 'pedido'. O 'carimbo' aparece
        /// em cima do aluno.
        struct Regra {
            Campo::Feito quando;
            Campo::Pedido pedido;
            int quanto;
            C::Cota cota;
            const char* carimbo;
        };

        Pedinte(Campo& campo, const Aprendizados::Conexao id, const int linha, Regra regra)
            : ConexaoEmCampo(campo, id, linha), mCarimbo(campo), mRegra(std::move(regra)) {}

        void Tracar(Campo& campo) override {
            // O recado: um anel dourado que sai do aluno para a outra peca.
            if (mIdade >= kVidaDoRecado) return;
            const float u = mIdade / kVidaDoRecado;
            Circulo(campo.Linhas(), campo.Centro(), 20.0f + 26.0f * u, ComAlfa(kDouradoDaConexao, 1.0f - u), 20);
        }

    private:
        static constexpr float kVidaDoRecado = 0.35f;

        void Ler(Campo& campo, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            mIdade += deltaTime;
            const float t = campo.Relogio();
            for (const Campo::Aviso& a : Avisos(campo)) {
                if (a.feito != mRegra.quando || !mRegra.cota.Gastar(t)) continue;
                campo.Pedir(mRegra.pedido, mRegra.quanto);
                mIdade = 0.0f;
                mCarimbo.Bater(mRegra.carimbo, campo.LugarDoNomeDaConexao(), kDouradoDaConexao);
                Agiu();
            }
        }

        Carimbo mCarimbo;
        Regra mRegra;
        float mIdade = kVidaDoRecado;
    };

    // ---- A tabela particionada: a consulta le as bordas do corredor ----

    class TabelaParticionada final : public ConexaoEmCampo {
    public:
        TabelaParticionada(Campo& campo, const int linha)
            : ConexaoEmCampo(campo, Aprendizados::Conexao::TabelaParticionada, linha), mCarimbo(campo) {}

        void Tracar(Campo& campo) override {
            // As duas particoes lidas: as colunas das bordas, apagando com a da consulta.
            if (mIdade >= Aprendizados::Select::kVidaDaColuna) return;
            const float alfa = 0.8f * (1.0f - mIdade / Aprendizados::Select::kVidaDaColuna);
            const SDL_FRect f = campo.batalha.GetPlayfieldBounds();
            for (const float lado : {-1.0f, 1.0f}) {
                const float x = mCorredor + lado * Aprendizados::Particao::kCorredor;
                Retangulo(campo.Linhas(), Vector2(x - Aprendizados::Select::kMeiaColuna, f.y + 2.0f),
                          Vector2(x + Aprendizados::Select::kMeiaColuna, f.y + f.h - 2.0f), ComAlfa(kDouradoDaConexao, alfa));
            }
        }

    private:
        void Ler(Campo& campo, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            mIdade += deltaTime;
            for (const Campo::Aviso& a : Avisos(campo)) {
                if (a.feito == Campo::Feito::CorredorAbriu) {
                    mAberto = true;
                    mCabem = C::TabelaParticionada::kLinhas;
                } else if (a.feito == Campo::Feito::CorredorFechou) {
                    mAberto = false;
                } else if (a.feito == Campo::Feito::Consultou && mAberto) {
                    Consultar(campo, a.onde.x);
                }
            }
        }

        /// Se um corpo em 'x', de raio 'raio', esta numa das bordas do corredor do aluno em 'aluno': na da dupla, o
        /// corredor e em volta do outro, e a coluna da consulta, deste.
        static bool NaBorda(const float aluno, const float x, const float raio) {
            using namespace Aprendizados;
            return Select::NaColuna(aluno - Particao::kCorredor, x, raio) || Select::NaColuna(aluno + Particao::kCorredor, x, raio);
        }

        void Consultar(Campo& campo, const float x) {
            mCorredor = DaDupla() && campo.Parceiro() ? campo.Parceiro()->Centro().x : x;
            mIdade = 0.0f;
            int linhas = 0;
            // O professor numa borda leva, se a coluna do meio ja nao o leu: a consulta alcanca mais, e nao
            // acerta mais de uma vez.
            std::vector<Vector2> respostas;
            for (const Boss* corpo : campo.batalha.Corpos()) {
                if (!corpo || corpo->GetState() != ActorState::Active) continue;
                const auto* colisor = corpo->GetComponent<CircleColliderComponent>();
                const float raio = colisor ? colisor->GetRadius() : 0.0f;
                const Vector2 centro = CentroDe(*corpo);
                if (!Aprendizados::Select::NaColuna(x, centro.x, raio) && NaBorda(mCorredor, centro.x, raio)) respostas.push_back(centro);
            }
            for (const Vector2& centro : respostas) campo.aluno.DispararExtra(centro, Vector2(0.0f, -1.0f));
            linhas += static_cast<int>(respostas.size());
            for (BossProjectile* p : campo.TirosSoltos()) {
                if (mCabem <= 0) break;
                if (!p->Derrubavel()) continue;
                const auto* colisor = p->GetComponent<CircleColliderComponent>();
                const Vector2 onde = CentroDe(*p);
                if (!NaBorda(mCorredor, onde.x, colisor ? colisor->GetRadius() : 0.0f)) continue;
                p->Kill();
                campo.batalha.Faiscar(onde, Hud::Faisca::Derrubada);
                campo.aluno.DispararExtra(onde, RumoAoProfessor(campo, onde));
                --mCabem;
                ++linhas;
            }
            if (linhas == 0) return;
            Agiu();
            mCarimbo.Bater("PARTITION BY", campo.LugarDoNomeDaConexao(), kDouradoDaConexao);
        }

        Carimbo mCarimbo;
        bool mAberto = false;
        /// Quantas linhas ainda cabem neste corredor.
        int mCabem = 0;
        /// O meio do corredor (px).
        float mCorredor = 0.0f;
        float mIdade = 1000.0f;
    };

    // ---- O pop guloso: cada devolvida da pilha vai no derrubavel mais perto ----

    class PopGuloso final : public ConexaoEmCampo {
    public:
        PopGuloso(Campo& campo, const int linha)
            : ConexaoEmCampo(campo, Aprendizados::Conexao::PopGuloso, linha), mCarimbo(campo) {}

        void Tracar(Campo& campo) override {
            // Cada uma com um tracejado ate o que escolheu.
            for (const Escolha& e : mEscolhas) {
                Tracejado(campo.Linhas(), e.de, e.ate, 7.0f, campo.Relogio() * 60.0f, 2.0f, ComAlfa(kDouradoDaConexao, 0.7f));
            }
        }

    private:
        void Ler(Campo& campo, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            for (const Campo::Aviso& a : Avisos(campo)) {
                if (a.feito == Campo::Feito::Devolveu) mDevolvidas.insert(a.duvida);
            }
            mEscolhas.clear();
            ProjectileManager* gerente = campo.batalha.GerenteDeProjeteis();
            if (mDevolvidas.empty() || !gerente) return;
            std::vector<Vector2> derrubaveis;
            for (const BossProjectile* p : campo.TirosSoltos()) {
                if (p->Derrubavel() && !p->Blindado()) derrubaveis.push_back(CentroDe(*p));
            }
            std::unordered_set<std::uint64_t> vivas;
            for (const auto& tiro : gerente->GetPlayerProjectiles()) {
                if (!tiro || tiro->GetState() != ActorState::Active || mDevolvidas.count(tiro->Id()) == 0) continue;
                vivas.insert(tiro->Id());
                auto* corpo = tiro->GetComponent<RigidBodyComponent>();
                // A devolvida e de quem tem a pilha: na da dupla, os poderes do outro tambem a podem segurar.
                const bool presa = campo.Presa(tiro->Id()) || (DaDupla() && campo.Parceiro() && campo.Parceiro()->Presa(tiro->Id()));
                if (!corpo || presa) continue;
                const Vector2 de = tiro->GetPosition();
                const int alvo = Aprendizados::Guloso::Alvo(de, derrubaveis);
                if (alvo < 0) {
                    // Sem nenhum a vista, a que tinha virado volta para o professor.
                    if (mViradas.erase(tiro->Id()) > 0) corpo->SetVelocity(RumoAoProfessor(campo, de) * PlayerProjectile::kVelocidade);
                    continue;
                }
                const Vector2 ate = derrubaveis[static_cast<std::size_t>(alvo)];
                Vector2 rumo = ate - de;
                if (rumo.LengthSq() < 1.0f) continue;
                rumo.Normalize();
                corpo->SetVelocity(rumo * PlayerProjectile::kVelocidade);
                mEscolhas.push_back({de, ate});
                if (!mViradas.insert(tiro->Id()).second) continue;
                Agiu();
                mCarimbo.Bater("min()", de + Vector2(0.0f, -20.0f), kDouradoDaConexao);
            }
            mDevolvidas = vivas;
            for (auto it = mViradas.begin(); it != mViradas.end();) {
                it = vivas.count(*it) ? std::next(it) : mViradas.erase(it);
            }
        }

        struct Escolha {
            Vector2 de;
            Vector2 ate;
        };
        Carimbo mCarimbo;
        /// As devolvidas no ar, e as que ja viraram para um derrubavel.
        std::unordered_set<std::uint64_t> mDevolvidas;
        std::unordered_set<std::uint64_t> mViradas;
        std::vector<Escolha> mEscolhas;
    };

    // ---- A limpeza de dados: os desviados que ficam juntos sao repetidos ----

    class LimpezaDeDados final : public ConexaoEmCampo {
    public:
        LimpezaDeDados(Campo& campo, const int linha)
            : ConexaoEmCampo(campo, Aprendizados::Conexao::LimpezaDeDados, linha), mCarimbo(campo) {}

        void Tracar(Campo& campo) override {
            // O repetido riscado, ligado ao que ficou.
            DrawLinhasComponent& l = campo.Linhas();
            for (const Limpo& s : mLimpos) {
                const float alfa = 1.0f - s.idade / kVida;
                Grossa(l, s.fica, s.sai, 2.0f, ComAlfa(kDouradoDaConexao, alfa));
                Xis(l, s.sai, 7.0f, ComAlfa(kDouradoDaConexao, alfa));
            }
        }

    private:
        static constexpr float kVida = 0.5f;

        void Ler(Campo& campo, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            for (Limpo& s : mLimpos) s.idade += deltaTime;
            mLimpos.erase(std::remove_if(mLimpos.begin(), mLimpos.end(), [](const Limpo& s) { return s.idade >= kVida; }),
                          mLimpos.end());
            bool acabou = false;
            const float t = campo.Relogio();
            for (const Campo::Aviso& a : Avisos(campo)) {
                if (a.feito == Campo::Feito::Desviou && a.tiro) mDesviados[a.tiro] = Lembrado(*a.tiro, t);
                if (a.feito == Campo::Feito::DesviosAcabaram) acabou = true;
            }
            if (!acabou) return;
            std::vector<BossProjectile*> quais;
            std::vector<Vector2> onde;
            for (BossProjectile* p : campo.TirosSoltos()) {
                const auto it = mDesviados.find(p);
                if (it == mDesviados.end() || !it->second.E(*p, t)) continue;
                quais.push_back(p);
                onde.push_back(CentroDe(*p));
            }
            mDesviados.clear();
            int limpos = 0;
            for (const Aprendizados::Distinct::Par& par : Aprendizados::Distinct::Repetidos(onde, C::LimpezaDeDados::kPerto)) {
                if (limpos >= C::LimpezaDeDados::kMaximo) break;
                quais[par.sai]->Kill();
                campo.batalha.Faiscar(onde[par.sai], Hud::Faisca::Dissolvido);
                mLimpos.push_back({onde[par.fica], onde[par.sai], 0.0f});
                ++limpos;
            }
            if (limpos == 0) return;
            Agiu();
            mCarimbo.Bater("dropna()", campo.LugarDoNomeDaConexao(), kDouradoDaConexao);
        }

        struct Limpo {
            Vector2 fica;
            Vector2 sai;
            float idade = 0.0f;
        };
        Carimbo mCarimbo;
        std::unordered_map<const BossProjectile*, Lembrado> mDesviados;
        std::vector<Limpo> mLimpos;
    };

    // ---- O passo a passo: o tiro parado vira derrubavel, e a divisao divide quem o derruba ----

    class PassoAPasso final : public ConexaoEmCampo {
    public:
        PassoAPasso(Campo& campo, const int linha)
            : ConexaoEmCampo(campo, Aprendizados::Conexao::PassoAPasso, linha), mCarimbo(campo) {}

        void Tracar(Campo& campo) override {
            // A mira do depurador no tiro aberto.
            const BossProjectile* p = Aberto(campo);
            if (!p) return;
            const Vector2 c = CentroDe(*p);
            const float r = 17.0f + 2.0f * std::sin(campo.Relogio() * 9.0f);
            for (int k = 0; k < 4; ++k) {
                const float a = 0.25f * Math::TwoPi * static_cast<float>(k);
                const Vector2 rumo(Math::Cos(a), Math::Sin(a));
                Grossa(campo.Linhas(), c + rumo * r, c + rumo * (r + 8.0f), 2.5f, kDouradoDaConexao);
            }
        }

    private:
        void Ler(Campo& campo, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            for (const Campo::Aviso& a : Avisos(campo)) {
                if (a.feito == Campo::Feito::TiroSeguiu) {
                    // Seguiu: volta a ser o tiro que era.
                    if (BossProjectile* p = Aberto(campo)) p->DefinirDerrubavel(false);
                    mAberto = {};
                } else if (a.feito == Campo::Feito::TiroParou && a.tiro && !a.tiro->Derrubavel() && !a.tiro->Blindado()) {
                    a.tiro->DefinirDerrubavel(true);
                    mAberto = Lembrado(*a.tiro, campo.Relogio());
                    mCarimbo.Bater("step into", a.onde + Vector2(0.0f, 28.0f), kDouradoDaConexao);
                    Agiu();
                }
            }
        }

        /// O tiro aberto, se ainda e ele e esta vivo.
        [[nodiscard]] BossProjectile* Aberto(const Campo& campo) const {
            if (!mAberto.tiro) return nullptr;
            for (BossProjectile* p : campo.TirosSoltos()) {
                if (mAberto.E(*p, campo.Relogio())) return p;
            }
            return nullptr;
        }

        Carimbo mCarimbo;
        Lembrado mAberto;
    };

    // ---- A restauracao: o acerto que o snapshot desfaz volta para o professor ----

    class Restauracao final : public ConexaoEmCampo {
    public:
        Restauracao(Campo& campo, const int linha)
            : ConexaoEmCampo(campo, Aprendizados::Conexao::Restauracao, linha), mCarimbo(campo),
              mCota(1, C::Restauracao::kJanela) {}

        void Tracar(Campo& campo) override {
            if (mFaltam > 0) Circulo(campo.Linhas(), mDe, 12.0f, kDouradoDaConexao, 16);
        }

    private:
        void Ler(Campo& campo, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            for (const Campo::Aviso& a : Avisos(campo)) {
                if (a.feito != Campo::Feito::Restaurou || !mCota.Gastar(campo.Relogio())) continue;
                mDe = a.onde;
                mFaltam = C::Restauracao::kDuvidas;
                mProxima = 0.0f;
                mCarimbo.Bater("rollback + backward()", mDe + Vector2(0.0f, -30.0f), kDouradoDaConexao);
                Agiu();
            }
            if (mFaltam <= 0 || deltaTime <= 0.0f) return;
            mProxima -= deltaTime;
            while (mFaltam > 0 && mProxima <= 0.0f) {
                mProxima += C::Restauracao::kEntre;
                --mFaltam;
                campo.aluno.DispararExtra(mDe, RumoAoProfessor(campo, mDe));
            }
        }

        Carimbo mCarimbo;
        C::Cota mCota;
        Vector2 mDe;
        int mFaltam = 0;
        float mProxima = 0.0f;
    };

    // ---- As que sao so dados (Conexoes::Regra): o gatilho age, e a outra peca responde ----

    class Ligacao final : public ConexaoEmCampo {
    public:
        Ligacao(Campo& campo, const Aprendizados::Conexao id, const int linha, const Poder& gatilho, Poder& alvo)
            : ConexaoEmCampo(campo, id, linha), mCarimbo(campo), mRegra(C::Da(id).regra), mGatilho(gatilho), mAlvo(alvo),
              mCota(mRegra.vezes, mRegra.janela), mVistas(Conta()) {}

        void Tracar(Campo& campo) override {
            DrawLinhasComponent& l = campo.Linhas();
            // O recado: um anel dourado que sai do aluno; e, no acerto sem voo, o clarao no professor.
            if (mIdade < kVidaDoRecado) {
                const float u = mIdade / kVidaDoRecado;
                Circulo(l, campo.Centro(), 20.0f + 26.0f * u, ComAlfa(kDouradoDaConexao, 1.0f - u), 20);
                if (mAcertou) Clarao(l, *mAcertou, kClarao, u, kDouradoDaConexao);
            }
            // Os cantos em volta de cada tiro aberto.
            if (mAbertos.empty()) return;
            const float agora = campo.Relogio();
            for (const BossProjectile* p : campo.TirosSoltos()) {
                if (std::none_of(mAbertos.begin(), mAbertos.end(), [&](const Lembrado& a) { return a.E(*p, agora); })) continue;
                const Vector2 centro = CentroDoTiro(*p);
                const float r = RaioDoTiro(*p) + 7.0f;
                for (const float x : {-1.0f, 1.0f}) {
                    for (const float y : {-1.0f, 1.0f}) {
                        const Vector2 canto = centro + Vector2(x * r, y * r);
                        Grossa(l, canto, canto - Vector2(x * 6.0f, 0.0f), 2.0f, kDouradoDaConexao);
                        Grossa(l, canto, canto - Vector2(0.0f, y * 6.0f), 2.0f, kDouradoDaConexao);
                    }
                }
            }
        }

    private:
        static constexpr float kVidaDoRecado = 0.35f;
        static constexpr float kClarao = 34.0f;

        /// O que se conta do gatilho: as vezes dele, ou so as uteis.
        [[nodiscard]] int Conta() const { return mRegra.quando == C::Quando::Serviu ? mGatilho.Uteis() : mGatilho.Vezes(); }

        /// Se o gatilho agiu por conta dele desde a ultima leitura.
        bool Disparou(const Campo& campo) {
            if (mRegra.quando == C::Quando::Gastou) {
                // Na da dupla, so o gasto do outro: o Ponto Extra que este aluno gasta nao e a peca dela.
                const std::vector<Campo::Aviso>& avisos = DaDupla() ? campo.AvisosDoParceiro() : campo.Avisos();
                return std::any_of(avisos.begin(), avisos.end(),
                                   [](const Campo::Aviso& a) { return a.feito == Campo::Feito::Gastou; });
            }
            const int agora = Conta();
            const bool agiu = agora > mVistas;
            mVistas = agora;
            // Quem puxou o gatilho o marcou no campo de quem o tem.
            const Campo& dele = DaDupla() && campo.Parceiro() ? *campo.Parceiro() : campo;
            return agiu && !dele.Puxado(mGatilho);
        }

        void Ler(Campo& campo, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            mIdade += deltaTime;
            Soltar(campo, deltaTime);
            Esquecer(campo);
            // A vez que ficou na fila comeca quando a de agora acaba.
            if (mNaFila && !mAlvo.Recarga(campo).agindo) {
                mNaFila = false;
                FazerAgir(campo);
            }
            // So gasta a cota se a outra peca teve o que fazer.
            const float t = campo.Relogio();
            if (!Disparou(campo) || mCota.Restam(t) <= 0 || !Responder(campo)) return;
            mCota.Gastar(t);
            mIdade = 0.0f;
            mCarimbo.Bater(mRegra.carimbo, campo.LugarDoNomeDaConexao(), kDouradoDaConexao);
            Agiu();
        }

        /// O efeito da regra. Devolve se alguma coisa aconteceu.
        bool Responder(Campo& campo) {
            const int quantos = static_cast<int>(mRegra.quanto);
            const Vector2 de = campo.Centro();
            mAcertou.reset();
            switch (mRegra.efeito) {
                case C::Efeito::Agir:      return FazerAgir(campo);
                case C::Efeito::Encher: {
                    const Aprendizados::Recarga barra = mAlvo.Recarga(campo);
                    if (barra.agindo || barra.cheia >= 1.0f) return false;
                    campo.Puxar(mAlvo);
                    mAlvo.Encher(campo, mRegra.quanto);
                    return true;
                }
                case C::Efeito::Notificar:
                    campo.Pedir(Campo::Pedido::Notificar, 1);
                    return true;
                case C::Efeito::Retornar:
                    campo.Pedir(Campo::Pedido::Retornar, 1);
                    return true;
                case C::Efeito::Estrela:
                    if (!campo.estrelas || !campo.estrelas->Contando()) return false;
                    campo.ContarAcertos(mRegra.quanto);
                    return true;
                case C::Efeito::Rajada:
                    mFaltam += quantos;
                    return true;
                case C::Efeito::Leque: {
                    const Vector2 rumo = campo.RumoAoProfessor(de);
                    for (int k = 0; k < quantos; ++k) {
                        const float grau = C::kGrausDoLeque * (static_cast<float>(k) - 0.5f * static_cast<float>(quantos - 1));
                        const float a = Math::ToRadians(grau);
                        campo.aluno.DispararExtra(de, Vector2(rumo.x * Math::Cos(a) - rumo.y * Math::Sin(a),
                                                              rumo.x * Math::Sin(a) + rumo.y * Math::Cos(a)));
                    }
                    return true;
                }
                case C::Efeito::Grade: {
                    const Hud::Caixa f = campo.DentroDaMoldura();
                    const float coluna = (f.direita - f.esquerda) / static_cast<float>(quantos);
                    for (int k = 0; k < quantos; ++k) {
                        campo.aluno.DispararExtra(Vector2(f.esquerda + coluna * (static_cast<float>(k) + 0.5f), de.y),
                                                  Vector2(0.0f, -1.0f));
                    }
                    return true;
                }
                case C::Efeito::Acertar:
                    mAcertou = campo.Acertar(de, quantos);
                    return mAcertou.has_value();
                case C::Efeito::Abrir:     return Abrir(campo, quantos);
            }
            return false;
        }

        bool FazerAgir(Campo& campo) {
            if (mAlvo.SeuRitmo()) {
                // Ainda na vez dela: a proxima fica na fila, uma so, e a que esta em campo dura mais.
                if (mAlvo.Recarga(campo).agindo) return !std::exchange(mNaFila, true);
                campo.Puxar(mAlvo);
                mAlvo.AgirAgora(campo);
                return true;
            }
            // O que nao tem ritmo age ali mesmo, ou nao tem em que: o disco vazio, nenhum tiro na coluna.
            const int uteis = mAlvo.Uteis();
            const int disparos = campo.aluno.Disparos();
            campo.Puxar(mAlvo);
            mAlvo.AgirAgora(campo);
            return mAlvo.Uteis() != uteis || campo.aluno.Disparos() != disparos;
        }

        bool Abrir(Campo& campo, const int quantos) {
            int abriu = 0;
            for (BossProjectile* p : campo.TirosEmVolta(C::kAlcanceDoAbrir)) {
                if (abriu >= quantos) break;
                if (p->Derrubavel() || p->Blindado()) continue;
                p->DefinirDerrubavel(true);
                mAbertos.emplace_back(*p, campo.Relogio());
                ++abriu;
            }
            return abriu > 0;
        }

        /// As Duvidas da rajada que ainda faltam sair.
        void Soltar(const Campo& campo, const float deltaTime) {
            if (mFaltam <= 0 || deltaTime <= 0.0f) return;
            mProxima -= deltaTime;
            while (mFaltam > 0 && mProxima <= 0.0f) {
                mProxima += C::kEntreDaRajada;
                --mFaltam;
                const Vector2 de = campo.Centro();
                campo.aluno.DispararExtra(de, campo.RumoAoProfessor(de));
            }
            if (mFaltam <= 0) mProxima = 0.0f;
        }

        /// Os abertos que ja sairam do campo.
        void Esquecer(const Campo& campo) {
            if (mAbertos.empty()) return;
            const std::vector<BossProjectile*> soltos = campo.TirosSoltos();
            const float agora = campo.Relogio();
            mAbertos.erase(std::remove_if(mAbertos.begin(), mAbertos.end(), [&](const Lembrado& a) {
                return std::none_of(soltos.begin(), soltos.end(), [&](const BossProjectile* p) { return a.E(*p, agora); });
            }), mAbertos.end());
        }

        Carimbo mCarimbo;
        const C::Regra& mRegra;
        const Poder& mGatilho;
        Poder& mAlvo;
        C::Cota mCota;
        /// Quantas vezes do gatilho ja foram lidas.
        int mVistas;
        /// Uma vez puxada espera a de agora acabar.
        bool mNaFila = false;
        float mIdade = kVidaDoRecado;
        int mFaltam = 0;
        float mProxima = 0.0f;
        std::optional<Vector2> mAcertou;
        std::vector<Lembrado> mAbertos;
    };

    std::unique_ptr<ConexaoEmCampo> Montar(const Aprendizados::Conexao id, Campo& campo, const int linha, Poder& a, Poder& b) {
        using Aprendizados::Conexao;
        using Feito = Campo::Feito;
        using Pedido = Campo::Pedido;
        const C::Descricao& d = C::Da(id);
        if (d.regra.quando != C::Quando::Propria) {
            const bool primeira = d.regra.gatilho == d.a;
            return std::make_unique<Ligacao>(campo, id, linha, primeira ? a : b, primeira ? b : a);
        }
        switch (id) {
            case Conexao::Desvio:             return std::make_unique<Desvio>(campo, linha);
            case Conexao::DadosDeTreino:      return std::make_unique<DadosDeTreino>(campo, linha);
            case Conexao::Await:              return std::make_unique<Await>(campo, linha);
            case Conexao::TabelaParticionada: return std::make_unique<TabelaParticionada>(campo, linha);
            case Conexao::PopGuloso:          return std::make_unique<PopGuloso>(campo, linha);
            case Conexao::LimpezaDeDados:     return std::make_unique<LimpezaDeDados>(campo, linha);
            case Conexao::PassoAPasso:        return std::make_unique<PassoAPasso>(campo, linha);
            case Conexao::Restauracao:        return std::make_unique<Restauracao>(campo, linha);
            case Conexao::TesteDeTuring:
                return std::make_unique<Pedinte>(campo, id, linha,
                    Pedinte::Regra{Feito::Disparou, Pedido::LerCasas, C::TesteDeTuring::kCasas,
                                   C::Cota(1, C::TesteDeTuring::kJanela), "+4 casas"});
            case Conexao::VetorOrdenado:
                return std::make_unique<Pedinte>(campo, id, linha,
                    Pedinte::Regra{Feito::Ordenou, Pedido::Prever, C::VetorOrdenado::kDuvidas,
                                   C::Cota(1, C::VetorOrdenado::kJanela), "previsto"});
            case Conexao::Thrashing:
                return std::make_unique<Pedinte>(campo, id, linha,
                    Pedinte::Regra{Feito::Vazou, Pedido::Descarregar, 1, C::Cota(1, C::Thrashing::kJanela), "thrashing"});
            case Conexao::AddEventListener:
                return std::make_unique<Pedinte>(campo, id, linha,
                    Pedinte::Regra{Feito::Borbulhou, Pedido::Notificar, 1,
                                   C::Cota(1, C::AddEventListener::kJanela), "notify()"});
            default: break;   // as de regra ja sairam
        }
        return nullptr;
    }
}

    std::unique_ptr<Poder> CriarConexao(const Aprendizados::Conexao id, Campo& campo, const int linha, Poder& a, Poder& b,
                                        const bool daDupla) {
        std::unique_ptr<ConexaoEmCampo> conexao = Montar(id, campo, linha, a, b);
        if (conexao && daDupla) conexao->SerDaDupla();
        return conexao;
    }
}
