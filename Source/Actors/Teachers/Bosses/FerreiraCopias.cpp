//
// As copias de quem joga na Fase Final da INF 216: o Ctrl+C, as que o seguem, a fila, e a vez de cada uma
// (TruquesDoMotor.h, CopiasDaFinal.h).
//

#include "Ferreira.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <memory>

#include "../../../Aluno/Cosmeticos.h"
#include "../../../Components/DrawComponents/DrawCopiaComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/DrawComponents/SimboloDaClasse.h"
#include "../../../Curso/Semestre.h"
#include "../../../Interface/Defeito.h"
#include "../../../Interface/Devolutiva.h"
#include "../../../Motor/CaminhosArquivo.h"
#include "../../../Motor/Game.h"
#include "../../../Personagem/ComporPersonagem.h"
#include "../../../Personagem/PersonagensArquivo.h"
#include "../../../Scenes/Battle/Battle.h"
#include "../../../Scenes/EnfeitesDoAluno.h"
#include "../../Player/Player.h"
#include "BossesProjectiles/BossProjectile.h"
#include "PainelDeCodigo.h"

#include "FerreiraComum.h"

using namespace FerreiraComum;

namespace {
    using CopiasDaFinal::Golpe;

    constexpr int kOrdemDaCopia = 99;
    constexpr float kRaioDela = 30.0f;            ///< o que as perguntas acertam
    constexpr float kFalhaSempre = 0.16f;         ///< quanto ela falha quando nada acontece com ela
    constexpr float kRaioDoSimbolo = 9.0f;
    constexpr float kEscalaDaEstrela = 1.9f;
    constexpr float kMostraONome = 0.6f;          ///< quanto o nome fica depois do aviso
    constexpr float kLadoDoXadrez = 26.0f;
    constexpr float kMedeOAluno = 0.12f;          ///< em quanto tempo se mede a velocidade de quem joga
    constexpr float kParado = 40.0f;              ///< abaixo disto (px/s) ele esta parado
    constexpr float kQuaseParada = 120.0f;        ///< e uma Duvida, sem ir a lugar nenhum
    constexpr SDL_Color kBranco{255, 255, 255, 255};
    constexpr SDL_Color kMiraTravada{255, 60, 70, 255};
    /// O que a devolutiva escreve: "o que mais tirou nota".
    const std::string kDoChao = Devolutiva::kZona + "o chão sem textura";
    const std::string kDaColuna = Devolutiva::kZona + "a coluna selecionada";

    /// Fora da vez: de quando em quando ela falha sozinha.
    float Falha(const int k, const float relogio) { return std::max(kFalhaSempre, Defeito::Tique(k, relogio)); }
}

// ---- O corpo e o papel de cada uma ----

Actor* Ferreira::CorpoDaCopia(const size_t k) {
    while (mCorposDasCopias.size() <= k) {
        // Na dupla, metade delas de cada um.
        const size_t quem = Jogadores().size() > 1 ? mCorposDasCopias.size() % 2 : 0;
        Game* jogo = mScene->GetGame();
        const Personagens::Composta c = Personagens::Compor(jogo, Personagens::Carregado(), jogo->AparenciaDe(quem), jogo->ComCapelo(quem));
        auto ator = std::make_unique<Actor>(mScene);
        auto* d = ator->AddComponent<DrawCopiaComponent>(c.ok ? c.chaveDaTextura : Caminhos::Asset("Player/DPIBHPlayer.png"),
                                                         c.ok ? c.atlas : Caminhos::Asset("Player/DPIBHPlayer.json"), kOrdemDaCopia);
        d->AddAnimation("Moving", {0, 1, 2, 3});
        d->SetAnimation("Moving");
        if (!jogo->ComCapelo(quem)) PorOChapeu(*d, jogo->CosmeticoDe(quem, Cosmeticos::Lugar::Cabeca));
        d->SetIsVisible(false);
        mCorposDasCopias.push_back(ator.get());
        mScene->AddActor(std::move(ator));
    }
    return mCorposDasCopias[k];
}

DrawCopiaComponent* Ferreira::DesenhoDaCopia(const size_t k) { return CorpoDaCopia(k)->GetComponent<DrawCopiaComponent>(); }

void Ferreira::DistribuirOsPapeis(const int quantas, const int desde, const float primeiraVez) {
    const Semestre::Andamento* semestre = mScene && mScene->GetGame() ? mScene->GetGame()->SemestreEmCurso() : nullptr;
    std::vector<const Aprendizados::Caderno*> cadernos;
    for (size_t quem = 0; quem < std::clamp<size_t>(Jogadores().size(), 1, 2); ++quem) cadernos.push_back(semestre ? &semestre->Caderno(quem) : nullptr);
    mTruques.papeis = CopiasDaFinal::Papeis(cadernos, quantas, desde);
    mTruques.ordemDasVezes = CopiasDaFinal::OrdemDasVezes(mTruques.papeis, mSorteio);
    mTruques.vezesFeitas = 0;
    mTruques.proximaVez = primeiraVez;
}

void Ferreira::RecolherAsCopias() {
    for (EstrelaNoAr& e : mTruques.estrelas) Matar(e.p);
    mTruques.estrelas.clear();
    // As Duvidas que ja andam seguem como iam; as que ainda esperavam a hora, e a que freava para voltar, somem com as
    // copias: sem quem as conduza, ficariam ali.
    for (DuvidaNoAr& x : mTruques.duvidas) {
        if (!Vivo(x.p) || VelocidadeDe(x.p).Length() > kQuaseParada) continue;
        if (Battle* b = Batalha()) b->Faiscar(x.p->GetPosition(), Hud::Faisca::Dissolvido);
        Matar(x.p);
    }
    mTruques.duvidas.clear();
    mTruques.zonas.clear();
    mTruques.vezes.clear();
    Esconder(mEtiquetasDasCopias);
}

void Ferreira::SumirACopia(const size_t k, BossProjectile*& p, const bool apagada) {
    Actor* corpo = CorpoDaCopia(k);
    DrawCopiaComponent* d = DesenhoDaCopia(k);
    Battle* b = Batalha();
    if (d && d->IsVisible() && b) b->Faiscar(corpo->GetPosition(), apagada ? Hud::Faisca::Derrubada : Hud::Faisca::Dissolvido);
    if (d) d->SetIsVisible(false);
    Matar(p);
    // O que ela ia fazer vai com ela; o que ja soltou, fica.
    std::vector<VezDaCopia>& vezes = mTruques.vezes;
    vezes.erase(std::remove_if(vezes.begin(), vezes.end(), [k](const VezDaCopia& v) { return v.corpo == k; }), vezes.end());
    if (k < mEtiquetasDasCopias.size() && mEtiquetasDasCopias[k]) mEtiquetasDasCopias[k]->Mostrar(false);
}

int Ferreira::AtualizarACopia(const size_t k, const Vector2 casa, const float u, float& apanhou, BossProjectile*& p, const float te, const float deltaTime) {
    using namespace CopiasDaFinal;
    const auto vez = std::find_if(mTruques.vezes.begin(), mTruques.vezes.end(), [k](const VezDaCopia& v) { return v.corpo == k; });
    const bool age = vez != mTruques.vezes.end();
    const Papel papel = k < mTruques.papeis.size() ? mTruques.papeis[k] : Papel{};
    const float ha = age ? te - vez->desde : 0.0f;
    const Tempos t = TemposDe(papel.golpe);
    const Vector2 onde = age ? PassarAVez(*vez, casa, te) : casa;
    CorpoDaCopia(k)->SetPosition(onde);
    apanhou = std::max(0.0f, apanhou - deltaTime);

    // Primeiro ela e so um contorno: da para sair de baixo. E na volta do bote ela e outra vez.
    const bool surge = u < 1.0f, volta = age && papel.golpe == Golpe::Bote && !BoteMachuca(ha), avisa = age && ha < t.faz;
    const std::uint32_t semente = Defeito::Semente(static_cast<int>(k), mRelogio);
    const SDL_Color daClasse = SimboloDaClasse::Cor(papel.tipo);
    if (DrawCopiaComponent* d = DesenhoDaCopia(k)) {
        const float forca = surge ? 1.0f - 0.4f * u : volta ? 0.9f : avisa ? 1.0f : age ? 0.5f : Falha(static_cast<int>(k), mRelogio);
        const SDL_Color contorno = apanhou > 0.0f ? kBranco : surge || volta ? kCiano : age ? daClasse : kMagenta;
        d->SetIsVisible(true);
        d->DefinirDefeito(surge ? 0.25f + 0.55f * u : volta ? 0.4f : 0.95f, forca, semente, contorno);
        d->DefinirClasse(papel.tipo, surge ? 0.4f * u : age ? 1.0f : 0.8f, age ? kRaioDoSimbolo + 4.0f + 1.5f * Math::Sin(24.0f * te) : kRaioDoSimbolo);
    }
    // O nome do que ela copiou, com umas letras erradas.
    if (age && ha < t.faz + kMostraONome) {
        if (EtiquetaDeCodigo* e = Etiqueta(mEtiquetasDasCopias, k, 128, 28, kOrdemDoContador + 2, 19)) {
            e->Pintar(daClasse, SDL_Color{10, 6, 24, 225}, SDL_Color{255, 245, 255, 255});
            Escrever(e, Defeito::Corromper(papel.nome, avisa ? 0.25f : 0.08f, semente / 3u), onde - Vector2(0.0f, 78.0f));
        }
    } else if (k < mEtiquetasDasCopias.size() && mEtiquetasDasCopias[k]) {
        mEtiquetasDasCopias[k]->Mostrar(false);
    }
    if (age && ha >= t.acaba) mTruques.vezes.erase(vez);
    if (surge || volta) {
        Matar(p);
        return 0;
    }

    // Encostar nela machuca: um colisor sem cara embaixo do desenho, como o da cobrinha.
    if (!p) {
        p = Peca(TruquesDoMotor::kGatilhoDaCopia, onde, "Vazia");
        if (p) p->DefinirCenario(true);
    }
    if (p) {
        p->SetPosition(onde);
        p->RenovarTempoDeVida();
    }
    // As perguntas que a acertam tambem gastam o motor: ela e dele.
    const int levou = PerguntasEm(onde, kRaioDela);
    if (levou > 0) {
        apanhou = 0.08f;
        mMotor.levados += static_cast<float>(levou);
    }
    return levou;
}

// ---- A vez de cada uma ----

void Ferreira::DarAVez(const float te, const float entre, const std::function<std::optional<Vector2>(size_t)>& onde) {
    EstadoDosTruques& t = mTruques;
    const size_t quantas = t.ordemDasVezes.size();
    if (te < t.proximaVez || quantas == 0) return;
    std::vector<Vector2> alunos;
    for (const Player* a : Jogadores()) alunos.push_back(a->GetPosition());
    for (size_t passo = 0; passo < quantas; ++passo) {
        const auto k = static_cast<size_t>(t.ordemDasVezes[(t.vezesFeitas + passo) % quantas]);
        const bool ja = std::any_of(t.vezes.begin(), t.vezes.end(), [k](const VezDaCopia& v) { return v.corpo == k; });
        const std::optional<Vector2> aqui = ja ? std::nullopt : onde(k);
        if (!aqui || !CopiasDaFinal::PodeAgir(*aqui, alunos)) continue;
        VezDaCopia v;
        v.corpo = k;
        v.papel = t.papeis[k];
        v.desde = te;
        // Na dupla, uma em cada um.
        v.aluno = t.vezesDadas++ % std::max<size_t>(1, alunos.size());
        t.vezes.push_back(v);
        t.vezesFeitas += passo + 1;
        t.proximaVez = te + entre;
        TocarSom("toque.wav");
        return;
    }
    // Ninguem pode agora: daqui a pouco ele pergunta de novo.
    t.proximaVez = te + 0.1f;
}

Vector2 Ferreira::OndeAnda(const size_t aluno) const {
    const std::vector<Player*> alunos = Jogadores();
    if (aluno >= alunos.size() || aluno >= mTrilhas.size()) return Vector2::Zero;
    const Vector2 v = (alunos[aluno]->GetPosition() - mTrilhas[aluno].Em(mRelogio - kMedeOAluno)) * (1.0f / kMedeOAluno);
    return v.Length() < kParado ? Vector2::Zero : v;
}

Vector2 Ferreira::PassarAVez(VezDaCopia& v, const Vector2 casa, const float te) {
    using namespace CopiasDaFinal;
    const std::vector<Player*> alunos = Jogadores();
    const Vector2 aluno = v.aluno < alunos.size() ? alunos[v.aluno]->GetPosition() : PosicaoDoAluno();
    const Golpe g = v.papel.golpe;
    const Tempos t = TemposDe(g);
    const JogosDigitais::Campo campo = CampoPuro();
    const float ha = te - v.desde;
    const bool travou = ha >= t.trava, avisa = ha < t.faz;
    if (!travou) v.alvo = aluno;
    const Mirando mira{casa, aluno, v.alvo, OndeAnda(v.aluno)};

    // O que ela solta, leva a leva.
    const Salva c = SalvaDe(g);
    while (v.soltos < c.levas && ha >= t.faz + c.entre * static_cast<float>(v.soltos)) {
        for (const Duvida& d : Leva(g, v.soltos, mira, campo)) SoltarADuvida(d, v.corpo, v.aluno, te);
        if (g != Golpe::Mira || v.soltos % 3 == 0) SomDoDisparo();
        ++v.soltos;
    }

    const Vector2 vai = (travou ? v.alvo : aluno) - casa, rumo = vai * (1.0f / std::max(1.0f, vai.Length()));
    const SDL_Color aviso = travou ? (Aceso(te, 0.05f) ? kBranco : kMiraTravada) : ComAlfa(kPerigo, 0.35f + 0.5f * ha / t.trava);
    switch (g) {
        case Golpe::Levas:
        case Golpe::Divide:
        case Golpe::Persegue:
        case Golpe::Gigante:
        case Golpe::Gera:
        case Golpe::Volta:
        case Golpe::Preve: {
            if (!avisa) return casa;
            // Para onde ela vai atirar: a que preve, onde quem joga vai estar.
            const std::vector<Duvida> primeira = Leva(g, 0, mira, campo);
            const Vector2 para = primeira.empty() ? rumo : primeira.front().v * (1.0f / std::max(1.0f, primeira.front().v.Length()));
            const Vector2 seta = g == Golpe::Preve ? para : rumo;
            Seta(casa + seta * 40.0f, casa + seta * (56.0f + (g == Golpe::Gigante ? 40.0f : 24.0f) * ha / t.faz), kPerigo);
            if (g == Golpe::Preve || g == Golpe::Volta) Tracejada(casa + seta * 60.0f, AteABorda(casa, seta, campo), ComAlfa(kPerigo, 0.3f), 6.0f);
            return casa;
        }
        case Golpe::Espera:
        case Golpe::Orbita:
        case Golpe::Cerca:
            // O contorno de cada uma, onde ela vai aparecer.
            if (avisa) {
                for (const Duvida& d : Leva(g, 0, mira, campo)) Circulo(d.de, 5.0f + 9.0f * ha / t.faz, Aceso(te, 0.07f) ? kPerigo : kMagenta, 10);
            }
            return casa;
        case Golpe::Mira: {
            // Mesmo com a fila andando, a linha passa sempre por onde quem joga estava quando ela travou.
            const float fecha = 1.0f - std::clamp(ha / t.trava, 0.0f, 1.0f);
            const Vector2 de = casa + rumo * 28.0f;
            Tracejada(de, AteABorda(de, rumo, campo), ComAlfa(aviso, 0.7f), 7.0f);
            Circulo(v.alvo, 20.0f + 34.0f * fecha, aviso, 20);
            for (const Vector2 d : {Vector2(1.0f, 0.0f), Vector2(-1.0f, 0.0f), Vector2(0.0f, 1.0f), Vector2(0.0f, -1.0f)}) {
                Linha(v.alvo + d * (12.0f + 34.0f * fecha), v.alvo + d * (30.0f + 34.0f * fecha), aviso);
            }
            return casa;
        }
        case Golpe::Observa: {
            // Um olho em cima dela, que nao larga quem joga: quando ele muda de direcao, ela atira.
            const Vector2 olho = casa - Vector2(0.0f, 6.0f), pupila = olho + rumo * 9.0f;
            const float abre = std::clamp(ha / t.faz, 0.0f, 1.0f), piscou = te - v.piscou < 0.12f ? 1.0f : 0.0f;
            for (int k = 0; k < 20; ++k) {
                const auto ponto = [&](const int i) {
                    const float a = Math::TwoPi * static_cast<float>(i) / 20.0f;
                    return olho + Vector2(30.0f * Math::Cos(a), 17.0f * abre * Math::Sin(a));
                };
                Linha(ponto(k), ponto(k + 1), piscou > 0.0f ? kBranco : kMiraTravada);
            }
            Circulo(pupila, 7.0f * abre, kBranco, 12);
            Circulo(pupila, 3.0f * abre, kMiraTravada, 8);
            if (avisa) {
                v.rumo = mira.anda;
                return casa;
            }
            Tracejada(casa + rumo * 40.0f, aluno, ComAlfa(kPerigo, 0.22f), 5.0f);
            const bool mudou = MudouDeRumo(v.rumo, mira.anda);
            v.rumo = mira.anda;
            if (!mudou || v.soltos >= kOlhares || te - v.piscou < kEntreOlhares) return casa;
            ++v.soltos;
            v.piscou = te;
            for (const Duvida& d : Leva(g, 0, mira, campo)) SoltarADuvida(d, v.corpo, v.aluno, te);
            SomDoDisparo();
            return casa;
        }
        case Golpe::Bote:
            if (!travou) v.bote = BoteEm(casa, v.alvo, campo);
            if (avisa) {
                // A faixa inteira por onde ela vai passar.
                const Vector2 corre = v.bote.ate - v.bote.de;
                const Vector2 frente = corre * (1.0f / std::max(1.0f, corre.Length())), lado = Vector2(-frente.y, frente.x) * kRaioDela;
                Tracejada(v.bote.de + lado, v.bote.ate + lado, aviso, 9.0f);
                Tracejada(v.bote.de - lado, v.bote.ate - lado, aviso, 9.0f);
                Seta(v.bote.ate - frente * 60.0f, v.bote.ate, aviso);
            } else if (v.soltos == 0) {
                v.soltos = 1;
                TocarSom("gamer_racha.wav");
            }
            return NoBote(v.bote, ha, casa);
        case Golpe::Coluna:
        case Golpe::SemTextura:
            if (avisa || v.soltos > 0) return casa;
            v.soltos = 1;
            for (const Zona& z : ZonasDe(g, aluno, mSorteio, campo)) mTruques.zonas.push_back(ZonaNoChao{z, te});
            TocarSom("sinal.wav");
            return casa;
        case Golpe::Estrela: {
            if (avisa || v.soltos > 0) return casa;
            v.soltos = 1;
            const Vector2 de = casa - Vector2(0.0f, 46.0f);
            EstrelaNoAr e{de, AlvoDaEstrela(mSorteio, aluno, campo), te, Peca(kGatilhoDaEstrela, de, "Poder")};
            if (e.p) {
                e.p->SetScale(e.p->GetScale() * kEscalaDaEstrela);
                mTruques.estrelas.push_back(e);
            }
            SomDoDisparo();
            return casa;
        }
        case Golpe::Escudo:
            return casa;   // e de PassarOsEscudos, antes que as perguntas cheguem as copias
    }
    return casa;
}

// ---- As Duvidas que fazem mais que andar reto ----

void Ferreira::SoltarADuvida(const CopiasDaFinal::Duvida& d, const size_t corpo, const size_t aluno, const float te) {
    BossProjectile* p = Um(CopiasDaFinal::kGatilhoDaDuvida, d.de, "Seu", d.v);
    if (!p) return;
    p->SetScale(p->GetScale() * d.escala);
    if (d.faz != CopiasDaFinal::Programa::Reta) mTruques.duvidas.push_back(DuvidaNoAr{d, te, corpo, aluno, p});
}

void Ferreira::AtualizarAsDuvidas(const float te, const float deltaTime) {
    using namespace CopiasDaFinal;
    Battle* b = Batalha();
    const std::vector<Player*> alunos = Jogadores();
    std::vector<DuvidaNoAr>& duvidas = mTruques.duvidas;
    std::vector<std::pair<Duvida, DuvidaNoAr>> novas;
    for (DuvidaNoAr& x : duvidas) {
        if (!x.p) continue;
        const float ha = te - x.desde;
        const Vector2 onde = x.p->GetPosition(), v = VelocidadeDe(x.p);
        const bool espera = (x.d.faz == Programa::Espera || x.d.faz == Programa::Orbita) && ha < x.d.quando;
        if (x.d.faz == Programa::Orbita && espera) {
            // Ela gira em volta da copia: sem a copia, some.
            const DrawCopiaComponent* d = DesenhoDaCopia(x.corpo);
            if (!d || !d->IsVisible()) {
                if (b) b->Faiscar(onde, Hud::Faisca::Dissolvido);
                Matar(x.p);
                continue;
            }
            x.p->SetPosition(NaOrbita(x.d, CorpoDaCopia(x.corpo)->GetPosition(), ha));
        }
        if (SeDivide(x.d, ha)) {
            for (const Duvida& d : Dividir(x.d, onde, v)) novas.emplace_back(d, x);
            if (b) b->Faiscar(onde, Hud::Faisca::Acerto);
            Matar(x.p);
            continue;
        }
        const Vector2 aluno = x.aluno < alunos.size() ? alunos[x.aluno]->GetPosition() : PosicaoDoAluno();
        const Vector2 anda = Conduzir(x.d, onde, v, aluno, ha, deltaTime);
        Andar(x.p, anda);
        if (espera) {
            x.p->RenovarTempoDeVida();
            const float falta = std::clamp((x.d.quando - ha) / 0.5f, 0.0f, 1.0f);
            Circulo(x.p->GetPosition(), 11.0f + 9.0f * falta, falta < 0.4f && Aceso(te, 0.05f) ? kBranco : kPerigo, 12);
        } else if (v.Length() < 1.0f && anda.Length() > 1.0f) {
            SomDoDisparo();
        }
        // A que persegue se ve de longe: um anel nela, enquanto ela ainda faz a curva.
        if (x.d.faz == Programa::Persegue && ha < x.d.quando) Circulo(onde, 13.0f, Aceso(te, 0.09f) ? kPerigo : kOuro, 10);
    }
    duvidas.erase(std::remove_if(duvidas.begin(), duvidas.end(), [](const DuvidaNoAr& x) { return !x.p; }), duvidas.end());
    for (const auto& [d, mae] : novas) SoltarADuvida(d, mae.corpo, mae.aluno, te);
}

void Ferreira::PassarOsEscudos(const float te) {
    using namespace CopiasDaFinal;
    const Tempos t = TemposDe(Golpe::Escudo);
    for (VezDaCopia& v : mTruques.vezes) {
        const float ha = te - v.desde;
        if (v.papel.golpe != Golpe::Escudo || ha >= t.acaba) continue;
        const Vector2 centro = CorpoDaCopia(v.corpo)->GetPosition();
        const SDL_Color cor = SimboloDaClasse::Cor(Aprendizados::Tipo::Defesa);
        if (ha < t.faz) {
            Circulo(centro, kRaioDoEscudo * ha / t.faz, ComAlfa(cor, 0.6f), 8);
            continue;
        }
        // O que ele come nao vale nota; e uma parte volta.
        const int comeu = GastarPerguntasEm(centro, kRaioDoEscudo), voltam = Devolve(v.comeu, comeu);
        v.comeu += comeu;
        for (int k = 0; k < voltam; ++k) {
            Um(kGatilhoDaDuvida, centro + Vector2(mSorteio.Real(-0.6f, 0.6f) * kRaioDoEscudo, 0.6f * kRaioDoEscudo), "Seu", Vector2(0.0f, kVelocidadeDaVolta));
        }
        // Um campo de forca de fliperama, que pisca antes de cair.
        const bool acabando = ha > t.acaba - 0.6f && Aceso(te, 0.07f);
        const float luz = acabando ? 0.3f : comeu > 0 ? 1.0f : 0.75f;
        if (mLinhas) mLinhas->Clarear(centro, kRaioDoEscudo, ComAlfa(cor, comeu > 0 ? 0.35f : 0.16f));
        Circulo(centro, kRaioDoEscudo, comeu > 0 ? kBranco : ComAlfa(cor, luz), 8);
        Circulo(centro, kRaioDoEscudo - 4.0f, ComAlfa(cor, 0.5f * luz), 8);
    }
}

void Ferreira::DesenharAZona(const ZonaNoChao& x, const float te) {
    const MotorDoJogo::Caixa& c = x.z.caixa;
    const float ha = te - x.desde, u = std::clamp(ha / x.z.avisa, 0.0f, 1.0f), some = std::clamp((x.z.avisa + x.z.dura - ha) / 0.25f, 0.0f, 1.0f);
    const bool vale = ha >= x.z.avisa;
    const SDL_Color borda = vale ? ComAlfa(kBranco, some) : Aceso(te, 0.09f) ? kPerigo : kMagenta;
    if (x.z.coluna) {
        // A coluna do SELECT: primeiro so marcada, descendo; depois ela acende inteira.
        if (vale) {
            Preencher(c.de, c.ate, ComAlfa(SDL_Color{120, 200, 255, 200}, some));
            Preencher(c.de + Vector2(12.0f, 0.0f), c.ate - Vector2(12.0f, 0.0f), ComAlfa(kBranco, 0.9f * some));
        } else {
            Preencher(c.de, Vector2(c.ate.x, c.de.y + c.Altura() * std::min(1.0f, 2.0f * u)), SDL_Color{80, 170, 255, static_cast<Uint8>(26.0f + 50.0f * u)});
        }
        Retangulo(c.de, c.ate, borda);
        return;
    }
    // O xadrez de magenta e preto, o da textura que falta: no aviso, so uns quadrados dele.
    const int lados = static_cast<int>(std::lround(c.Largura() / kLadoDoXadrez));
    const int agora = static_cast<int>(Defeito::Semente(0, mRelogio) % 9973u), dela = static_cast<int>(x.desde * 60.0f);
    for (int k = 0; k < lados * lados; ++k) {
        if (!vale && Sorte(k * 13 + dela) > 0.75f * u) continue;
        const bool preto = ((k / lados + k % lados) % 2 == 0) != (vale && Sorte(k * 7 + agora) < 0.04f);
        const Vector2 de = c.de + Vector2(static_cast<float>(k % lados), static_cast<float>(k / lados)) * kLadoDoXadrez;
        Preencher(de, de + Vector2(kLadoDoXadrez, kLadoDoXadrez), ComAlfa(preto ? SDL_Color{8, 6, 18, 235} : SDL_Color{255, 0, 220, 215}, vale ? some : 0.30f * u));
    }
    Retangulo(c.de, c.ate, borda);
}

void Ferreira::AtualizarAsZonas(const float te) {
    Battle* b = Batalha();
    std::vector<ZonaNoChao>& zonas = mTruques.zonas;
    zonas.erase(std::remove_if(zonas.begin(), zonas.end(), [te](const ZonaNoChao& x) { return te - x.desde >= x.z.avisa + x.z.dura; }), zonas.end());
    for (ZonaNoChao& x : zonas) {
        DesenharAZona(x, te);
        if (te - x.desde < x.z.avisa) continue;
        if (!x.valeu) {
            x.valeu = true;
            TocarSom(x.z.coluna ? "prova8.wav" : "peca.wav");
        }
        for (Player* a : Jogadores()) {
            if (b && MotorDoJogo::Dentro(x.z.caixa, a->GetPosition())) b->AcertarOAluno(*a, x.z.coluna ? kDaColuna : kDoChao);
        }
    }
}

void Ferreira::AtualizarAsEstrelas(const float te) {
    using namespace CopiasDaFinal;
    Battle* b = Batalha();
    std::vector<EstrelaNoAr>& estrelas = mTruques.estrelas;
    for (EstrelaNoAr& e : estrelas) {
        // Quem a tirou do campo antes da hora (a onda do Ponto Extra) levou os tiros junto.
        if (!e.p) continue;
        const float ha = te - e.desde, parada = ha - kVoaAEstrela;
        Vector2 onde = OndeAEstrela(e.de, e.alvo, ha);
        if (parada > 0.0f) {
            const float u = std::clamp(parada / kTremeAEstrela, 0.0f, 1.0f);
            onde += Vector2((Ruido(11, mRelogio) - 0.5f) * 10.0f * u, (Ruido(12, mRelogio) - 0.5f) * 10.0f * u);
            Circulo(e.alvo, 66.0f - 44.0f * u, Aceso(te, 0.06f) ? kBranco : kOuro, 20);
        } else {
            Circulo(e.alvo, 22.0f, ComAlfa(kOuro, 0.5f), 14);
        }
        e.p->SetPosition(onde);
        e.p->RenovarTempoDeVida();
        if (parada < kTremeAEstrela) continue;
        for (const Vector2& v : TirosDaEstrela(mSorteio.Real(0.0f, 360.0f))) Um(MotorDoJogo::kGatilhoDoFoton, e.alvo, "Foton", v);
        if (b) b->Faiscar(e.alvo, Hud::Faisca::Coleta);
        SomDoDisparo();
        Matar(e.p);
    }
    estrelas.erase(std::remove_if(estrelas.begin(), estrelas.end(), [](const EstrelaNoAr& e) { return !e.p; }), estrelas.end());
}

// ---- processarEntrada(): copiar e colar ----

void Ferreira::ColarUmaCopia(const float quando, const float atraso, const float ate) {
    const size_t alunos = std::max<size_t>(1, Jogadores().size());
    CopiaViva c;
    c.aluno = mTruques.copias.size() % std::min<size_t>(2, alunos);
    c.quando = quando;
    c.atraso = atraso;
    c.ate = ate;
    mTruques.copias.push_back(c);
}

void Ferreira::AtualizarAsCopias(const float te, const float deltaTime) {
    using namespace TruquesDoMotor;
    AtualizarAsZonas(te);
    AtualizarAsEstrelas(te);
    AtualizarAsDuvidas(te, deltaTime);
    PassarOsEscudos(te);
    std::vector<CopiaViva>& copias = mTruques.copias;
    if (copias.empty()) return;
    const bool noLaco = MotorDoJogo::AtoDa(mFase) == MotorDoJogo::Ato::Laco;
    if (mTruques.papeis.size() < copias.size()) {
        // No laco elas trazem outros aprendizados que os do primeiro ato.
        const int quantas = noLaco ? kCopiasNoLaco : static_cast<int>(kColadas.size());
        DistribuirOsPapeis(quantas, noLaco ? static_cast<int>(kColadas.size()) : 0, copias.front().quando + kMaterializa + 0.3f);
    }
    const float vida = CopiasDaFinal::kVidaDaCopia * (Jogadores().size() > 1 ? MotorDoJogo::kNaDupla : 1.0f);
    Battle* b = Batalha();
    for (size_t k = 0; k < copias.size(); ++k) {
        CopiaViva& c = copias[k];
        if (te >= c.ate) {
            SumirACopia(k, c.p, false);
            continue;
        }
        if (te < c.quando) continue;
        if (const DrawCopiaComponent* d = DesenhoDaCopia(k); d && !d->IsVisible()) TocarSom("gamer_tecla.wav");
        const Vector2 casa = mTrilhas[c.aluno].Em(mRelogio - c.atraso);
        const float u = std::clamp((te - c.quando) / kMaterializa, 0.0f, 1.0f);
        c.levou += static_cast<float>(AtualizarACopia(k, casa, u, c.apanhou, c.p, te, deltaTime));
        if (c.levou < vida) continue;
        // Apagada: ele cola outra no lugar, se ainda couber.
        SumirACopia(k, c.p, true);
        if (b) b->Conquistar(CopiasDaFinal::kPremioDaCopiaAtras);
        TocarSom("gamer_quebra1.wav");
        c.levou = 0.0f;
        c.quando = te + CopiasDaFinal::kColaDeNovo;
        if (c.quando + kMaterializa + CopiasDaFinal::kCopiaCabe > c.ate) c.quando = c.ate;
    }
    DarAVez(te, noLaco ? CopiasDaFinal::kEntreVezesAtrasNoLaco : CopiasDaFinal::kEntreVezesAtras, [&](const size_t k) -> std::optional<Vector2> {
        if (k >= copias.size() || te < copias[k].quando + kMaterializa || te + 1.0f > copias[k].ate) return std::nullopt;
        return CorpoDaCopia(k)->GetPosition();
    });
    copias.erase(std::remove_if(copias.begin(), copias.end(), [&](const CopiaViva& c) { return te >= c.ate; }), copias.end());
    if (copias.empty()) {
        RecolherAsCopias();
        mTruques.papeis.clear();
    }
}

void Ferreira::MarcarACopia(const float te) {
    using namespace TruquesDoMotor;
    const float ha = te - kCopiaEm;
    if (ha < 0.0f) return;
    // O mouse arrasta uma selecao justa em volta de quem joga, e a segue: e ele que vai ser copiado.
    const Vector2 o = PosicaoDoAluno(), meia(38.0f, 42.0f);
    if (ha < kPegaACopia + 0.5f) {
        const float u = std::clamp(ha / kPegaACopia, 0.0f, 1.0f);
        const Vector2 de = o - meia, ate = de + meia * (2.0f * u);
        Preencher(de, ate, SDL_Color{80, 190, 255, static_cast<Uint8>(u < 1.0f ? 50 : 100)});
        Retangulo(de, ate, u < 1.0f ? kCiano : SDL_Color{255, 255, 255, 255});
        mTruques.mouse = ate;
        if (u >= 1.0f) EscreverOTruque("Ctrl+C", o + Vector2(0.0f, -76.0f), kCiano);
        else Esconder(mEtiquetasDosTruques);
        return;
    }
    if (mTruques.coladas > 0 && te < kColadas[mTruques.coladas - 1].quando + 0.8f) {
        EscreverOTruque("Ctrl+V", o + Vector2(0.0f, -76.0f - (Aceso(te, 0.08f) ? 4.0f : 0.0f)), kMagenta);
    } else {
        Esconder(mEtiquetasDosTruques);
    }
}

// ---- A fila ----

void Ferreira::DissolverAFila() {
    RecolherAsCopias();
    if (!mTruques.fila) return;
    for (size_t k = 0; k < mTruques.naFila.size(); ++k) SumirACopia(k, mTruques.naFila[k], false);
    Esconder(mEtiquetasDosTruques);
    mTruques.papeis.clear();
    mTruques.fila.reset();
    mTruques.filaAcabou = -1.0f;
}

void Ferreira::AtualizarAFila(const float te, const float deltaTime, const float acaba) {
    using namespace TruquesDoMotor;
    Battle* b = Batalha();
    const JogosDigitais::Campo campo = CampoPuro();
    // Apagada a fila inteira, ele cola outra.
    if (mTruques.fila && Restam(*mTruques.fila) == 0) {
        if (mTruques.filaAcabou < 0.0f) mTruques.filaAcabou = te;
        if (te < mTruques.filaAcabou + kOutraFilaEm || !CabeOutraFila(te, acaba)) {
            Esconder(mEtiquetasDosTruques);
            return;
        }
        mTruques.fila.reset();
        mTruques.filaAcabou = -1.0f;
    }
    if (!mTruques.fila) {
        const float vida = static_cast<float>(kVidaNaFila) * (Jogadores().size() > 1 ? MotorDoJogo::kNaDupla : 1.0f);
        mTruques.fila = FilaNova(campo, mSorteio.Chance(0.5f) ? 1.0f : -1.0f, static_cast<int>(std::lround(vida)));
        mTruques.filaDesde = te;
        mTruques.proximoPassoDaFila = te + kEntreColas * static_cast<float>(kNaFila) + kMaterializa;
        mTruques.proximoTiroDaFila = mTruques.proximoPassoDaFila;
        DistribuirOsPapeis(kNaFila, 0, mTruques.proximoPassoDaFila);
    }
    Fila& f = *mTruques.fila;
    const float ha = te - mTruques.filaDesde;
    const int prontas = std::min(kNaFila, static_cast<int>(ha / kEntreColas) + 1);
    const bool montando = te < mTruques.proximoPassoDaFila && prontas < kNaFila;
    if (Restam(f) > 0 && ha < 1.6f) {
        EscreverOTruque("Ctrl+V x" + std::to_string(prontas), f.canto + Vector2(kEntreColunas * 2.5f, kEntreLinhas * 2.0f), kMagenta);
        mTruques.mouse = OndeNaFila(f, prontas - 1);
    } else {
        Esconder(mEtiquetasDosTruques);
    }
    if (montando && static_cast<int>((ha - deltaTime) / kEntreColas) + 1 != prontas) TocarSom("gamer_tecla.wav");
    for (int k = 0; k < prontas; ++k) {
        const auto i = static_cast<size_t>(k);
        if (f.vidas[i] <= 0) continue;
        const float u = std::clamp((ha - kEntreColas * static_cast<float>(k)) / kMaterializa, 0.0f, 1.0f);
        f.vidas[i] -= AtualizarACopia(i, OndeNaFila(f, k), u, mTruques.apanhou[i], mTruques.naFila[i], te, deltaTime);
        if (f.vidas[i] > 0) continue;
        SumirACopia(i, mTruques.naFila[i], true);
        if (b) b->Conquistar(kPremioDaCopia);
        TocarSom("gamer_quebra1.wav");
    }
    // Cada uma na sua vez faz o que copiou; e as outras, enquanto isso, perguntam.
    const bool noLaco = MotorDoJogo::AtoDa(mFase) == MotorDoJogo::Ato::Laco;
    DarAVez(te, noLaco ? CopiasDaFinal::kEntreVezesNoLaco : CopiasDaFinal::kEntreVezes, [&](const size_t k) -> std::optional<Vector2> {
        if (k >= f.vidas.size() || f.vidas[k] <= 0) return std::nullopt;
        return OndeNaFila(f, static_cast<int>(k));
    });
    if (te >= mTruques.proximoPassoDaFila) {
        mTruques.proximoPassoDaFila = te + EntrePassosDaFila(f);
        Marchar(f, campo);
    }
    if (te < mTruques.proximoTiroDaFila) return;
    mTruques.proximoTiroDaFila = te + kEntreTirosDaFila;
    const int quem = QuemAtiraNaFila(f, mSorteio);
    // Quem saiu para o bote nao esta na casa dela para perguntar.
    const bool saiu = std::any_of(mTruques.vezes.begin(), mTruques.vezes.end(), [quem](const VezDaCopia& v) { return static_cast<int>(v.corpo) == quem && v.papel.golpe == Golpe::Bote; });
    if (quem < 0 || saiu) return;
    Um(CopiasDaFinal::kGatilhoDaDuvida, OndeNaFila(f, quem) + Vector2(0.0f, 30.0f), "Seu", Vector2(0.0f, kTiroDaFila));
    SomDoDisparo();
}
