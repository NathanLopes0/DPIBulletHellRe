//
// Created by nslop on 16/09/2024.
//

#include "Battle.h"

#include "../../Aluno/Progresso.h"
#include "../../Regras/Nota.h"

#include <algorithm>
#include <cmath>
#include <random>

#include "BattleHUD.h"
#include "AprendizadosEmCampo.h"
#include "Agravantes/AgravanteEmCampo.h"
#include "DesenhoSobreOsAlunos.h"
#include "EfeitoDaTroca.h"
#include "EfeitosDaBatalha.h"
#include "NumeroDePerto.h"
#include "FaixaDaNota.h"
#include "MolduraDoCampo.h"
#include "MusicaDaBatalha.h"
#include "PausaDaBatalha.h"
#include "PlacarDaFase.h"
#include "GradeDoSemestre.h"
#include "RelogioDaFase.h"
#include "ProjectileManager.h"
#include "TelaDoResultado.h"
#include "FormaturaNasPilastras.h"
#include "../../Motor/AudioSystem.h"
#include "../../Motor/Font.h"
#include "../../Interface/Pausa.h"
#include "../../Interface/Resultado.h"
#include "../../Actors/Player/Player.h"
#include "../../Actors/Player/PlayerProjectile.h"
#include "../../Actors/Teachers/Boss.h"
#include "../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../Actors/Teachers/BossFactory/IBossFactory.h"
#include "../../Components/ColliderComponents/CentroDe.h"
#include "../../Components/ColliderComponents/CircleColliderComponent.h"
#include "../../Components/RigidBodyComponent.h"
#include "../../Components/DrawComponents/DrawAnimatedComponent.h"
#include "../../Components/DrawComponents/DrawMolduraDoCampoComponent.h"
#include "../../Components/DrawComponents/DrawTextComponent.h"
#include "../../Actors/Teachers/ExtraPointItem.h"
#include "MedidorDaDupla.h"
#include "MomentosDaDupla.h"
#include "../../Attacks/FasesDeAtaqueArquivo.h"
#include "../../Interface/Devolutiva.h"
#include "../../Regras/PontoExtra.h"
#include "../../Regras/Raspao.h"
#include "../../Regras/Cobertura.h"
#include "../../Aluno/Matricula.h"
#include "../../Aluno/Mencoes.h"
#include "../../Aluno/Rival.h"
#include "../../Aluno/FichaArquivo.h"
#include "../../Aluno/ProvaDaSemanaArquivo.h"
#include "ContagemDaProva.h"
#include "../../Motor/Random.h"
#include "../../Motor/Relogio.h"
#include "../../Regras/Destrutivel.h"
#include "../../Actors/Orientador/Orientador.h"
#include "../../Curso/Aprendizados/Foco.h"
#include "../../Curso/MateriasArquivo.h"
#include "../../Curso/SemestreArquivo.h"
#include "../../Personagem/PersonagensArquivo.h"

#include "../../Motor/CaminhosArquivo.h"
#include "../../Motor/Fontes.h"
#include "DevolutivaDaBatalha.h"
#include "RegistroDaTentativa.h"
#include "MedidaDoSemestre.h"
#include "MelhoriasEmCampo.h"
#include "CosmeticosEmCampo.h"
#include "../../Interface/QuadroDasMelhorias.h"
#include "RelatorioDaSimulacao.h"
#include "ClaroesDaMoldura.h"
#include "FundoDaBatalha.h"
#include "../../Components/DrawComponents/CenasDoFundo.h"
#include "TelaDeCarregamento.h"
#include "../../Components/AIComponents/FSMComponent.h"

// Quantas instâncias de cada tipo de projétil são pré-aquecidas no pool antes da batalha começar.

static constexpr int kPreAquecidosPorTipo = 300;

namespace {

/// O colisor de um jogador, ou nullptr se nao houver jogador ou colisor.
const CircleColliderComponent* ColisorDe(const Player* jogador) {
    return jogador ? jogador->GetComponent<CircleColliderComponent>() : nullptr;
}

} // namespace

Battle::Battle(Game* game, const int selectedStage)
    : Scene(game, SceneType::Battle)
    , mConta(Progresso::kNotaInicial)
    , mMateria(selectedStage)
{
    if (game) mCondicao = game->Condicao();
    mMira = Papeis::Mira(mCondicao.Ligada(Experimento::Mecanica::Papeis));
}

Battle::~Battle() {
    Avisar([&](OuvinteDaBatalha& o) { o.AoTerminar(*this, Tentativas::Resultado::Abandonou, false); });
}

//region LoadFunctions
void Battle::Load() {

    // 1.
    mProjeteis = std::make_unique<ProjectileManager>();

    MedidaDoSemestre* const medidaDoSemestre = CriarOuvintes();

    // Toda batalha comeca em 40, mesmo que o aluno ja tenha tirado mais nesta materia, e sem os
    // acertos de ontem: quem foi atingido ontem nao perde a nota cheia de hoje.
    mConta = Nota::Conta(Progresso::kNotaInicial, mGame->QuantosJogadores());
    mAvisoDeFaseLimpa = 0.0f;

    // O modo e a semente antes do chefe: a fabrica e o chefe podem perguntar pelos dois.
    mNivel = mGame->NivelDeDificuldade();
    mProvaFinal = mGame->EmSemestre() && mGame->SemestreEmCurso()->NaFinal();

    EscolherOAjuste();
    EscolherASemente();

    // 2.
    CriarJogadores();
    // No semestre, o bolso de cada aluno e o do caderno dele: sem a classe Ponto Extra, fechado
    // (Aprendizados::Estrelas; requisitos-semestre.md, D16). E o Botao 4 so vale com a classe Foco
    // (Aprendizados::Foco, D20) - ou na prova final, em que a prova do FPS pede o foco de todo mundo (D21).
    if (const Semestre::Andamento* andamento = mGame->EmSemestre() ? mGame->SemestreEmCurso() : nullptr) {
        for (size_t quem = 0; quem < std::min(mJogadores.size(), andamento->Alunos()); ++quem) {
            if (!mJogadores[quem]) continue;
            mJogadores[quem]->DefinirBolso(andamento->BolsoDe(quem));
            mJogadores[quem]->LiberarOFoco(mProvaFinal || Aprendizados::Foco::Liberado(andamento->Caderno(quem)));
        }
    }
    // Os momentos da dupla antes do chefe: a primeira fase ja avisa ao comecar (Boss::Start). Sorteados
    // so nas materias em que cabem; nas outras, so os que o tutorial da dupla pede.
    if (mJogadores.size() >= 2) {
        const Materias::Materia* m = Materias::Carregadas().Por(mMateria);
        const bool sorteia = m && Momentos::Cabem(m->orientacao, m->secreta, m->tutorial);
        mMomentos = std::make_unique<MomentosDaDupla>(*this, mGame->GetWindowWidth(), sorteia);
    }
    CriarChefe();
    CriarOrientador();
    CriarHUD();
    // A base e privada: a conversao para as regras so vale aqui dentro, e nao no make_unique.
    Colisoes::Regras& regras = *this;
    mColisoes = std::make_unique<Colisoes>(mJogadores, mCorpos, mPontosExtras, *mEfeitos, regras);
    mDesenhoSobreOsAlunos = std::make_unique<DesenhoSobreOsAlunos>(*this);
    mMedidorDaDupla = std::make_unique<MedidorDaDupla>(*this, mGame->GetWindowWidth(), mGame->GetWindowHeight());
    mPausa = std::make_unique<PausaDaBatalha>(*this, mFonteDaNota.get(), GetPlayfieldBounds(),
                                              mGame->EmSemestre(), mProvaFinal);
    if (mGame->EmSemestre()) LigarOSemestre(medidaDoSemestre);

    // Os cosmeticos (CosmeticosEmCampo.h): so com alguem usando algum. Valem em qualquer prova, e so desenham.
    if (CosmeticosEmCampo::Ha(*this)) mOuvintes.push_back(std::make_unique<CosmeticosEmCampo>(*this));

    // Tocando desde o Load, ela comecava por cima de uma tela parada.

    // 3.
    ComecarCarregamento();

}

MedidaDoSemestre* Battle::CriarOuvintes() {
    const bool semestre = mGame->EmSemestre();
    // O registro da tentativa ouve a batalha desde o comeco. Na simulacao ele nao grava: os dados da
    // pesquisa sao so de gente jogando. A prova do semestre grava, com as colunas que a separam das do
    // curso (o formato 7 do tentativas.csv; requisitos-semestre.md, S9).
    mOuvintes.push_back(std::make_unique<RegistroDaTentativa>(!mGame->ConfiguracaoDaSimulacao().Ativa()));
    // E o relatorio da simulacao, quando pedido (--relatorio). No semestre, a luta nao fecha o jogo: quem
    // sai no fim e o semestre (Game::RegistrarNotaDoSemestre) - menos na medida de uma etapa so (--etapa).
    MedidaDoSemestre* medidaDoSemestre = nullptr;
    if (mGame->ConfiguracaoDaSimulacao().relatorio) {
        const auto& sim = mGame->ConfiguracaoDaSimulacao();
        // No semestre, tambem a medida dos poderes: antes do relatorio, que pode fechar o jogo no fim.
        if (semestre) {
            auto medida = std::make_unique<MedidaDoSemestre>();
            medidaDoSemestre = medida.get();
            mOuvintes.push_back(std::move(medida));
        }
        mOuvintes.push_back(std::make_unique<RelatorioDaSimulacao>(sim.sairNoFim && (!semestre || sim.etapa > 0)));
    }
    // E a devolutiva, que a tela do resultado mostra no fim.
    auto devolutiva = std::make_unique<DevolutivaDaBatalha>(mGame->QuantosJogadores(), mCondicao);
    mDevolutiva = devolutiva.get();
    mOuvintes.push_back(std::move(devolutiva));
    // E a contagem que os desafios pedem.
    auto contagem = std::make_unique<ContagemDaProva>();
    mContagem = contagem.get();
    mOuvintes.push_back(std::move(contagem));
    return medidaDoSemestre;
}

void Battle::EscolherOAjuste() {
    const bool semestre = mGame->EmSemestre();
    // O ajuste automatico de dificuldade (Ajuste.h): quem vem reprovando nesta materia ganha uma prova
    // um pouco mais leve. Na dupla, o menor dos dois degraus; a simulacao diz o dela (--ajuste).
    std::vector<int> degraus;
    for (const Sessao::Dados& s : mGame->Sessoes()) {
        degraus.push_back(Ajuste::NivelPara(s.progresso.ReprovacoesSeguidas(mMateria),
                                            s.progresso.Aprovado(mMateria), mNivel));
    }
    int degrau = Ajuste::DaDupla(degraus);
    if (!mCondicao.Ligada(Experimento::Mecanica::Ajuste)) degrau = 0;
    // O semestre tem a curva dele (Assets/semestre.json), igual para todo mundo: nunca alivia, e nas
    // ultimas provas aperta.
    if (semestre) degrau = 0;
    if (mGame->ConfiguracaoDaSimulacao().ajuste >= 0) degrau = mGame->ConfiguracaoDaSimulacao().ajuste;
    mAjuste = Ajuste::Do(degrau);
    const Semestre::Andamento* andamento = semestre ? mGame->SemestreEmCurso() : nullptr;
    if (andamento && andamento->Atual() && degrau == 0) {
        mAjuste = Ajuste::ComADupla(Ajuste::Apertada(andamento->Atual()->aperto), andamento->Atual()->apertoDaDupla,
                                    mGame->QuantosJogadores());
    }
    mConta.DefinirAlivio(mAjuste.perda);
    mConta.DefinirGanho(mAjuste.ganho);
    if (mAjuste.nivel > 0) {
        SDL_Log("BATALHA: ajuste de dificuldade no degrau %d (velocidade x%.2f, perda x%.2f)", mAjuste.nivel,
                static_cast<double>(mAjuste.velocidade), static_cast<double>(mAjuste.perda));
    }
}

void Battle::EscolherASemente() {
    const bool semestre = mGame->EmSemestre();
    // A simulacao prende a semente da luta (--variacao, ou a --semente); o jogo, nao.
    const auto& sim = mGame->ConfiguracaoDaSimulacao();
    mSemente = sim.variacao ? *sim.variacao
             : sim.semente  ? *sim.semente
                            : Variacao::SementeNova();
    // A prova da semana: na materia dela, a semente e a da semana - a mesma luta para todo mundo -, e
    // o sorteador global comeca dela tambem. A simulacao nao a faz: mede com a semente que pediu.
    mProvaDaSemana = false;
    if (semestre) {
        // A prova do semestre tem a semente dela, presa na do semestre (Semestre::SementeDaProva), e o
        // sorteador global comeca dela: a mesma semente, o mesmo semestre. E nunca e a prova da semana.
        mSemente = mGame->SementeDaProvaDoSemestre();
        Random::Seed(mSemente);
    } else if (!sim.Ativa()) {
        const ProvaDaSemana::Semana semana = ProvaDaSemana::Da(Relogio::Agora());
        if (ProvaDaSemana::MateriaDa(semana, Materias::Carregadas()) == mMateria) {
            mProvaDaSemana = true;
            mSemanaDaProva = semana;
            mSemente = ProvaDaSemana::Semente(semana);
            Random::Seed(mSemente);
        }
    }
    SDL_Log("BATALHA: semente %u, modo %s%s", mSemente, Dificuldade::Chave(mNivel),
            mProvaDaSemana ? " (prova da semana)" : semestre ? " (semestre)" : "");
}

void Battle::LigarOSemestre(MedidaDoSemestre* medidaDoSemestre) {
    const Semestre::Andamento* andamento = mGame->SemestreEmCurso();
    if (!andamento) return;

    // O que cada aluno aprendeu no semestre vale na luta (AprendizadosEmCampo.h): so no semestre, e so
    // com algum aprendizado - fora dele, nada disto nasce (requisitos-semestre.md, P1).
    mAprendizados.assign(mJogadores.size(), nullptr);
    for (size_t quem = 0; quem < std::min(mJogadores.size(), andamento->Alunos()); ++quem) {
        if (!mJogadores[quem] || andamento->Caderno(quem).Vazio()) continue;
        auto aprendizados = std::make_unique<AprendizadosEmCampo>(
            *this, *mJogadores[quem], andamento->Caderno(quem), quem > 0 ? &andamento->Caderno(0) : nullptr);
        aprendizados->Medir(medidaDoSemestre);
        mAprendizados[quem] = aprendizados.get();
        mOuvintes.push_back(std::move(aprendizados));
    }
    // As conexoes com uma peca em cada caderno.
    if (mAprendizados.size() == 2 && mAprendizados[0] && mAprendizados[1]) {
        AprendizadosEmCampo::Ligar(*mAprendizados[0], *mAprendizados[1]);
    }

    // O agravante da etapa (S7, AgravanteEmCampo.h): so no semestre, na etapa com agravante e na materia
    // que ja tem o dela - fora disso, nada disto nasce (P1).
    if (andamento->Atual() && andamento->Atual()->agravante > 0 && !mJogadores.empty() && mJogadores[0]) {
        const Semestre::Prova& prova = *andamento->Atual();
        if (const Materias::Materia* m = Materias::Carregadas().Por(prova.materia)) {
            if (const auto id = Agravantes::DaMateria(m->codigo)) {
                mOuvintes.push_back(std::make_unique<AgravanteEmCampo>(*this, mJogadores, *id, prova.agravante));
            }
        }
    }

    // O que as horas complementares de cada um compraram e que mexe na nota (MelhoriasEmCampo.h): so no
    // semestre, e so com quem tenha alguma dessas (P1).
    std::vector<HorasDoSemestre::Efeitos> melhorias;
    for (size_t quem = 0; quem < andamento->Alunos(); ++quem) melhorias.push_back(andamento->Melhorias(quem));
    if (std::any_of(melhorias.begin(), melhorias.end(), [](const auto& e) { return e.NaLuta(); })) {
        auto emCampo = std::make_unique<MelhoriasEmCampo>(*this, std::move(melhorias));
        mMelhorias = emCampo.get();
        mOuvintes.push_back(std::move(emCampo));
    }
}

void Battle::CriarChefe() {

    if (IBossFactory *factory = mGame->GetFactory(mMateria)) {

        auto boss = factory->CreateBoss(this);
        mChefe = dynamic_cast<Boss*>(this->AddActor(std::move(boss)));

        // O original e o primeiro corpo.
        mCorpos.clear();
        if (mChefe) mCorpos.push_back(mChefe);
        if (mChefe && mChefe->SoPagaNoQueEntrega()) mConta.GuardarOsGanhos();

        mChefe->SetPosition(Vector2(static_cast<float>(mGame->GetWindowWidth())/2.0f,
                                        static_cast<float>(mGame->GetWindowHeight())/6.0f));
    } else {
        // %d, e nao %s: mMateria e o enum int, ou seja um inteiro.
        SDL_Log("Erro fatal: Nenhuma BossFactory encontrada para a materia %d, "
                "voltando pra StageSelect", static_cast<int>(mMateria));
        mGame->RequestSceneChange(SceneType::StageSelect);
    }
}
void Battle::CriarOrientador() {

    mOrientador = nullptr;

    // So na materia que pede orientacao.
    const Materias::Lista& materias = Materias::Carregadas();
    const Materias::Materia* aqui = materias.Por(mMateria);
    if (!aqui || !aqui->orientacao) return;

    const int materia = mGame->Orientador();
    if (materia < 0) return;
    const Materias::Materia* dele = materias.Por(materia);
    IBossFactory* fabrica = mGame->GetFactory(static_cast<size_t>(materia));
    if (!dele || !fabrica) {
        SDL_Log("ORIENTADOR: a materia %d nao tem professor com batalha - o TCC segue sem orientador.",
                materia);
        return;
    }

    auto orientador = std::make_unique<Orientador>(this, dele->professor,
                                                   Caminhos::Asset(fabrica->Retrato() + ".png"));
    mOrientador = dynamic_cast<Orientador*>(AddActor(std::move(orientador)));
    if (mOrientador) mOrientador->Pousar();
}

void Battle::CriarHUD() {

    // Cria a HUD para segurar todas as infos.
    mHUD = std::make_unique<BattleHUD>(this);
    const Materias::Materia* aqui = Materias::Carregadas().Por(mMateria);
    mMoldura = std::make_unique<MolduraDoCampo>(*this, GetPlayfieldBounds(), mGame->GetWindowWidth(),
                                                mGame->GetWindowHeight(), mJogadores,
                                                aqui ? CenasDoFundo::Da(aqui->codigo) : nullptr);
    mEfeitos = std::make_unique<EfeitosDaBatalha>(*this);
    mOuvintes.push_back(std::make_unique<ClaroesDaMoldura>(mMoldura->Desenho()));
    mOuvintes.push_back(std::make_unique<FundoDaBatalha>(mMoldura->Fundo()));

    // A capsula do tempo segue o professor, e o BattleHUD a esvazia.
    if (mChefe) {
        mRelogio = std::make_unique<RelogioDaFase>(*this, *mChefe);
        mHUD->SetTimeBar(mRelogio->DesenhoDaCapsula());
    } else {
        SDL_Log("ERRO: CriarHUD chamado antes do mChefe ser criado!");
    }
    // A fonte da faixa e tambem a dos menus e da tela de carregamento.
    mFonteDaNota = std::make_unique<Font>();
    mFonteDaNota->Load(Caminhos::Asset(Fontes::kJogo));
    mFaixa = std::make_unique<FaixaDaNota>(*this, mFonteDaNota.get(), mGame->GetWindowWidth(),
                                           mGame->GetWindowHeight(), mConta.Valor(), mNivel);
    mNumeroDePerto = std::make_unique<NumeroDePerto>(*this, mFonteDaNota.get(), mGame->GetAudio(), mJogadores.size());
    // O quadro da sala, no canto de cima a esquerda.
    mFonteDoPlacar = std::make_unique<Font>();
    mFonteDoPlacar->Load(Caminhos::Asset(Fontes::kPlacar));
    mPlacar = std::make_unique<PlacarDaFase>(*this, mFonteDoPlacar.get(), mMoldura->AreaDoAluno().esquerda);
    // No semestre, no canto de cima a direita, a grade das provas e o caderno (requisitos-semestre.md, S8).
    // Fora dele, nada nasce.
    if (const Semestre::Andamento* andamento = mGame->EmSemestre() ? mGame->SemestreEmCurso() : nullptr) {
        mGradeDoSemestre = std::make_unique<GradeDoSemestre>(*this, mFonteDaNota.get(), mMoldura->AreaDoAluno().direita,
                                                             *andamento, Materias::Carregadas());
    }
    mEfeitoDaTroca = std::make_unique<EfeitoDaTroca>(*this);

}
void Battle::CriarJogadores() {

    // Um aluno por sessao.
    const size_t quantos = mGame->QuantosJogadores();

    const SDL_FRect campo = GetPlayfieldBounds();

    for (size_t quem = 0; quem < quantos; ++quem) {

        auto player = std::make_unique<Player>(this, quem);

        // Nasce dentro do campo, e nao numa fracao da janela.
        const auto alturaDoAluno = static_cast<float>(
            player->GetComponent<DrawAnimatedComponent>()->GetSpriteHeight());

        // Lado a lado, repartindo a largura em partes iguais.
        const float fatia = campo.w / static_cast<float>(quantos + 1);
        const float x = campo.x + fatia * static_cast<float>(quem + 1);
        const float y = campo.y + campo.h - alturaDoAluno;

        player->SetPosition(Vector2(x, y));
        mJogadores.push_back(dynamic_cast<Player*>(this->AddActor(std::move(player))));
    }
}
void Battle::AtualizarPlacar() {
    if (!mPlacar || !mChefe) return;

    // FaseAtual, e nao o nome que a maquina de estados acabou de trocar. O quadro mostra so o titulo
    // da parte da fase (Boss::TituloDaFase), e nao cada coisa que o professor escreve durante ela.
    mPlacar->Mostrar(Intercambio::Avisando(mRelogioDoIntercambio) ? mChefe->AvisoDoIntercambio()
                                                                  : mChefe->TituloDaFase(mChefe->FaseAtual()));
}

void Battle::AtualizarIntercambio(const float deltaTime) {
    if (!mChefe) return;

    // O relogio e da fase.
    const std::string& fase = mChefe->FaseAtual();
    if (fase != mFaseDoIntercambio) {
        mFaseDoIntercambio = fase;
        mRelogioDoIntercambio = Intercambio::Relogio{};
        if (const auto ic = mChefe->IntercambioDaFase(fase)) {
            mRelogioDoIntercambio.aCada = ic->first;
            mRelogioDoIntercambio.aviso = ic->second;
        }
    }

    const bool trocou = Intercambio::Avancar(mRelogioDoIntercambio, deltaTime);

    // O destino e recalculado todo quadro, e nao congelado quando o aviso acende.
    std::vector<Vector2> posicoes;
    for (const Player* jogador : mJogadores) {
        if (jogador) posicoes.push_back(jogador->GetPosition());
    }
    const auto destinos = Intercambio::Destinos(
        posicoes, static_cast<float>(mGame->GetWindowWidth()));

    if (trocou) {
        for (size_t i = 0; i < mJogadores.size() && i < destinos.size(); ++i) {
            if (mJogadores[i]) mJogadores[i]->SetPosition(destinos[i]);
        }
        mEfeitoDaTroca->Trocou(posicoes, destinos);
        // O chefe fica sabendo, depois que os alunos ja estao no lugar novo.
        mChefe->OnIntercambio();
    }

    mEfeitoDaTroca->Atualizar(deltaTime, Intercambio::Proximidade(mRelogioDoIntercambio), posicoes, destinos);
}

void Battle::ComecarCarregamento() {

    mTiposACarregar.clear();

    if (mChefe) {
        // Pega exatamente os nomes que este Boss registrou.
        mTiposACarregar = mChefe->GetProjectileFactoryNames();
    }

    mTiposNoTotal = static_cast<int>(mTiposACarregar.size());

    mCarregando = true;

    // Pausa o Player durante o carregamento.
    for (Player* jogador : mJogadores) {
        if (jogador) jogador->SetState(ActorState::Paused);
    }

    mTelaDeCarregamento = std::make_unique<TelaDeCarregamento>(*this, Materias::Carregadas().Por(mMateria), mNivel,
                                                               mFonteDaNota.get(), mFonteDoPlacar.get());
}

void Battle::AvancarCarregamento(const float deltaTime) {

    // Processa um tipo de projétil inteiro nesta chamada.
    if (!mTiposACarregar.empty()) {
        const std::string nextName = mTiposACarregar.back();
        mTiposACarregar.pop_back();
        if (ProjectileFactory* factory = mChefe ? mChefe->GetProjectileFactory(nextName) : nullptr) {
            factory->Prewarm(this, mChefe, kPreAquecidosPorTipo);
        }
    }

    // O primeiro quadro carrega o Load inteiro no deltaTime.
    const float feito = mTiposNoTotal > 0
        ? static_cast<float>(mTiposNoTotal - static_cast<int>(mTiposACarregar.size())) /
          static_cast<float>(mTiposNoTotal)
        : 1.0f;
    mTelaDeCarregamento->Avancar(feito, std::min(deltaTime, 0.05f));
    if (mTelaDeCarregamento->Acabou()) TerminarCarregamento();
}

void Battle::TerminarCarregamento() {

    mCarregando = false;

    mTelaDeCarregamento->Remover();
    mTelaDeCarregamento.reset();

    // A etapa do semestre e a materia podem pedir a sua (as provas mais dificeis, a secreta e o TCC tem a delas).
    const Semestre::Andamento* andamento = mGame->EmSemestre() ? mGame->SemestreEmCurso() : nullptr;
    const Semestre::Etapa* etapa = andamento ? Semestre::Carregadas().EtapaDe(andamento->Feitas()) : nullptr;
    const Semestre::Prova* prova = andamento ? andamento->Atual() : nullptr;
    mMusica = std::make_unique<MusicaDaBatalha>(mGame->GetAudio());
    mMusica->Comecar(Materias::Carregadas().Por(mMateria), etapa ? etapa->musica : Materias::Musica{},
                     prova ? FasesDaProva{prova->fasesExtras, prova->aFinal} : FasesDaProva{});

    // Reativa o Player, pausado em ComecarCarregamento().
    for (Player* jogador : mJogadores) {
        if (jogador) jogador->SetState(ActorState::Active);
    }

    Avisar([&](OuvinteDaBatalha& o) { o.AoComecar(*this); });

    if (mChefe) {
        mChefe->Start();
    }
}

//endregion LoadFunctions
//region UpdateFunctions
void Battle::OnUpdate(float deltaTime) {

    // ---- A simulacao (Simulacao.h): a pausa, o foco e o fim, num quadro dado ----
    {
        const auto& sim = mGame->ConfiguracaoDaSimulacao();
        const int quadro = mGame->Quadro();
        if (quadro == sim.pausaNoQuadro) AbrirPausa();
        if (quadro == sim.focoNoQuadro) AoPerderOFoco();
        if (quadro == sim.fimNoQuadro) {
            if (sim.fimComNota) mConta.Definir(*sim.fimComNota);
            EncerrarBatalha(sim.fimAprovado);
        }
    }

    // ---- Tela de Carregamento (pré-aquecimento dos pools de projétil) ----
    if (mCarregando) {
        AvancarCarregamento(deltaTime);
        return;
    }

    // ---- A pausa: a cena ja nao atualizou os atores (Scene::mAtoresCongelados), ----
    if (mPausa->Parada()) {
        Avisar([&](OuvinteDaBatalha& o) { o.AoPassarOTempo(*this, deltaTime, true); });
        if (mPausa->Avancar(deltaTime)) Retomar();
        return;
    }

    // ---- O fim da luta: o painel do resultado esta na tela (EncerrarBatalha) ----
    if (mAcabando) {
        // O ClearBossProjectiles() de EncerrarBatalha apenas marca os projeteis.
        if (mProjeteis) mProjeteis->Cleanup();
        if (mFormatura) {
            mFormatura->Atualizar(deltaTime);
            if (!mResultado && mFormatura->Terminou()) AbrirOPainelDoResultado();
        }
        if (mResultado) mResultado->Avancar(deltaTime);
        return;
    }

    // A cena base já atualiza todos os atores.
    Avisar([&](OuvinteDaBatalha& o) { o.AoPassarOTempo(*this, deltaTime, false); });
    mRelogioDaLuta += deltaTime;

    // Atualiza os sistemas principais apenas da Battle (os atores são atualizados pela Scene)
    if (mProjeteis) mProjeteis->Update(deltaTime);

    // O fio da explicacao e a turma, antes das colisoes: o fio desfaz neste mesmo quadro.
    LigarOsDois();
    // O cadeado tambem: o professor fica onde o fechou antes de alguem acertar uma metade.
    PrepararOsMomentos();
    // Orquestra a checagem de colisões.
    VerificarColisoes();
    mMira.Avancar(deltaTime);
    MostrarOsConvites();
    AtualizarOsBrancos(deltaTime);
    AtualizarOsMomentos(deltaTime);
    mDesenhoSobreOsAlunos->Atualizar(deltaTime, mJogadores, FocoDaMira());
    mEstudoEmGrupo = std::max(0.0f, mEstudoEmGrupo - deltaTime);
    if (mMedidorDaDupla && mCondicao.Ligada(Experimento::Mecanica::Medidor)) {
        mMedidorDaDupla->Atualizar(deltaTime, mMedidorDaAjuda.Fracao(0), mMedidorDaAjuda.Fracao(1),
                                   mEstudoEmGrupo / Ajuda::kDuracaoDoEstudo, mJogadores);
    }
    MarcarOCaminhoDosAlunos();
    if (mMoldura) mMoldura->Atualizar(mJogadores, mCorpos, mFonteDoPlacar.get());
    mEfeitos->AvancarOndas(deltaTime, mProjeteis->GetBossProjectiles());
    mEfeitos->Desenhar(deltaTime, mFaixa->Ponta(mConta.Valor()));

    if (mHUD) mHUD->OnUpdate(deltaTime, mChefe && mChefe->Congelado());
    if (mMusica) mMusica->SeguirORelogio(deltaTime, mChefe && mChefe->Congelado());
    if (mCapturando > 0.0f) mCapturando = std::max(0.0f, mCapturando - deltaTime);

    if (mRelogio && mChefe && mHUD) mRelogio->Seguir(*mChefe, mHUD->Restante());
    mNumeroDePerto->Atualizar(deltaTime);
    mFaixa->Atualizar(mConta.Valor(), mAvisoDeFaseLimpa > 0.0f, Nota::PerdeuACheia(mConta.AcertosQueContam()));

    AtualizarIntercambio(deltaTime);
    AtualizarPlacar();

    // Purga os ponteiros observadores de pontos extras.
    mPontosExtras.erase(std::remove_if(mPontosExtras.begin(), mPontosExtras.end(),
        [](const ExtraPointItem* item) {
            return item->GetState() == ActorState::Destroy;
        }), mPontosExtras.end());

    if (mAvisoDeFaseLimpa > 0.0f) mAvisoDeFaseLimpa -= deltaTime;
    Avisar([&](OuvinteDaBatalha& o) { o.AoFimDoQuadro(*this); });
    // No semestre, a recarga de cada aprendizado na grade do canto (requisitos-semestre.md, S8).
    for (size_t quem = 0; mGradeDoSemestre && quem < mAprendizados.size(); ++quem) {
        if (mAprendizados[quem]) mGradeDoSemestre->Recarregar(quem, mAprendizados[quem]->Recargas());
    }

    // Se a nota cair a 0, termina a fase.
    if (mConta.Valor() <= 0 && !mGame->ConfiguracaoDaSimulacao().imortal) {
        EncerrarBatalha(false);
    }

}
//endregion UpdateFunctions

void Battle::OnProcessInput(const Uint8* keyState) {
    // Nao chame ProcessInput dos jogadores aqui.

    // O START de qualquer jogador, ou o ESC de quem desenvolve. E borda, e nao estado: segurado, ele
    // abriria e fecharia a pausa a cada quadro.
    const bool esc = keyState[SDL_SCANCODE_ESCAPE] != 0 || Painel::AlgumApertado(keyState, Painel::Sistema::Start);
    const bool escNovo = mBordaEsc.Bateu(esc);
    const bool selectNovo = mBordaSelect.Bateu(Painel::AlgumApertado(keyState, Painel::Sistema::Select));

    if (mAcabando) {
        if (mResultado) mResultado->Processar(keyState);
        else if (mFormatura) mFormatura->Processar(keyState);
        return;
    }
    if (!mPausa) return;
    if (mPausa->Aberta()) {
        switch (mPausa->Processar(keyState, escNovo, selectNovo)) {
            case PausaDaBatalha::Pedido::Recomecar:
                // A mesma materia, de novo e do zero: a troca de cena refaz a batalha com o que o Game guarda.
                SairDaBatalha(SceneType::Battle);
                break;
            case PausaDaBatalha::Pedido::Sair:
                // No semestre, quem sai pela pausa tranca o semestre, e ve o fim dele.
                if (mGame->EmSemestre()) {
                    mGame->TrancarSemestre();
                    SairDaBatalha(SceneType::Semestre);
                    break;
                }
                SairDaBatalha(SceneType::StageSelect);
                break;
            case PausaDaBatalha::Pedido::Nada:
                break;
        }
        return;
    }
    // Na contagem, a pausa reabre o menu: quem se arrependeu de voltar nao precisa esperar o 1.
    if ((escNovo || selectNovo) && Pausa::PodePausar(mGame->NoGabinete(), EmCombate())) {
        AbrirPausa();
        // O SELECT vai direto para as opcoes; a volta delas e para o menu da pausa.
        if (selectNovo) mPausa->AbrirAsOpcoes();
    }
}

void Battle::AoPerderOFoco() {
    if (mPausa && Pausa::PausaAoPerderOFoco(mGame->NoGabinete(), EmCombate(), mPausa->Aberta())) AbrirPausa();
}

//region Pausa
void Battle::AbrirPausa() {
    if (!mPausa) return;
    mPausa->Abrir(mChefe ? mChefe->Extras() : nullptr);
    mAtoresCongelados = true;

    // O aluno para onde esta.
    for (Player* jogador : mJogadores) {
        if (jogador) if (auto* rb = jogador->GetComponent<RigidBodyComponent>()) rb->SetVelocity(Vector2::Zero);
    }
    if (mMusica) mMusica->Pausar();
}

void Battle::Retomar() {
    mAtoresCongelados = false;
    if (mMusica) mMusica->Retomar();
}

void Battle::SairDaBatalha(const SceneType destino) {
    Abandonar();
    // Quem sai do tutorial pela pausa segue a entrada do mesmo jeito.
    if (EhTutorial() && destino == SceneType::StageSelect) {
        mGame->DepoisDoTutorial();
        return;
    }
    mGame->RequestSceneChange(destino);
}

bool Battle::EhTutorial() const {
    const Materias::Materia* m = Materias::Carregadas().Por(mMateria);
    return m && m->tutorial;
}

void Battle::Abandonar() {
    // Quem sai pela pausa desistiu - inclusive no Recomecar, e quem a deixou aberta no gabinete.
    Avisar([&](OuvinteDaBatalha& o) { o.AoTerminar(*this, Tentativas::Resultado::Abandonou, false); });
    if (mProjeteis) {
        mProjeteis->ClearBossProjectiles();
        mProjeteis->Cleanup();
    }
    for (Boss* corpo : Corpos()) if (corpo) corpo->AoTerminarABatalha();
}

bool Battle::Pausada() const {
    return !mAcabando && mPausa && mPausa->Aberta();
}

SDL_Point Battle::TremorDaTela() const {
    // Na pausa, na contagem da volta e no resultado nada anda: um tremor pela metade deixaria a tela torta.
    if (mAcabando || !mEfeitos || (mPausa && mPausa->Parada())) return {0, 0};
    const Vector2 t = mEfeitos->Tremor();
    return {static_cast<int>(std::lround(t.x)), static_cast<int>(std::lround(t.y))};
}

void Battle::AoSairPorOciosidade() {
    Abandonar();
}
//endregion Pausa

void Battle::VerificarColisoes() {
    Avisar([&](OuvinteDaBatalha& o) { o.AoAntesDasColisoes(*this); });
    if (mColisoes && mProjeteis) {
        mColisoes->Verificar(mChefe, mProjeteis->GetBossProjectiles(), mProjeteis->GetPlayerProjectiles());
    }
}

std::string Battle::EntrarNoRankingDaSemana() {
    const bool dupla = mJogadores.size() > 1;
    const bool dificil = mNivel == Dificuldade::Nivel::Dificil;
    const std::string quando = Relogio::Agora();

    // Uma entrada por aluno com ficha: o visitante nao tem matricula para o ranking.
    std::string quem;
    for (size_t i = 0; i < mGame->Sessoes().size(); ++i) {
        if (!mGame->ProgressoEGravado(i)) continue;
        ProvaDaSemana::Entrada e;
        e.semana = mSemanaDaProva.segunda;
        e.materia = Materias::Carregadas().CodigoDe(mMateria);
        e.dupla = dupla;
        e.dificil = dificil;
        e.matricula = mGame->MatriculaDe(i);
        if (dupla) e.parceiro = Sessao::ParceiroDe(mGame->Sessoes(), i);
        e.nota = mConta.Valor();
        e.quando = quando;
        ProvaDaSemana::Acrescentar(e);
        if (quem.empty()) quem = ProvaDaSemana::Quem(e);
    }
    if (quem.empty()) return "";

    const auto ranking = ProvaDaSemana::Ranking(ProvaDaSemana::Carregar(), mSemanaDaProva, dupla, dificil);
    const int posicao = ProvaDaSemana::PosicaoDe(ranking, quem);
    if (posicao <= 0) return "";
    return std::to_string(posicao) + "º de " + std::to_string(ranking.size());
}

void Battle::DeixarPendencia(std::function<void()> fechar, const void* dono) {
    mPendencias.erase(std::remove_if(mPendencias.begin(), mPendencias.end(),
                                     [dono](const auto& pendencia) { return pendencia.first == dono; }),
                      mPendencias.end());
    if (fechar) mPendencias.emplace_back(dono, std::move(fechar));
}

void Battle::FecharPendencias() {
    const auto pendencias = std::move(mPendencias);
    mPendencias.clear();
    for (const auto& [dono, fechar] : pendencias) fechar();
}

void Battle::CapturarAcertos(const float segundos, std::function<void(Player&)> aoCapturar) {
    mCapturando = std::max(0.0f, segundos);
    mAoCapturar = std::move(aoCapturar);
}

void Battle::AlunoAcertado(Player& aluno, const std::string& causa, const float multiplicador, const bool porUmTiro) {
    // Dentro do try, o acerto e uma excecao capturada: nao tira nota nem entra na devolutiva.
    if (mCapturando > 0.0f) {
        if (mAoCapturar) mAoCapturar(aluno);
        return;
    }
    // O snapshot do semestre desfaz o acerto: a VM restaura, e a nota fica (AprendizadosEmCampo.h).
    for (AprendizadosEmCampo* aprendizados : mAprendizados) {
        if (aprendizados && aprendizados->DesfazerOAcerto(aluno)) return;
    }
    // O atestado das horas complementares: a nota fica, e o 100 continua possivel (Nota::Conta::Perdoar).
    const bool perdoado = mMelhorias && mMelhorias->Perdoar(PosicaoDoAluno(&aluno), aluno.GetPosition());
    if (perdoado) mConta.Perdoar();
    const float perda = perdoado ? 0.0f : mConta.Descer(multiplicador);
    Avisar([&](OuvinteDaBatalha& o) { o.AoPerderNota(*this, aluno, causa, perda); });
    // O perdoado ja tem o som dele (MelhoriasEmCampo).
    if (!perdoado) SentirODano(aluno);
    Avisar([&](OuvinteDaBatalha& o) { o.AoSerAcertado(*this, aluno, porUmTiro); });
    ErrouNoBranco(aluno);
}

bool Battle::AcertarOAluno(Player& aluno, const std::string& causa) {
    if (!EmCombate() || aluno.EstaInvencivel()) return false;
    aluno.DefinirInvencivel(true);
    Faiscar(CentroDe(aluno), Hud::Faisca::Dano);
    AlunoAcertado(aluno, causa, 1.0f, false);
    return true;
}

void Battle::GolpearSemContar(Player& aluno, const float nota) {
    if (!EmCombate()) return;
    mConta.Definir(nota);
    aluno.DefinirInvencivel(true);
    Faiscar(CentroDe(aluno), Hud::Faisca::Dano);
    if (mMoldura) mMoldura->Desenho().Acender(SDL_Color{255, 60, 50, 255}, 0.5f);
    SentirODano(aluno);
}

void Battle::SentirODano(const Player& aluno) {
    if (mEfeitos) mEfeitos->Tremer();
    if (const int quem = PosicaoDoAluno(&aluno); quem >= 0) mNumeroDePerto->Errou(static_cast<size_t>(quem));
    if (mGame && mGame->GetAudio()) mGame->GetAudio()->PlaySound("dano.wav", false);
}

void Battle::ErrouNoBranco(Player& aluno) {
    // So na dupla: sozinho nao ha quem explique, e o branco seria so castigo.
    if (mJogadores.size() < 2) return;
    const int i = PosicaoDoAluno(&aluno);
    if (i < 0 || i > 1 || !mBrancos[static_cast<size_t>(i)].Errou(mRelogioDaLuta)) return;
    // A medida conta sempre; o experimento sem branco so nao o aplica (Experimento.h).
    Avisar([&](OuvinteDaBatalha& o) { o.AoDarBranco(*this, aluno); });
    if (!mCondicao.Ligada(Experimento::Mecanica::Branco)) return;
    aluno.DefinirDeBranco(true);
    if (mGame && mGame->GetAudio()) mGame->GetAudio()->PlaySound("branco.wav", false);
}

void Battle::AtualizarOsBrancos(const float deltaTime) {
    if (mJogadores.size() < 2 || !mJogadores[0] || !mJogadores[1]) return;
    const bool ligado = mCondicao.Ligada(Experimento::Mecanica::Branco);
    const bool perto = (CentroDe(*mJogadores[0]) - CentroDe(*mJogadores[1])).Length() <= Branco::kAlcance;

    bool explicou = false;
    for (size_t i = 0; i < 2; ++i) {
        const size_t j = 1 - i;
        if (!mBrancos[i].DeBranco()) continue;
        // Quem esta perto explica: depressa, de cabeca fresca; devagar, se tambem esta de branco. Sem o
        // branco ligado, ninguem explica - ele so passa sozinho, e e contado.
        const float tempo = !ligado || !perto ? 0.0f
                                              : (mBrancos[j].DeBranco() ? Branco::kLembrarJuntos : Branco::kExplicar);
        const Branco::Fim fim = mBrancos[i].Avancar(mRelogioDaLuta, deltaTime, tempo);
        if (fim == Branco::Fim::Nao) continue;
        mJogadores[i]->DefinirDeBranco(false);
        if (fim == Branco::Fim::Sozinho) continue;
        explicou = true;
        if (mBrancos[j].DeBranco()) {
            // Os dois de branco se lembraram juntos: saem no mesmo quadro, e cada um explicou o outro.
            mBrancos[j].Acabar(mRelogioDaLuta);
            mJogadores[j]->DefinirDeBranco(false);
            ExplicouAMateria(j, i, 0.5f);
            ExplicouAMateria(i, j, 0.5f);
        } else {
            ExplicouAMateria(j, i, 1.0f);
        }
    }
    if (explicou && mGame && mGame->GetAudio()) mGame->GetAudio()->PlaySound("explicou.wav", false);

    // O desenho de quem ainda esta de branco: o que ele ve, e o caminho do parceiro ate ele.
    if (!ligado) return;
    for (size_t i = 0; i < 2; ++i) {
        if (!mBrancos[i].DeBranco()) continue;
        const size_t j = 1 - i;
        mDesenhoSobreOsAlunos->Branco(mJogadores[i], i, mBrancos[i].Resto(), mJogadores[j], mBrancos[i].Explicado(), j);
    }
}

Vector2 Battle::CentroDoAluno(const Player* p) const {
    return p ? CentroDe(*p) : Vector2::Zero;
}

bool Battle::NaTurma(const Player* quem) const {
    if (mJogadores.size() < 2 || !mCondicao.Ligada(Experimento::Mecanica::Turma)) return false;
    const Player* outro = OutroJogador(quem);
    return outro && Juntos::DeTurma(CentroDoAluno(quem), CentroDoAluno(outro));
}

bool Battle::FioNaDupla() const {
    return mJogadores.size() >= 2 && mCondicao.Ligada(Experimento::Mecanica::Fio);
}

std::optional<std::pair<Vector2, Vector2>> Battle::FioAgora() const {
    if (!mColisoes) return std::nullopt;
    return mColisoes->FioDoQuadro();
}

void Battle::AcendeuComOFio(const Vector2 onde) {
    if (mJogadores.size() < 2) return;
    const float metade = Ajuda::Pontos(Ajuda::Tipo::Corte) / 2.0f;
    EncherOMedidor(0, metade, onde);
    EncherOMedidor(1, metade, onde);
}

void Battle::LigarOsDois() {
    if (!mColisoes) return;
    mColisoes->DefinirFio(std::nullopt);
    if (mJogadores.size() < 2 || !mJogadores[0] || !mJogadores[1]) return;
    const Vector2 a = CentroDoAluno(mJogadores[0]), b = CentroDoAluno(mJogadores[1]);
    if (mCondicao.Ligada(Experimento::Mecanica::Fio) &&
        Juntos::FioLigado(mJogadores[0]->Focado(), mJogadores[1]->Focado(), a, b)) {
        const Juntos::Trecho fio = Juntos::Aparado(a, b);
        mColisoes->DefinirFio(std::make_pair(fio.de, fio.ate));
        mDesenhoSobreOsAlunos->Fio(mJogadores[0], mJogadores[1]);
    } else if (NaTurma(mJogadores[0])) {
        mDesenhoSobreOsAlunos->Turma(mJogadores[0], mJogadores[1]);
    }
}

void Battle::ProvocarBranco(const std::size_t quem) {
    if (mJogadores.size() < 2 || quem > 1 || !mJogadores[quem] || !mBrancos[quem].Forcar()) return;
    Player& aluno = *mJogadores[quem];
    Avisar([&](OuvinteDaBatalha& o) { o.AoDarBranco(*this, aluno); });
    aluno.DefinirDeBranco(true);
    if (mGame && mGame->GetAudio()) mGame->GetAudio()->PlaySound("branco.wav", false);
}

void Battle::SoltarOEstudoEmGrupo() {
    if (mJogadores.size() < 2) return;
    mMedidorDaAjuda.Esvaziar();
    ComecarOEstudoEmGrupo();
}

void Battle::CancelarOsMomentos() {
    if (mMomentos) mMomentos->Cancelar();
}

void Battle::RecomecarABarraDoTempo(const float duracao) {
    if (mHUD) mHUD->ResetTimeBar(duracao);
}

std::pair<Vector2, float> Battle::CirculoDoCadeado() const {
    const auto* c = mChefe ? mChefe->GetComponent<CircleColliderComponent>() : nullptr;
    if (!c) return {mChefe ? mChefe->GetPosition() : Vector2::Zero, Cadeado::kFolga};
    return {c->GetCenter(), c->GetRadius() + Cadeado::kFolga};
}

void Battle::PrepararOsMomentos() {
    if (!mColisoes) return;
    mColisoes->DefinirCadeado(std::nullopt);
    if (!mMomentos || mJogadores.size() < 2) return;
    // Com o cadeado fechado, o professor para onde estava (e continua atacando). A Duvida leva uns
    // 0,3 s ate o cadeado, e o professor que anda a 230 px/s leva as metades 70 px nesse tempo: a do
    // aluno que estava do seu lado chegava na metade do outro (requisitos-coop-2.md, 2.6).
    if (mMomentos->OCadeado().Fechado() && mChefe) mChefe->SetPosition(mAncoraDoCadeado);
    if (mMomentos->OCadeado().Valendo()) mColisoes->DefinirCadeado(CirculoDoCadeado());
}

bool Battle::PodeComecarUmMomento() const {
    if (!mMomentos || !EmCombate() || mMomentos->AlgumValendo()) return false;
    if (mJogadores.size() < 2 || !mJogadores[0] || !mJogadores[1]) return false;
    if (!mChefe || mCorpos.size() != 1 || mChefe->Congelado()) return false;
    return !mBrancos[0].DeBranco() && !mBrancos[1].DeBranco();
}

void Battle::AtualizarOsMomentos(const float deltaTime) {
    if (!mMomentos) return;
    // O relogio da fase para com o professor congelado, como o da propria fase.
    mMomentos->Avancar(mChefe && mChefe->Congelado() ? 0.0f : deltaTime);

    // O fim antes do comeco: um momento por vez.
    AcabarOCadeado(mMomentos->OCadeado().Avancar(deltaTime));
    if (mMomentos->Hora(PodeComecarUmMomento()) == Momentos::Tipo::Cadeado) FecharOCadeado();

    const auto [centro, raio] = CirculoDoCadeado();
    mMomentos->Desenhar(deltaTime, centro, raio, mJogadores);
}

void Battle::FecharOCadeado() {
    if (!mCondicao.Ligada(Experimento::Mecanica::Cadeado)) return;
    FecharOCadeadoAgora();
}

void Battle::FecharOCadeadoAgora() {
    if (!mMomentos || mMomentos->AlgumValendo() || mJogadores.size() < 2) return;
    const bool dificil = mNivel == Dificuldade::Nivel::Dificil;
    mMomentos->OCadeado().Fechar(dificil ? Cadeado::kMarcasNoDificil : Cadeado::kMarcas);
    if (mChefe) mAncoraDoCadeado = mChefe->GetPosition();
    Avisar([&](OuvinteDaBatalha& o) { o.AoFecharOCadeado(*this); });
    if (mGame && mGame->GetAudio()) mGame->GetAudio()->PlaySound("cadeado.wav", false);
}

void Battle::AcabarOCadeado(const Cadeado::Fim fim) {
    if (fim == Cadeado::Fim::Nao) return;
    const bool aberto = fim == Cadeado::Fim::Aberto;
    Avisar([&](OuvinteDaBatalha& o) { o.AoAcabarOCadeado(*this, aberto); });
    if (!aberto) return;
    ++mFeitos.cadeadosAbertos;
    // Os dois fizeram a sua parte: o professor fica sem resposta, e o medidor enche dos dois lados.
    const Vector2 onde = CirculoDoCadeado().first;
    mMomentos->DeixarSemResposta();
    const float metade = Ajuda::Pontos(Ajuda::Tipo::Cadeado) / 2.0f;
    EncherOMedidor(0, metade, onde);
    EncherOMedidor(1, metade, onde);
    mEfeitos->Faiscar(onde, Hud::Faisca::Coleta);
    if (mGame && mGame->GetAudio()) mGame->GetAudio()->PlaySound("destrancou.wav", false);
}

bool Battle::CadeadoAcertado(const PlayerProjectile& tiro, const std::size_t metade) {
    if (!mMomentos) return false;
    const int quem = PosicaoDoAluno(tiro.Dono());
    return quem >= 0 && mMomentos->OCadeado().Acertar(static_cast<std::size_t>(quem), metade);
}

void Battle::CortadoPeloFio(const BossProjectile& projetil) {
    CortouComOFio(CentroDe(projetil));
}

void Battle::CortouComOFio(const Vector2 onde) {
    Avisar([&](OuvinteDaBatalha& o) { o.AoCortarComOFio(*this); });
    ++mFeitos.cortes;
    // O corte e dos dois, que seguravam o foco: metade para cada lado do medidor.
    const float metade = Ajuda::Pontos(Ajuda::Tipo::Corte) / 2.0f;
    EncherOMedidor(0, metade, onde);
    EncherOMedidor(1, metade, onde);
}

void Battle::ExplicouAMateria(const std::size_t explicador, const std::size_t explicado, const float fracao) {
    const Player* quem = mJogadores[explicador];
    Player* colega = mJogadores[explicado];
    Avisar([&](OuvinteDaBatalha& o) { o.AoExplicar(*this, *quem, *colega); });
    ++mFeitos.explicacoes;
    const Vector2 onde = CentroDe(*colega);
    EncherOMedidor(explicador, Ajuda::Pontos(Ajuda::Tipo::Explicacao) * fracao, onde);
    mEfeitos->Faiscar(onde, Hud::Faisca::Coleta);
    // O valeu: a joinha sobe de quem foi ajudado, na cor de quem ajudou.
    if (mCondicao.Ligada(Experimento::Mecanica::Valeu)) mDesenhoSobreOsAlunos->Valeu(colega, explicador);
}

void Battle::AlunoRaspou(Player& aluno, const BossProjectile& projetil, const Vector2& onde) {
    // A medida conta sempre; o experimento sem raspao so nao paga nem acende.
    Avisar([&](OuvinteDaBatalha& o) { o.AoRaspar(*this, aluno, projetil); });
    if (!mCondicao.Ligada(Experimento::Mecanica::Raspao)) return;
    mConta.Subir(mConta.PorJogador(Raspao::kGanho));
    mEfeitos->Faiscar(onde, Hud::Faisca::Raspao);
}

void Battle::ProfessorAcertado(const PlayerProjectile& tiro, const CircleColliderComponent& corpo, const bool ouviu) {
    // Acerto de um jogador: repartido.
    Avisar([&](OuvinteDaBatalha& o) { o.AoAcertarOProfessor(*this, tiro.Dono(), ouviu); });

    if (ouviu && mChefe) mChefe->AoSerPerguntado();
    // A pose de quem recebe a pergunta, no corpo que ela acertou (o clone tambem ouve).
    if (ouviu) {
        if (auto* quem = dynamic_cast<Boss*>(corpo.GetOwner())) quem->FoiPerguntado();
    }
    if (ouviu) {
        // A duvida perguntada de perto vale mais (Nota::FatorDePerto) - a do aluno; a do orientador, nao.
        const int quem = PosicaoDoAluno(tiro.Dono());
        // Quem pergunta incomoda, e chama a mira (Papeis.h).
        if (quem >= 0) mMira.Acertou(static_cast<size_t>(quem));
        const float fatorDaDistancia = quem >= 0 ? Nota::FatorDePerto((tiro.Dono()->GetPosition() -
                                                                       corpo.GetCenter()).Length())
                                                 : 1.0f;
        // Perguntou de perto: conta pela distancia; o experimento sem o perto so nao paga.
        if (quem >= 0 && fatorDaDistancia >= Nota::kFatorDaRespostaDupla) {
            const Player& aluno = *mJogadores[static_cast<size_t>(quem)];
            Avisar([&](OuvinteDaBatalha& o) { o.AoAcertarDePerto(*this, aluno); });
        }
        const float fator = mCondicao.Ligada(Experimento::Mecanica::Perto) ? fatorDaDistancia : 1.0f;
        // A Duvida da turma vale mais, e e uma ajuda: enche o lado de quem perguntou.
        const float turma = tiro.DaTurma() ? Juntos::kFatorDaTurma : 1.0f;
        // E a de quem tem a Bolsa de Pesquisa, um pouco mais.
        const float bolsa = mMelhorias ? mMelhorias->Ganho(quem) : 1.0f;
        const float notaAntes = mConta.Valor();
        mConta.Subir(mConta.PorJogador(Nota::kGanhoPorAcerto * fator * (mChefe ? mChefe->FatorDoGanho() : 1.0f) *
                                       FatorDaDupla() * turma * tiro.Peso() * bolsa));
        if (tiro.DaTurma() && quem >= 0) {
            const Player& aluno = *mJogadores[static_cast<size_t>(quem)];
            Avisar([&](OuvinteDaBatalha& o) { o.AoPerguntarEmTurma(*this, aluno); });
            Ajudou(static_cast<size_t>(quem), Ajuda::Tipo::Turma, tiro.GetPosition());
        }
        // A duvida respondida: o "?" vira um "!" na cor de quem perguntou - "!!", dourado, de perto. E de perto
        // a nota ganha aparece ao lado do professor, e a ponta da barra acende.
        const bool dePerto = quem >= 0 && fator >= Nota::kFatorDaRespostaDupla;
        mEfeitos->Faiscar(tiro.GetPosition(), dePerto ? Hud::Faisca::RespostaDePerto : Hud::Faisca::Resposta, quem);
        if (dePerto) {
            mNumeroDePerto->Acertou(static_cast<size_t>(quem), mConta.Valor() - notaAntes, corpo.GetCenter(), corpo.GetRadius());
            mFaixa->Dourar();
        }
    }

    // O acerto de um aluno carrega o poder do orientador, blindado ou nao; o do orientador (o golpe
    // e o proprio poder) nao.
    if (mOrientador && PosicaoDoAluno(tiro.Dono()) >= 0) mOrientador->Carregar();
}

void Battle::PontoExtraPego(Player& aluno, const bool coube, const bool primeiroDoQuadro) {
    Avisar([&](OuvinteDaBatalha& o) { o.AoPegarPontoExtra(*this, aluno, coube); });
    if (coube && mChefe) mChefe->AoPegaremOPontoExtra(CentroDe(aluno));
    // O som toca uma vez por quadro, por mais Pontos Extras que se peguem nele.
    if (primeiroDoQuadro) mGame->GetAudio()->PlaySound("ponto_extra.wav", false);
}

Cobertura::Aluno Battle::AlunoDaCobertura(const Player* aluno) const {
    const auto* colisor = aluno ? ColisorDe(aluno) : nullptr;
    // O que nada atinge (o escudo, a piscada) nao precisa de cobertura.
    if (!colisor || aluno->EstaInvencivel()) return Cobertura::Aluno{};
    return Cobertura::Aluno{colisor->GetCenter(), colisor->GetRadius(), true};
}

bool Battle::ProjetilDerrubado(const PlayerProjectile& tiro, const BossProjectile& projetil) {
    Avisar([&](OuvinteDaBatalha& o) { o.AoDerrubar(*this, tiro.Dono(), projetil.GetPosition()); });
    // So na dupla, e so o tiro de um aluno.
    const int quem = PosicaoDoAluno(tiro.Dono());
    if (quem < 0 || mJogadores.size() < 2) return false;
    const Player* parceiro = mJogadores[quem == 0 ? 1 : 0];
    const auto* colisorDoProjetil = projetil.GetComponent<CircleColliderComponent>();
    if (!colisorDoProjetil) return false;
    const auto* rb = projetil.GetComponent<RigidBodyComponent>();
    const Vector2 velocidade = rb ? rb->GetVelocity() : Vector2::Zero;
    // "Ia nele": passaria na faixa do raspao dele, ou mais perto.
    if (!Cobertura::VaiNele(colisorDoProjetil->GetCenter(), velocidade, colisorDoProjetil->GetRadius(),
                            AlunoDaCobertura(parceiro))) return false;

    // A medida conta sempre; o experimento sem cobertura so nao paga (Experimento.h).
    Avisar([&](OuvinteDaBatalha& o) { o.AoCobrir(*this, *mJogadores[static_cast<size_t>(quem)], *parceiro); });
    if (!mCondicao.Ligada(Experimento::Mecanica::Cobertura)) return false;

    // E da dupla: pago inteiro, sem a divisao.
    mConta.Subir(Cobertura::kGanho);
    mEfeitos->Faiscar(colisorDoProjetil->GetCenter(), Hud::Faisca::Cobertura, quem);
    // O valeu: sobe de quem foi coberto, na cor de quem cobriu - os dois veem que contou, na hora.
    if (mCondicao.Ligada(Experimento::Mecanica::Valeu)) {
        mDesenhoSobreOsAlunos->Valeu(parceiro, static_cast<size_t>(quem));
    }
    Ajudou(static_cast<size_t>(quem), Ajuda::Tipo::Cobertura, colisorDoProjetil->GetCenter());
    return true;
}

void Battle::Sinalizar(const Player& quem) {
    // So na dupla, e fora do TCC: la o Botao 3 e o poder do orientador.
    if (mJogadores.size() < 2 || mOrientador || mAcabando || mCarregando) return;
    const int i = PosicaoDoAluno(&quem);
    if (i < 0 || i > 1) return;
    if (!Comunicacao::PodeSinalizar(mRelogioDaLuta, mUltimoSinal[static_cast<size_t>(i)])) return;
    mUltimoSinal[static_cast<size_t>(i)] = mRelogioDaLuta;
    // Os dois sinais juntos sao o toca aqui (Comunicacao::Juntos): a festa do tutorial da dupla.
    const bool toque = Comunicacao::Juntos(mUltimoSinal[0], mUltimoSinal[1]);
    if (toque) {
        ++mFeitos.tocaAqui;
        // Cada toca aqui vale um so: o proximo precisa de dois sinais novos.
        mUltimoSinal[static_cast<size_t>(1 - i)] = Comunicacao::kNuncaSinalizou;
        // A palma do resultado, e o dourado entre os dois.
        const Player* outro = mJogadores[static_cast<size_t>(1 - i)];
        if (outro) mEfeitos->Faiscar((CentroDoAluno(&quem) + CentroDoAluno(outro)) * 0.5f, Hud::Faisca::Coleta);
        if (mGame && mGame->GetAudio()) mGame->GetAudio()->PlaySound("toque.wav", false);
    }
    // A medida conta sempre; o experimento sem sinal so nao mostra nem toca.
    Avisar([&](OuvinteDaBatalha& o) { o.AoSinalizar(*this, quem); });
    if (!mCondicao.Ligada(Experimento::Mecanica::Sinal)) return;
    mDesenhoSobreOsAlunos->Sinal(&quem, static_cast<size_t>(i));
    if (mGame && mGame->GetAudio()) mGame->GetAudio()->PlaySound("sinal.wav", false);
}

void Battle::MarcarOCaminhoDosAlunos() {
    // Sozinho, nao ha quem cubra, e nenhum projetil brilha.
    if (mJogadores.size() < 2 || !mProjeteis) return;
    std::vector<Cobertura::Aluno> alunos;
    for (const Player* p : mJogadores) alunos.push_back(AlunoDaCobertura(p));
    const Uint8 alfa = Hud::AlfaDoBrilho(mDesenhoSobreOsAlunos->Pulso());
    const bool brilha = mCondicao.Ligada(Experimento::Mecanica::Brilho);

    for (const auto& projetil : mProjeteis->GetBossProjectiles()) {
        if (projetil->GetState() != ActorState::Active) continue;
        auto* desenho = projetil->GetComponent<DrawAnimatedComponent>();
        if (!desenho) continue;
        int quem = -1;
        // So o que tem o contorno vermelho: o que o tiro derruba.
        const auto* colisor = projetil->GetComponent<CircleColliderComponent>();
        if (colisor && Destrutivel::Pode(projetil->Derrubavel(), projetil->Blindado(), projetil->Abrigo(),
                                         projetil->Enfeite())) {
            const auto* rb = projetil->GetComponent<RigidBodyComponent>();
            quem = Cobertura::AlunoNoCaminho(colisor->GetCenter(), rb ? rb->GetVelocity() : Vector2::Zero,
                                             colisor->GetRadius(), alunos);
        }
        // Uma chance de cobertura por projetil e aluno - brilhe ele ou nao (Experimento.h).
        if (quem >= 0 && projetil->PrimeiraVezNoCaminhoDe(static_cast<size_t>(quem))) {
            const Player& alvo = *mJogadores[static_cast<size_t>(quem)];
            Avisar([&](OuvinteDaBatalha& o) { o.AoIrNoAluno(*this, alvo); });
        }
        if (quem < 0 || !brilha) {
            desenho->DefinirBrilho(false);
            continue;
        }
        const Hud::Rgb c = Hud::CorDoAluno(static_cast<size_t>(quem));
        desenho->DefinirBrilho(true, SDL_Color{c.r, c.g, c.b, alfa}, Hud::kAlcanceDoBrilho);
    }
}

Player* Battle::JogadorEm(const size_t posicao) const {
    return posicao < mJogadores.size() ? mJogadores[posicao] : nullptr;
}

Player* Battle::Alvo() const {

    // Quem passa a vez e RevezarAlvo, chamado por quem sabe que um disparo comecou; quem prende a
    // mira e o incomodo (IndiceDoAlvo).
    if (mJogadores.empty()) return nullptr;
    const size_t i = IndiceDoAlvo();
    return i < mJogadores.size() ? mJogadores[i] : mJogadores.front();
}

void Battle::DarAVez(const size_t posicao) {
    mMira.DarAVez(posicao, mJogadores.size());
}

void Battle::RevezarAlvo() {
    mMira.Revezar(mJogadores.size());
}

/// Segundos que o aviso de fase limpa fica na tela. Curto: ele informa, nao
/// comemora - e o jogador esta no meio de uma batalha.
static constexpr float kDuracaoDoAvisoDeFaseLimpa = 2.5f;

void Battle::AoMudarDeFase(const float novaDuracao) {

    // A ordem importa.
    EncerrarFase();

    if (mHUD) {
        mHUD->ResetTimeBar(novaDuracao);
    }
    if (mMusica) mMusica->AoMudarDeFase(novaDuracao);

    // O FSM ja esta na fase nova quando avisa (FSMComponent::SetState).
    const auto* fsm = mChefe ? mChefe->GetComponent<FSMComponent>() : nullptr;
    const std::string fase = fsm ? fsm->GetStateName() : "";
    mFaseEmCurso = fase;
    const std::string anuncio = mChefe ? mChefe->AnuncioDaFase(fase) : "";
    Avisar([&](OuvinteDaBatalha& o) { o.AoTrocarDeFase(*this, fase, anuncio); });
    // O que estava valendo acaba com a fase, sem premio; e sai o momento da nova.
    if (mMomentos) mMomentos->TrocarDeFase(mSemente, fase);
}

void Battle::DeslocarOFundo(const Vector2 d) {
    if (mMoldura) mMoldura->DeslocarOFundo(d);
}

void Battle::EncerrarFase() {

    // Depois que a batalha acabou, nao ha mais fase a fechar.
    if (mAcabando) return;

    // A conta paga o bonus da fase limpa (e nao paga nada na entrada da primeira) - o que o chefe
    // diz que a fase que acaba vale dele.
    const float fator = mChefe ? mChefe->FatorDaFaseLimpa(mFaseEmCurso) : 1.0f;
    if (!mConta.FecharFase(fator)) return;
    Avisar([&](OuvinteDaBatalha& o) { o.AoLimparFase(*this); });

    // O aviso existe para a nota nao subir por motivo invisivel.
    mAvisoDeFaseLimpa = kDuracaoDoAvisoDeFaseLimpa;
}

SDL_FRect Battle::GetPlayfieldBounds() const
{
    // O campo acaba onde a faixa da nota comeca, e esse numero e o da barra - nao uma copia dele.
    return {
        0.0f, // x
        0.0f, // y
        static_cast<float>(mGame->GetWindowWidth()), // w
        static_cast<float>(mGame->GetWindowHeight() - FaixaDaNota::kDoFundo) // h
    };
}

void Battle::DividirChefe(const std::string& faseDoClone) {

    if (!mChefe || mCorpos.size() > 1) return;   // ja dividido, ou sem original

    IBossFactory* fabrica = mGame->GetFactory(static_cast<size_t>(mMateria));
    if (!fabrica) {
        SDL_Log("BATALHA: a fase pediu divisao, mas esta materia nao tem fabrica de chefe.");
        return;
    }

    // O clone e um chefe inteiro da mesma fabrica, e e isso que o deixa barato.
    auto clone = fabrica->CreateBoss(this);
    if (!clone) return;

    clone->MarcarComoClone();
    clone->SetInitialState(faseDoClone);

    // Nasce ao lado do original, e nao em cima.
    const auto largura = static_cast<float>(mGame->GetWindowWidth());
    const Vector2 ondeEstava = mChefe->GetPosition();
    clone->SetPosition(Vector2(largura - ondeEstava.x, ondeEstava.y));

    Boss* bruto = dynamic_cast<Boss*>(this->AddActor(std::move(clone)));
    if (!bruto) return;

    // Start() e o que dispara a FSM e os primeiros ataques.
    bruto->Start();
    mCorpos.push_back(bruto);

    SDL_Log("BATALHA: o chefe se dividiu. O segundo corpo usa os ataques de \"%s\".",
            faseDoClone.c_str());
}

void Battle::JuntarCorpos() {

    // O original fica, os extras saem.
    for (size_t i = mCorpos.size(); i-- > 1; ) {
        if (mCorpos[i]) {

            // Antes de destruir o corpo, tira os tiros dele de cena.
            if (mProjeteis) {
                mProjeteis->DescartarProjeteisDe(mCorpos[i]);
            }
            mCorpos[i]->SetState(ActorState::Destroy);
        }
        mCorpos.pop_back();
    }
}

Player* Battle::OutroJogador(const Player* quem) const {

    // Com um jogador so nao ha outro, e quem pergunta trata o nulo.
    if (mJogadores.size() < 2) return nullptr;

    for (size_t i = 0; i < mJogadores.size(); ++i) {
        if (mJogadores[i] == quem) return mJogadores[(i + 1) % mJogadores.size()];
    }
    return nullptr;
}

void Battle::AoGastarPontoExtra(Player* quemGastou) {

    // O mesmo nos dois modos, e repartido: e acao de um jogador.
    mConta.GastarPontoExtra();
    // Sem quem gastou nao ha de onde soltar a onda: so a conta muda.
    if (!quemGastou) return;
    Avisar([&](OuvinteDaBatalha& o) { o.AoUsarPontoExtra(*this, *quemGastou); });

    Player* oOutro = OutroJogador(quemGastou);

    if (!oOutro) {
        // Sozinho, o Ponto Extra limpa a tela, como sempre fez. No semestre, quem diz o que ele faz sao os
        // poderes do aluno, no aviso ai em cima (AprendizadosEmCampo::AoUsarPontoExtra).
        const Vector2 centro = CentroDe(*quemGastou);
        if (!mGame->EmSemestre()) mEfeitos->SoltarOnda(centro);
        mEfeitos->Faiscar(centro, Hud::Faisca::Coleta);
        return;
    }

    // Em dupla, o Ponto Extra e do outro, e nao limpa a tela.
    oOutro->Proteger(PontoExtra::kImunidadeDoPresente);
    ++mFeitos.presentes;
    mDesenhoSobreOsAlunos->Feixe(quemGastou, oOutro);

    // A sincronia: os dois juntos, e a onda do solo sai do meio dos dois, alem dos escudos. Com o
    // convite (requisitos-coop-2.md, D17), ela e a resposta ao anel que acendeu no parceiro, e a
    // janela e a dele; sem, e so combinada, como antes.
    const int quem = PosicaoDoAluno(quemGastou);
    const int outro = PosicaoDoAluno(oOutro);
    if (quem < 0 || outro < 0 || quem > 1 || outro > 1) return;
    if (!PontoExtra::EmSincronia(mRelogioDaLuta, mUltimoPontoExtra[static_cast<size_t>(outro)], JanelaDaSincronia())) {
        mUltimoPontoExtra[static_cast<size_t>(quem)] = mRelogioDaLuta;
        // O parceiro pode responder: e um convite - conte ele aparecer ou nao (Experimento.h).
        if (oOutro->PodeGastarPontoExtra()) Avisar([&](OuvinteDaBatalha& o) { o.AoConvidar(*this, *quemGastou); });
        return;
    }
    // Cada gasto vale uma sincronia so.
    mUltimoPontoExtra = {PontoExtra::kNuncaGastou, PontoExtra::kNuncaGastou};
    // A medida conta sempre; o experimento sem sincronia so nao solta a onda.
    Avisar([&](OuvinteDaBatalha& o) { o.AoSincronizar(*this); });
    ++mFeitos.sincronias;
    if (!mCondicao.Ligada(Experimento::Mecanica::Sincronia)) return;
    const Vector2 meio = (CentroDe(*quemGastou) + CentroDe(*oOutro)) * 0.5f;
    mEfeitos->SoltarOnda(meio);
    mEfeitos->Faiscar(meio, Hud::Faisca::Coleta);
    // A sincronia e dos dois: metade para cada lado do medidor.
    const float metade = Ajuda::Pontos(Ajuda::Tipo::Sincronia) / 2.0f;
    EncherOMedidor(static_cast<size_t>(quem), metade, meio);
    EncherOMedidor(static_cast<size_t>(outro), metade, meio);
}

void Battle::Ajudou(const std::size_t quem, const Ajuda::Tipo tipo, const Vector2 onde) {
    // A turma e de toda hora: o "+" dela sai mais espacado (MedidorDaDupla::Voar).
    EncherOMedidor(quem, Ajuda::Pontos(tipo), onde, tipo == Ajuda::Tipo::Turma);
}

void Battle::EncherOMedidor(const std::size_t quem, const float pontos, const Vector2 onde, const bool miuda) {
    // So na dupla, e so com o medidor ligado (Experimento.h): a ajuda continua contada pelos ouvintes
    // de cada mecanica.
    if (mJogadores.size() < 2 || quem > 1 || !mCondicao.Ligada(Experimento::Mecanica::Medidor)) return;
    if (mMedidorDaDupla) mMedidorDaDupla->Voar(quem, onde, miuda);
    if (mMedidorDaAjuda.Somar(quem, pontos)) ComecarOEstudoEmGrupo();
}

void Battle::ComecarOEstudoEmGrupo() {
    mEstudoEmGrupo = Ajuda::kDuracaoDoEstudo;
    Avisar([&](OuvinteDaBatalha& o) { o.AoEstudarEmGrupo(*this); });
    // A onda do meio dos dois varre a tela, cada um ganha um Ponto Extra, e as Duvidas valem em dobro.
    Vector2 meio = Vector2::Zero;
    for (Player* p : mJogadores) {
        if (!p) continue;
        meio += CentroDe(*p) * (1.0f / static_cast<float>(mJogadores.size()));
        p->GanharPontoExtra();
    }
    mEfeitos->SoltarOnda(meio);
    mEfeitos->Faiscar(meio, Hud::Faisca::Coleta);
    if (mGame && mGame->GetAudio()) mGame->GetAudio()->PlaySound("ponto_extra.wav", false);
}

float Battle::FatorDaDupla() const {
    // O estudo em grupo e o professor sem resposta nao se somam: vale o maior.
    float fator = 1.0f;
    if (mEstudoEmGrupo > 0.0f) fator = std::max(fator, Ajuda::kFatorDoEstudo);
    if (mMomentos && mMomentos->SemResposta()) fator = std::max(fator, Momentos::kFatorSemResposta);
    return fator;
}

float Battle::JanelaDaSincronia() const {
    return mCondicao.Ligada(Experimento::Mecanica::Convite) ? PontoExtra::kJanelaDaResposta
                                                           : PontoExtra::kJanelaDaSincronia;
}

void Battle::MostrarOsConvites() {
    // O anel do convite em quem pode responder ao Ponto Extra que o outro acabou de gastar.
    if (mJogadores.size() < 2 || !mCondicao.Ligada(Experimento::Mecanica::Convite)) return;
    for (size_t i = 0; i < 2 && i < mJogadores.size(); ++i) {
        Player* parceiro = mJogadores[1 - i];
        const float resto = PontoExtra::RestoDoConvite(mRelogioDaLuta, mUltimoPontoExtra[i], JanelaDaSincronia());
        if (!parceiro || resto <= 0.0f || !parceiro->PodeGastarPontoExtra()) continue;
        mDesenhoSobreOsAlunos->Convite(parceiro, 1 - i, resto);
    }
}

int Battle::PosicaoDoAluno(const Actor* ator) const {
    for (size_t i = 0; i < mJogadores.size(); ++i) {
        if (ator && mJogadores[i] == ator) return static_cast<int>(i);
    }
    return -1;
}

void Battle::Faiscar(const Vector2& onde, const Hud::Faisca tipo) {
    if (mEfeitos) mEfeitos->Faiscar(onde, tipo);
}

void Battle::AdiantarOFimDaMusica() {
    if (mMusica) mMusica->TocarOUltimoAcorde();
}

void Battle::SoltarPontoExtra(Vector2 position) {
    auto item = std::make_unique<ExtraPointItem>(this, mChefe ? mChefe->FolhaDoPontoExtra() : nullptr);
    item->SetPosition(position);
    // No jogo de plataforma do Lucas Ferreira, ja nasce caindo para o chao de agora; e, com o campo
    // pausado pelo menu da camera, nasce parada.
    if (mChaoDosPontosExtras) item->DefinirChao(mChaoDosPontosExtras, mMargemDosPontosExtras);
    if (mPontosExtrasParados) item->Congelar(true);

    mPontosExtras.emplace_back(item.get());

    AddActor(std::move(item));
}

void Battle::ProfessorSoltaPontoExtra(const Vector2 position) {
    if (!mGame->EmSemestre()) SoltarPontoExtra(position);
}

void Battle::SoltarOnda(const Vector2 centro, const float alcance, const std::optional<SDL_Color> cor) {
    if (mEfeitos) mEfeitos->SoltarOnda(centro, alcance, cor);
}

void Battle::DefinirChaoDosPontosExtras(const std::optional<Plataforma::Lado> lado, const float margem) {
    mChaoDosPontosExtras = lado;
    mMargemDosPontosExtras = margem;
    for (ExtraPointItem* item : mPontosExtras) {
        if (item && item->GetState() == ActorState::Active) item->DefinirChao(lado, margem);
    }
}

void Battle::MoverPontosExtras(const Vector2 passo) {
    for (ExtraPointItem* item : mPontosExtras) {
        if (item && item->GetState() == ActorState::Active) item->SetPosition(item->GetPosition() + passo);
    }
}

void Battle::CongelarPontosExtras(const bool parada) {
    mPontosExtrasParados = parada;
    for (ExtraPointItem* item : mPontosExtras) {
        if (item && item->GetState() == ActorState::Active) item->Congelar(parada);
    }
}

void Battle::DestruirANota(std::string frase) {
    if (!EmCombate()) return;
    mFraseDoFim = std::move(frase);
    mNotaDestruida = true;
    mConta.Definir(0.0f);
    // A faixa para de andar com a luta: o zero tem de estar nela antes.
    if (mFaixa) mFaixa->Atualizar(0.0f, false, Nota::PerdeuACheia(mConta.AcertosQueContam()));
    EncerrarBatalha(false);
}

bool Battle::DissolvidoPelaOnda(const BossProjectile* p) const {
    return mEfeitos && mEfeitos->DissolvidoPelaOnda(p);
}

void Battle::EncerrarBatalha(bool aprovado) {
    if (mAcabando) return; // Já está acabando, ignora chamadas duplicadas
    if (mMomentos) mMomentos->Encerrar();
    if (mNumeroDePerto) mNumeroDePerto->Esconder();
    Avisar([&](OuvinteDaBatalha& o) { o.AoDecidir(*this, aprovado); });

    // A fase tutorial (Materia::tutorial): sem resultado, sem ficha, sem tentativa - so segue a
    // primeira entrada.
    if (EhTutorial()) {
        mAcabando = true;
        if (mProjeteis) mProjeteis->ClearBossProjectiles();
        for (Boss* corpo : Corpos()) if (corpo) corpo->AoTerminarABatalha();
        mGame->DepoisDoTutorial();
        return;
    }

    // A ultima fase tambem paga - menos a nota que se destruiu (DestruirANota).
    if (!mNotaDestruida) EncerrarFase();

    mAcabando = true;

    Resultado::Resumo resumo = ResumoDaLuta(aprovado);

    // O semestre se registra a parte (requisitos-semestre.md, D11): nada vai para a ficha - nem a nota,
    // nem o recorde, as mencoes, o rival ou o capelo -, e a nota vai para o andamento dele.
    if (mGame->EmSemestre()) {
        resumo.temFicha = false;
        std::vector<int> estrelas;
        for (const Player* aluno : mJogadores) estrelas.push_back(aluno ? aluno->PontosExtras() : 0);
        const int horas = mGame->RegistrarNotaDoSemestre(mConta.Valor(), estrelas);
        // Reprovou, e a prova da vez continua sendo esta: a Prova Substitutiva a refaz.
        resumo.semestre = !aprovado && mGame->SemestreEmCurso()->NaSubstitutiva()
                              ? QuadroDasMelhorias::Substitutiva(mJogadores.size() > 1)
                              : QuadroDasMelhorias::DaProva(horas);
        MostrarOResultado(aprovado, resumo);
        return;
    }

    // Quem ja usava o capelo antes desta nota (Personagens::Formatura).
    std::vector<bool> formadoAntes;
    for (size_t i = 0; i < mJogadores.size(); ++i) formadoAntes.push_back(mGame->Formado(i));

    // A prova da semana: a nota entra no ranking dela, e o lugar vai ao lado da nota.
    if (mProvaDaSemana) resumo.provaDaSemana = EntrarNoRankingDaSemana();

    // As mencoes de antes desta nota (Mencoes.h): as da materia, e as da materia do orientador.
    const Materias::Lista& materias = Materias::Carregadas();
    std::vector<Mencoes::DaMateria> mencoesAntes, orientouAntes;
    for (const auto& sessao : mGame->Sessoes()) {
        mencoesAntes.push_back(Mencoes::Da(sessao.progresso, materias, mMateria));
        orientouAntes.push_back(Mencoes::Da(sessao.progresso, materias, mGame->Orientador()));
    }

    if (aprovado) RegistrarDesafios();
    resumo.rival = FraseDoRival(resumo.temFicha);

    // O unico ponto em que a nota vai para o armazenamento persistente.
    mGame->RegistrarNota(mMateria, mConta.Valor(), mConta.Extra());

    if (aprovado) {
        resumo.mencoes = FraseDasMencoesNovas(mencoesAntes, orientouAntes);
        Formar(formadoAntes, resumo);
    }
    MostrarOResultado(aprovado, resumo);
}

void Battle::MostrarOResultado(const bool aprovado, const Resultado::Resumo& resumo) {
    // E a tentativa, com o resultado.
    Avisar([&](OuvinteDaBatalha& o) { o.AoFimDoQuadro(*this); });
    const auto resultado = aprovado ? Tentativas::Resultado::Aprovado : Tentativas::Resultado::Reprovado;
    Avisar([&](OuvinteDaBatalha& o) { o.AoTerminar(*this, resultado, mConta.Valor() > 0.0f); });
    CongelarOCampo();
    if (mMusica) {
        mMusica->Soltar();
        // Na ultima prova do semestre, quem passa ouve o ultimo acorde. A quem reprova, a musica segue na prova final.
        if (aprovado && mGame->EmSemestre()) mMusica->TocarOUltimoAcorde();
    }

    mResumo = std::make_unique<Resultado::Resumo>(resumo);
    // Toda aprovacao na materia que forma tem a formatura, a primeira ou nao. Depois de o campo parar, para os
    // atores dela andarem; e com a marcha no lugar da musica, que antes da o ultimo acorde.
    if (aprovado && !mGame->EmSemestre() && EhDaFormatura()) {
        if (mMusica) mMusica->TocarOUltimoAcorde();
        mFormatura = std::make_unique<FormaturaNasPilastras>(*this, mFonteDaNota.get(), mMateria,
                                                             [this]() { if (mMusica) mMusica->Pausar(); });
        return;
    }
    AbrirOPainelDoResultado();
}

bool Battle::EhDaFormatura() const {
    const Personagens::Formatura& formatura = Personagens::Carregado().formatura;
    return formatura.Existe() && Materias::Carregadas().IndiceDe(formatura.materia) == mMateria;
}

void Battle::AbrirOPainelDoResultado() {
    if (mFormatura && mMusica) mMusica->Recomecar();
    mResultado = std::make_unique<TelaDoResultado>(
        *this, *mGame, mFonteDaNota.get(), mJogadores.size(), mCondicao.Ligada(Experimento::Mecanica::Toque),
        [this]() { Avisar([&](OuvinteDaBatalha& o) { o.AoTocarAqui(*this); }); });
    mResultado->Mostrar(*mResumo, mChefe);
}

std::string Battle::NomeDoAluno(const size_t i) const {
    const std::string& m = mGame->MatriculaDe(i);
    return (m.empty() || m == Matricula::kVisitante) ? "Estudante " + std::to_string(i + 1) : m;
}

Resultado::Resumo Battle::ResumoDaLuta(const bool aprovado) const {
    Resultado::Resumo resumo;
    resumo.nota = mConta.Valor();
    resumo.extra = mConta.Extra();
    resumo.aprovado = aprovado;
    resumo.temFicha = mGame->ProgressoEGravado(0);
    resumo.recordeAntes = mGame->RecordeDaPartida(mMateria);
    resumo.extraAntes = mGame->ExtraDoRecordeDaPartida(mMateria);
    resumo.fasesLimpas = mConta.FasesLimpas();
    resumo.acertosSofridos = mConta.AcertosSofridos();
    resumo.fraseDoFim = mFraseDoFim;
    // A devolutiva, para quem reprovou: onde a nota mais caiu e o que mais acertou.
    if (!aprovado && mCondicao.Ligada(Experimento::Mecanica::Devolutiva)) {
        resumo.piorFase = mDevolutiva->Caderno().PiorFase();
        resumo.causas = mDevolutiva->Caderno().Causas();
        if (resumo.causas.size() > static_cast<size_t>(Devolutiva::kCausasNaTela)) {
            resumo.causas.resize(static_cast<size_t>(Devolutiva::kCausasNaTela));
        }
    }
    // A justica, na dupla: a parte de cada um, com a matricula dele (a cor diz qual e o visitante).
    if (mDevolutiva->Partes().size() >= 2) {
        resumo.partes = mDevolutiva->Partes();
        for (size_t i = 0; i < resumo.partes.size(); ++i) resumo.partes[i].quem = NomeDoAluno(i);
        // E o papel de cada um, pelo que mais fez (Devolutiva::Titulos).
        if (mCondicao.Ligada(Experimento::Mecanica::Titulos)) resumo.titulos = Devolutiva::Titulos(resumo.partes);
    }
    return resumo;
}

void Battle::RegistrarDesafios() {
    // Os desafios (Mencoes.h): como a prova foi jogada, da dupla inteira. Entram na ficha junto com a
    // nota; a linha das mencoes novas os anuncia.
    Mencoes::Prova prova;
    prova.aprovado = true;
    for (const Player* aluno : mJogadores) if (aluno) prova.tiros += aluno->Disparos();
    prova.acertosNoProfessor = mContagem ? mContagem->AcertosNoProfessor() : 0;
    prova.acertosDePerto = mContagem ? mContagem->AcertosDePerto() : 0;
    prova.acertosSofridos = mConta.AcertosSofridos();
    const std::vector<std::string> desafios = Mencoes::Desafios(prova, Materias::Carregadas().CodigoDe(mMateria));
    for (size_t i = 0; i < mGame->Sessoes().size(); ++i) mGame->RegistrarAtividades(i, desafios);
}

std::string Battle::FraseDoRival(const bool temFicha) const {
    std::vector<std::string> alunos;
    for (size_t i = 0; i < mGame->QuantosJogadores(); ++i) alunos.push_back(mGame->MatriculaDe(i));
    const Materias::Lista& materias = Materias::Carregadas();
    const Rival::Turma turma = Rival::DaTurma(FichaArquivo::TodasAsFichas(materias), mMateria, mNivel, alunos,
                                              mGame->Sessoes().front().progresso);
    const bool entra = temFicha && std::none_of(alunos.begin(), alunos.end(), Matricula::ForaDoRanking);
    return Rival::FraseDoResultado(turma.colegas, turma.nota, std::max(turma.nota, mConta.Valor()), entra);
}

std::string Battle::FraseDasMencoesNovas(const std::vector<Mencoes::DaMateria>& antes,
                                         const std::vector<Mencoes::DaMateria>& orientouAntes) const {
    // As mencoes novas de quem jogou (na dupla, as de qualquer um dos dois), e o orientador novo no
    // curriculo - pelo nome da materia dele.
    const Materias::Lista& materias = Materias::Carregadas();
    const int orientador = mGame->Orientador();
    std::vector<Mencoes::Mencao> novas;
    bool orientadorNovo = false;
    for (size_t i = 0; i < mGame->Sessoes().size() && i < antes.size(); ++i) {
        const Progresso& p = mGame->Sessoes()[i].progresso;
        for (const Mencoes::Mencao m : Mencoes::Novas(antes[i], Mencoes::Da(p, materias, mMateria))) {
            if (std::find(novas.begin(), novas.end(), m) == novas.end()) novas.push_back(m);
        }
        orientadorNovo = orientadorNovo || !Mencoes::Novas(orientouAntes[i], Mencoes::Da(p, materias, orientador)).empty();
    }
    std::string frase = Mencoes::FraseDasNovas(novas);
    if (const Materias::Materia* m = materias.Por(orientador); m && orientadorNovo) {
        frase += std::string(frase.empty() ? "" : "  ·  ") + "Currículo: " + m->nome + " orientou";
    }
    return frase;
}

void Battle::Formar(const std::vector<bool>& formadoAntes, Resultado::Resumo& resumo) {
    bool todosGravados = true;
    for (size_t i = 0; i < mJogadores.size(); ++i) {
        if (formadoAntes[i] || !mGame->Formado(i)) continue;
        resumo.formados.push_back(NomeDoAluno(i));
        todosGravados = todosGravados && mGame->ProgressoEGravado(i);
    }
    resumo.formaturaGravada = !resumo.formados.empty() && todosGravados;
}

void Battle::CongelarOCampo() {
    for (auto& actor : mActors) actor->SetState(ActorState::Paused);
    if (mProjeteis) mProjeteis->ClearBossProjectiles();
    // E o que o chefe desenhou no campo sem ser projetil (Boss.h).
    for (Boss* corpo : Corpos()) if (corpo) corpo->AoTerminarABatalha();
    for (Player* jogador : mJogadores) {
        if (jogador) jogador->DefinirInvencivel(true);
    }
}

float Battle::TempoNoResultado() const {
    return mResultado ? mResultado->Tempo() : 0.0f;
}
