//
// Created by nslop on 25/09/2024.
//

#pragma once

#include <functional>
#include <SDL_pixels.h>
#include <SDL_rect.h>

#include "../Actor.h"
#include <string>
#include <vector>
#include <map>
#include <memory>
#include <optional>
#include <utility>

#include "../ProjectileFactory.h"
#include "../../Attacks/IAttackStrategy.h"
#include "../../Attacks/AttackParameters/AttackParams.h"
#include "Bosses/BossesProjectiles/BossProjectile.h"
#include "../../Regras/Dificuldade.h"
#include "../../Regras/Variacao.h"
#include "../../Regras/Balanco.h"
#include "../../Regras/PoseDoProfessor.h"

class Battle;
class IMovementStrategy;
class FSMComponent;
class ProjectileManager;
class Player;
class ProjectileFactory;
class Projectile;
class DrawLinhasComponent;
class ExtrasDaPausa;

using ProjectileConfigurator = std::function<void(Projectile* projectile, int index)>;

class Boss : public Actor {
public:

    explicit Boss(Scene* scene);
    ~Boss() override;

    // ---- Ciclo de Vida ----
    void Start();
    void OnUpdate(float deltaTime) override;
    void OnCollision(Actor *other) override;

    struct AttackDefinition {
        std::unique_ptr<IAttackStrategy> strategy; // A lógica (Circle, Wave, etc)
        std::unique_ptr<AttackParams> params;                       // Parâmetros (Speed, Angle, NumProj)
        ProjectileConfigurator configurator;       // Lambda para customização (behaviors, animação)
        float cooldownTotal;                       // Tempo entre disparos desse ataque
        float currentTimer;                        // Timer atual desse ataque específico

        /// O trecho da fase em que este ataque dispara, em segundos desde o comeco dela. O padrao e
        /// a fase inteira.
        float janelaDe = 0.0f;
        float janelaAte = 1.0e9f;

        /// O gatilho que o dispara, de fases.json. Vazio = o relogio: o ataque dispara a cada
        /// cooldown.
        std::string gatilho;

        /// O quanto cada disparo muda ("variar" em fases.json); sem ele, todo disparo e igual.
        std::optional<Variacao::DoDisparo> variar;
        /// A posicao do ataque na fase: o rotulo da sequencia dele (SortearDisparo).
        size_t indice = 0;
        /// A sequencia deste ataque nesta luta, criada no primeiro disparo - quando a semente da
        /// batalha ja existe.
        mutable std::optional<Variacao::Sorteio> sorteio;
        /// O que multiplica o cooldown ate o proximo disparo, do ultimo sorteio.
        mutable float espera = 1.0f;
        /// Se o disparo faz barulho ("som" em fases.json): o fluxo continuo (a chuva, os pedacos que
        /// caem) e o enfeite ficam calados, para nao cobrir a musica.
        bool som = true;
        /// Na dupla, um em cada quantos projeteis deste ataque o fio desfaz ("fio" em fases.json);
        /// 0 = nenhum. A conta e a dos projeteis que o ataque ja soltou nesta luta, sem o Random.
        int fio = 0;
        mutable int soltosNaDupla = 0;
    };

    // Quando sai o primeiro disparo de cada ataque (kPrimeiroDisparoDaFase e
    // kPrimeiroDisparoDaJanela) mora em FasesDeAtaque.h, e nao aqui.

    void AddAttackPattern(const std::string& stateName,
                          std::unique_ptr<IAttackStrategy> strategy,
                          std::unique_ptr<AttackParams> params,
                          float cooldown,
                          ProjectileConfigurator config = nullptr,
                          float janelaDe = 0.0f,
                          float janelaAte = 1.0e9f,
                          std::string gatilho = "",
                          std::optional<Variacao::DoDisparo> variar = std::nullopt,
                          bool som = true,
                          int fio = 0);

    void SetInitialState(const std::string& stateName);

    [[nodiscard]] ProjectileFactory* GetProjectileFactory(const std::string& factoryName) const;

    void AddProjectileFactory(const std::string& projectileName, std::unique_ptr<ProjectileFactory> factory);

    /// Retorna os nomes de todas as ProjectileFactory registradas por este Boss (ex: {"Baloes",
    /// "Arduino", ...}).
    [[nodiscard]] std::vector<std::string> GetProjectileFactoryNames() const;

    [[nodiscard]] Vector2 GetDirectionToPlayer() const;

    /// Direcao ate onde o jogador estara daqui a leadTime segundos, extrapolando pela velocidade
    /// atual dele.
    [[nodiscard]] Vector2 GetPredictedPlayerDirection(float leadTime) const;

    /// Distancia em pixels ate o jogador. Devolve 0 se nao houver jogador.
    [[nodiscard]] float GetDistanceToPlayer() const;

    void RegisterMovementStrategy(const std::string& stateName, std::unique_ptr<IMovementStrategy> strategy);

    // ---- A fase que se divide em dois corpos ----

    /// Anota que, ao entrar nesta fase, o chefe se divide. So uma anotacao: quem cria o segundo
    /// corpo e a batalha, no momento em que a fase comeca.
    void RegistrarClone(const std::string& fase, const std::string& ataquesDoClone);

    /// De qual fase o clone desta fase tira os ataques. Vazio = sem clone.
    [[nodiscard]] std::string CloneDaFase(const std::string& fase) const;

    // ---- O projetil derrubado ----

    /// Um tiro do aluno derrubou um projetil derrubavel deste chefe.
    virtual void OnProjetilDerrubado() {}

    /// Um tiro do aluno acertou um projetil derrubavel deste chefe e nao o derrubou: a resistencia
    /// dele (DescricaoDeProjetil::resistencia) comeu o tiro.
    virtual void OnProjetilBarrado() {}

    /// O mesmo aviso de OnProjetilDerrubado, dizendo qual projetil caiu. Chamado logo depois de
    /// OnProjetilDerrubado; o padrao nao faz nada.
    virtual void OnDerrubou(BossProjectile* /*qual*/) {}
    /// A duvida de um aluno acertou o professor e ele ouviu (Battle::ProfessorAcertado): a
    /// caixa-preta do Daniel conta as perguntas.
    virtual void AoSerPerguntado() {}

    /// A folha do Ponto Extra que cai deste professor, sem extensao (Caminhos::Asset), com a animacao da
    /// estrela: nove quadros de 16 px. Nula, a estrela de sempre; a do Mauro e uma bala de caramelo.
    [[nodiscard]] virtual const char* FolhaDoPontoExtra() const { return nullptr; }
    /// Um aluno, em 'onde', pegou um Ponto Extra que coube no bolso (Battle::PontoExtraPego).
    virtual void AoPegaremOPontoExtra(Vector2 /*onde*/) {}

    // ---- A pose (PoseDoProfessor.h) ----

    /// O desenho e uma folha animada (IBossFactory): a pose passa a seguir o que o professor faz.
    /// Sem isso, ele fica no quadro unico de sempre.
    void LigarPoses(const int quadrosDoAtaque) {
        mComPoses = true;
        mPose = PoseDoProfessor::Estado(quadrosDoAtaque);
    }
    /// Uma pergunta chegou neste corpo e ele ouviu: a pose de quem recebe a pergunta. Nao e
    /// virtual, e nao passa pelo AoSerPerguntado de cada professor - e so o desenho.
    void FoiPerguntado() { mPose.FoiPerguntado(); }
    /// O professor que tem uma animacao para o que esta fazendo agora (o Ferreira, uma por comando,
    /// PoseDoFerreira.h): o nome dela na folha e o ritmo. Vazio, valem as poses de sempre. Ela vale
    /// por cima do parado, do andando e do atacando - o gesto do comando ja e o ataque -, mas nao da
    /// pergunta ouvida.
    [[nodiscard]] virtual std::string AnimacaoPropria() const { return {}; }
    [[nodiscard]] virtual float RitmoProprio() const { return 8.0f; }

    /// Quantos px o relogio da fase (RelogioDaFase) fica mais para fora: o corpo que e maior que o desenho.
    [[nodiscard]] virtual float FolgaDoRelogio() const { return 0.0f; }

    // ---- O escudo ----

    /// O padrao e sim.
    [[nodiscard]] virtual bool AceitaDano() const { return true; }
    /// Se encostar no corpo dele machuca agora. O padrao e sim.
    [[nodiscard]] virtual bool Esbarra() const { return true; }
    /// Quanto do ganho de sempre (Nota::kGanhoPorAcerto) cada acerto nele paga. As fases do Lucas
    /// Ferreira duram o dobro: o acerto vale pouco mais que a metade, e a nota anda no ritmo das outras.
    [[nodiscard]] virtual float FatorDoGanho() const { return 1.0f; }

    /// Este professor so da nota no que ele mesmo entrega (as balas de caramelo do Mauro): nada mais sobe a
    /// nota - nem o acerto nele, nem o raspao, nem a fase limpa. O que pagariam fica guardado
    /// (Battle::GanhoGuardado), e e ele quem o troca por entregas. O que
    /// sobra guardado quando a luta acaba se perde, com o bonus da ultima fase.
    [[nodiscard]] virtual bool SoPagaNoQueEntrega() const { return false; }

    // ---- As fases ----

    /// A fase em cujo fim a nota decide (Nota::AposTerceiraFase): a terceira, para quase todos; o
    /// Lucas Ferreira tem sete, e as fases extras (FasesExtras.h) entram antes da decisao.
    [[nodiscard]] virtual const char* UltimaFaseRegular() const;
    /// A nota sem a qual a luta acaba, reprovada, no fim da fase 'fase'. Zero, o padrao: a luta segue.
    [[nodiscard]] virtual float NotaMinimaNoFimDe(const std::string& /*fase*/) const { return 0.0f; }
    /// Quanto do bonus de fase limpa (Nota::kBonusDeFaseLimpa) a fase 'fase' paga. Quem tem mais
    /// fases paga menos em cada uma, para o bonus da luta inteira ser o mesmo.
    [[nodiscard]] virtual float FatorDaFaseLimpa(const std::string& fase) const;
    /// Quantas fases extras este chefe joga depois da terceira (ConfigurarFasesDeArquivo).
    void DefinirFasesExtras(const int quantas) { mFasesExtras = quantas; }

    /// Alguem de fora quebrou o escudo - a bala de prata da Maria Lucia, como orientadora. Devolve
    /// se havia escudo para quebrar.
    virtual bool QuebrarEscudo() { return false; }

    /// O hlt (o poder do Ricardo, como orientador): o chefe para por 'segundos' - nem anda, nem a
    /// fase corre, nem ataca.
    void Congelar(float segundos);
    [[nodiscard]] bool Congelado() const { return mCongelado > 0.0f; }

    /// O padrao nao tem.
    [[nodiscard]] virtual std::vector<Vector2> AlvosDestrutiveis() const { return {}; }

    // ---- O placar ----

    /// Anota o que o placar mostra enquanto esta fase dura ("anuncio" em fases.json). Como o clone,
    /// e so uma anotacao: quem desenha e a batalha.
    void RegistrarAnuncio(const std::string& fase, const std::string& texto);

    /// O anuncio desta fase. Vazio = a fase nao anuncia nada.
    [[nodiscard]] std::string AnuncioDaFase(const std::string& fase) const;

    /// Com 't' negativo, o da fase.
    [[nodiscard]] std::string AnuncioDaFaseEm(const std::string& fase, float t) const;

    /// O titulo da fase, como o arquivo o escreveu ("anuncio" em fases.json): e so ele que o quadro da
    /// batalha mostra. O que o professor reescreve durante a luta (RegistrarAnuncio, TrocarAnuncio) nao
    /// vai para o quadro - mudava rapido demais para alguem ler desviando.
    void RegistrarTitulo(const std::string& fase, const std::string& texto);
    /// O que o quadro mostra agora: o texto da etapa em curso, se ela dura ao menos kEtapaLegivel
    /// segundos (uma parte da fase, como "Programacao dinamica"); senao, o titulo da fase. Sem titulo
    /// registrado, o anuncio do arquivo de antes de qualquer troca.
    [[nodiscard]] std::string TituloDaFase(const std::string& fase) const;
    static constexpr float kEtapaLegivel = 6.0f;

    /// Anota as etapas da fase: onde cada uma acaba, em segundos desde o comeco da fase, e o que o
    /// placar diz durante ela.
    void RegistrarEtapas(const std::string& fase, std::vector<std::pair<float, std::string>> fimETexto);

    /// As etapas registradas da fase (onde cada uma acaba e o texto dela), ou vazia.
    [[nodiscard]] std::vector<std::pair<float, std::string>> EtapasDa(const std::string& fase) const;

    // ---- A arena do semestre ----

    /// Anota em que trechos [de, ate) da fase, em segundos desde o comeco dela, as zonas da arena descansam
    /// (DescansosDasZonas).
    void RegistrarDescansos(const std::string& fase, std::vector<std::pair<float, float>> trechos);
    /// Se elas descansam agora.
    [[nodiscard]] bool ZonasDescansam() const;

    // ---- O intercambio ----

    /// Anota que nesta fase os alunos trocam de lugar a cada 'aCada' segundos, com aviso 'aviso'
    /// segundos antes.
    void RegistrarIntercambio(const std::string& fase, float aCada, float aviso);

    /// O periodo e o aviso do intercambio desta fase, se ela tiver um.
    [[nodiscard]] std::optional<std::pair<float, float>>
    IntercambioDaFase(const std::string& fase) const;

    /// O que o placar diz durante o aviso do intercambio, quando o chefe nao
    /// diz outra coisa.
    static inline const std::string kAvisoDoIntercambio = "Programa de Intercâmbio";

    /// O que o placar diz durante o aviso do intercambio. O padrao e o nome do programa; o Vladimir
    /// avisa tambem o que a troca faz com as letras.
    [[nodiscard]] virtual std::string AvisoDoIntercambio() const { return kAvisoDoIntercambio; }

    /// Os alunos acabaram de trocar de lugar.
    virtual void OnIntercambio() {}

    /// A batalha acabou: a tela da nota vai entrar. Quem chama e Battle::EncerrarBatalha, depois de
    /// limpar os projeteis.
    virtual void AoTerminarABatalha() {}

    /// As linhas que ele poe na pausa de verdade, depois das de sempre (ExtrasDaPausa.h). O padrao e
    /// nenhuma; o Lucas Ferreira poe o que ele mexeu pelo menu dele.
    [[nodiscard]] virtual ExtrasDaPausa* Extras() { return nullptr; }

    /// Para onde o professor quer ir, quando e ele quem diz - o movimento "Conduzido" de fases.json
    /// o leva ate la. Sem alvo, o Conduzido o deixa parado.
    [[nodiscard]] const std::optional<Vector2>& AlvoDoMovimento() const { return mAlvo; }

    /// A fase em que o chefe esta agindo - a mesma que escolhe o movimento e os ataques do quadro.
    /// Vazio antes do primeiro OnUpdate.
    [[nodiscard]] const std::string& FaseAtual() const { return mLastStateName; }

    /// O modo da batalha em que o chefe luta (Battle::NivelDeDificuldade). Normal fora de uma
    /// Battle - nos testes, por exemplo.
    [[nodiscard]] Dificuldade::Nivel NivelDeDificuldade() const;

    /// O valor do modo da batalha: `normal` no Normal, `dificil` no Dificil.
    template <typename T>
    [[nodiscard]] T NoNivel(const T normal, const T dificil) const {
        return Dificuldade::Escolher(NivelDeDificuldade(), normal, dificil);
    }

    /// A sequencia da fase `fase` nesta batalha (Variacao::SorteioDa).
    [[nodiscard]] Variacao::Sorteio SorteioDaFase(const std::string& fase) const;

    /// Este corpo e o segundo, e nao o original?
    [[nodiscard]] bool EhClone() const { return mEhClone; }
    void MarcarComoClone() { mEhClone = true; }

protected:
    // ---- O que todo chefe usa da batalha (Subclass Sandbox) ----

    /// O som do disparo, e os bracos que se levantam com ele. O chefe que cala um fluxo ("som": false)
    /// marca com ele o comeco do fluxo - a faixa que comeca a chover, a coluna que comeca a cair. Passa
    /// sempre pelo limite do disparo (LimiteDeSom::kDisparo).
    void SomDoDisparo();
    static constexpr int kVolumeDoDisparo = 32;

    /// A batalha em que este chefe luta.
    [[nodiscard]] Battle* Batalha() const { return mBatalha; }

    /// O campo de jogo, onde os alunos andam.
    [[nodiscard]] SDL_FRect Campo() const;

    /// O aluno que o chefe mira agora (Battle::Alvo).
    [[nodiscard]] Player* Aluno() const;

    /// Onde esta o aluno mirado; sem aluno, o meio do pe do campo.
    [[nodiscard]] Vector2 PosicaoDoAluno() const;

    /// Os alunos da luta, sem os vazios. Fora de uma batalha, nenhum.
    [[nodiscard]] std::vector<Player*> Jogadores() const;

    /// O rumo de 'de' a 'para', em graus.
    [[nodiscard]] static float AnguloAte(Vector2 de, Vector2 para);
    /// O rumo de 'de' ao aluno mirado (PosicaoDoAluno), em graus.
    [[nodiscard]] float AnguloAteOAluno(Vector2 de) const;

    /// Se 'p' esta no campo, com 'folga' (px) para fora dele.
    [[nodiscard]] bool DentroDoCampo(Vector2 p, float folga = 0.0f) const;

    /// Aponta 'd' de 'de' para o aluno, normalizado; sem aluno, deixa 'd' como esta.
    void ApontarParaOAluno(const Vector2& de, Vector2& d) const;

    /// Para onde o movimento "Conduzido" leva o professor (AlvoDoMovimento).
    std::optional<Vector2> mAlvo;
    /// Poe o alvo a varrer o alto do campo: 'periodo' segundos de um lado ao outro e de volta.
    void VarrerOAlto(float t, float amplitude, float periodo);

    /// Troca o texto do placar da fase, se ele e outro, sem guardar o do arquivo.
    void PlacarDaFase(const std::string& fase, const std::string& texto);
    /// Troca o texto do placar de uma fase, guardando o do arquivo para RestaurarAnuncio.
    void TrocarAnuncio(const std::string& fase, const std::string& texto);

    /// Volta o placar da fase ao texto do arquivo.
    void RestaurarAnuncio(const std::string& fase);

    /// Por fase, o anuncio escrito em fases.json, antes de qualquer troca.
    std::map<std::string, std::string> mAnunciosDoArquivo;

    /// Gancho para o que depende do disparo anterior - o unico pedaco do balanceamento que nao cabe
    /// em fases.json, porque um arquivo nao tem memoria.
    virtual void CustomizeAttackParams(AttackParams& params, const std::string& stateName);

    /// Gancho chamado logo depois de a strategy criar os projeteis e antes de eles serem entregues
    /// ao ProjectileManager.
    virtual void OnProjectilesCreated(std::vector<std::unique_ptr<Projectile>>& projectiles,
                                      const std::string& stateName);

    /// De onde uma PontosAttack atira: os pontos do posto nomeado.
    [[nodiscard]] virtual std::vector<Vector2> PontosDoPosto(const std::string& posto) const;

    /// Quem puxa e o chefe concreto, quando acontece o que o gatilho nomeia - na Maria Lucia, o
    /// aluno mudar de estado (Observer.h).
    void Disparar(const std::string& gatilho, int alvo = -1, float rapidez = 1.0f);

    // ---- O disparo dirigido ----

    /// Puxa 'gatilho' com o ataque nascendo em 'onde', e devolve os projeteis que nasceram. 'quantos',
    /// 'centro' e 'abertura' (graus) e 'velocidade' trocam o que fases.json diz, quando dados; 'alvo' e
    /// 'rapidez' vao para Disparar. E o caminho de quem decide no codigo onde cada tiro nasce.
    std::vector<BossProjectile*> DispararEm(const char* gatilho, Vector2 onde, int quantos = 0,
                                            std::optional<float> centro = std::nullopt,
                                            std::optional<float> abertura = std::nullopt,
                                            std::optional<float> velocidade = std::nullopt, int alvo = -1,
                                            float rapidez = 1.0f);
    /// Puxa 'gatilho' e fica com um projetil so, parado em 'onde'; nulo se nenhum nasceu. Com 'velocidade', o
    /// disparo sai no rumo e na rapidez dela; sem ela, na rapidez 'semRumo' - vazia, a de fases.json.
    BossProjectile* SoltarUm(const char* gatilho, Vector2 onde, std::optional<Vector2> velocidade,
                             std::optional<float> semRumo = std::nullopt);
    /// Se um disparo dirigido esta em curso: o chefe que acrescenta algo a ele, no CustomizeAttackParams.
    [[nodiscard]] bool EmDisparoDirigido() const { return mDirigido.has_value(); }

    // ---- Os projeteis que o chefe segura (pelo ponteiro cru, enquanto vivem) ----

    /// Se 'p' ainda esta no campo: o pool reaproveita o morto, e o ponteiro passa a ser de outro.
    [[nodiscard]] static bool Vivo(const BossProjectile* p);
    /// Mata 'p' se ainda vive, e esquece o ponteiro.
    static void Matar(BossProjectile*& p);
    static void MatarTodos(std::vector<BossProjectile*>& ps);
    /// Troca a animacao (a cara) de 'p', se ela e outra.
    static void Cara(BossProjectile* p, const std::string& cara);
    static void Andar(BossProjectile* p, Vector2 velocidade);
    static void Parar(BossProjectile* p);
    /// Poe 'p' em 'onde'. Quem o leva e o chefe: a 'velocidade' so serve ao raspao e ao desenho.
    static void Mover(BossProjectile* p, Vector2 onde, Vector2 velocidade);
    /// Os 'ps' de um disparo de 'centro' e 'abertura' (graus) ja andando, no leque do WaveAttack: ele so poe a
    /// velocidade no primeiro quadro do tiro, e quem le o tiro no quadro em que ele nasce precisa dela ja.
    static void AndarEmLeque(const std::vector<BossProjectile*>& ps, float centro, float abertura, float velocidade);
    /// Os projeteis do chefe que estao no posto 'posto', na ordem em que nasceram.
    [[nodiscard]] std::vector<BossProjectile*> NoPosto(const std::string& posto) const;

    // ---- O desenho de linhas no campo ----

    /// As linhas do quadro: o chefe que desenha a cria na primeira vez e a limpa a cada quadro.
    DrawLinhasComponent* mLinhas = nullptr;
    /// Cria as linhas, na ordem de desenho 'ordem', se ainda nao existem.
    void CriarLinhas(int ordem);
    /// O comeco do quadro de quem desenha: cria as linhas, se for a primeira vez, e as limpa.
    void ComecarLinhas(int ordem);
    void Linha(Vector2 de, Vector2 ate, SDL_Color cor);
    void Tracejada(Vector2 de, Vector2 ate, SDL_Color cor, float traco = 8.0f);
    void Circulo(Vector2 centro, float raio, SDL_Color cor, int lados = 16);
    /// O disco cheio: uma linha horizontal por pixel.
    void Disco(Vector2 centro, float raio, SDL_Color cor);
    /// O contorno, pelos cantos opostos - ou pelo centro e o tamanho.
    void Retangulo(Vector2 de, Vector2 ate, SDL_Color cor);
    void Retangulo(Vector2 centro, float largura, float altura, SDL_Color cor);

private:
    /// O disparo dirigido em curso: CustomizeAttackParams o aplica, OnProjectilesCreated guarda o que
    /// nasceu.
    struct Dirigido {
        Vector2 onde;
        int quantos = 0;
        std::optional<float> centro;
        std::optional<float> abertura;
        std::optional<float> velocidade;
    };
    std::optional<Dirigido> mDirigido;
    std::vector<BossProjectile*> mCriadosNoDirigido;

    Battle* mBatalha = nullptr;

    // Função interna para executar um ataque específico.
    void ExecuteAttack(const AttackDefinition& attackDef, const std::string& stateName, float rapidez = 1.0f);

    /// O disparo da vez de um ataque com "variar", da sequencia dele: a semente da batalha, a fase, a
    /// posicao do ataque e o corpo (o clone tem a sua).
    Variacao::Disparo SortearDisparo(const AttackDefinition& def, const std::string& stateName) const;

    void CalculateNextDropThreshold();
    int mHitCounter = 0;
    int mNextDropThreshold = 0;

    std::string mInitialState;
    int mFasesExtras = 0;

    /// Por fase, de qual fase o clone dela tira os ataques.
    std::map<std::string, std::string> mClonePorFase;

    /// Por fase, o texto do placar.
    std::map<std::string, std::string> mAnuncioPorFase;
    std::map<std::string, std::string> mTituloPorFase;
    std::map<std::string, std::vector<std::string>> mTitulosDasEtapas;

    /// Por fase, as etapas: onde cada uma acaba e o texto dela.
    std::map<std::string, std::vector<std::pair<float, std::string>>> mEtapasPorFase;

    /// Por fase, onde as zonas da arena descansam.
    std::map<std::string, std::vector<std::pair<float, float>>> mDescansosPorFase;

    /// Por fase, o periodo e o aviso do intercambio.
    std::map<std::string, std::pair<float, float>> mIntercambioPorFase;

    bool mEhClone = false;
    /// A pose: o que ela decide e onde o desenho estava no quadro anterior, para medir o passo.
    PoseDoProfessor::Estado mPose;
    bool mComPoses = false;
    Balanco mBalanco{Balanco::kDoProfessor};
    bool mAtacava = false;
    std::optional<Vector2> mOndeEstava;
    void AtualizarPose(float deltaTime);
    float mCongelado = 0.0f;   ///< Os segundos de hlt que faltam.

    // Mapeia: Nome do projétil -> Fábrica dele (Populado na Fábrica)
    std::unordered_map<std::string, std::unique_ptr<ProjectileFactory>> mProjectileFactories;

    // Mapeia: Nome do Estado -> Lista de Definições de Ataque.
    std::map<std::string, std::vector<AttackDefinition>> mAttacksMap;

    std::map<std::string, std::unique_ptr<IMovementStrategy>> mMovementStrategies;
    IMovementStrategy* mCurrentMovementStrategy = nullptr;
    std::string mLastStateName {}; // Para detectar mudança de estado

};