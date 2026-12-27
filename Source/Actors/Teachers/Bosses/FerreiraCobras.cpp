//
// A INF 216 na prova final do semestre: a prova da cobra, com macas e rabo (CobrasDaFinal.h).
//

#include "Ferreira.h"

#include <algorithm>
#include <cmath>

#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Scenes/Battle/Battle.h"
#include "../../Player/Player.h"
#include "BossesProjectiles/BossProjectile.h"

#include "FerreiraComum.h"

using namespace FerreiraComum;

namespace {
    /// Dourada: o vermelho, nesta prova, e o tiro que volta.
    constexpr SDL_Color kMaca = {255, 206, 66, 255};
    constexpr SDL_Color kMacaEscura = {176, 98, 20, 255};
    constexpr SDL_Color kFolha = {120, 240, 120, 255};
    constexpr SDL_Color kRabo = {120, 220, 255, 245};
    constexpr SDL_Color kRaboEscuro = {30, 90, 150, 245};
    constexpr SDL_Color kRaboDoOutro = {255, 190, 110, 245};
    constexpr SDL_Color kRaboDoOutroEscuro = {150, 86, 30, 245};
}

void Ferreira::AtualizarAsCobrasDaFinal(const float te) {
    using namespace CobrasDaFinal;
    const RegrasTrocadas::Degrau& g = mDegrauDasRegras;
    const JogosDigitais::Campo campo = CampoPuro();
    const Grade grade = RegrasTrocadas::GradeDo(campo);
    CobrasDaProvaFinal& f = mFinalDasCobras;
    if (mCobras.empty()) {
        for (int k = 0; k < std::max(1, g.cobras); ++k) {
            CobraViva c;
            c.cobra = RegrasTrocadas::CobraNova(k, LinhaDaEntrada(grade), g.comprimentoDaCobra, grade);
            c.entraEm = RegrasTrocadas::kEntraACobra + RegrasTrocadas::kEntreCobras * static_cast<float>(k);
            mCobras.push_back(std::move(c));
        }
    }

    // O rabo segue o caminho de quem joga.
    const std::vector<Player*> alunos = Jogadores();
    for (size_t i = 0; i < alunos.size() && i < f.rabo.size(); ++i) {
        f.trilhas[i].Pisar(alunos[i]->GetPosition(), mRelogio);
        f.pedacos[i] = f.trilhas[i].Atras(f.rabo[i], kEntrePedacos);
    }
    ComerAsMacas(te, grade);
    for (size_t k = 0; k < mCobras.size(); ++k) AndarACobra(k, te, grade);

    // O fogo amigo entre elas: quem bate a cabeca noutra, ou num rabo, explode.
    std::vector<const Cobra*> vivas;
    for (const CobraViva& c : mCobras) vivas.push_back(c.viva ? &c.cobra : nullptr);
    std::vector<size_t> batidas = QuemBateu(vivas);
    for (size_t k = 0; k < mCobras.size(); ++k) {
        if (!mCobras[k].viva) continue;
        const Vector2 cabeca = RegrasTrocadas::CentroDa(mCobras[k].cobra.corpo.front(), campo);
        for (size_t i = 0; i < f.pedacos.size(); ++i) {
            const int onde = OndeBateNoRabo(cabeca, f.pedacos[i]);
            if (onde < 0) continue;
            // O rabo gasta o pedaco em que ela bateu, e os de tras.
            f.rabo[i] = std::min(f.rabo[i], onde);
            f.pedacos[i].resize(std::min(f.pedacos[i].size(), static_cast<size_t>(onde)));
            if (std::find(batidas.begin(), batidas.end(), k) == batidas.end()) batidas.push_back(k);
            break;
        }
    }
    for (const size_t k : batidas) ExplodirACobra(k, te);
    for (const CobraViva& c : mCobras) {
        if (c.viva) DesenharACobra(c);
    }
    DesenharAsMacasEOsRabos(te);
}

void Ferreira::AndarACobra(const size_t k, const float te, const RegrasTrocadas::Grade grade) {
    using namespace CobrasDaFinal;
    const RegrasTrocadas::Degrau& g = mDegrauDasRegras;
    const JogosDigitais::Campo campo = CampoPuro();
    CobraViva& c = mCobras[k];
    if (c.dissolvida) {
        // A onda do Ponto Extra a levou: some inteira e volta, do comeco.
        MatarTodos(c.blocos);
        c = CobraViva{};
        c.cobra = RegrasTrocadas::CobraNova(static_cast<int>(k), LinhaDaEntrada(grade), g.comprimentoDaCobra, grade);
        c.entraEm = te + RegrasTrocadas::kVoltaDaCobra;
    }
    const int vezes = std::min(kVezesMaior, mFinalDasCobras.vezes[std::min(k, mFinalDasCobras.vezes.size() - 1)]);
    const float passo = g.passoDaCobra * std::pow(kVoltaMaisRapida, static_cast<float>(vezes));
    if (!c.viva) {
        AvisarACobra(c, te);
        if (te < c.entraEm) return;
        c.viva = true;
        c.proximoPasso = te + passo;
        c.proximoCrescer = te + g.crescer;
    }
    if (te >= c.proximoPasso) {
        c.proximoPasso = std::max(c.proximoPasso + passo, te);
        // O que ela enxerga: as outras cobras e os rabos; e o que ela quer: a maca, ou quem joga.
        std::vector<Celula> ocupadas, macas;
        for (size_t o = 0; o < mCobras.size(); ++o) {
            if (o != k && mCobras[o].viva) ocupadas.insert(ocupadas.end(), mCobras[o].cobra.corpo.begin(), mCobras[o].cobra.corpo.end());
        }
        for (const auto& rabo : mFinalDasCobras.pedacos) {
            for (const Vector2& p : rabo) ocupadas.push_back(RegrasTrocadas::CelulaDe(p, campo));
        }
        for (const Maca& m : mFinalDasCobras.macas) macas.push_back(m.onde);
        const Vector2 cabeca = RegrasTrocadas::CentroDa(c.cobra.corpo.front(), campo);
        Vector2 perto = PosicaoDoAluno();
        for (const Player* a : Jogadores()) {
            if ((a->GetPosition() - cabeca).LengthSq() < (perto - cabeca).LengthSq()) perto = a->GetPosition();
        }
        CobrasDaFinal::Andar(c.cobra, AlvoDa(c.cobra, RegrasTrocadas::CelulaDe(perto, campo), macas, grade), ocupadas, grade, mSorteio);
        PorOsBlocosDaCobra(c);
    }
    if (te >= c.proximoCrescer) {
        c.proximoCrescer += g.crescer;
        // A que ja passou do maximo comendo macas, ou por voltar maior, fica como esta.
        if (c.cobra.comprimento < g.maximoDaCobra) ++c.cobra.comprimento;
    }
}

void Ferreira::ExplodirACobra(const size_t k, const float te) {
    using namespace CobrasDaFinal;
    const JogosDigitais::Campo campo = CampoPuro();
    const Grade grade = RegrasTrocadas::GradeDo(campo);
    CobraViva& c = mCobras[k];
    Battle* b = Batalha();
    if (b) {
        for (size_t i = 0; i < c.cobra.corpo.size(); i += 2) b->Faiscar(RegrasTrocadas::CentroDa(c.cobra.corpo[i], campo), Hud::Faisca::Derrubada);
        b->Conquistar(kPremioDaBatida);
    }
    for (const Celula& m : EmMacas(c.cobra)) mFinalDasCobras.macas.push_back(Maca{m, te + kDuraAMaca, true});
    MatarTodos(c.blocos);
    int& vezes = mFinalDasCobras.vezes[std::min(k, mFinalDasCobras.vezes.size() - 1)];
    ++vezes;
    c = CobraViva{};
    c.cobra = RegrasTrocadas::CobraNova(static_cast<int>(k), LinhaDaEntrada(grade),
                                        mDegrauDasRegras.comprimentoDaCobra + kVoltaMaior * std::min(vezes, kVezesMaior), grade);
    c.entraEm = te + RegrasTrocadas::kVoltaDaCobra;
    mGlitch = JogosDigitais::kGlitch * 0.5f;
    mClarao = 0.08f;
    mCorDoClarao = kCobra;
    TocarSom("gamer_quebra2.wav");
}

void Ferreira::ComerAsMacas(const float te, const RegrasTrocadas::Grade grade) {
    using namespace CobrasDaFinal;
    CobrasDaProvaFinal& f = mFinalDasCobras;
    const JogosDigitais::Campo campo = CampoPuro();
    const std::vector<Player*> alunos = Jogadores();
    const auto daVez = std::count_if(f.macas.begin(), f.macas.end(), [](const Maca& m) { return !m.deCobra; });
    if (te >= f.proximaMaca && daVez < kMacasNoCampo) {
        f.proximaMaca = te + kEntreMacas;
        std::vector<const Cobra*> cobras;
        for (const CobraViva& c : mCobras) cobras.push_back(c.viva ? &c.cobra : nullptr);
        // Na dupla, uma para cada um.
        const Vector2 perto = alunos.empty() ? PosicaoDoAluno() : alunos[static_cast<size_t>(te / kEntreMacas) % alunos.size()]->GetPosition();
        f.macas.push_back(Maca{NasceAMaca(mSorteio, RegrasTrocadas::CelulaDe(perto, campo), cobras, grade), te + kDuraAMaca * 1.5f, false});
    }
    Battle* b = Batalha();
    f.macas.erase(std::remove_if(f.macas.begin(), f.macas.end(), [&](const Maca& m) {
        if (te >= m.ate) return true;
        const Vector2 onde = RegrasTrocadas::CentroDa(m.onde, campo);
        for (size_t i = 0; i < alunos.size() && i < f.rabo.size(); ++i) {
            if ((alunos[i]->GetPosition() - onde).LengthSq() > kRaioDaMaca * kRaioDaMaca) continue;
            f.rabo[i] = std::min(kMaximoDoRabo, f.rabo[i] + kPedacosPorMaca);
            if (b) {
                b->Conquistar(kPremioDaMaca);
                b->Faiscar(onde, Hud::Faisca::Coleta);
            }
            TocarSom("powerup.wav");
            return true;
        }
        // A cobra tambem come, e cresce.
        for (CobraViva& c : mCobras) {
            if (!c.viva || !Come(c.cobra, m.onde)) continue;
            c.cobra.comprimento = std::min(mDegrauDasRegras.maximoDaCobra + kVoltaMaior * kVezesMaior, c.cobra.comprimento + kCresceComMaca);
            return true;
        }
        return false;
    }), f.macas.end());
}

void Ferreira::DesenharAsMacasEOsRabos(const float te) {
    using namespace CobrasDaFinal;
    const CobrasDaProvaFinal& f = mFinalDasCobras;
    const JogosDigitais::Campo campo = CampoPuro();
    for (const Maca& m : f.macas) {
        // No ultimo segundo ela pisca.
        if (m.ate - te < 1.2f && Aceso(te, 0.09f)) continue;
        const Vector2 o = RegrasTrocadas::CentroDa(m.onde, campo) + Vector2(0.0f, 2.0f * Math::Sin(te * 6.0f + static_cast<float>(m.onde.coluna)));
        if (mLinhas) mLinhas->Clarear(o, 30.0f, SDL_Color{255, 200, 80, 60});
        Preencher(o - Vector2(12.0f, 9.0f), o + Vector2(12.0f, 11.0f), kMacaEscura);
        Preencher(o - Vector2(9.0f, 12.0f), o + Vector2(9.0f, 14.0f), kMacaEscura);
        Preencher(o - Vector2(9.0f, 9.0f), o + Vector2(9.0f, 11.0f), kMaca);
        Preencher(o + Vector2(-7.0f, -7.0f), o + Vector2(-3.0f, -2.0f), SDL_Color{255, 220, 220, 255});
        Preencher(o + Vector2(-1.0f, -17.0f), o + Vector2(2.0f, -9.0f), SDL_Color{120, 74, 40, 255});
        Preencher(o + Vector2(2.0f, -17.0f), o + Vector2(10.0f, -12.0f), kFolha);
    }
    for (size_t i = 0; i < f.pedacos.size(); ++i) {
        const auto& rabo = f.pedacos[i];
        for (size_t k = rabo.size(); k-- > 0;) {
            // O fim dele e mais fino, como o de toda cobra.
            const float l = kPedaco * (k + 3 >= rabo.size() ? 0.62f + 0.12f * static_cast<float>(rabo.size() - 1 - k) : 1.0f);
            Preencher(rabo[k] - Vector2(l, l), rabo[k] + Vector2(l, l), i == 0 ? kRaboEscuro : kRaboDoOutroEscuro);
            Preencher(rabo[k] - Vector2(l - 3.0f, l - 3.0f), rabo[k] + Vector2(l - 3.0f, l - 3.0f), i == 0 ? kRabo : kRaboDoOutro);
        }
    }
}

std::optional<Vector2> Ferreira::MacaDoPiloto(const Vector2 aluno) const {
    // A mais perto que nao tem uma cobra por perto.
    const JogosDigitais::Campo campo = CampoPuro();
    std::optional<Vector2> melhor;
    for (const Maca& m : mFinalDasCobras.macas) {
        const Vector2 onde = RegrasTrocadas::CentroDa(m.onde, campo);
        const bool tomada = std::any_of(mCobras.begin(), mCobras.end(), [&](const CobraViva& c) {
            return c.viva && std::any_of(c.cobra.corpo.begin(), c.cobra.corpo.end(), [&](const RegrasTrocadas::Celula k) {
                return (RegrasTrocadas::CentroDa(k, campo) - onde).Length() < 80.0f;
            });
        });
        if (!tomada && (!melhor || (onde - aluno).Length() < (*melhor - aluno).Length())) melhor = onde;
    }
    return melhor;
}
