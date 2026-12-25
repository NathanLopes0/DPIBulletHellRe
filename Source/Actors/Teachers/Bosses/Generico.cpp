//
// O professor generico da fase tutorial (INF 191 - Introducao a Ciencia da Computacao).
//

#include "Generico.h"

#include <algorithm>
#include <cmath>

#include "PainelDeCodigo.h"
#include "../../Player/Player.h"
#include "../../../Attacks/AttackParameters/AttackParams.h"
#include "../../../Components/AIComponents/FSMComponent.h"
#include "../../../Components/ColliderComponents/CircleColliderComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Entrada/Painel.h"
#include "../../../Interface/Botoes.h"
#include "../../../Motor/Game.h"
#include "../../../Scenes/Battle/Battle.h"
#include "../../../Scenes/Battle/FaixaDaNota.h"
#include "../../../Scenes/Battle/MomentosDaDupla.h"
#include "../../../Scenes/Battle/ProjectileManager.h"
#include "../../../Scenes/Scene.h"

namespace {
    const SDL_Color kBranco{240, 244, 255, 255};
    const SDL_Color kApagado{150, 156, 176, 200};
    const SDL_Color kEscuro{18, 20, 30, 235};
    const SDL_Color kVerde{110, 230, 120, 255};
    const SDL_Color kVermelho{255, 90, 90, 255};
    const SDL_Color kAmarelo{255, 214, 90, 255};
    const SDL_Color kVermelhoDoManche{230, 70, 70, 255};

    /// Onde os desenhos ficam em relacao ao aluno: acima dele, longe da chuva que vem de cima.
    const Vector2 kAcimaDoAluno(0.0f, -100.0f);
    constexpr float kRaioDoBotao = 22.0f;
    constexpr float kAlturaDaTecla = 38.0f;
    /// O manche desenhado: o raio da base, a altura da haste e o raio da bola.
    constexpr float kBaseDoManche = 19.0f;
    constexpr float kHasteDoManche = 32.0f;
    constexpr float kBolaDoManche = 10.0f;
    /// Onde as teclas do manche ficam no computador, debaixo do desenho; e o vao entre dois desenhos lado a lado.
    constexpr float kTeclaAbaixo = 52.0f;
    constexpr float kLadoALado = 48.0f;
    constexpr float kSetaNaBarraDura = 0.6f;
}

Generico::Generico(Scene* scene) : Boss(scene) {}

void Generico::ComecarEtapa(const Tutorial::Etapa e) {
    mEtapa = e;
    mDesempenho = Tutorial::Desempenho{};
    mProximoTiro = Tutorial::kPrimeiroTiro;
}

void Generico::AoSerPerguntado() {
    ++mDesempenho.acertosDados;
}

void Generico::AndarORelogio(const float deltaTime) {
    Battle* b = Batalha();
    if (!b) return;
    mTempo += deltaTime;
    if (Tutorial::EtapaEm(mTempo) != mEtapa) ComecarEtapa(Tutorial::EtapaEm(mTempo));

    // O desempenho: o tempo, os tiros levados (a conta da batalha) e o Ponto Extra gasto.
    mDesempenho.naEtapa += deltaTime;
    mDesempenho.semApanhar += deltaTime;
    const int sofridos = b->AcertosSofridos();
    if (mSofridosAntes >= 0 && sofridos > mSofridosAntes) {
        mDesempenho.acertosSofridos += sofridos - mSofridosAntes;
        mDesempenho.semApanhar = 0.0f;
    }
    mSofridosAntes = sofridos;
    const std::vector<Player*>& alunos = b->Jogadores();
    mExtrasAntes.resize(alunos.size(), 0);
    for (size_t i = 0; i < alunos.size(); ++i) {
        if (!alunos[i]) continue;
        const int agora = alunos[i]->PontosExtras();
        if (agora < mExtrasAntes[i]) mDesempenho.gastouPontoExtra = true;
        mExtrasAntes[i] = agora;
    }

    // Quem ja sabe passa: a etapa seguinte comeca agora.
    if (Tutorial::PodeAvancar(mEtapa, mDesempenho)) {
        mTempo = Tutorial::ComecoDa(static_cast<Tutorial::Etapa>(static_cast<int>(mEtapa) + 1));
        ComecarEtapa(Tutorial::EtapaEm(mTempo));
    }

    // Os tiros da etapa, no ritmo dela.
    if (const char* gatilho = Tutorial::GatilhoDe(mEtapa); gatilho && mDesempenho.naEtapa >= mProximoTiro) {
        mProximoTiro = mDesempenho.naEtapa + Tutorial::CadenciaDe(mEtapa);
        Disparar(gatilho);
    }
}

void Generico::LinhaAteOProfessor(const Vector2 sobre, const float te) {
    // A linha do aluno ao professor, tracejada e andando para cima: e para la que se atira.
    const Vector2 de = sobre + Vector2(0.0f, -kRaioDoBotao - 6.0f);
    const Vector2 ate = GetPosition() + Vector2(0.0f, 60.0f);
    const Vector2 d = ate - de;
    const float comprimento = d.Length();
    if (comprimento > 40.0f) {
        const Vector2 u = d * (1.0f / comprimento);
        constexpr float kTraco = 14.0f, kPasso = 30.0f;
        const float desloca = std::fmod(te * 90.0f, kPasso);
        for (float s = desloca; s + kTraco < comprimento - 20.0f; s += kPasso) {
            Linha(de + u * s, de + u * (s + kTraco), kAmarelo);
        }
        Seta(ate - u * 40.0f, ate - u * 8.0f, kAmarelo);
    }
}

void Generico::SetaAteOPontoExtra(const Player* a, const size_t i, const float te) {
    // Sem ele: a seta tracejada do aluno ate o Ponto Extra, que espera no campo.
    const Vector2 de = a->GetPosition() + Vector2(0.0f, -26.0f);
    const Vector2 ate = mOndeDoPontoExtra[i];
    const Vector2 d = ate - de;
    const float comprimento = d.Length();
    if (comprimento > 50.0f) {
        const Vector2 u = d * (1.0f / comprimento);
        constexpr float kTraco = 12.0f, kPasso = 26.0f;
        const float desloca = std::fmod(te * 80.0f, kPasso);
        for (float s = desloca; s + kTraco < comprimento - 30.0f; s += kPasso) {
            Linha(de + u * s, de + u * (s + kTraco), kVerde);
        }
        Seta(ate - u * 52.0f, ate - u * 24.0f, kVerde);
    }
    Circulo(ate, 22.0f + 3.0f * std::sin(te * 6.0f), kVerde, 26);
}

void Generico::MostrarOsControles(const Tutorial::Etapa etapa, const float te, const Painel::Jeitos& jeitos, const std::vector<Player*>& alunos) {
    size_t tecla = 0;
    for (size_t i = 0; i < alunos.size(); ++i) {
        const Player* a = alunos[i];
        if (!a) continue;
        const Painel::Jogador quem = Painel::kJogadores[std::min<size_t>(i, 1)];
        const Vector2 sobre = a->GetPosition() + kAcimaDoAluno;
        switch (etapa) {
            case Tutorial::Etapa::Desviar:
                Manche(sobre, Tutorial::LadoDoManche(te));
                if (jeitos.De(quem) == Painel::Jeito::ComATecla) EscreverTecla(tecla, Painel::NomeDoManche(quem), sobre + Vector2(0.0f, kTeclaAbaixo));
                break;
            case Tutorial::Etapa::Atirar: {
                // O Botao 1 segurado: as Duvidas saem sozinhas, sem precisar apertar de novo.
                BotaoSegurado(sobre, NaMao(quem, Painel::Botao::Um, jeitos), tecla, te);
                LinhaAteOProfessor(sobre, te);
                break;
            }
            case Tutorial::Etapa::SobeEDesce:
                // Os dois juntos: desviar e atirar.
                Manche(sobre + Vector2(-kLadoALado, 0.0f), Tutorial::LadoDoManche(te));
                BotaoSegurado(sobre + Vector2(kLadoALado, 0.0f), NaMao(quem, Painel::Botao::Um, jeitos), tecla, te);
                if (jeitos.De(quem) == Painel::Jeito::ComATecla) EscreverTecla(tecla, Painel::NomeDoManche(quem), sobre + Vector2(-kLadoALado, kTeclaAbaixo));
                break;
            case Tutorial::Etapa::Foco: {
                BotaoSegurado(sobre, FocoNaMao(quem, jeitos), tecla, te);
                break;
            }
            case Tutorial::Etapa::PontoExtra: {
                if (a->PontosExtras() > 0) {
                    // Com ele na mao: o Botao 2, que limpa a chuva.
                    Botao(sobre, NaMao(quem, Painel::Botao::Dois, jeitos), tecla,
                          Tutorial::BotaoApertado(te));
                } else if (i < mOndeDoPontoExtra.size()) {
                    SetaAteOPontoExtra(a, i, te);
                }
                break;
            }
            case Tutorial::Etapa::Chegada:
            case Tutorial::Etapa::Fim:
                break;
        }
    }
}

void Generico::MostrarOsSinaisDaNota() {
    Battle* b = Batalha();
    // A nota que sobe e desce: cada sinal voa ate a ponta da barra, e a seta fica ao lado dela.
    if (const FaixaDaNota* faixa = b->Faixa()) {
        const Vector2 ponta = faixa->Ponta(b->NotaAtual());
        for (const Voo& v : mVoos) Sinal(Tutorial::NoVoo(v.de, ponta, v.idade), v.mais, 10.0f);
        if (mSetaNaBarra > 0.0f) {
            const Vector2 base = ponta + Vector2(0.0f, -34.0f);
            if (mUltimoMais) Seta(base + Vector2(0.0f, 14.0f), base + Vector2(0.0f, -14.0f), kVerde, 10.0f);
            else Seta(base + Vector2(0.0f, -14.0f), base + Vector2(0.0f, 14.0f), kVermelho, 10.0f);
        }
    }
}

void Generico::MostrarOFim(const Tutorial::Etapa etapa, const float te) {
    Battle* b = Batalha();
    // O fim: o visto verde no meio do campo, e a prova se encerra sozinha.
    if (etapa == Tutorial::Etapa::Fim) {
        // O que ainda voava some: a festa e so festa.
        if (!mLimpouNoFim) {
            mLimpouNoFim = true;
            if (ProjectileManager* tiros = b->GerenteDeProjeteis()) tiros->ClearBossProjectiles();
        }
        const SDL_FRect c = Campo();
        const float u = std::clamp(te / 0.5f, 0.0f, 1.0f);
        Visto(Vector2(c.x + c.w / 2.0f, c.y + c.h / 2.0f), 30.0f + 50.0f * u);
        for (int k = 0; k < 3; ++k) Circulo(GetPosition(), 30.0f + std::fmod(te * 120.0f + k * 40.0f, 120.0f), kAmarelo, 28);
    }
    // O letreiro: na chegada, que isto e o tutorial; no fim, que ele acabou - com um som de vitoria.
    {
        const SDL_FRect c = Campo();
        if (etapa == Tutorial::Etapa::Chegada) {
            Letreiro(true, "TUTORIAL", "INF 191 · aprenda a jogar em um minuto", SDL_Color{255, 255, 255, 255},
                     c.y + c.h * 0.42f);
        } else if (etapa == Tutorial::Etapa::Fim) {
            if (!mTocouNoFim) {
                mTocouNoFim = true;
                if (mScene && mScene->GetGame() && mScene->GetGame()->GetAudio()) {
                    mScene->GetGame()->GetAudio()->PlaySound("powerup.wav", false);
                }
            }
            Letreiro(true, "TUTORIAL CONCLUÍDO!",
                     mComDupla ? "agora, o que vocês fazem em dupla" : "agora é com você: as matérias te esperam",
                     SDL_Color{255, 215, 80, 255}, c.y + c.h * 0.5f + 115.0f);   // embaixo do visto, longe do professor
        } else {
            Letreiro(false);
        }
    }
}

void Generico::OnUpdate(const float deltaTime) {
    Boss::OnUpdate(deltaTime);
    if (EhClone()) return;

    // O placar das etapas fica apagado: o tutorial nao tem uma palavra.
    if (!mEtapasSemTexto) {
        mEtapasSemTexto = true;
        auto etapas = EtapasDa(kFase);
        for (auto& e : etapas) e.second.clear();
        RegistrarEtapas(kFase, etapas);
    }
    ComecarLinhas(kOrdemDasLinhas);
    EsconderTeclas();

    Battle* b = Batalha();
    if (!b || !b->EmCombate()) return;
    DecidirAsPartes();
    if (mNaDupla) {
        AndarADupla(deltaTime);
        // Ninguem reprova aqui tambem.
        if (b->NotaAtual() < Tutorial::kNotaMinima) {
            b->DefinirNota(Tutorial::kNotaMinima);
            mNotaAntes = Tutorial::kNotaMinima;
        }
        AcompanharANota(deltaTime);
        MostrarADupla(mDesempenhoDaDupla.naEtapa, b->GetGame()->JeitosDosBotoes(), b->Jogadores());
        MostrarOsSinaisDaNota();
        if (TutorialDaDupla::Acabou(mTempoDaDupla) && !mEncerrou) {
            mEncerrou = true;
            b->EncerrarBatalha(true);
        }
        return;
    }
    AndarORelogio(deltaTime);
    const float t = mTempo;
    const Tutorial::Etapa etapa = mEtapa;
    const float te = mDesempenho.naEtapa;
    const Painel::Jeitos jeitos = b->GetGame()->JeitosDosBotoes();

    // O Ponto Extra da etapa dele: um para cada aluno, acima dele, uma vez.
    if (etapa == Tutorial::Etapa::PontoExtra && mOndeDoPontoExtra.empty()) {
        const SDL_FRect c = Campo();
        for (const Player* a : b->Jogadores()) {
            if (!a) continue;
            const Vector2 onde(std::clamp(a->GetPosition().x, c.x + 60.0f, c.x + c.w - 60.0f),
                               std::max(c.y + 80.0f, a->GetPosition().y - Tutorial::kPontoExtraAcima));
            mOndeDoPontoExtra.push_back(onde);
            b->SoltarPontoExtra(onde);
        }
    }

    // Ninguem reprova aqui.
    if (b->NotaAtual() < Tutorial::kNotaMinima) {
        b->DefinirNota(Tutorial::kNotaMinima);
        mNotaAntes = Tutorial::kNotaMinima;
    }
    if (etapa != Tutorial::Etapa::Chegada) AcompanharANota(deltaTime);

    MostrarOsControles(etapa, te, jeitos, b->Jogadores());
    MostrarOsSinaisDaNota();
    MostrarOFim(etapa, te);
    if (Tutorial::Acabou(t) && !mEncerrou) {
        // A da dupla vem logo em seguida, na mesma prova.
        if (mComDupla) {
            ComecarADupla();
            return;
        }
        mEncerrou = true;
        b->EncerrarBatalha(true);
    }
}

// ---- A parte da dupla ----

void Generico::DecidirAsPartes() {
    if (mPartesDecididas) return;
    mPartesDecididas = true;
    Battle* b = Batalha();
    Game* jogo = b ? b->GetGame() : nullptr;
    if (!b || !jogo) return;
    const bool emDupla = b->Jogadores().size() >= 2 && b->Jogadores()[1];
    Game::PartesDoTutorial partes = jogo->PartesDoTutorialAgora();
    // A simulacao que abre a prova direto (--batalha) pula a entrada: em dupla, as duas partes - ou as
    // que --tutorial pede. Os outros parametros dela (a janela, as fotos) nao mexem nisto.
    const Simulacao::Configuracao& sim = jogo->ConfiguracaoDaSimulacao();
    if (!sim.batalha.empty() || !sim.tutorial.empty()) {
        partes = Game::PartesDoTutorial{sim.tutorial != "dupla", emDupla && sim.tutorial != "solo"};
        if (!partes.solo && !partes.dupla) partes.solo = true;
    }
    mComDupla = emDupla && partes.dupla;
    if (mComDupla && !partes.solo) ComecarADupla();
}

void Generico::ComecarADupla() {
    Battle* b = Batalha();
    mNaDupla = true;
    mTempoDaDupla = 0.0f;
    mVoos.clear();
    Letreiro(false);
    if (b) {
        if (ProjectileManager* tiros = b->GerenteDeProjeteis()) tiros->ClearBossProjectiles();
        b->RecomecarABarraDoTempo(TutorialDaDupla::Duracao());
    }
    ComecarEtapaDaDupla(TutorialDaDupla::Etapa::Chegada);
}

TutorialDaDupla::Desempenho Generico::FeitosAgora() const {
    TutorialDaDupla::Desempenho d;
    const Battle* b = Batalha();
    if (!b) return d;
    const Battle::FeitosDaDupla& f = b->Feitos();
    d.presentes = f.presentes;
    d.sincronias = f.sincronias;
    d.explicacoes = f.explicacoes;
    d.cortes = f.cortes;
    d.cadeadosAbertos = f.cadeadosAbertos;
    d.tocaAqui = f.tocaAqui;
    return d;
}

void Generico::ComecarEtapaDaDupla(const TutorialDaDupla::Etapa e) {
    using E = TutorialDaDupla::Etapa;
    mEtapaDaDupla = e;
    mDesempenhoDaDupla = TutorialDaDupla::Desempenho{};
    mFeitosNoComeco = FeitosAgora();
    mProximoTiroDaDupla = Tutorial::kPrimeiroTiro;
    mProximoMomento = TutorialDaDupla::kComecoDoMomento;
    mRecargaDoPresente = {0.0f, 0.0f};
    Battle* b = Batalha();
    if (!b) return;
    // O momento da etapa anterior nao invade esta.
    b->CancelarOsMomentos();
    // O presente e a resposta pedem um Ponto Extra na mao de cada um.
    if (e == E::Presente || e == E::Resposta) {
        for (Player* a : b->Jogadores()) {
            if (a && a->PontosExtras() <= 0) a->GanharPontoExtra();
        }
    }
    // A festa: o medidor, que encheu nas etapas, solta o estudo em grupo - cheio ou nao.
    if (e == E::Festa) b->SoltarOEstudoEmGrupo();
    if (e == E::Fim && !mLimpouNaDupla) {
        mLimpouNaDupla = true;
        if (ProjectileManager* tiros = b->GerenteDeProjeteis()) tiros->ClearBossProjectiles();
        if (mScene && mScene->GetGame() && mScene->GetGame()->GetAudio()) {
            mScene->GetGame()->GetAudio()->PlaySound("powerup.wav", false);
        }
    }
}

void Generico::AndarADupla(const float deltaTime) {
    using E = TutorialDaDupla::Etapa;
    Battle* b = Batalha();
    if (!b) return;
    mTempoDaDupla += deltaTime;
    if (TutorialDaDupla::EtapaEm(mTempoDaDupla) != mEtapaDaDupla) ComecarEtapaDaDupla(TutorialDaDupla::EtapaEm(mTempoDaDupla));

    // O desempenho: o que a dupla fez desde que a etapa comecou.
    const TutorialDaDupla::Desempenho agora = FeitosAgora();
    TutorialDaDupla::Desempenho& d = mDesempenhoDaDupla;
    d.naEtapa += deltaTime;
    d.presentes = agora.presentes - mFeitosNoComeco.presentes;
    d.sincronias = agora.sincronias - mFeitosNoComeco.sincronias;
    d.explicacoes = agora.explicacoes - mFeitosNoComeco.explicacoes;
    d.cortes = agora.cortes - mFeitosNoComeco.cortes;
    d.cadeadosAbertos = agora.cadeadosAbertos - mFeitosNoComeco.cadeadosAbertos;
    d.tocaAqui = agora.tocaAqui - mFeitosNoComeco.tocaAqui;

    // Quem ja mostrou passa: a etapa seguinte comeca agora.
    if (TutorialDaDupla::PodeAvancar(mEtapaDaDupla, d)) {
        mTempoDaDupla = TutorialDaDupla::ComecoDa(static_cast<E>(static_cast<int>(mEtapaDaDupla) + 1));
        ComecarEtapaDaDupla(TutorialDaDupla::EtapaEm(mTempoDaDupla));
        return;
    }

    PuxarOMomento();

    // O presente e a resposta: quem gastou ganha outro um pouco depois, para tentar de novo.
    if (mEtapaDaDupla == E::Presente || mEtapaDaDupla == E::Resposta) {
        const std::vector<Player*>& alunos = b->Jogadores();
        for (std::size_t i = 0; i < alunos.size() && i < 2; ++i) {
            if (!alunos[i] || alunos[i]->PontosExtras() > 0) {
                mRecargaDoPresente[i] = 0.0f;
                continue;
            }
            mRecargaDoPresente[i] += deltaTime;
            if (mRecargaDoPresente[i] >= 1.5f) {
                alunos[i]->GanharPontoExtra();
                mRecargaDoPresente[i] = 0.0f;
            }
        }
    }

    // Os tiros da etapa, no ritmo dela.
    if (const char* gatilho = TutorialDaDupla::GatilhoDe(mEtapaDaDupla); gatilho && d.naEtapa >= mProximoTiroDaDupla) {
        mProximoTiroDaDupla = d.naEtapa + TutorialDaDupla::CadenciaDe(mEtapaDaDupla);
        Disparar(gatilho);
    }
}

void Generico::PuxarOMomento() {
    using E = TutorialDaDupla::Etapa;
    Battle* b = Batalha();
    if (!b || mDesempenhoDaDupla.naEtapa < mProximoMomento) return;
    const MomentosDaDupla* m = b->MomentosEmCampo();
    const std::vector<Player*>& alunos = b->Jogadores();
    if (alunos.size() < 2 || !alunos[0] || !alunos[1]) return;
    // Cada momento de novo quando o anterior acabou sem dar certo: a dupla tenta ate a etapa acabar.
    switch (mEtapaDaDupla) {
        case E::Branco:
            if (mDesempenhoDaDupla.explicacoes == 0 && !alunos[0]->DeBranco() && !alunos[1]->DeBranco()) {
                b->ProvocarBranco(1);
                mProximoMomento = mDesempenhoDaDupla.naEtapa + 1.0f;
            }
            break;
        case E::Trabalho:
            if (mDesempenhoDaDupla.cadeadosAbertos == 0 && m && !m->AlgumValendo()) {
                b->FecharOCadeadoAgora();
                mProximoMomento = mDesempenhoDaDupla.naEtapa + 1.0f;
            }
            break;
        default:
            break;
    }
}

void Generico::Tracejado(const Vector2 de, const Vector2 ate, const float te, const SDL_Color cor) {
    const Vector2 d = ate - de;
    const float comprimento = d.Length();
    if (comprimento < 50.0f) return;
    const Vector2 u = d * (1.0f / comprimento);
    constexpr float kTraco = 12.0f, kPasso = 26.0f;
    const float desloca = std::fmod(te * 80.0f, kPasso);
    for (float s = desloca; s + kTraco < comprimento - 30.0f; s += kPasso) Linha(de + u * s, de + u * (s + kTraco), cor);
    Seta(ate - u * 48.0f, ate - u * 20.0f, cor);
}

void Generico::MostrarADupla(const float te, const Painel::Jeitos& jeitos, const std::vector<Player*>& alunos) {
    using E = TutorialDaDupla::Etapa;
    Battle* b = Batalha();
    if (!b) return;
    const SDL_FRect c = Campo();
    size_t tecla = 0;
    const auto acima = [](const Player* a) { return a->GetPosition() + kAcimaDoAluno; };
    const Player* um = alunos.size() > 0 ? alunos[0] : nullptr;
    const Player* outro = alunos.size() > 1 ? alunos[1] : nullptr;
    if (!um || !outro) return;
    const std::array<const Player*, 2> dupla{um, outro};

    switch (mEtapaDaDupla) {
        case E::Chegada:
            Letreiro(true, "TUTORIAL DA DUPLA", "o que vocês fazem em dupla", SDL_Color{255, 255, 255, 255},
                     c.y + c.h * 0.42f);
            return;
        case E::Presente:
            // Com o Ponto Extra na mao: o Botao 2 em cima, e o tracejado ate o colega - o presente e dele.
            for (std::size_t i = 0; i < 2; ++i) {
                const Player* a = dupla[i];
                if (a->PontosExtras() <= 0) continue;
                Botao(acima(a), NaMao(Painel::kJogadores[i], Painel::Botao::Dois, jeitos), tecla,
                      Tutorial::BotaoApertado(te));
                Tracejado(a->GetPosition() + Vector2(0.0f, -26.0f), dupla[1 - i]->GetPosition() + Vector2(0.0f, -26.0f), te, kVerde);
            }
            break;
        case E::Resposta:
            // Um comeca: o Botao 2 so no primeiro. O convite acende no outro sozinho (D17), com o Botao 2 dele.
            if (um->PontosExtras() > 0) {
                Botao(acima(um), NaMao(Painel::Jogador::Um, Painel::Botao::Dois, jeitos), tecla,
                      Tutorial::BotaoApertado(te));
                Tracejado(um->GetPosition() + Vector2(0.0f, -26.0f), outro->GetPosition() + Vector2(0.0f, -26.0f), te, kAmarelo);
            }
            break;
        case E::Juntos:
            // Os dois Botoes 4 segurados, e a linha entre os dois: o fio, que a chuva vermelha cruza.
            for (std::size_t i = 0; i < 2; ++i) {
                const Player* a = dupla[i];
                BotaoSegurado(acima(a), FocoNaMao(Painel::kJogadores[i], jeitos), tecla,
                              te);
            }
            if (!(um->Focado() && outro->Focado())) {
                const Vector2 de = um->GetPosition(), ate = outro->GetPosition();
                const Vector2 dd = ate - de;
                const float comprimento = dd.Length();
                if (comprimento > 1.0f) {
                    const Vector2 u = dd * (1.0f / comprimento);
                    for (float s = std::fmod(te * 40.0f, 18.0f); s + 8.0f < comprimento; s += 18.0f) {
                        Linha(de + u * s, de + u * (s + 8.0f), kAmarelo);
                    }
                }
            }
            break;
        case E::Trabalho: {
            // O Botao 1 em cada um, e a seta ate a sua metade do cadeado: a esquerda e do aluno 1.
            const auto* corpo = GetComponent<CircleColliderComponent>();
            const Vector2 centro = corpo ? corpo->GetCenter() : GetPosition();
            const float raio = (corpo ? corpo->GetRadius() : 40.0f) + Cadeado::kFolga;
            for (std::size_t i = 0; i < 2; ++i) {
                const Player* a = dupla[i];
                BotaoSegurado(acima(a), NaMao(Painel::kJogadores[i], Painel::Botao::Um, jeitos), tecla,
                              te);
                const Vector2 metade = centro + Vector2(i == 0 ? -0.6f * raio : 0.6f * raio, 0.8f * raio);
                Tracejado(acima(a) + Vector2(0.0f, -kRaioDoBotao - 6.0f), metade, te, kAmarelo);
            }
            break;
        }
        case E::Festa:
            // Os dois Botoes 3: o toca aqui.
            for (std::size_t i = 0; i < 2; ++i) {
                Botao(acima(dupla[i]), NaMao(Painel::kJogadores[i], Painel::Botao::Tres, jeitos), tecla,
                      Tutorial::BotaoApertado(te));
            }
            break;
        case E::Fim: {
            const float u = std::clamp(te / 0.5f, 0.0f, 1.0f);
            Visto(Vector2(c.x + c.w / 2.0f, c.y + c.h / 2.0f), 30.0f + 50.0f * u);
            for (int k = 0; k < 3; ++k) Circulo(GetPosition(), 30.0f + std::fmod(te * 120.0f + k * 40.0f, 120.0f), kAmarelo, 28);
            Letreiro(true, "DUPLA PRONTA!", "agora é com vocês: as matérias esperam a dupla",
                     SDL_Color{255, 215, 80, 255}, c.y + c.h * 0.5f + 115.0f);
            return;
        }
        case E::Branco:
            // O desenho e o da batalha: a nuvem e a linha ate o colega.
            break;
    }
    Letreiro(false);
}

void Generico::AcompanharANota(const float deltaTime) {
    Battle* b = Batalha();
    if (!b) return;
    const float agora = b->NotaAtual();
    if (mNotaAntes < 0.0f) mNotaAntes = agora;
    const Tutorial::Sinal s = Tutorial::SinalDaNota(mNotaAntes, agora);
    mNotaAntes = agora;
    if (s != Tutorial::Sinal::Nada) {
        const bool mais = s == Tutorial::Sinal::Subiu;
        Vector2 de = GetPosition();
        if (!mais) {
            // O "-" sai de quem levou o tiro.
            for (const Player* a : b->Jogadores()) {
                if (a && a->AcabouDeApanhar()) { de = a->GetPosition(); break; }
            }
        }
        mVoos.push_back(Voo{de, mais, 0.0f});
        mUltimoMais = mais;
        mSetaNaBarra = kSetaNaBarraDura;
    }
    for (Voo& v : mVoos) v.idade += deltaTime;
    mVoos.erase(std::remove_if(mVoos.begin(), mVoos.end(), [](const Voo& v) { return v.idade >= Tutorial::kVooDoSinal; }),
                mVoos.end());
    mSetaNaBarra = std::max(0.0f, mSetaNaBarra - deltaTime);
}

void Generico::CustomizeAttackParams(AttackParams& params, const std::string& stateName) {
    Boss::CustomizeAttackParams(params, stateName);
    if (mEtapa != Tutorial::Etapa::SobeEDesce) return;
    const Vector2 d = GetDirectionToPlayer();
    if (d.LengthSq() > 1e-6f) params.centralAngle = Math::ToDegrees(std::atan2(d.y, d.x));
}

void Generico::AoTerminarABatalha() {
    if (mLinhas) mLinhas->Limpar();
    EsconderTeclas();
    mVoos.clear();
}

// ---- O desenho ----

void Generico::Seta(const Vector2 de, const Vector2 ate, const SDL_Color cor, const float ponta) {
    const Vector2 d = ate - de;
    const float comprimento = d.Length();
    if (comprimento < 1.0f) return;
    const Vector2 u = d * (1.0f / comprimento);
    const Vector2 n(-u.y, u.x);
    for (float s = -1.0f; s <= 1.0f; s += 1.0f) Linha(de + n * s, ate + n * s, cor);
    Linha(ate, ate - u * ponta + n * (ponta * 0.7f), cor);
    Linha(ate, ate - u * ponta - n * (ponta * 0.7f), cor);
    Linha(ate - n, ate - u * ponta + n * (ponta * 0.7f) - n, cor);
    Linha(ate + n, ate - u * ponta - n * (ponta * 0.7f) + n, cor);
}

void Generico::Simbolo(const char d, const Vector2 centro, const float altura, const SDL_Color cor) {
    for (const auto& [de, ate] : Botoes::Tracos(d, centro, altura)) Linha(de, ate, cor);
}

void Generico::Manche(const Vector2 centro, const Vector2 lado) {
    // A base do manche, a haste inclinada para o lado da vez e a bola vermelha em cima.
    const Vector2 base = centro + Vector2(0.0f, 20.0f);
    Disco(base, kBaseDoManche, kEscuro);
    Circulo(base, kBaseDoManche, kApagado, 26);
    const Vector2 topo = base + Vector2(lado.x * 16.0f, -kHasteDoManche + lado.y * 9.0f);
    for (float s = -2.5f; s <= 2.5f; s += 1.0f) Linha(base + Vector2(s, 0.0f), topo + Vector2(s, 0.0f), kBranco);
    Disco(topo, kBolaDoManche, kVermelhoDoManche);
    // A seta do lado da vez, saindo da bola.
    Seta(topo + lado * (kBolaDoManche + 6.0f), topo + lado * (kBolaDoManche + 28.0f), kBranco, 9.0f);
}

Generico::NaTela Generico::NaMao(const Painel::Jogador quem, const Painel::Botao botao, const Painel::Jeitos& jeitos) {
    const Painel::Jeito jeito = jeitos.De(quem);
    return {Painel::Simbolo(quem, botao, jeito), jeito == Painel::Jeito::ComATecla ? Painel::NomeDaTecla(quem, botao) : nullptr};
}

Generico::NaTela Generico::FocoNaMao(const Painel::Jogador quem, const Painel::Jeitos& jeitos) {
    const Painel::Jeito jeito = jeitos.De(quem);
    // O L2 nao e redondo: desenha-se como uma tecla, com o nome dele.
    if (Painel::EControle(jeito)) return {' ', Painel::NomeDoGatilho(jeito)};
    return {'4', jeito == Painel::Jeito::ComATecla ? Painel::NomeDaTeclaDoFoco(quem) : nullptr};
}

void Generico::Botao(const Vector2 centro, const NaTela& botao, size_t& k, const bool apertado) {
    const char* nomeDaTecla = botao.nomeDaTecla;
    // No computador, a tecla com o nome dela no lugar do disco com o numero.
    if (nomeDaTecla) {
        const Vector2 meio = centro + Vector2(0.0f, apertado ? 3.0f : 0.0f);
        const Vector2 meia(LarguraDaTecla(nomeDaTecla) / 2.0f, kAlturaDaTecla / 2.0f);
        EscreverTecla(k, nomeDaTecla, meio);
        if (EtiquetaDeCodigo* e = Tecla(k - 1)) {
            e->Redimensionar(static_cast<int>(2.0f * meia.x), static_cast<int>(kAlturaDaTecla));
            e->Pintar(kEscuro, apertado ? kAmarelo : SDL_Color{232, 236, 246, 255}, SDL_Color{20, 26, 52, 255});
        }
        // A beira de baixo, que some quando ela afunda.
        if (!apertado) for (float s = 0.0f; s < 4.0f; s += 1.0f) {
            Linha(meio + Vector2(-meia.x, meia.y + s), meio + Vector2(meia.x, meia.y + s), kApagado);
        }
        return;
    }
    // Apertado, o botao afunda e acende.
    const Vector2 c = centro + Vector2(0.0f, apertado ? 2.0f : 0.0f);
    if (!apertado) Disco(centro + Vector2(0.0f, 3.0f), kRaioDoBotao, kEscuro);
    Disco(c, kRaioDoBotao, apertado ? kAmarelo : kApagado);
    Circulo(c, kRaioDoBotao, kBranco, 24);
    Simbolo(botao.simbolo, c, 24.0f, kEscuro);
}

float Generico::LarguraDaTecla(const std::string& nome) { return nome.size() > 1 ? 92.0f : kAlturaDaTecla; }

void Generico::BotaoSegurado(const Vector2 centro, const NaTela& botao, size_t& k, const float te) {
    // Segurado: sempre aceso, com o anel de quem segura pulsando em volta. E o desenho do tiro
    // (o Botao 1 segurado atira sem parar) e o do foco.
    const char* nomeDaTecla = botao.nomeDaTecla;
    Botao(centro, botao, k, true);
    const float folga = 7.0f + 3.0f * std::sin(te * 6.0f);
    if (nomeDaTecla) {
        const Vector2 meio = centro + Vector2(0.0f, 3.0f);
        for (const float f : {folga, folga + 1.0f}) {
            Retangulo(meio, LarguraDaTecla(nomeDaTecla) + 2.0f * f, kAlturaDaTecla + 2.0f * f, kAmarelo);
        }
        return;
    }
    const float raio = kRaioDoBotao + folga;
    Circulo(centro, raio, kAmarelo, 28);
    Circulo(centro, raio + 1.0f, kAmarelo, 28);
}

void Generico::Sinal(const Vector2 centro, const bool mais, const float tamanho) {
    const SDL_Color cor = mais ? kVerde : kVermelho;
    for (float s = -2.0f; s <= 2.0f; s += 1.0f) {
        Linha(centro + Vector2(-tamanho, s), centro + Vector2(tamanho, s), cor);
        if (mais) Linha(centro + Vector2(s, -tamanho), centro + Vector2(s, tamanho), cor);
    }
}

void Generico::Visto(const Vector2 centro, const float tamanho) {
    const Vector2 a = centro + Vector2(-tamanho, 0.0f);
    const Vector2 b = centro + Vector2(-tamanho * 0.3f, tamanho * 0.65f);
    const Vector2 c = centro + Vector2(tamanho, -tamanho * 0.7f);
    for (float s = -4.0f; s <= 4.0f; s += 1.0f) {
        Linha(a + Vector2(0.0f, s), b + Vector2(0.0f, s), kVerde);
        Linha(b + Vector2(0.0f, s), c + Vector2(0.0f, s), kVerde);
    }
}

// ---- As teclas ----

EtiquetaDeCodigo* Generico::Tecla(const size_t k) {
    if (!mScene) return nullptr;
    while (mTeclas.size() <= k) {
        auto nova = std::make_unique<EtiquetaDeCodigo>(mScene, " ", 90, 24, kOrdemDasLinhas + 1);
        nova->Mostrar(false);
        mTeclas.push_back(nova.get());
        mScene->AddActor(std::move(nova));
    }
    return mTeclas[k];
}

void Generico::EsconderTeclas() {
    for (EtiquetaDeCodigo* e : mTeclas) if (e) e->Mostrar(false);
}

void Generico::Letreiro(const bool mostrar, const std::string& titulo, const std::string& subtitulo,
                        const SDL_Color cor, const float y) {
    if (!mostrar) {
        if (mTitulo) mTitulo->Mostrar(false);
        if (mSubtitulo) mSubtitulo->Mostrar(false);
        return;
    }
    if (!mScene) return;
    if (!mTitulo) {
        auto t = std::make_unique<EtiquetaDeCodigo>(mScene, " ", 520, 70, kOrdemDasLinhas + 3, 54);
        mTitulo = t.get();
        mScene->AddActor(std::move(t));
        auto s = std::make_unique<EtiquetaDeCodigo>(mScene, " ", 520, 32, kOrdemDasLinhas + 3, 22);
        s->Pintar(SDL_Color{0, 0, 0, 0}, SDL_Color{10, 12, 24, 200}, SDL_Color{225, 232, 250, 255});
        mSubtitulo = s.get();
        mScene->AddActor(std::move(s));
    }
    const SDL_FRect c = Campo();
    const float x = c.x + c.w / 2.0f;
    mTitulo->Pintar(SDL_Color{cor.r, cor.g, cor.b, 220}, SDL_Color{10, 12, 24, 225}, cor);
    mTitulo->Escrever(titulo);
    mTitulo->SetPosition(Vector2(x, y));
    mTitulo->Mostrar(true);
    mSubtitulo->Escrever(subtitulo);
    mSubtitulo->SetPosition(Vector2(x, y + 56.0f));
    mSubtitulo->Mostrar(true);
}

void Generico::EscreverTecla(size_t& k, const std::string& texto, const Vector2 onde) {
    EtiquetaDeCodigo* e = Tecla(k++);
    if (!e) return;
    e->Redimensionar(90, 24);
    e->Pintar(SDL_Color{235, 240, 255, 120}, SDL_Color{10, 12, 24, 215}, SDL_Color{240, 244, 255, 255});
    e->Escrever(texto);
    e->SetPosition(onde);
    e->Mostrar(true);
}
