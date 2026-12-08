//
// O aluno: anda, atira, gasta o Ponto Extra e mostra no corpo o estado em que esta.
//

#ifndef DPIBULLETHELLRE_PLAYER_H
#define DPIBULLETHELLRE_PLAYER_H

#include <cstddef>
#include <optional>
#include <SDL_pixels.h>

#include "../Actor.h"
#include "PilotoDoAluno.h"
#include "../../Entrada/Painel.h"
#include "../../Regras/Acerto.h"
#include "../../Regras/Plataforma.h"
#include "../../Regras/PontoExtra.h"
#include "../../Regras/Raspao.h"
#include "../../Personagem/ComporPersonagem.h"

class DrawAnimatedComponent;
class RigidBodyComponent;

class Player : public Actor {

public:
    /// 'quem': a posicao do aluno no painel (0 e o jogador 1).
    explicit Player(Scene* scene, size_t quem = 0);

    void OnProcessInput(const Uint8* keyState) override;
    void OnUpdate(float deltaTime) override;

    /// Os quadros de graca depois de apanhar. Liga-los recomeca o pisca-pisca; ligar de novo quem ja
    /// esta invencivel nao estende nada.
    void DefinirInvencivel(bool invencivel);

    /// Monta a personagem de novo, da sessao: e assim que o aluno que acabou de se formar aparece
    /// de capelo ainda na tela do resultado.
    void RecomporPersonagem();

    /// Invencivel por qualquer motivo: os quadros de graca depois de apanhar ou a imunidade dada
    /// pelo parceiro.
    [[nodiscard]] bool EstaInvencivel() const { return mInvencivel || mTempoDeImunidade > 0.0f; }

    /// So os quadros de graca: o aluno acabou de apanhar (a imunidade dada nao conta).
    [[nodiscard]] bool AcabouDeApanhar() const { return mInvencivel; }

    /// A classe do aluno (-1: nenhuma): o tiro do chefe da mesma classe (BossProjectile::Classe)
    /// passa por ele. Quem a muda e o chefe - a fronteira de decisao do Daniel.
    void DefinirClasse(const int classe) { mClasse = classe; }
    [[nodiscard]] int Classe() const { return mClasse; }

    /// O mesmo causador nao acerta duas vezes seguidas (Acerto.h): 'quem' e o projetil ou o corpo
    /// do chefe, e 'idade' a vida dele (0 para o corpo).
    [[nodiscard]] bool JaFoiAcertadoPor(const void* quem, const float idade) const { return mAcertos.Lembra(quem, idade); }
    void FoiAcertadoPor(const void* quem, const float idade) { mAcertos.Lembrar(quem, idade); }

    /// Um projetil raspa o aluno uma vez so (Raspao.h): a mesma memoria dos acertos, com o prazo da
    /// vida de um projetil.
    [[nodiscard]] bool JaRaspou(const void* quem, const float idade) const { return mRaspoes.Lembra(quem, idade); }
    void Raspou(const void* quem, const float idade) { mRaspoes.Lembrar(quem, idade); }

    /// Protege este aluno por um tempo, as custas do Ponto Extra do parceiro. Renova, nao acumula.
    void Proteger(float segundos);

    /// O rastro de sombras coloridas do modo deus (DrawAnimatedComponent::DefinirRastro).
    void LigarRastro(bool ligado);

    /// Prende o aluno: ele anda a uma fracao da velocidade por um tempo. E o efeito das correntes
    /// do Vitor - a piada de "concorrentes".
    void Acorrentar(float segundos, float fatorDeVelocidade);

    /// Battle e as regras de projetil leem isto.
    [[nodiscard]] bool EstaAcorrentado() const { return mTempoDeCorrente > 0.0f; }

    /// O contrario da corrente: o aluno anda 'fator' vezes mais rapido por um tempo (o impulso de
    /// quem solta o foco no FPS da INF 216). Renova, nao acumula.
    void Impulsionar(float segundos, float fator);
    [[nodiscard]] bool Impulsionado() const { return mTempoDeImpulso > 0.0f; }

    /// O reforco do tiro (o Elixir do Lucas): por 'segundos', cada tiro sai em duas duvidas lado a
    /// lado, tingidas de 'tinta', e um rastro fraco da cor 'rastro' fica para tras quando ele anda
    /// (DrawAnimatedComponent::DefinirRastroDeCor). Renova, nao acumula.
    void Reforcar(float segundos, SDL_Color tinta, SDL_Color rastro);

    /// A camera do Lucas Ferreira (HudHostil::Camera): enquanto alguem chamar isto a cada quadro, o
    /// aluno fica preso em 'ancora' e o manche nao o move - vira so a intencao (IntencaoDaCamera), que
    /// a camera usa. Quem para de chamar o solta.
    void SegurarNaCamera(Vector2 ancora);
    [[nodiscard]] bool NaCamera() const { return mNaCamera; }
    /// O que o manche pediu neste quadro, preso na camera: a velocidade que ele teria (px/s). Zero fora.
    [[nodiscard]] Vector2 IntencaoDaCamera() const { return mIntencaoDaCamera; }

    /// O Ctrl+D da prova final do Lucas Ferreira (Lancamento): o aluno ganha um gemeo, o espelho dele
    /// do outro lado da linha x = 'meio', que anda junto - ao contrario, no x. So um dos dois tem a
    /// hitbox: com ela no gemeo, o colisor do aluno vai para la (CircleColliderComponent::
    /// DefinirEspelho). 'luzDoOriginal' e 'luzDoGemeo' sao a opacidade de cada desenho. Sem 'meio',
    /// nao ha gemeo.
    void DefinirGemeo(std::optional<float> meio, bool hitboxNoGemeo, Uint8 luzDoOriginal, Uint8 luzDoGemeo);
    [[nodiscard]] std::optional<float> MeioDoGemeo() const { return mMeioDoGemeo; }
    [[nodiscard]] bool HitboxNoGemeo() const { return mMeioDoGemeo.has_value() && mHitboxNoGemeo; }
    /// Onde o gemeo esta (sem gemeo, onde o aluno esta).
    [[nodiscard]] Vector2 OndeDoGemeo() const;
    /// O trilho do Space Invaders da mesma prova: enquanto houver, o aluno so anda para os lados, na
    /// altura 'y'. Sem 'y', solto.
    void PrenderNoTrilho(std::optional<float> y) { mTrilho = y; }
    [[nodiscard]] std::optional<float> Trilho() const { return mTrilho; }
    [[nodiscard]] bool Reforcado() const { return mTempoDeReforco > 0.0f; }
    /// Quanto cada duvida do reforco sai para o lado (px): as duas ainda cabem no professor.
    static constexpr float kAfastamentoDoReforco = 9.0f;

    /// Se o aluno segura o foco neste quadro (Painel::TeclaDoFoco): anda devagar e mostra a hitbox.
    [[nodiscard]] bool Focado() const { return mFocado; }

    /// Quao rapido o aluno anda neste instante, ja com a corrente e o foco. Fonte unica.
    [[nodiscard]] float VelocidadeDeAndar() const {
        return kVelocidade * (mTempoDeCorrente > 0.0f ? mFatorDaCorrente : 1.0f) * (mFocado ? kFatorDoFoco : 1.0f) *
               (mTempoDeImpulso > 0.0f ? mFatorDoImpulso : 1.0f);
    }

    /// Quanto ainda falta da imunidade do parceiro. Zero quer dizer desprotegido.
    [[nodiscard]] float TempoDeImunidade() const { return mTempoDeImunidade; }

    [[nodiscard]] int PontosExtras() const { return mPontosExtras; }
    void GanharPontoExtra();
    /// O branco da dupla (Branco.h, requisitos-coop-2.md D19): de branco, o Botao 1 nao lanca Duvidas
    /// e o aluno fica cinza - mas continua andando. Quem decide entrar e sair e a batalha.
    void DefinirDeBranco(bool deBranco) { mDeBranco = deBranco; }
    [[nodiscard]] bool DeBranco() const { return mDeBranco; }

    /// Se o Botao 2 gastaria um Ponto Extra agora: ha um no estoque, e a espera do ultimo ja passou.
    /// E o que o convite da sincronia pergunta antes de acender (requisitos-coop-2.md, D17).
    [[nodiscard]] bool PodeGastarPontoExtra() const { return mPontosExtras > 0 && mEsperaDoPontoExtra <= 0.0f; }

    /// Quantos tiros ele ja deu na batalha. O Observer da Maria Lucia, como
    /// orientadora do TCC, atira a cada tantos (Golpe::Notificacoes).
    [[nodiscard]] int Disparos() const { return mDisparos; }

    /// O modo de plataforma (Plataforma.h): o Lucas Ferreira vira a gravidade para 'lado', e o aluno
    /// cai para ele, anda ao longo dele e pula para longe - o tiro sai para o lado oposto, o do
    /// professor, e o desenho gira com os pes no chao. Trocar de lado arremessa o aluno no chao novo.
    /// Sem lado, o voo de sempre.
    void DefinirChao(std::optional<Plataforma::Lado> lado);
    [[nodiscard]] std::optional<Plataforma::Lado> Chao() const { return mChao; }
    /// Se ele esta encostado no chao, no modo de plataforma.
    [[nodiscard]] bool NoChao() const { return mChao.has_value() && mPlataforma.noChao; }

private:
    // ---- As constantes do aluno ----
    static constexpr float kVelocidade = 300.0f;
    /// Segurando o foco (Painel::TeclaDoFoco), o aluno anda a esta fracao da velocidade.
    static constexpr float kFatorDoFoco = 0.5f;
    /// O tempo entre dois tiros: o mesmo que o Ponto Extra paga por tiro.
    static constexpr float kEntreTiros = PontoExtra::kEntreTiros;
    /// De quanto em quanto tempo o aluno pisca enquanto esta invencivel.
    static constexpr float kPiscar = 0.1f;
    static constexpr int kMaximoDePontosExtras = 3;
    static constexpr int kVolumeDoTiro = 10;
    /// A duracao de referencia da corrente, para o pulso dela acelerar ate o fim.
    static constexpr float kDuracaoTipicaDaCorrente = 3.5f;

    /// A posicao deste aluno no painel, e o painel que o move.
    size_t mQuem = 0;
    [[nodiscard]] Painel::Jogador MeuPainel() const {
        return mQuem == 1 ? Painel::Jogador::Dois : Painel::Jogador::Um;
    }

    /// Os componentes que o aluno usa todo quadro, guardados ao nascer.
    DrawAnimatedComponent* mDesenho = nullptr;
    RigidBodyComponent* mCorpo = nullptr;

    /// A personagem da sessao deste aluno (ComporPersonagem.h), com o capelo de quem se formou.
    Personagens::Composta MinhaPersonagem();

    // ---- A entrada ----
    void LerManche(const Uint8* state);
    void LerBotaoDeTiro(const Uint8* state);
    void Atirar();
    void LerBotaoDoPontoExtra(const Uint8* state);
    /// O Botao 3: na dupla, fora do TCC, o sinal ao parceiro (Battle::Sinalizar). Vale o aperto, e
    /// nao o botao segurado.
    void LerBotaoDoSinal(const Uint8* state);
    bool mSinalAntes = false;
    /// Quem anda no lugar do manche quando o jogo roda sozinho.
    PilotoDoAluno mPiloto;
    /// Se o aluno esta andando: decide a animacao.
    bool mAndando = false;

    // ---- O modo de plataforma ----
    std::optional<Plataforma::Lado> mChao;
    Plataforma::Estado mPlataforma;
    /// O que o manche pediu neste quadro: no modo de plataforma ele e uma intencao, e nao a velocidade.
    Vector2 mIntencao = Vector2::Zero;
    void AndarNaPlataforma(float deltaTime);

    // ---- O tiro e o Ponto Extra ----
    float mRecargaDoTiro = kEntreTiros;
    int mDisparos = 0;
    int mPontosExtras = 1;
    /// Quanto falta para este aluno poder gastar outro Ponto Extra.
    float mEsperaDoPontoExtra = 0.0f;
    /// A sobrecarga do solo: o tempo que falta e o pulso do vermelho.
    float mTempoDeSobrecarga = 0.0f;
    float mPulsoDaSobrecarga = 0.0f;

    // ---- Os estados que o corpo mostra ----
    bool mInvencivel = false;
    float mTempoInvencivel = 0.0f;
    /// Tempo desde a ultima troca de visibilidade durante a invencibilidade.
    float mTempoDePiscar = kPiscar;
    /// A imunidade dada pelo parceiro: o que resta, e o pulso do azul.
    float mTempoDeImunidade = 0.0f;
    int mClasse = -1;
    float mPulsoDaImunidade = 0.0f;
    /// A corrente: o que resta, quanto ela corta da velocidade, e o pulso do ferro.
    float mTempoDeCorrente = 0.0f;
    float mFatorDaCorrente = 1.0f;
    /// O impulso: o que resta, e quanto ele soma a velocidade.
    float mTempoDeImpulso = 0.0f;
    float mFatorDoImpulso = 1.0f;
    /// O reforco do tiro: o que resta, e a tinta das duvidas.
    float mTempoDeReforco = 0.0f;
    /// A camera: o pedido deste quadro, se ele esta preso, onde, e o que o manche pediu.
    bool mSeguradoNaCamera = false;
    bool mNaCamera = false;
    Vector2 mAncoraDaCamera = Vector2::Zero;
    Vector2 mIntencaoDaCamera = Vector2::Zero;
    void AtualizarCamera();
    /// O gemeo e o trilho (DefinirGemeo, PrenderNoTrilho).
    std::optional<float> mMeioDoGemeo;
    bool mHitboxNoGemeo = false;
    std::optional<float> mTrilho;
    SDL_Color mTintaDoReforco{255, 255, 255, 255};
    /// O foco segurado neste quadro: anda devagar e mostra a hitbox.
    bool mFocado = false;
    /// De branco: nao pergunta (DefinirDeBranco).
    bool mDeBranco = false;
    float mPulsoDoBranco = 0.0f;
    float mPulsoDaCorrente = 0.0f;
    Acerto::Memoria mAcertos;
    Acerto::Memoria mRaspoes{Raspao::kMemoria};

    // ---- O quadro ----
    void AtualizarInvencibilidade(float deltaTime);
    void AtualizarAnimacao();
    void DescontarRecarga(float deltaTime);
    void PrenderNoCampo();
    void AtualizarCorrente(float deltaTime);
    void AtualizarSobrecarga(float deltaTime);
    void AtualizarImunidade(float deltaTime);
    /// O relogio do reforco: quando acaba, o rastro de cor apaga.
    void AtualizarReforco(float deltaTime);
    /// O unico lugar que pinta o aluno; a ordem dos estados e a prioridade.
    void AtualizarCorDoEstado();
};

#endif // DPIBULLETHELLRE_PLAYER_H
