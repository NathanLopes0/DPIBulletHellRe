//
// O aluno.
//

#include <algorithm>
#include <cmath>

#include "Player.h"

#include "PlayerProjectile.h"
#include "../../Scenes/Battle/Battle.h"
#include "../../Components/RigidBodyComponent.h"
#include "../../Scenes/Battle/ProjectileManager.h"
#include "../../Components/DrawComponents/DrawAnimatedComponent.h"
#include "../../Components/ColliderComponents/CircleColliderComponent.h"

#include "../../Motor/CaminhosArquivo.h"
#include "../../Personagem/ComporPersonagem.h"
#include "../../Motor/Game.h"
#include "../../Personagem/PersonagensArquivo.h"
#include "../../Interface/Conforto.h"

namespace {

    /// O pulso da sobrecarga e o da imunidade: acelera ate o fim. As duas se distinguem pela cor, e
    /// nao pelo ritmo.
    float FrequenciaDoPulso(const float decorrido) {
        return Conforto::Pulso(5.0f + decorrido * 15.0f);
    }

    /// O contorno do aluno protegido que nao pisca (Conforto.h).
    constexpr SDL_Color kContornoDoProtegido{235, 240, 255, 255};

    /// O seno de um pulso, de 0 a 255.
    Uint8 Onda(const float pulso) {
        return static_cast<Uint8>((Math::Sin(pulso) + 1.0f) * 127.5f);
    }

}

Player::Player(Scene* scene, const size_t quem) : Actor(scene), mQuem(quem) {

    // A aparencia vem do perfil, e nao de um caminho fixo; o sprite antigo e o plano B.
    std::string folha = Caminhos::Asset("Player/DPIBHPlayer.png");
    std::string atlas = Caminhos::Asset("Player/DPIBHPlayer.json");
    const Personagens::Composta composta = MinhaPersonagem(GetScene()->GetGame()->ComCapelo(mQuem));
    if (composta.ok) {
        folha = composta.chaveDaTextura;   // ja esta no cache de texturas
        atlas = composta.atlas;
    } else {
        // Um catalogo faltando ou uma arte ilegivel nao podem impedir alguem de jogar.
        SDL_Log("PLAYER: a personagem nao pode ser composta; usando o sprite antigo.");
    }

    mDesenho = AddComponent<DrawAnimatedComponent>(folha, atlas);
    mDesenho->AddAnimation("Moving", {0, 1, 2, 3});
    mDesenho->AddAnimation("Idle", {1});
    mDesenho->SetAnimation("Idle");

    mCorpo = AddComponent<RigidBodyComponent>();
    auto* colisor = AddComponent<CircleColliderComponent>(static_cast<float>(mDesenho->GetSpriteWidth()) / 10.f);
    colisor->SetTag(ColliderTag::Player);
}

Personagens::Composta Player::MinhaPersonagem(const bool comCapelo) {
    Game* game = GetScene()->GetGame();
    return Personagens::Compor(game, Personagens::Carregado(), game->AparenciaDe(mQuem), comCapelo);
}

void Player::DefinirInvencivel(const bool invencivel) {
    // Comecar a invencibilidade recomeca o pisca: a primeira troca e ja no quadro seguinte.
    if (invencivel && !mInvencivel) mTempoDePiscar = kPiscar;
    mInvencivel = invencivel;
    if (!invencivel) mDesenho->DefinirFantasma(1.0f, SDL_Color{});
}

void Player::OnProcessInput(const Uint8* keyState) {
    LerManche(keyState);
    LerBotaoDeTiro(keyState);
    LerBotaoDoPontoExtra(keyState);
    LerBotaoDoSinal(keyState);
}

void Player::OnUpdate(const float deltaTime) {
    AtualizarInvencibilidade(deltaTime);
    mAcertos.Avancar(deltaTime);
    mRaspoes.Avancar(deltaTime);
    AtualizarAnimacao();
    DescontarRecarga(deltaTime);
    AtualizarCamera();
    PrenderNoCampo();
    AndarNaPlataforma(deltaTime);
    AtualizarBalanco(deltaTime);
    // Cada um so anda o relogio dele; quem pinta e um so.
    AtualizarCorrente(deltaTime);
    mTempoDeImpulso = std::max(0.0f, mTempoDeImpulso - deltaTime);
    AtualizarReforco(deltaTime);
    AtualizarSobrecarga(deltaTime);
    AtualizarImunidade(deltaTime);
    if (mDeBranco) mPulsoDoBranco += deltaTime * 3.0f;
    AtualizarCorDoEstado();
}

// ---- A entrada ----

void Player::LerManche(const Uint8* keyState) {

    // No modo de plataforma o manche e so uma intencao: quem decide a velocidade e AndarNaPlataforma,
    // e o piloto da simulacao, que a escreve direto, a devolve.
    const Vector2 daPlataforma = mCorpo->GetVelocity();
    // O piloto da simulacao nao segura o foco: a medida e a de sempre. Com --em-foco, segura - a
    // medida do fio da dupla (Game::FocoDoPiloto) -, e com a classe Foco do semestre tambem. Sem piloto, o
    // manche abaixo decide.
    mFocado = mFocoLiberado && (GetScene()->GetGame()->FocoDoPiloto() || mPiloto.SeguraOFoco(*this));
    if (mPiloto.Dirigir(*this, *mCorpo, mAndando)) {
        if (mChao) {
            mIntencao = mCorpo->GetVelocity();
            mCorpo->SetVelocity(daPlataforma);
        }
        return;
    }

    // A velocidade e lida com o fator da corrente e o do foco; kVelocidade fica intacta.
    const Painel::Jogador eu = MeuPainel();
    mFocado = mFocoLiberado && Painel::FocoApertado(keyState, eu);
    const float velocidade = VelocidadeDeAndar();

    const auto apertado = [&](const Painel::Direcao d) { return Painel::Apertado(keyState, eu, d); };
    const int x = mEixoX.Ler(apertado(Painel::Direcao::Esquerda), apertado(Painel::Direcao::Direita));
    const int y = mEixoY.Ler(apertado(Painel::Direcao::Cima), apertado(Painel::Direcao::Baixo));
    const float vx = velocidade * static_cast<float>(x);
    const float vy = velocidade * static_cast<float>(y);

    mAndando = vx != 0.0f || vy != 0.0f;
    if (mChao) {
        mIntencao = Vector2(vx, vy);
        return;
    }
    mCorpo->SetVelocity(Vector2(vx, vy));
}

void Player::DefinirChao(const std::optional<Plataforma::Lado> lado) {
    if (lado == mChao) return;
    mChao = lado;
    mIntencao = Vector2::Zero;
    if (!lado) {
        mPlataforma = Plataforma::Estado{};
        SetRotation(0.0f);
        if (mCorpo) mCorpo->SetVelocity(Vector2::Zero);
        return;
    }
    Plataforma::Virar(mPlataforma);
    // Giro e horario (como o SDL); a rotacao do ator e anti-horaria (DrawAnimatedComponent).
    SetRotation(-Math::ToRadians(Plataforma::Giro(*lado)));
}

void Player::AndarNaPlataforma(const float deltaTime) {
    if (!mChao || !mScene) return;
    // O chao e ate onde PrenderNoCampo deixa o centro ir, do lado da gravidade.
    const SDL_FRect campo = mScene->GetPlayfieldBounds();
    const auto largura = static_cast<float>(mDesenho->GetSpriteWidth());
    const auto altura = static_cast<float>(mDesenho->GetSpriteHeight());
    const Vector2 g = Plataforma::Direcao(*mChao);
    const Vector2 borda(g.x < 0.0f ? campo.x + largura : campo.x + campo.w - largura,
                        g.y < 0.0f ? campo.y + altura : campo.y + campo.h - altura);
    const bool encostou = Vector2::Dot(GetPosition(), g) >= Vector2::Dot(borda, g) - 0.5f;
    const Vector2 v = Plataforma::Passo(mPlataforma, *mChao, mIntencao, encostou, deltaTime, VelocidadeDeAndar());
    mCorpo->SetVelocity(v);
    mAndando = std::fabs(Vector2::Dot(v, Plataforma::AoLongo(*mChao))) > 1.0f;
}

void Player::LerBotaoDeTiro(const Uint8* keyState) {
    // A sobrecarga trava o tiro, o branco tambem, e o foco de quem enche o lote. O piloto da simulacao atira
    // sempre que pode (--atira).
    if (TiroTravado() || (mFocado && mSeguraOTiroNoFoco)) return;
    const bool atira = GetScene()->GetGame()->ConfiguracaoDaSimulacao().atira ||
                       Painel::Apertado(keyState, MeuPainel(), Painel::Botao::Um);
    if (atira) Atirar();
}

void Player::Atirar() {

    if (mRecargaDoTiro > 0) return;

    auto* battle = dynamic_cast<Battle*>(GetScene());
    if (!battle) return;
    auto* projeteis = battle->GerenteDeProjeteis();
    if (!projeteis) return;

    // Para cima - ou, no modo de plataforma, para longe do chao, onde o professor esta.
    const Vector2 rumo = mChao ? Plataforma::Direcao(*mChao) * -1.0f : Vector2(0.0f, -1.0f);
    // Com o reforco (o Elixir do Lucas), duas duvidas lado a lado, na tinta dele. Cada uma conta como
    // um tiro: a conta dos desafios (acertos por tiro) nao muda.
    const bool reforcado = mTempoDeReforco > 0.0f;
    const Vector2 lado(-rumo.y, rumo.x);
    const float desvios[2] = {reforcado ? -kAfastamentoDoReforco : 0.0f, kAfastamentoDoReforco};
    // Na dupla, de perto, a Duvida sai da turma: maior, e valendo mais (Juntos.h).
    const bool daTurma = battle->NaTurma(this);
    for (int k = 0; k < (reforcado ? 2 : 1); ++k) {
        // TODO: o tiro do aluno ainda nao usa o pool de projeteis (ProjectilePool.h), como os do chefe.
        auto tiro = std::make_unique<PlayerProjectile>(GetScene(), this, mQuem, daTurma);
        tiro->SetPosition(GetPosition());
        tiro->GetComponent<RigidBodyComponent>()->SetVelocity(rumo * PlayerProjectile::kVelocidade);
        tiro->ActivateProjectile();
        if (reforcado) {
            // Depois de ativar, que poe o tiro onde o dono esta.
            tiro->SetPosition(GetPosition() + lado * desvios[k]);
            if (auto* dc = tiro->GetComponent<DrawAnimatedComponent>()) {
                dc->SetColor(mTintaDoReforco.r, mTintaDoReforco.g, mTintaDoReforco.b);
            }
        }
        projeteis->AddPlayerProjectile(std::move(tiro));
        ++mDisparos;
    }

    mScene->GetGame()->GetAudio()->TocarVariacao(LimiteDeSom::kSomDoTiro, LimiteDeSom::kTiro, kVolumeDoTiro);

    mRecargaDoTiro = kEntreTiros;
    // No foco o aluno mira um vao: o corpo fica quieto.
    if (!mFocado) mBalanco.Golpear();
}

void Player::LerBotaoDoPontoExtra(const Uint8* keyState) {

    if (!PodeGastarPontoExtra()) return;
    if (!Painel::Apertado(keyState, MeuPainel(), Painel::Botao::Dois) && !mPiloto.GastaOPontoExtra(*this)) return;

    mPontosExtras--;
    auto* battle = dynamic_cast<Battle*>(GetScene());
    // So o solo sobrecarrega; na dupla o Ponto Extra protege o parceiro.
    const bool sozinho = !battle || !battle->OutroJogador(this);
    mEsperaDoPontoExtra = sozinho ? PontoExtra::kSobrecarga : PontoExtra::kImunidadeDoPresente;
    if (sozinho) mTempoDeSobrecarga = PontoExtra::kSobrecarga;
    if (battle) battle->AoGastarPontoExtra(this);
}

void Player::LerBotaoDoSinal(const Uint8* keyState) {
    const bool apertado = Painel::Apertado(keyState, MeuPainel(), Painel::Botao::Tres);
    if (apertado && !mSinalAntes) {
        if (auto* battle = dynamic_cast<Battle*>(GetScene())) battle->Sinalizar(*this);
    }
    mSinalAntes = apertado;
}

// ---- O quadro ----

void Player::AtualizarInvencibilidade(const float deltaTime) {
    if (!mInvencivel) return;

    // O tempo depende do modo (Dificuldade::Invencibilidade).
    mTempoInvencivel += deltaTime;
    const Dificuldade::Nivel nivel = (mScene && mScene->GetGame()) ? mScene->GetGame()->NivelDeDificuldade()
                                                                   : Dificuldade::Nivel::Normal;
    if (mTempoInvencivel >= Dificuldade::Invencibilidade(nivel)) {
        mInvencivel = false;
        mTempoInvencivel = 0.0f;
        mTempoDePiscar = kPiscar;
        mDesenho->SetIsVisible(true);
        mDesenho->DefinirFantasma(1.0f, SDL_Color{});
        return;
    }

    // Com o conforto ligado, ele fica transparente em vez de piscar. A opcao muda no meio da luta, pela pausa.
    if (Conforto::Reduzido()) {
        mDesenho->SetIsVisible(true);
        mDesenho->DefinirFantasma(Conforto::kOpacidadeDoProtegido, kContornoDoProtegido);
        return;
    }
    mDesenho->DefinirFantasma(1.0f, SDL_Color{});

    mTempoDePiscar += deltaTime;
    if (mTempoDePiscar >= kPiscar) {
        mTempoDePiscar = 0.0f;
        mDesenho->SetIsVisible(!mDesenho->GetIsVisible());
    }
}

void Player::AtualizarAnimacao() {
    mDesenho->SetAnimation(mAndando ? "Moving" : "Idle");
}

void Player::AtualizarBalanco(const float deltaTime) {
    Vector2 andou = mOndeEstava ? GetPosition() - *mOndeEstava : Vector2::Zero;
    mOndeEstava = GetPosition();
    // Preso na camera, quem anda e o mundo.
    if (mNaCamera) andou = mIntencaoDaCamera * deltaTime;
    // A direita dele, que gira com ele no modo de plataforma.
    const float giro = -GetRotation();
    mBalanco.Passar(deltaTime, Vector2::Dot(andou, Vector2(std::cos(giro), std::sin(giro))), andou.Length());
    mDesenho->DefinirBalanco(mBalanco.Inclinacao(), mBalanco.Recuo(), mBalanco.Respiro());
}

void Player::DescontarRecarga(const float deltaTime) {
    if (mRecargaDoTiro > 0) mRecargaDoTiro -= deltaTime;
}

void Player::PrenderNoCampo() {
    const SDL_FRect campo = mScene->GetPlayfieldBounds();
    const auto largura = static_cast<float>(mDesenho->GetSpriteWidth());
    const auto altura = static_cast<float>(mDesenho->GetSpriteHeight());
    SetPosition(Vector2(Math::Clamp(GetPosition().x, campo.x + largura, campo.x + campo.w - largura),
                        Math::Clamp(GetPosition().y, campo.y + altura, campo.y + campo.h - altura)));
}

void Player::AtualizarSobrecarga(const float deltaTime) {

    mEsperaDoPontoExtra = std::max(0.0f, mEsperaDoPontoExtra - deltaTime);

    if (mTempoDeSobrecarga <= 0.0f) {
        mPulsoDaSobrecarga = 0.0f;
        return;
    }
    mTempoDeSobrecarga -= deltaTime;
    mPulsoDaSobrecarga += FrequenciaDoPulso(PontoExtra::kSobrecarga - mTempoDeSobrecarga) * deltaTime;
}

void Player::AtualizarImunidade(const float deltaTime) {

    if (mTempoDeImunidade <= 0.0f) return;

    mTempoDeImunidade -= deltaTime;
    if (mTempoDeImunidade <= 0.0f) {
        mTempoDeImunidade = 0.0f;
        mPulsoDaImunidade = 0.0f;
        return;
    }
    mPulsoDaImunidade += FrequenciaDoPulso(PontoExtra::kImunidadeDoPresente - mTempoDeImunidade) * deltaTime;
}

void Player::AtualizarCorrente(const float deltaTime) {

    if (mTempoDeCorrente <= 0.0f) return;

    mTempoDeCorrente -= deltaTime;
    if (mTempoDeCorrente <= 0.0f) {
        mTempoDeCorrente = 0.0f;
        mFatorDaCorrente = 1.0f;
        mPulsoDaCorrente = 0.0f;
        return;
    }
    // Peso se le apagado, e nao agitado: o pulso so acelera perto do fim.
    const float fracaoRestante = mTempoDeCorrente / kDuracaoTipicaDaCorrente;
    mPulsoDaCorrente += (4.0f + (1.0f - fracaoRestante) * 14.0f) * deltaTime;
}

void Player::AtualizarCorDoEstado() {

    // A ordem e a prioridade: o branco, a imunidade, a sobrecarga, a corrente.
    if (mDeBranco) {
        // Cinza, respirando devagar: sem voz, mas ainda aqui.
        const float osc = (Math::Sin(mPulsoDoBranco) + 1.0f) * 0.5f;
        const auto cinza = static_cast<Uint8>(120.0f + osc * 40.0f);
        mDesenho->SetColor(cinza, cinza, static_cast<Uint8>(cinza + 10));
        return;
    }
    if (mTempoDeImunidade > 0.0f) {
        const Uint8 rg = Onda(mPulsoDaImunidade);
        mDesenho->SetColor(rg, rg, 255);
        return;
    }
    if (TravadoPelaSobrecarga()) {
        const Uint8 gb = Onda(mPulsoDaSobrecarga);
        mDesenho->SetColor(255, gb, gb);
        return;
    }
    if (mTempoDeCorrente > 0.0f) {
        // Ferro, escuro e pulsando.
        const float osc = (Math::Sin(mPulsoDaCorrente) + 1.0f) * 0.5f;
        const auto escuro = static_cast<Uint8>(70.0f + osc * 45.0f);
        const auto azul = static_cast<Uint8>(150.0f + osc * 60.0f);
        mDesenho->SetColor(escuro, escuro, azul);
        return;
    }
    mDesenho->SetColor(255, 255, 255);
}

// ---- Os efeitos de fora ----

void Player::LigarRastro(const bool ligado) {
    if (mDesenho) mDesenho->DefinirRastro(ligado);
}

void Player::Proteger(const float segundos) {
    // O maior dos dois, e nao a soma.
    mTempoDeImunidade = std::max(mTempoDeImunidade, segundos);
}

void Player::Acorrentar(const float segundos, const float fatorDeVelocidade) {
    // O maior dos dois, como em Proteger; o fator acompanha o tempo que venceu.
    if (segundos > mTempoDeCorrente) {
        mTempoDeCorrente = segundos;
        mFatorDaCorrente = fatorDeVelocidade;
    }
}

void Player::Impulsionar(const float segundos, const float fator) {
    mTempoDeImpulso = std::max(mTempoDeImpulso, segundos);
    mFatorDoImpulso = fator;
}

PlayerProjectile* Player::DispararExtra(const Vector2 onde, const Vector2 rumo) {
    auto* battle = dynamic_cast<Battle*>(GetScene());
    auto* projeteis = battle ? battle->GerenteDeProjeteis() : nullptr;
    if (!projeteis) return nullptr;
    auto tiro = std::make_unique<PlayerProjectile>(GetScene(), this, mQuem, false);
    tiro->mExtra = true;
    // Ativar poe o tiro onde o dono esta: o lugar dele vem depois.
    tiro->ActivateProjectile();
    tiro->SetPosition(onde);
    tiro->GetComponent<RigidBodyComponent>()->SetVelocity(rumo * PlayerProjectile::kVelocidade);
    PlayerProjectile* feito = tiro.get();
    projeteis->AddPlayerProjectile(std::move(tiro));
    ++mDisparos;
    return feito;
}

void Player::Reforcar(const float segundos, const SDL_Color tinta, const SDL_Color rastro) {
    mTempoDeReforco = std::max(mTempoDeReforco, segundos);
    mTintaDoReforco = tinta;
    if (mDesenho && mTempoDeReforco > 0.0f) mDesenho->DefinirRastroDeCor(true, rastro);
}

void Player::SegurarNaCamera(const Vector2 ancora) {
    mSeguradoNaCamera = true;
    mAncoraDaCamera = ancora;
}

void Player::AtualizarCamera() {
    // O pedido vale um quadro: quem nao o renova solta o aluno.
    mNaCamera = mSeguradoNaCamera;
    mSeguradoNaCamera = false;
    if (!mNaCamera) {
        mIntencaoDaCamera = Vector2::Zero;
        return;
    }
    // O manche vira intencao: a velocidade que ele teria vai para a camera, e ele fica na ancora.
    mIntencaoDaCamera = mCorpo ? mCorpo->GetVelocity() : Vector2::Zero;
    if (mCorpo) mCorpo->SetVelocity(Vector2::Zero);
    SetPosition(mAncoraDaCamera);
}

void Player::AtualizarReforco(const float deltaTime) {
    if (mTempoDeReforco <= 0.0f) return;
    mTempoDeReforco = std::max(0.0f, mTempoDeReforco - deltaTime);
    if (mTempoDeReforco <= 0.0f && mDesenho) mDesenho->DefinirRastroDeCor(false, SDL_Color{});
}

bool Player::GanharPontoExtra() {
    const int antes = mPontosExtras;
    mPontosExtras = PontoExtra::MaisUm(mBolso, antes);
    return mPontosExtras > antes;
}

void Player::DefinirBolso(const PontoExtra::Bolso& bolso) {
    mBolso = bolso;
    mPontosExtras = bolso.comeca;
}
