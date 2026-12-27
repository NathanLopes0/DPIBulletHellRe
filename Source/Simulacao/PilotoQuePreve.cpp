//
// O piloto que preve.
//

#include "PilotoQuePreve.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <new>
#include <thread>

#if defined(__unix__) || defined(__APPLE__)
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>
#define DPI_TEM_FORK 1
#endif

#include "../Actors/Player/Player.h"
#include "../Actors/Teachers/Boss.h"
#include "../Motor/Game.h"
#include "../Scenes/Battle/Battle.h"

namespace {
    constexpr int kQuadrosPorOrdem = 12;
    /// Quanto custa, na escolha, cada acerto sofrido, alem da nota que ele ja tira: o bonus da fase limpa que
    /// se perde, e o 100, que acaba no terceiro.
    constexpr double kMedoDoAcerto = 8.0;
    /// Quanto vale a nota chegar cedo: a media da nota ao longo da jogada, alem da do fim.
    constexpr double kPressa = 0.1;
    /// O que vale perder a luta.
    constexpr float kPerdeu = -1000.0f;
}

PilotoQuePreve::PilotoQuePreve(Game& jogo)
    : mJogo(jogo), mSorteio(jogo.ConfiguracaoDaSimulacao().semente.value_or(1u)) {
    const auto& c = jogo.ConfiguracaoDaSimulacao();
    mProcessos = static_cast<std::size_t>(c.processos > 0 ? c.processos
                                                         : std::max(1, static_cast<int>(std::thread::hardware_concurrency())));
#ifdef DPI_TEM_FORK
    void* memoria = mmap(nullptr, sizeof(Resultado) * static_cast<std::size_t>(c.jogadas), PROT_READ | PROT_WRITE,
                         MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    if (memoria != MAP_FAILED) mResultados = static_cast<Resultado*>(memoria);
#endif
    if (!mResultados) SDL_Log("SIMULACAO: o piloto que preve nao funciona neste sistema; ele joga como o esquiva.");
}

Battle* PilotoQuePreve::Luta() const {
    auto* luta = dynamic_cast<Battle*>(mJogo.GetScene());
    return luta && luta->EmCombate() && luta->JogadorEm(0) ? luta : nullptr;
}

const PilotoQuePreve::Ordem& PilotoQuePreve::Agora() const {
    static const Ordem doEsquiva{Vector2::Zero, true, true, true, false};
    return mOrdem < mJogada.size() ? mJogada[mOrdem] : doEsquiva;
}

void PilotoQuePreve::AntesDoQuadro() {
    const Battle* luta = Luta();
    if (!luta || !mResultados) return;
    if (!mJogada.empty() && ++mQuadroDaOrdem < kQuadrosPorOrdem) return;
    if (mPrevista >= 0.0f && std::fabs(luta->NotaAtual() - mPrevista) > 0.001f) ++mDesvios;
    Decidir(*luta);
    mOrdem = 0;
    mQuadroDaOrdem = 0;
}

PilotoQuePreve::Ordem PilotoQuePreve::Sortear(const Battle& luta) {
    std::uniform_real_distribution<float> u(0.0f, 1.0f);
    const SDL_FRect c = luta.GetPlayfieldBounds();
    const Vector2 eu = luta.JogadorEm(0)->GetPosition();
    Ordem o;
    const float qual = u(mSorteio);
    if (qual < 0.2f) {
        o.segueOChefe = true;
    } else if (qual < 0.55f) {
        // Perto de onde esta.
        o.alvo = eu + Vector2((u(mSorteio) - 0.5f) * 300.0f, (u(mSorteio) - 0.5f) * 300.0f);
    } else if (qual < 0.75f && luta.Chefe()) {
        // Embaixo do professor, a alguma distancia.
        o.alvo = luta.Chefe()->GetPosition() + Vector2((u(mSorteio) - 0.5f) * 80.0f, 60.0f + u(mSorteio) * 400.0f);
    } else {
        o.alvo = Vector2(c.x + u(mSorteio) * c.w, c.y + u(mSorteio) * c.h);
    }
    o.alvo = Vector2(std::clamp(o.alvo.x, c.x, c.x + c.w), std::clamp(o.alvo.y, c.y, c.y + c.h));
    o.desvia = u(mSorteio) < 0.6f;
    o.atira = u(mSorteio) >= 0.1f;
    o.gasta = u(mSorteio) < 0.05f;
    return o;
}

PilotoQuePreve::Jogada PilotoQuePreve::JogadaNova(const Battle& luta) {
    const auto quantas = static_cast<std::size_t>(std::max(1, mJogo.ConfiguracaoDaSimulacao().adiante / kQuadrosPorOrdem));
    Jogada j;
    while (j.size() < quantas) {
        const Ordem o = Sortear(luta);
        const std::size_t dura = std::uniform_int_distribution<std::size_t>(1, quantas)(mSorteio);
        for (std::size_t k = 0; k < dura && j.size() < quantas; ++k) {
            j.push_back(o);
            if (k > 0) j.back().gasta = false;
        }
    }
    return j;
}

PilotoQuePreve::Jogada PilotoQuePreve::Mudar(const Battle& luta, const Jogada& de) {
    Jogada j = de;
    const auto sorteia = [&](const std::size_t a, const std::size_t b) {
        return std::uniform_int_distribution<std::size_t>(a, b)(mSorteio);
    };
    const std::size_t desde = sorteia(0, j.size() - 1);
    const std::size_t ate = sorteia(desde + 1, j.size());
    Ordem o = Sortear(luta);
    // Metade das vezes, so entorta o caminho que ja tinha.
    if (!j[desde].segueOChefe && sorteia(0, 1) == 0) {
        std::normal_distribution<float> n(0.0f, 40.0f);
        const Vector2 antes = j[desde].alvo;
        o = j[desde];
        o.alvo = antes + Vector2(n(mSorteio), n(mSorteio));
    }
    for (std::size_t k = desde; k < ate; ++k) {
        j[k] = o;
        if (k > desde) j[k].gasta = false;
    }
    return j;
}

void PilotoQuePreve::Decidir(const Battle& luta) {
    const auto quantas = static_cast<std::size_t>(mJogo.ConfiguracaoDaSimulacao().jogadas);
    const auto ordens = static_cast<std::size_t>(std::max(1, mJogo.ConfiguracaoDaSimulacao().adiante / kQuadrosPorOrdem));
    Ordem doEsquiva;
    doEsquiva.segueOChefe = true;

    std::vector<Jogada> jogadas;
    // A de antes, sem o pedaco ja jogado, e a do piloto que desvia; o resto, metade novo e metade mudado.
    if (mJogada.size() == ordens) {
        jogadas.push_back(mJogada);
        jogadas.back().erase(jogadas.back().begin());
        jogadas.back().push_back(jogadas.back().empty() ? doEsquiva : jogadas.back().back());
        jogadas.back().back().gasta = false;
    }
    jogadas.emplace_back(ordens, doEsquiva);
    const Jogada antes = jogadas.front();
    while (jogadas.size() < quantas / 2) jogadas.push_back(jogadas.size() % 2 == 0 ? Mudar(luta, antes) : JogadaNova(luta));
    Jogar(jogadas, 0);

    const auto melhores = [&] {
        std::vector<std::size_t> ordem(jogadas.size());
        for (std::size_t i = 0; i < ordem.size(); ++i) ordem[i] = i;
        // No empate, a primeira: a jogada de antes.
        std::stable_sort(ordem.begin(), ordem.end(),
                         [&](const std::size_t a, const std::size_t b) { return mResultados[a].valor > mResultados[b].valor; });
        return ordem;
    };
    // As duas levas seguintes mudam as melhores.
    for (const std::size_t ate : {quantas * 3 / 4, quantas}) {
        const std::vector<std::size_t> ordem = melhores();
        const std::size_t desde = jogadas.size();
        while (jogadas.size() < ate) jogadas.push_back(Mudar(luta, Jogada(jogadas[ordem[jogadas.size() % std::min<std::size_t>(3, ordem.size())]])));
        Jogar(jogadas, desde);
    }
    const std::size_t melhor = melhores().front();
    mJogada = jogadas[melhor];
    mPrevista = mResultados[melhor].acabou ? -1.0f : mResultados[melhor].notaDaPrimeira;
}

void PilotoQuePreve::Jogar(const std::vector<Jogada>& jogadas, const std::size_t desde) {
#ifdef DPI_TEM_FORK
    std::size_t abertos = 0;
    const auto esperarUm = [&] {
        if (waitpid(-1, nullptr, 0) > 0) --abertos;
        else abertos = 0;
    };
    for (std::size_t i = desde; i < jogadas.size(); ++i) {
        // A copia que cair no meio conta como luta perdida.
        mResultados[i] = Resultado{kPerdeu * 2.0f, 0.0f, true};
        if (abertos >= mProcessos) esperarUm();
        const pid_t quem = fork();
        if (quem == 0) NaCopia(jogadas[i], mResultados[i]);
        if (quem > 0) ++abertos;
    }
    while (abertos > 0) esperarUm();
#else
    (void)jogadas;
    (void)desde;
#endif
}

void PilotoQuePreve::NaCopia(const Jogada& jogada, Resultado& resultado) {
    mCopia = &resultado;
    mJogada = jogada;
    mSofridosAntes = Luta()->AcertosSofridos();
    for (mOrdem = 0; mOrdem < mJogada.size(); ++mOrdem) {
        for (int q = 0; q < kQuadrosPorOrdem; ++q) {
            mJogo.AndarSemDesenhar();
            const Battle* luta = Luta();
            if (!luta) AcabarACopia(0.0f, mSofridosAntes, false);
            mSoma += static_cast<double>(luta->NotaAtual());
            ++mQuadrosDaCopia;
        }
        if (mOrdem == 0) resultado.notaDaPrimeira = Luta()->NotaAtual();
    }
    const Battle* luta = Luta();
    // Acima do 100, a extra ainda diz qual jogada foi melhor.
    const double nota = static_cast<double>(luta->NotaComAExtra());
    resultado.valor = static_cast<float>(nota + kPressa * mSoma / mQuadrosDaCopia -
                                         kMedoDoAcerto * (luta->AcertosSofridos() - mSofridosAntes));
    resultado.acabou = false;
#ifdef DPI_TEM_FORK
    _exit(0);
#else
    std::abort();
#endif
}

void PilotoQuePreve::AcabarACopia(const float nota, const int sofridos, const bool aprovado) {
    const double media = mQuadrosDaCopia > 0 ? mSoma / mQuadrosDaCopia : static_cast<double>(nota);
    mCopia->valor = aprovado ? static_cast<float>(static_cast<double>(nota) + kPressa * media - kMedoDoAcerto * (sofridos - mSofridosAntes))
                             // Perder mais tarde ainda e melhor que perder agora.
                             : kPerdeu + static_cast<float>(mQuadrosDaCopia);
    mCopia->acabou = true;
#ifdef DPI_TEM_FORK
    _exit(0);
#else
    std::abort();
#endif
}
