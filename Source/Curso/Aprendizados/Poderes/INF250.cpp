//
// As regras dos poderes da INF 250, o Ricardo (INF250.h).
//

#include "INF250.h"

#include <algorithm>
#include <cmath>

namespace Aprendizados {

    // ---- O pipeline ----

    const char* Pipeline::Estagio(const int k) {
        static const char* const kNomes[kEstagios] = {"IF", "ID", "EX", "MEM", "WB"};
        return (k >= 0 && k < kEstagios) ? kNomes[k] : "";
    }

    int Pipeline::Encher(const int estagios) {
        return std::clamp(estagios + 1, 0, kEstagios);
    }

    bool Pipeline::Duvida(Estado& e) {
        e.semDuvida = 0.0f;
        e.estagios = Encher(e.estagios);
        if (e.estagios < kEstagios) return false;
        return ++e.cheias % kCadaQuantas == 0;
    }

    void Pipeline::SemDuvida(Estado& e, const float dt) {
        if (e.estagios <= 0) return;
        e.semDuvida += dt;
        if (e.semDuvida < kBolha) return;
        --e.estagios;
        e.semDuvida = 0.0f;
        e.cheias = 0;
    }

    bool Pipeline::Hazard(Estado& e) {
        const bool havia = e.estagios > 0;
        e = Estado{};
        return havia;
    }

    // ---- A predicao de desvio ----

    bool Predicao::Preve(const int n) {
        return n >= 0 && n % 4 == 3;
    }

    Vector2 Predicao::Encontro(const Vector2 de, const Vector2 alvo, const Vector2 velocidade, const float rapidez) {
        // |alvo + v t - de| = rapidez t: a t^2 + b t + c = 0, com o menor t positivo.
        const Vector2 r = alvo - de;
        const float a = velocidade.LengthSq() - rapidez * rapidez;
        const float b = 2.0f * Vector2::Dot(r, velocidade);
        const float c = r.LengthSq();
        float t = -1.0f;
        if (std::fabs(a) < 1e-6f) {
            if (std::fabs(b) > 1e-6f) t = -c / b;
        } else {
            const float delta = b * b - 4.0f * a * c;
            if (delta >= 0.0f) {
                const float raiz = std::sqrt(delta);
                const float t1 = (-b - raiz) / (2.0f * a);
                const float t2 = (-b + raiz) / (2.0f * a);
                const float menor = std::min(t1, t2);
                const float maior = std::max(t1, t2);
                t = menor > 0.0f ? menor : maior;
            }
        }
        if (t <= 0.0f) return alvo;
        return alvo + velocidade * t;
    }

    Vector2 Predicao::Media(const Vector2 media, const Vector2 passo, const float dt) {
        if (dt <= 0.0f) return media;
        if (passo.LengthSq() > kSalto * kSalto) return Vector2::Zero;
        const float peso = std::min(1.0f, dt / kMedia);
        return media + (passo * (1.0f / dt) - media) * peso;
    }

    // ---- O overclock ----

    bool Overclock::ProfessorAnda(const float t) { return std::fmod(t, kCiclo) < kLento * kCiclo; }

    void Overclock::Clock::ComecarDeUm() {
        mComeca = kMinimo + kPorRaspao;
        mGhz = std::max(mGhz, mComeca);
    }

    bool Overclock::Clock::Raspou() {
        if (mDescanso.Valendo()) return false;
        mGhz = std::min(kMaximo, mGhz + kPorRaspao);
        if (mGhz < kMaximo) return false;
        mGhz = mComeca;
        mTurbo = kTurbo;
        mDescanso.Comecar();
        return true;
    }

    void Overclock::Clock::Andar(const float dt) {
        mTurbo = std::max(0.0f, mTurbo - dt);
        mDescanso.Andar(dt);
    }

    void Overclock::Clock::Esquentar() {
        if (!NoTurbo()) mGhz = mComeca + (mGhz - mComeca) / 2.0f;
    }

    Recarga Overclock::Clock::NaGrade() const {
        if (mDescanso.Valendo()) return mDescanso.NaGrade();
        return {false, (mGhz - kMinimo) / (kMaximo - kMinimo)};
    }

    // ---- O ECC ----

    bool Ecc::Armado(const float t, const float ultima) {
        return t >= (ultima < 0.0f ? kPrimeiro : ultima + kRecarga);
    }

    Recarga Ecc::EmT(const float t, const float ultima) {
        if (ultima >= 0.0f && t - ultima < kCorrigindo) return {true, std::clamp(1.0f - (t - ultima) / kCorrigindo, 0.0f, 1.0f)};
        if (Armado(t, ultima)) return {false, 1.0f};
        return ultima < 0.0f ? Enchendo(0.0f, kPrimeiro, t) : Enchendo(ultima + kCorrigindo, ultima + kRecarga, t);
    }

    // ---- O DMA ----

    bool Dma::NoBarramento(const Vector2 onde, const Vector2 aluno, const Vector2 professor) {
        const Vector2 faixa = professor - aluno;
        const float inteira = faixa.LengthSq();
        const float u = inteira > 0.0f ? std::clamp(Vector2::Dot(onde - aluno, faixa) / inteira, 0.0f, 1.0f) : 0.0f;
        return (onde - (aluno + faixa * u)).LengthSq() <= kMeiaFaixa * kMeiaFaixa;
    }

    Vector2 Dma::Transferir(const Vector2 onde, const Vector2 velocidade, const Vector2 aluno, const float dt) {
        const Vector2 falta = aluno - onde;
        const float distancia = falta.Length();
        if (distancia < 1.0f) return Vector2::Zero;
        const Vector2 quer = falta * (kRapidez / distancia);
        const Vector2 muda = quer - velocidade;
        const float quanto = muda.Length();
        const float cabe = kVira * std::max(0.0f, dt);
        if (distancia <= kPerto || quanto <= cabe) return quer;
        return velocidade + muda * (cabe / quanto);
    }
}
