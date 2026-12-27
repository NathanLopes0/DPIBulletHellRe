//
// Created by nslop on 16/09/2024.
//

#ifndef DPIBULLETHELLRE_BATTLE_H
#define DPIBULLETHELLRE_BATTLE_H

#include <algorithm>
#include <array>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>
#include "../Scene.h"
#include "../../Regras/Intercambio.h"
#include "../../Regras/Papeis.h"
#include "../../Regras/Cobertura.h"
#include "../../Regras/PontoExtra.h"
#include "../../Regras/Plataforma.h"
#include "../../Regras/ContaDaNota.h"
#include "../../Aluno/ProvaDaSemana.h"
#include "../../Pesquisa/Experimento.h"
#include "../../Motor/Game.h"
#include "../../Motor/AudioSystem.h"
#include "../../Entrada/Borda.h"
#include "../../Interface/Devolutiva.h"
#include "../../Regras/Dificuldade.h"
#include "../../Interface/Hud.h"
#include "../../Interface/Comunicacao.h"
#include "../../Regras/Variacao.h"
#include "Colisoes.h"
#include "OuvinteDaBatalha.h"
#include "../../Regras/Ajuste.h"
#include "../../Regras/Ajuda.h"
#include "../../Regras/Branco.h"
#include "../../Regras/Cadeado.h"
#include "../../Regras/Juntos.h"
#include "../../Actors/Teachers/BossFactory/IBossFactory.h"

class Font;
class Player;
class ProjectileManager;
class BattleHUD;
class FaixaDaNota;
class MolduraDoCampo;
class MusicaDaBatalha;
class PlacarDaFase;
class GradeDoSemestre;
class RelogioDaFase;
class EfeitoDaTroca;
class EfeitosDaBatalha;
class AprendizadosEmCampo;
class MedidaDoSemestre;
class MelhoriasEmCampo;
class DesenhoSobreOsAlunos;
class MedidorDaDupla;
class MomentosDaDupla;
class ExtraPointItem;
class Orientador;
class PausaDaBatalha;
class TelaDoResultado;
class FormaturaNasPilastras;
namespace Resultado { struct Resumo; }
namespace Mencoes { struct DaMateria; }
class DevolutivaDaBatalha;
class BossProjectile;
class PlayerProjectile;
class ZonasEmCampo;

/// A cena da luta. Ela orquestra o quadro e guarda o estado da prova; quem conta a nota, mostra a
/// faixa, os menus e os efeitos, e acha as colisoes, sao os colaboradores dela (FaixaDaNota,
/// PausaDaBatalha, TelaDoResultado, EfeitosDaBatalha, DesenhoSobreOsAlunos, Colisoes). O que as
/// colisoes acham, ela paga e cobra (Colisoes::Regras).
class Battle : public Scene, private Colisoes::Regras {

public:

    explicit Battle(Game* game, int selectedStage);
    ~Battle() override;
    void Load() override;
    void VerificarColisoes();
    /// Uma fase do chefe acabou e outra comecou. Chamado pelo callback que o Boss registra na
    /// maquina de estados.
    void AoMudarDeFase(float novaDuracao);

    [[nodiscard]] Boss* Chefe() const { return mChefe; }

    /// O orientador do TCC, quando ha um em campo.
    [[nodiscard]] Orientador* OrientadorEmCampo() const { return mOrientador; }

    /// Paga uma conquista da dupla: um ganho bruto, inteiro (nao passa por Nota::PorJogador - ver
    /// Nota::Conta::Subir). Vale tambem com o professor que so paga no que entrega: e a entrega dele.
    void Conquistar(const float bruto) { if (EmCombate()) mConta.Entregar(bruto); }

    /// O que os alunos fizeram por merecer com o professor que so paga no que entrega
    /// (Boss::SoPagaNoQueEntrega), em bruto: quanto ha, e tirar 'quanto' dali para uma entrega.
    [[nodiscard]] float GanhoGuardado() const { return mConta.Guardado(); }
    bool ResgatarGanho(const float quanto) { return EmCombate() && mConta.Resgatar(quanto); }

    /// A nota desce 'perda' sem ser um acerto sofrido: o teto e a fase limpa nao mudam (as regras
    /// invertidas do Lucas Ferreira, em que o acerto no professor cobra).
    void Cobrar(const float perda) { if (EmCombate()) mConta.Definir(Nota::Subtrair(mConta.Valor(), perda)); }

    /// A nota passa a ser 'nota', sem conta nenhuma: o quick load do Lucas Ferreira, e o modo deus
    /// dele no TCC.
    void DefinirNota(const float nota) { if (EmCombate()) mConta.Definir(nota); }

    /// Um golpe que nao e acerto sofrido - o primeiro do Lucas Ferreira, que nao ha como evitar: o
    /// aluno pisca e o campo acende como num acerto, e a nota vai a 'nota'. Nao conta para os acertos
    /// que custam a nota cheia, nao tira a fase limpa e nao entra na devolutiva.
    void GolpearSemContar(Player& aluno, float nota);

    /// A prova final vem ao fim da terceira fase, seja qual for a nota (Nota::AposTerceiraFase): a
    /// nota do Lucas Ferreira esteve em 100.
    void DesbloquearAFinal() { mFinalDesbloqueada = true; }
    [[nodiscard]] bool FinalDesbloqueada() const { return mFinalDesbloqueada; }

    /// A nota foi destruida (o Ponto Extra do aluno na barra do Lucas Ferreira): ela e zero, a luta
    /// acaba sem pagar a fase limpa, e 'frase' vai na tela do resultado, no lugar da devolutiva
    /// (Resultado::Resumo::fraseDoFim).
    void DestruirANota(std::string frase);

    /// Se a onda do Ponto Extra dissolveu 'p' no ultimo quadro (EfeitosDaBatalha::DissolvidoPelaOnda).
    [[nodiscard]] bool DissolvidoPelaOnda(const BossProjectile* p) const;

    /// Uma faisca que o chefe pede: o que a fase dele faz brilhar (a base que encaixa no aluno, na
    /// Sabrina).
    void Faiscar(const Vector2& onde, Hud::Faisca tipo);
    /// A musica da luta vai ja para o fim dela: a prova final do semestre acabou antes do relogio (FerreiraMotor.cpp).
    void AdiantarOFimDaMusica();

    /// A faixa da nota: o Lucas Ferreira arranca a barra dela e a usa de golpe (FaixaDaNota::Soltar).
    [[nodiscard]] FaixaDaNota* Faixa() const { return mFaixa.get(); }

    /// A camera do Lucas Ferreira andou 'd' desde que ele a ligou: o caderno do fundo anda com ela
    /// (MolduraDoCampo::DeslocarOFundo). Zero, o fundo de sempre.
    void DeslocarOFundo(Vector2 d);

    /// A transacao do Thiago (Poder.h): o ponto de volta da nota, e o fim - ROLLBACK se ela caiu
    /// (devolve true), COMMIT se nao.
    [[nodiscard]] Nota::Conta::Marca MarcarNota() const { return mConta.Marcar(); }
    bool DesfazerNota(const Nota::Conta::Marca& marca) { return mConta.Desfazer(marca); }

    /// O que tem de se resolver antes de a nota decidir a luta (a transacao aberta): 'fechar' e
    /// chamado uma vez, no fim da fase que decide - ou nunca, se quem deixou a pendencia a tirar
    /// antes (com nulo). Cada 'dono' tem uma: na dupla, os dois alunos podem ter a transacao aberta.
    void DeixarPendencia(std::function<void()> fechar, const void* dono = nullptr);
    void FecharPendencias();

    /// O try/catch do Luizinho (Poder.h): por 'segundos', o acerto que um aluno levaria nao tira
    /// nota - vira uma excecao capturada, e 'aoCapturar' fica sabendo de quem.
    void CapturarAcertos(float segundos, std::function<void(Player&)> aoCapturar);

    /// Um golpe do professor que nao e um projetil (o rastro da janela travada, a frota que invade -
    /// o lancamento do Lucas Ferreira): o acerto de sempre, se o aluno nao esta invencivel - a nota
    /// desce, conta, e ele pisca. Diz se acertou.
    bool AcertarOAluno(Player& aluno, const std::string& causa);

    /// As zonas da arena (ZonasEmCampo.h), que o agravante da prova do semestre mostra aqui; fora dele, e
    /// na materia que nao as tem, nulo. Quem olha: o piloto e os poderes que mudam o aluno de lugar.
    void DefinirZonas(const ZonasEmCampo* zonas) { mZonas = zonas; }
    [[nodiscard]] const ZonasEmCampo* Zonas() const { return mZonas; }

    /// Se a luta esta valendo: nem carregando os projeteis, nem na tela de fim.
    /// Quem age por conta propria (o orientador) so age enquanto isto vale.
    [[nodiscard]] bool EmCombate() const { return !mCarregando && !mAcabando; }

    /// Todos os corpos do chefe em campo, e nao so o original. Normalmente e um so.
    [[nodiscard]] const std::vector<Boss*>& Corpos() const { return mCorpos; }

    /// O modo desta batalha (Dificuldade.h).
    [[nodiscard]] Dificuldade::Nivel NivelDeDificuldade() const { return mNivel; }
    /// Se esta e a prova final do semestre (requisitos-semestre.md, D21): a INF 216 no nivel mais dificil, com a
    /// Fase Final. O chefe e as fases dele perguntam.
    [[nodiscard]] bool EhAProvaFinal() const { return mProvaFinal; }

    /// A semente desta luta (Variacao.h): de onde cada chefe tira o que muda de uma batalha para a
    /// outra dentro de cada fase.
    [[nodiscard]] std::uint32_t SementeDaBatalha() const { return mSemente; }
    /// O ajuste automatico de dificuldade desta prova (Ajuste.h): o degrau, e o que ele muda.
    [[nodiscard]] const Ajuste::Degrau& AjusteDaProva() const { return mAjuste; }

    /// Poe um segundo corpo em campo, com os ataques da fase nomeada. Chamada pelo chefe ao entrar
    /// numa fase que declara "clone" em fases.json.
    void DividirChefe(const std::string& faseDoClone);

    /// Tira de campo os corpos extras, deixando so o original.
    void JuntarCorpos();

    /// Os jogadores em campo, na ordem das posicoes do painel.
    [[nodiscard]] const std::vector<Player*>& Jogadores() const { return mJogadores; }

    /// Em quem um ataque mirado mira.
    [[nodiscard]] Player* Alvo() const;

    /// Em qual posicao esta a vez: a de quem mais incomodou o professor (Papeis.h) ou, se os dois
    /// incomodam parecido, a do revezamento. A vez dada (DarAVez) vale para o proximo disparo.
    [[nodiscard]] size_t IndiceDoAlvo() const { return mMira.Alvo(mJogadores.size()); }

    /// Em quem a mira esta presa (o marcador vermelho sobre o aluno); -1 quando os dois revezam.
    [[nodiscard]] int FocoDaMira() const { return mMira.Foco(mJogadores.size()); }

    /// O jogador de uma posicao, ou nullptr fora da lista. E como um projetil
    /// resolve o numero que guardou.
    [[nodiscard]] Player* JogadorEm(size_t posicao) const;

    /// Passa a vez para o proximo jogador. Chamado uma vez por disparo, em Boss::ExecuteAttack - o
    /// unico lugar por onde todo ataque de todo chefe passa.
    void RevezarAlvo();

    /// Da a vez a um jogador, antes de um disparo que e dele - mesmo que a mira esteja no outro.
    void DarAVez(size_t posicao);
    [[nodiscard]] ProjectileManager* GerenteDeProjeteis() const { return mProjeteis.get(); }

    /// A fonte do placar (Carlito), para quem escreve codigo no campo (EtiquetaDeCodigo). E da
    /// batalha, que vive mais que os atores dela.
    [[nodiscard]] Font* FonteDoPlacar() const { return mFonteDoPlacar.get(); }
    /// A fonte da pausa (e da nota): quem imita a pausa (o menu do Lucas Ferreira) usa a mesma.
    [[nodiscard]] Font* FonteDaNota() const { return mFonteDaNota.get(); }

    SDL_FRect GetPlayfieldBounds() const override;
    /// Um aluno gastou um Ponto Extra. Recebe quem gastou porque em dupla o efeito e no outro: a
    /// tela nao e limpa, o parceiro fica imune.
    void AoGastarPontoExtra(Player* quemGastou);

    /// Segundos desde que o painel do resultado apareceu (zero antes dele).
    [[nodiscard]] float TempoNoResultado() const;

    /// Na dupla, fora do TCC (la o Botao 3 e o poder do orientador), o aluno da um sinal ao
    /// parceiro: um anel na cor dele e um som curto (Comunicacao.h).
    void Sinalizar(const Player& quem);

    /// O outro aluno em campo, ou nullptr se este estiver sozinho.
    [[nodiscard]] Player* OutroJogador(const Player* quem) const;
    void SoltarPontoExtra(Vector2 position);
    /// O professor, em 'position', ouviu perguntas bastantes e solta uma estrela (Boss::OnCollision). No Modo
    /// Semestre nao: la quem conta e quem solta e cada aluno, e so com a classe Ponto Extra
    /// (AprendizadosEmCampo).
    void ProfessorSoltaPontoExtra(Vector2 position);
    /// As estrelas do Ponto Extra no campo. As que ja sairam dele nao estao ativas.
    [[nodiscard]] const std::vector<ExtraPointItem*>& EstrelasEmCampo() const { return mPontosExtras; }
    /// Uma onda como a do Ponto Extra, de 'centro' ate 'alcance' px dele (PontoExtra::RaioDaOnda). Com 'cor', a
    /// de outro poder, nessa cor (EfeitosDaBatalha::SoltarOnda).
    void SoltarOnda(Vector2 centro, float alcance, std::optional<SDL_Color> cor = std::nullopt);
    /// A nota sobe como com mais 'quantos' acertos de um aluno no professor.
    void PagarAcertos(int quantos) { mConta.PagarAcertos(quantos); }

    /// O jogo de plataforma do Lucas Ferreira (INF 216): a estrela do Ponto Extra cai para o lado
    /// 'lado' e para no chao, a 'margem' da borda (ExtraPointItem::DefinirChao) - as que ja estao no
    /// campo e as que nascerem. Sem lado, ela volta a cair para baixo.
    void DefinirChaoDosPontosExtras(std::optional<Plataforma::Lado> lado, float margem);
    /// A camera dele move o mundo 'passo' na tela: a estrela anda com o mundo.
    void MoverPontosExtras(Vector2 passo);
    /// O menu da camera dele pausa o campo: a estrela para junto, e volta com a velocidade que tinha.
    void CongelarPontosExtras(bool parada);

    /// Na dupla, o aluno 'quem' (0 ou 1) ajudou com 'tipo' em 'onde': enche o lado dele do medidor
    /// (Ajuda.h), com o "+" voando de 'onde' ate a barra; cheio, comeca o estudo em grupo.
    void Ajudou(std::size_t quem, Ajuda::Tipo tipo, Vector2 onde);
    /// Se o estudo em grupo esta valendo: cada Duvida respondida vale Ajuda::kFatorDoEstudo.
    [[nodiscard]] bool EstudandoEmGrupo() const { return mEstudoEmGrupo > 0.0f; }

    /// Se a Duvida que 'quem' lanca agora e da turma: na dupla, com o parceiro de perto (Juntos.h).
    [[nodiscard]] bool NaTurma(const Player* quem) const;

    /// Se esta luta tem o fio da explicacao (requisitos-coop-2 §2.4): dois alunos, com a mecanica
    /// ligada. So entao o que um ataque com "fio" em fases.json solta se desfaz nele.
    [[nodiscard]] bool FioNaDupla() const;
    /// O fio deste quadro, de um aluno ao outro (ja aparado, Juntos::Aparado), ou nenhum: para o
    /// chefe cujo alvo do fio nao e um projetil (as letras dos creditos do Lucas Ferreira).
    [[nodiscard]] std::optional<std::pair<Vector2, Vector2>> FioAgora() const;
    /// O fio acendeu em 'onde' o que nao e questao (a letra dos creditos): enche o medidor da dupla
    /// como um corte, metade para cada lado, sem contar como questao desfeita (Feitos().cortes).
    void AcendeuComOFio(Vector2 onde);
    /// O fio desfez em 'onde' uma questao de que o codigo do professor cuida, e nao Colisoes::Fio (o
    /// registrador do Ricardo, que o fio zera): conta como corte, e enche o medidor como um.
    void CortouComOFio(Vector2 onde);

    /// O cadeado duplo (MomentosDaDupla.h): so na dupla. Sorteado so nas materias em que cabe
    /// (Momentos::Cabem); nas outras, so o que o tutorial da dupla pede.
    [[nodiscard]] const MomentosDaDupla* MomentosEmCampo() const { return mMomentos.get(); }

    // ---- O tutorial da dupla (TutorialDaDupla.h, no professor generico) ----
    /// O que a dupla ja fez nesta luta: o tutorial passa as etapas olhando para isto.
    struct FeitosDaDupla {
        int presentes = 0;        ///< Pontos Extras dados ao parceiro
        int sincronias = 0;
        int explicacoes = 0;
        int cortes = 0;           ///< questoes desfeitas pelo fio
        int cadeadosAbertos = 0;
        int tocaAqui = 0;         ///< os dois Botoes 3 juntos (Comunicacao::Juntos)
    };
    [[nodiscard]] const FeitosDaDupla& Feitos() const { return mFeitos; }
    /// O branco em 'quem', agora, sem os erros (Branco::Estado::Forcar).
    void ProvocarBranco(std::size_t quem);
    /// O cadeado duplo, agora (nada se ele ja vale).
    void FecharOCadeadoAgora();
    /// O medidor cheio de uma vez: o estudo em grupo.
    void SoltarOEstudoEmGrupo();
    /// O cadeado em curso some, sem premio nem castigo.
    void CancelarOsMomentos();
    /// A barra do tempo recomeca com 'duracao' segundos: a parte da dupla do tutorial tem a dela.
    void RecomecarABarraDoTempo(float duracao);

    void EncerrarBatalha(bool aprovado);

    /// A nota da batalha em curso. Quem precisa dela e a maquina de estados do chefe, para decidir
    /// entre a repescagem e o fim.
    [[nodiscard]] float NotaAtual() const { return mConta.Valor(); }
    /// A nota mais a extra escondida depois do 100 (Nota::Conta::Extra).
    [[nodiscard]] float NotaComAExtra() const { return mConta.Valor() + mConta.Extra(); }
    /// A nota com que o aluno sairia se a fase acabasse agora: com o bonus da fase limpa, se ela esta.
    [[nodiscard]] float NotaComAFaseFechada() const;
    /// Quantas vezes a dupla foi acertada nesta batalha.
    [[nodiscard]] int AcertosSofridos() const { return mConta.AcertosSofridos(); }
    /// O indice da materia desta batalha (Materias::Lista).
    [[nodiscard]] int MateriaDaBatalha() const { return mMateria; }
    /// A fase tutorial (INF 191): acaba sem tela de resultado e sem ir para a ficha.
    [[nodiscard]] bool EhTutorial() const;

    /// A janela perdeu o foco: a luta pausa sozinha (Pausa::PausaAoPerderOFoco).
    void AoPerderOFoco() override;

    /// O menu da pausa esta aberto: no gabinete, a ociosidade vale (Game::AtualizarGabinete).
    [[nodiscard]] bool Pausada() const override;
    /// So com a luta valendo; carregando e na tela de fim, as opcoes abrem por cima, como nas outras telas.
    [[nodiscard]] bool CuidaDoSelect() const override { return EmCombate(); }
    /// A pausa ficou aberta sem ninguem: a tentativa conta como abandonada.
    void AoSairPorOciosidade() override;

protected:
    void OnUpdate(float deltaTime) override;
    void OnProcessInput(const Uint8 *keyState) override;

private:
    // ---- As colisoes (Colisoes.h): elas acham, a batalha paga e cobra ----
    std::unique_ptr<Colisoes> mColisoes;
    void AlunoAcertado(Player& aluno, const std::string& causa, float multiplicador, bool porUmTiro) override;
    void AlunoRaspou(Player& aluno, const BossProjectile& projetil, const Vector2& onde) override;
    /// Se o projetil ia no parceiro de quem o derrubou, e uma cobertura (Cobertura.h): paga inteira, com
    /// a faisca dela e o valeu. Devolve se foi.
    bool ProjetilDerrubado(const PlayerProjectile& tiro, const BossProjectile& projetil) override;
    void ProfessorAcertado(const PlayerProjectile& tiro, const CircleColliderComponent& corpo, bool ouviu) override;
    void PontoExtraPego(Player& aluno, bool coube, bool primeiroDoQuadro) override;
    void CortadoPeloFio(const BossProjectile& projetil) override;
    bool CadeadoAcertado(const PlayerProjectile& tiro, std::size_t metade) override;

    // ---- Funções Auxiliares de Lógica Interna ----
    // Os passos do Load, na ordem dele.
    /// Quem ouve a luta: o registro, o relatorio, a devolutiva e a contagem. Devolve a medida dos poderes, se a
    /// simulacao a pediu no semestre.
    MedidaDoSemestre* CriarOuvintes();
    void EscolherOAjuste();
    void EscolherASemente();
    /// O que so existe no semestre (P1): os aprendizados, o agravante e as melhorias.
    void LigarOSemestre(MedidaDoSemestre* medidaDoSemestre);
    void CriarHUD();
    void CriarJogadores();
    void CriarChefe();

    /// O orientador, se a materia pede um e alguem foi escolhido. Quem escolhe e a
    /// EscolhaDoOrientador, e o escolhido chega pelo Game (Game::Orientador).
    void CriarOrientador();



    // ---- O placar: o que o chefe anuncia na fase ("anuncio" em fases.json) ----
    /// O placar diz o anuncio da fase, ou o aviso do intercambio enquanto ele esta aceso.
    void AtualizarPlacar();

    // ---- O intercambio: os alunos trocam de lugar ("intercambio" em fases.json) ----
    void AtualizarIntercambio(float deltaTime);

    // ---- Membros de Estado da Batalha ----

    /// A nota, os acertos sofridos e as fases limpas: quem paga e cobra passa por aqui.
    Nota::Conta mConta;
    int mMateria{};

    /// Fecha a fase em curso (Nota::Conta::FecharFase) e, se ela foi limpa, avisa.
    void EncerrarFase();

    /// Quanto tempo o aviso de fase limpa ainda fica na tela.
    float mAvisoDeFaseLimpa{};

    Dificuldade::Nivel mNivel = Dificuldade::Nivel::Normal;
    bool mProvaFinal = false;   ///< decidido no Load: depois de a nota ir para o semestre, ele ja nao diz

    std::uint32_t mSemente = 0;
    Ajuste::Degrau mAjuste;

    // ---- Quem ouve a batalha (OuvinteDaBatalha) ----

    std::vector<std::unique_ptr<OuvinteDaBatalha>> mOuvintes;
    /// As zonas da arena, de um dos ouvintes (AgravanteEmCampo).
    const ZonasEmCampo* mZonas = nullptr;
    /// Os aprendizados do semestre de cada aluno (dos ouvintes), na ordem de mJogadores: so no semestre,
    /// e nulo para quem nao tem nenhum; vazio fora dele.
    std::vector<AprendizadosEmCampo*> mAprendizados;
    /// As melhorias das horas complementares que mexem na nota (dos ouvintes): so no semestre, e so com
    /// um aluno que tenha alguma; nulo fora disso.
    MelhoriasEmCampo* mMelhorias = nullptr;

    /// Anuncia a todos os ouvintes, na ordem em que entraram:
    /// Avisar([&](OuvinteDaBatalha& o) { o.AoLimparFase(*this); }).
    template <typename Aviso>
    void Avisar(Aviso&& aviso) {
        for (const auto& o : mOuvintes) aviso(*o);
    }

    // ---- O que se desenha na luta ----

    /// As faiscas, as ondas do Ponto Extra e as moedas (EfeitosDaBatalha.h).
    std::unique_ptr<EfeitosDaBatalha> mEfeitos;
    /// Por cima dos alunos: o feixe e o escudo do Ponto Extra, o sinal, o valeu, a mira presa e a
    /// hitbox (DesenhoSobreOsAlunos.h).
    std::unique_ptr<DesenhoSobreOsAlunos> mDesenhoSobreOsAlunos;

    /// Quando cada aluno deu o ultimo sinal (mRelogioDaLuta): a espera entre um e outro.
    std::array<float, 2> mUltimoSinal{Comunicacao::kNuncaSinalizou, Comunicacao::kNuncaSinalizou};

    // ---- A HUD do campo ----

    /// O fundo, os trilhos e o "prof" (MolduraDoCampo.h).
    std::unique_ptr<MolduraDoCampo> mMoldura;
    bool mFinalDesbloqueada = false;
    /// A capsula do tempo da fase e o reloginho, ao lado do professor (RelogioDaFase.h).
    std::unique_ptr<RelogioDaFase> mRelogio;
    /// O quadro com o anuncio da fase (PlacarDaFase.h).
    std::unique_ptr<PlacarDaFase> mPlacar;
    /// No semestre, a grade das provas e o caderno, no outro canto (GradeDoSemestre.h).
    std::unique_ptr<GradeDoSemestre> mGradeDoSemestre;

    /// As pendencias, na ordem em que foram deixadas, e de quem e cada uma.
    std::vector<std::pair<const void*, std::function<void()>>> mPendencias;

    /// O try do Luizinho: quanto falta dele, e quem fica sabendo de cada captura.
    float mCapturando = 0.0f;
    std::function<void(Player&)> mAoCapturar;

    /// O aluno para as contas da cobertura: onde ele esta, o colisor e se algo o atinge.
    [[nodiscard]] Cobertura::Aluno AlunoDaCobertura(const Player* aluno) const;

    /// Na dupla, o projetil destrutivel que vai num aluno brilha na cor dele (Cobertura::AlunoNoCaminho):
    /// quem esta embaixo sabe que derruba-lo e a cobertura. E a mesma conta de ProjetilDerrubado.
    void MarcarOCaminhoDosAlunos();

    /// A posicao (0 ou 1) do aluno 'ator', ou -1 se ele nao e um aluno.
    [[nodiscard]] int PosicaoDoAluno(const Actor* ator) const;

    /// Segundos de luta: sem carregamento, sem pausa e sem o resultado.
    float mRelogioDaLuta = 0.0f;
    /// Na dupla, quando cada aluno gastou o Ponto Extra pela ultima vez (mRelogioDaLuta): dois gastos
    /// dentro de JanelaDaSincronia sao a sincronia.
    std::array<float, 2> mUltimoPontoExtra{PontoExtra::kNuncaGastou, PontoExtra::kNuncaGastou};
    /// A janela da sincronia: a da resposta, com o convite; a combinada, sem (Experimento.h).
    [[nodiscard]] float JanelaDaSincronia() const;
    /// O anel do convite (requisitos-coop-2.md, D17) em quem pode responder ao Ponto Extra do outro.
    void MostrarOsConvites();

    // ---- O medidor da dupla e o estudo em grupo (Ajuda.h, requisitos-coop-2.md D18) ----
    Ajuda::Medidor mMedidorDaAjuda;
    std::unique_ptr<MedidorDaDupla> mMedidorDaDupla;
    /// O que falta do estudo em grupo, em segundos; zero fora dele.
    float mEstudoEmGrupo = 0.0f;
    /// 'quem' encheu 'pontos' do medidor, com o "+" saindo de 'onde' ('miuda': espacado, MedidorDaDupla::Voar).
    void EncherOMedidor(std::size_t quem, float pontos, Vector2 onde, bool miuda = false);
    /// O medidor encheu: a onda do meio dos dois, um Ponto Extra para cada, e as Duvidas em dobro.
    void ComecarOEstudoEmGrupo();
    /// Quanto vale cada Duvida respondida agora, pelo que a dupla conquistou: o estudo em grupo.
    [[nodiscard]] float FatorDaDupla() const;

    // ---- O branco e o explicar a materia (Branco.h, requisitos-coop-2.md D19 e D20) ----
    std::array<Branco::Estado, 2> mBrancos;
    /// 'aluno' errou uma questao: na dupla, pode dar branco.
    void ErrouNoBranco(Player& aluno);
    /// O baque de quem levou um tiro.
    void TocarODano();
    /// Um quadro do branco dos dois: quem esta perto de quem, quem sai sozinho, quem foi explicado, e o
    /// desenho de quem esta de branco.
    void AtualizarOsBrancos(float deltaTime);
    /// O aluno da posicao 'explicador' tirou o da posicao 'explicado' do branco: o aviso, o medidor
    /// ('fracao' dos pontos da explicacao - metade quando os dois se lembraram juntos) e o valeu.
    void ExplicouAMateria(std::size_t explicador, std::size_t explicado, float fracao);

    // ---- O fio da explicacao e a turma (Juntos.h, requisitos-coop-2.md D21) ----
    /// O fio deste quadro, para as colisoes, e o desenho do fio e da turma.
    void LigarOsDois();
    /// O centro do colisor do aluno, ou a posicao dele.
    [[nodiscard]] Vector2 CentroDoAluno(const Player* p) const;

    // ---- O cadeado duplo e o professor sem resposta (requisitos-coop-2.md, 2.6 e 2.7) ----
    std::unique_ptr<MomentosDaDupla> mMomentos;
    FeitosDaDupla mFeitos;
    /// Onde o professor fechou o cadeado: ele fica ali enquanto o cadeado vale, e as metades nao andam.
    Vector2 mAncoraDoCadeado;
    /// Antes das colisoes: o professor parado no cadeado fechado, e o cadeado deste quadro para elas.
    void PrepararOsMomentos();
    /// Depois das colisoes: o tempo, os fins, o comeco do momento da fase e o desenho.
    void AtualizarOsMomentos(float deltaTime);
    /// Se um momento pode comecar agora: a luta em curso, os dois em campo e de cabeca fresca, um
    /// professor so (sem o clone) e nada valendo.
    [[nodiscard]] bool PodeComecarUmMomento() const;
    void FecharOCadeado();
    void AcabarOCadeado(Cadeado::Fim fim);
    /// O centro e o raio do cadeado: em volta do corpo do professor.
    [[nodiscard]] std::pair<Vector2, float> CirculoDoCadeado() const;

    // ---- Ponteiros observadores do Boss e do Player, que vão estar dentro ----
    Boss* mChefe{};

    /// O original mais os clones vivos.
    std::vector<Boss*> mCorpos;

    /// Os jogadores, em vez de um.
    std::vector<Player*> mJogadores;

    /// O orientador do TCC, ou nulo. O ator e da cena, como todos.
    Orientador* mOrientador = nullptr;

    /// Em quem os ataques mirados vao: o incomodo, o revezamento e a vez dada (Papeis.h).
    Papeis::Mira mMira;
    /// As mecanicas que esta execucao desliga (Experimento.h), lidas ao criar a batalha.
    Experimento::Condicao mCondicao;

    // O gerente de projéteis: Um sistema especializado, possuído pela cena.
    std::unique_ptr<ProjectileManager> mProjeteis;

    // O HUD.
    std::unique_ptr<BattleHUD> mHUD;
    /// A fonte da faixa da nota, que e tambem a dos menus e da tela de carregamento.
    std::unique_ptr<Font> mFonteDaNota;
    /// A faixa da nota, na base da tela (FaixaDaNota.h).
    std::unique_ptr<FaixaDaNota> mFaixa;

    /// A Carlito tem a notacao inteira, inclusive os sobrescritos e o delta: a do placar, do "prof"
    /// e da tela de carregamento.
    std::unique_ptr<Font> mFonteDoPlacar;

    /// O relogio do Intercambio da fase atual. Sem Intercambio ele fica
    /// invalido, e um relogio invalido nunca avisa nem troca (Intercambio.h).
    Intercambio::Relogio mRelogioDoIntercambio;

    /// A fase de que o relogio e. Trocar de fase zera o relogio: o periodo
    /// conta do comeco de cada fase, e nao da batalha.
    std::string mFaseDoIntercambio;
    /// A fase que corre agora (a que EncerrarFase fecha): o FSM ja esta na nova quando avisa.
    std::string mFaseEmCurso;
    std::string mFraseDoFim;
    bool mNotaDestruida = false;

    /// O aviso que cresce ate a troca, e o efeito no quadro dela (EfeitoDaTroca.h). O que o placar diz
    /// enquanto o aviso esta aceso e do chefe: ver Boss::AvisoDoIntercambio.
    std::unique_ptr<EfeitoDaTroca> mEfeitoDaTroca;

    std::vector<ExtraPointItem*> mPontosExtras;
    /// O chao das estrelas no jogo de plataforma, e se o menu da camera as parou: valem tambem para
    /// as que nascerem depois (SoltarPontoExtra).
    std::optional<Plataforma::Lado> mChaoDosPontosExtras;
    float mMargemDosPontosExtras = 0.0f;
    bool mPontosExtrasParados = false;

    // ---- O fim da luta ----

    bool mAcabando = false;
    /// O painel do resultado, com o toca aqui (TelaDoResultado.h): criado no fim, quando se sabe o
    /// resumo.
    std::unique_ptr<TelaDoResultado> mResultado;
    /// A cena de quem passou no TCC (FormaturaNasPilastras.h): vem antes do resultado, que espera por ela em
    /// mResumo, e continua em volta dele.
    std::unique_ptr<FormaturaNasPilastras> mFormatura;
    std::unique_ptr<Resultado::Resumo> mResumo;

    /// A devolutiva (onde a nota caiu e por que) e a justica da dupla (o que cada aluno fez): um
    /// ouvinte da batalha, que esta guarda em mOuvintes (DevolutivaDaBatalha.h).
    DevolutivaDaBatalha* mDevolutiva = nullptr;
    /// O que os desafios perguntam da prova (Mencoes.h).
    class ContagemDaProva* mContagem = nullptr;

    /// Esta luta e a prova da semana (ProvaDaSemana.h): a materia dela, na semana dela - a semente e
    /// a mesma para todo mundo, e a nota entra no ranking da semana. Nunca na simulacao.
    bool mProvaDaSemana = false;
    ProvaDaSemana::Semana mSemanaDaProva;
    /// Poe a nota no ranking da semana e devolve o lugar de quem jogou ("2o de 5"); vazio para o
    /// visitante.
    std::string EntrarNoRankingDaSemana();

    // ---- O fim da batalha (EncerrarBatalha), em pedacos ----
    /// A matricula do aluno da posicao 'i'; o visitante e "Aluno 1" ou "Aluno 2".
    [[nodiscard]] std::string NomeDoAluno(size_t i) const;
    /// O resumo da tela de resultado: a nota, o recorde de antes, a devolutiva e a parte de cada um.
    [[nodiscard]] Resultado::Resumo ResumoDaLuta(bool aprovado) const;
    /// O fim de EncerrarBatalha: a tentativa avisada, o campo parado e a tela do resultado.
    void MostrarOResultado(bool aprovado, const Resultado::Resumo& resumo);
    void AbrirOPainelDoResultado();
    /// Esta luta e a da materia que forma (Personagens::Formatura), o TCC.
    [[nodiscard]] bool EhDaFormatura() const;
    /// Os desafios que esta prova cumpriu (Mencoes.h), na ficha de cada aluno.
    void RegistrarDesafios();
    /// O rival da turma (Rival.h), antes de a nota entrar: o recorde de antes contra o de agora.
    [[nodiscard]] std::string FraseDoRival(bool temFicha) const;
    /// As mencoes novas de quem jogou e o orientador novo no curriculo, depois de a nota entrar.
    [[nodiscard]] std::string FraseDasMencoesNovas(const std::vector<Mencoes::DaMateria>& antes,
                                                   const std::vector<Mencoes::DaMateria>& orientouAntes) const;
    /// Quem se formou agora ganha o capelo, e o resumo diz.
    void Formar(const std::vector<bool>& formadoAntes, Resultado::Resumo& resumo);
    /// O campo para: os atores, os projeteis do chefe, o que ele desenhou, e os alunos invenciveis.
    void CongelarOCampo();

    /// A musica, do fim do carregamento em diante (MusicaDaBatalha.h).
    std::unique_ptr<MusicaDaBatalha> mMusica;

    // ---- Tela de Carregamento (pré-aquecimento dos pools de projétil) ----
    bool mCarregando = false;
    std::vector<std::string> mTiposACarregar; // nomes ainda não pré-aquecidos
    int mTiposNoTotal = 0;   // quantos tipos existem no total (para a barra de progresso)

    // A tela de carregamento cobre a batalha inteira - um veu escuro com o nome da materia e uma
    // barra enchendo.
    std::unique_ptr<class TelaDeCarregamento> mTelaDeCarregamento;

    void ComecarCarregamento();
    void AvancarCarregamento(float deltaTime); // processa 1 tipo de projétil por chamada
    void TerminarCarregamento();

    // ---- A pausa, so no computador (PausaDaBatalha.h) ----

    std::unique_ptr<PausaDaBatalha> mPausa;
    /// Abre o menu, congela os atores e para o aluno e a musica.
    void AbrirPausa();
    /// A contagem acabou: os atores e a musica voltam.
    void Retomar();

    /// Sai da batalha no meio, para 'destino', sem registrar a nota.
    void SairDaBatalha(SceneType destino);
    /// O que sair da luta antes do fim faz, menos a troca de cena.
    void Abandonar();

    /// O ESC e borda, e nao estado: segurado, ele abriria e fecharia a pausa a cada quadro.
    Borda mBordaEsc{true};
    /// O SELECT, que pausa direto nas opcoes.
    Borda mBordaSelect{true};
};

#endif // DPIBULLETHELLRE_BATTLE_H.
