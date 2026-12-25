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
#include "../../Entrada/EixoDoManche.h"
#include "../../Entrada/Painel.h"
#include "../../Regras/Acerto.h"
#include "../../Regras/Balanco.h"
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
    /// A posicao deste aluno no painel: 0 ou 1.
    [[nodiscard]] size_t Quem() const { return mQuem; }

    [[nodiscard]] bool JaRaspou(const void* quem, const float idade) const { return mRaspoes.Lembra(quem, idade); }
    void Raspou(const void* quem, const float idade) { mRaspoes.Lembrar(quem, idade); }
    /// Ate onde vai a faixa do raspao deste aluno (px). Quem a alarga e o combo de raspao do semestre.
    [[nodiscard]] float AlcanceDoRaspao() const { return mAlcanceDoRaspao; }
    void DefinirAlcanceDoRaspao(const float alcance) { mAlcanceDoRaspao = alcance; }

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
    /// Quantas vezes mais rapido o impulso valendo faz o aluno andar; 1 sem impulso.
    [[nodiscard]] float FatorDoImpulso() const { return mTempoDeImpulso > 0.0f ? mFatorDoImpulso : 1.0f; }
    /// Quanto ainda falta do impulso (s); zero sem ele.
    [[nodiscard]] float RestaDoImpulso() const { return mTempoDeImpulso; }

    /// O reforco do tiro (o Elixir do Lucas): por 'segundos', cada tiro sai em duas duvidas lado a
    /// lado, tingidas de 'tinta', e um rastro fraco da cor 'rastro' fica para tras quando ele anda
    /// (DrawAnimatedComponent::DefinirRastroDeCor). Renova, nao acumula.
    void Reforcar(float segundos, SDL_Color tinta, SDL_Color rastro);

    /// Um tiro a mais, fora do ritmo do botao (os poderes da INF 216: o leque, o drone): uma duvida
    /// deste aluno sai de 'onde' no rumo 'rumo' (unitario) e conta como um tiro. Devolve o tiro, para
    /// quem o pediu o reconhecer; nulo fora da batalha.
    class PlayerProjectile* DispararExtra(Vector2 onde, Vector2 rumo);

    /// A camera do Lucas Ferreira (HudHostil::Camera): enquanto alguem chamar isto a cada quadro, o
    /// aluno fica preso em 'ancora' e o manche nao o move - vira so a intencao (IntencaoDaCamera), que
    /// a camera usa. Quem para de chamar o solta.
    void SegurarNaCamera(Vector2 ancora);
    [[nodiscard]] bool NaCamera() const { return mNaCamera; }
    /// O que o manche pediu neste quadro, preso na camera: a velocidade que ele teria (px/s). Zero fora.
    [[nodiscard]] Vector2 IntencaoDaCamera() const { return mIntencaoDaCamera; }
    [[nodiscard]] bool Reforcado() const { return mTempoDeReforco > 0.0f; }
    /// Quanto cada duvida do reforco sai para o lado (px): as duas ainda cabem no professor.
    static constexpr float kAfastamentoDoReforco = 9.0f;

    /// Se o aluno segura o foco neste quadro (Painel::TeclaDoFoco): anda devagar e mostra a hitbox.
    [[nodiscard]] bool Focado() const { return mFocado; }
    /// Se o Botao 4 vale para ele. De sempre, sim; quem o tranca e o Modo Semestre, ate o primeiro aprendizado
    /// da classe Foco (Aprendizados::Foco): trancado, segurar nao faz nada.
    void LiberarOFoco(const bool liberado) { mFocoLiberado = liberado; }
    [[nodiscard]] bool FocoLiberado() const { return mFocoLiberado; }
    /// Se ele para de atirar enquanto segura o foco: as Duvidas vao para o lote (INF 420).
    void SegurarOTiroNoFoco(const bool segura) { mSeguraOTiroNoFoco = segura; }
    /// A que fracao da velocidade ele anda no foco. Quem a muda e o combo da classe Foco.
    void DefinirFatorDoFoco(const float fator) { mFatorDoFoco = fator; }

    /// Quao rapido o aluno anda neste instante, ja com a corrente e o foco. Fonte unica.
    [[nodiscard]] float VelocidadeDeAndar() const {
        return kVelocidade * (mTempoDeCorrente > 0.0f ? mFatorDaCorrente : 1.0f) * (mFocado ? mFatorDoFoco : 1.0f) *
               (mTempoDeImpulso > 0.0f ? mFatorDoImpulso : 1.0f);
    }

    /// Quanto ainda falta da imunidade do parceiro. Zero quer dizer desprotegido.
    [[nodiscard]] float TempoDeImunidade() const { return mTempoDeImunidade; }

    /// Quantos Pontos Extras ele tem. Abaixo de zero, esta devendo (PontoExtra::Bolso).
    [[nodiscard]] int PontosExtras() const { return mPontosExtras; }
    /// Mais um no bolso. Devolve se coube.
    bool GanharPontoExtra();
    /// O bolso dele nesta batalha, no lugar do de sempre: comeca com os que 'bolso' diz. Quem muda e o
    /// Modo Semestre, antes de a luta comecar.
    void DefinirBolso(const PontoExtra::Bolso& bolso);
    /// Quantos Pontos Extras cabem no bolso; zero, ele nao pega nenhum.
    [[nodiscard]] int CabemNoBolso() const { return mBolso.cabem; }
    /// Se ele continua atirando na sobrecarga do Ponto Extra, que de costume trava o tiro.
    void AtirarNaSobrecarga(const bool atira) { mAtiraNaSobrecarga = atira; }
    /// O branco da dupla (Branco.h, requisitos-coop-2.md D19): de branco, o Botao 1 nao lanca Duvidas
    /// e o aluno fica cinza - mas continua andando. Quem decide entrar e sair e a batalha.
    void DefinirDeBranco(bool deBranco) { mDeBranco = deBranco; }
    [[nodiscard]] bool DeBranco() const { return mDeBranco; }
    /// Se o botao de tiro nao vale agora: na sobrecarga, ou de branco.
    [[nodiscard]] bool TiroTravado() const { return TravadoPelaSobrecarga() || mDeBranco; }

    /// Se o Botao 2 gastaria um Ponto Extra agora: ha um no bolso, e a espera do ultimo ja passou.
    /// E o que o convite da sincronia pergunta antes de acender (requisitos-coop-2.md, D17).
    [[nodiscard]] bool PodeGastarPontoExtra() const {
        return mPontosExtras > mBolso.menor && mEsperaDoPontoExtra <= 0.0f;
    }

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
    /// Baixo de proposito: ele toca oito vezes por segundo, a luta inteira.
    static constexpr int kVolumeDoTiro = 11;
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

    /// A personagem da sessao deste aluno (ComporPersonagem.h), com ou sem o capelo de quem se formou.
    Personagens::Composta MinhaPersonagem(bool comCapelo);

    // ---- A entrada ----
    void LerManche(const Uint8* state);
    void LerBotaoDeTiro(const Uint8* state);
    void Atirar();
    void LerBotaoDoPontoExtra(const Uint8* state);
    /// O Botao 3: na dupla, fora do TCC, o sinal ao parceiro (Battle::Sinalizar). Vale o aperto, e
    /// nao o botao segurado.
    void LerBotaoDoSinal(const Uint8* state);
    bool mSinalAntes = false;
    EixoDoManche mEixoX, mEixoY;
    /// Quem anda no lugar do manche quando o jogo roda sozinho.
    PilotoDoAluno mPiloto;
    /// Se o aluno esta andando: decide a animacao.
    bool mAndando = false;
    /// O balanco do desenho, e onde ele estava no quadro anterior.
    Balanco mBalanco{Balanco::kDoAluno};
    std::optional<Vector2> mOndeEstava;
    void AtualizarBalanco(float deltaTime);

    // ---- O modo de plataforma ----
    std::optional<Plataforma::Lado> mChao;
    Plataforma::Estado mPlataforma;
    /// O que o manche pediu neste quadro: no modo de plataforma ele e uma intencao, e nao a velocidade.
    Vector2 mIntencao = Vector2::Zero;
    void AndarNaPlataforma(float deltaTime);

    // ---- O tiro e o Ponto Extra ----
    float mRecargaDoTiro = kEntreTiros;
    int mDisparos = 0;
    PontoExtra::Bolso mBolso;
    int mPontosExtras = mBolso.comeca;
    /// Quanto falta para este aluno poder gastar outro Ponto Extra.
    float mEsperaDoPontoExtra = 0.0f;
    /// A sobrecarga do solo: o tempo que falta e o pulso do vermelho.
    float mTempoDeSobrecarga = 0.0f;
    float mPulsoDaSobrecarga = 0.0f;
    bool mAtiraNaSobrecarga = false;
    /// Se a sobrecarga trava o tiro agora.
    [[nodiscard]] bool TravadoPelaSobrecarga() const { return mTempoDeSobrecarga > 0.0f && !mAtiraNaSobrecarga; }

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
    SDL_Color mTintaDoReforco{255, 255, 255, 255};
    /// O foco segurado neste quadro: anda devagar e mostra a hitbox.
    bool mFocado = false;
    bool mFocoLiberado = true;
    bool mSeguraOTiroNoFoco = false;
    float mFatorDoFoco = kFatorDoFoco;
    /// De branco: nao pergunta (DefinirDeBranco).
    bool mDeBranco = false;
    float mPulsoDoBranco = 0.0f;
    float mPulsoDaCorrente = 0.0f;
    Acerto::Memoria mAcertos;
    Acerto::Memoria mRaspoes{Raspao::kMemoria};
    float mAlcanceDoRaspao = Raspao::kAlcance;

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
