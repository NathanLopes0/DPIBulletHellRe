//
// Os aprendizados do semestre valendo na luta: o que os poderes do aluno dividem, e o molde de cada um.
//

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <limits>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

#include <SDL_pixels.h>

#include "../../../Curso/Aprendizados/Andares.h"
#include "../../../Curso/Aprendizados/DesenhosPresos.h"
#include "../../../Curso/Aprendizados/Caderno.h"
#include "../../../Curso/Aprendizados/Conexoes.h"
#include "../../../Curso/Aprendizados/Estrelas.h"
#include "../../../Curso/Aprendizados/Raspoes.h"
#include "../../../Curso/Aprendizados/Ritmo.h"
#include "../../../Interface/Hud.h"
#include "../../../Motor/Math.h"

class Battle;
class Boss;
class BossProjectile;
class DrawLinhasComponent;
class DrawTextComponent;
class Player;
class PlayerProjectile;

/// Cada aprendizado do caderno, valendo na luta (requisitos-semestre.md, S3 e secao 5): um Poder por
/// aprendizado, todos com o mesmo Campo. O AprendizadosEmCampo os cria e chama a cada quadro.
namespace PoderesDoAluno {

    class Poder;

    /// O que os poderes do aluno dividem na luta: a batalha, o aluno, a camada de linhas dos efeitos
    /// (por baixo das Duvidas e dos tiros do professor - nada esconde o perigo, V4) e o relogio da
    /// luta valendo, o dos ritmos (Aprendizados::Ritmo).
    class Campo {
    public:
        Campo(Battle& batalha, Player& aluno, int ordem);

        Battle& batalha;
        Player& aluno;

        [[nodiscard]] DrawLinhasComponent& Linhas() const { return *mLinhas; }
        /// A ordem de desenho das linhas: as figuras dos poderes vao logo acima dela.
        [[nodiscard]] int Ordem() const { return mOrdem; }
        /// Os segundos de luta valendo: so andam fora da pausa, do carregamento e do fim.
        [[nodiscard]] float Relogio() const { return mRelogio; }
        void Andar(float deltaTime) { mRelogio += deltaTime; }

        /// A parte do campo que se ve: dentro da moldura, que fica por cima dos efeitos (MolduraDoCampo).
        /// O que um poder desenha na borda vai aqui, e nao no fim do campo (Battle::GetPlayfieldBounds).
        [[nodiscard]] Hud::Caixa DentroDaMoldura() const;

        /// O centro do aluno: o do colisor.
        [[nodiscard]] Vector2 Centro() const;
        /// A cor dos efeitos: a do aluno (V2). Na dupla, cada um tem a dele.
        [[nodiscard]] SDL_Color Cor(Uint8 alfa = 255) const;
        /// Se ha dois alunos na luta: os poderes do outro tambem mexem nos tiros e no professor (S11).
        [[nodiscard]] bool EmDupla() const;
        /// Um texto do poder, escondido ate ele o usar. O 'doCarimbo' fica onde o campo manda (LugarDoCarimbo), e nao
        /// num lugar do poder: a conferencia dos desenhos nao o ve.
        [[nodiscard]] DrawTextComponent* Texto(int tamanho, int largura, bool doCarimbo = false);
        /// Os tiros soltos do professor - ativos, fora de posto, que nao sao enfeite nem abrigo -, e
        /// sem os falsos da alucinacao.
        /// O pedaco do cenario (BossProjectile::Cenario) tambem fica de fora (Aprendizados::Alvos).
        [[nodiscard]] std::vector<BossProjectile*> TirosSoltos() const;
        /// Dos soltos, os que se veem no campo e acertariam o aluno, a ate 'alcance' px dele: os 'quantos' mais
        /// perto, do mais perto ao mais longe.
        [[nodiscard]] std::vector<BossProjectile*> TirosEmVolta(float alcance, int quantos = kTodos) const;
        static constexpr int kTodos = std::numeric_limits<int>::max();
        /// Os tiros soltos e os pedacos do cenario: para quem so foge deles, e nao os apaga nem move.
        [[nodiscard]] std::vector<const BossProjectile*> Perigos() const;
        /// Se 'onde' esta numa zona da arena que machuca, ou vai machucar em ate 'em' s (ZonasEmCampo): o
        /// poder que muda o aluno de lugar nao o poe la.
        [[nodiscard]] bool EmZona(Vector2 onde, float em = 0.6f) const;
        /// Se 'duvida' e deste aluno e ainda esta no ar.
        [[nodiscard]] bool MinhaNoAr(const PlayerProjectile* duvida) const;
        /// O corpo do professor mais perto de 'onde', se ha algum.
        [[nodiscard]] Boss* ProfessorMaisPerto(Vector2 onde) const;
        /// O centro dele, o do colisor; vazio sem nenhum.
        [[nodiscard]] std::optional<Vector2> CentroDoProfessor(Vector2 maisPertoDe) const;
        /// O rumo (unitario) de 'de' a ele; sem nenhum, para cima.
        [[nodiscard]] Vector2 RumoAoProfessor(Vector2 de) const;
        /// 'quantas' Duvidas que acertam ja o professor mais perto de 'de'. Devolve onde ele esta; sem nenhum,
        /// nada sai.
        std::optional<Vector2> Acertar(Vector2 de, int quantas) const;
        void Tocar(const std::string& som, int volume = -1) const;

        // ---- As estrelas do Ponto Extra deste aluno (Aprendizados::Estrelas) ----

        /// A conta da proxima estrela; vazia para quem ainda nao tem a classe Ponto Extra.
        std::optional<Aprendizados::Estrelas::Conta> estrelas;
        /// Quanto da proxima ja foi (0 a 1).
        [[nodiscard]] float DaProximaEstrela() const { return estrelas ? estrelas->Fracao() : 0.0f; }
        /// Mais 'acertos' na conta. O AprendizadosEmCampo os soma no quadro seguinte, e solta a estrela que fechar.
        void ContarAcertos(const float acertos) { mAcertosAContar += acertos; }
        [[nodiscard]] float AcertosAContar() { return std::exchange(mAcertosAContar, 0.0f); }
        /// A barra na grade do poder que age quando o aluno gasta um Ponto Extra: cheia, ele pode gastar; senao,
        /// quanto falta da proxima estrela.
        [[nodiscard]] Aprendizados::Recarga AteGastar() const;

        /// O gasto de agora limpa mais 'px' em volta do aluno: as ondas dos poderes viram uma so, com a soma delas.
        void AlargarAOnda(const float px) { mOnda += px; }
        /// Ate onde vai a onda do gasto, e esquece; nada se nenhum poder a pediu.
        [[nodiscard]] std::optional<float> OndaDoGasto();

        // ---- O lugar dos desenhos perto do aluno (Aprendizados::Andares) ----

        /// Onde um desenho pode morar perto do aluno: em cima dele, ou de um dos lados, por fora das estrelas do bolso.
        enum class Lado { EmCima, AEsquerda, ADireita };
        using Vez = Aprendizados::Andares::Vez;
        /// O lugar que um poder reservou, ao ser criado.
        struct Reserva {
            Lado lado = Lado::EmCima;
            int andar = 0;
        };
        /// Reserva um lugar de 'largura' por 'altura' px para o que o poder desenha, para um nao ficar por cima do
        /// outro nem longe do aluno. E so do desenho: a Duvida que sai dele sai de onde sempre saiu.
        [[nodiscard]] Reserva Reservar(Lado lado, float largura, float altura, Vez vez);
        /// O ponto do lugar mais perto do aluno: em cima, o meio do pe dele; de um lado, a beirada de dentro, na altura
        /// do centro do aluno. Vazio se ele nao coube perto do aluno: o poder nao o desenha, e a grade do canto conta.
        [[nodiscard]] std::optional<Vector2> Onde(const Reserva& reserva) const;
        /// O poder tem um desenho que nao sai do lugar, a ate 'ate' px do aluno desse lado: os outros vao depois dele.
        void Livrar(Lado lado, float ate);
        /// O poder desenha uma figura em volta do aluno, ate 'raio' px dele. Os outros vao depois dela, de todos os lados;
        /// a que vai mais longe que as estrelas do bolso marca uma area do campo, e eles ficam dentro.
        void EmVolta(float raio);
        /// O poder desenha de proposito longe do aluno: um ajudante, uma linha que cruza o campo. Quem desenha preso a
        /// ele e nao reserva nem declara nada e acusado pela conferencia dos desenhos (ConferenciaDosDesenhos.h).
        void DesenhaLonge();
        [[nodiscard]] const Aprendizados::Andares& Andares(Lado lado) const;
        /// O que os poderes ja reservaram, declararam e escreveram, na ordem: para a conferencia dos desenhos.
        [[nodiscard]] const std::vector<Reserva>& Reservas() const { return mReservas; }
        [[nodiscard]] const std::vector<Aprendizados::DesenhosPresos::Traco>& Proprios() const { return mProprios; }
        [[nodiscard]] const std::vector<const DrawTextComponent*>& Textos() const { return mTextos; }
        /// Os cantos do lugar reservado, a partir do aluno. De um lado, ele vai de onde comecam os de cima ate o chao.
        [[nodiscard]] std::optional<Aprendizados::DesenhosPresos::Traco> Ocupa(const Reserva& reserva) const;

        /// Um lugar para um carimbo em cima do aluno, numa das linhas de la. A linha so se toma ao bater
        /// (AcimaDoAluno): o carimbo que ainda se le e bate de novo continua na dele.
        struct LinhaDeCarimbo {
            Campo* campo = nullptr;
            float aoMenos = 0.0f;
            bool daConexao = false;
        };
        /// Onde bater o carimbo de um poder: acima dos desenhos, e dos carimbos que ainda se leem. 'aoMenos': quao
        /// longe do aluno (px), para quem desenha uma figura em volta dele.
        [[nodiscard]] LinhaDeCarimbo LugarDoCarimbo(const float aoMenos = 0.0f) { return {this, aoMenos, false}; }
        /// Onde bater o nome dourado de uma conexao: acima dos carimbos dos poderes. As duas pecas dela agem na
        /// mesma hora, e o nome ficaria por cima do que elas escrevem.
        [[nodiscard]] LinhaDeCarimbo LugarDoNomeDaConexao() { return {this, kNomeDaConexao, true}; }
        /// Quanto acima do centro do aluno (px) o carimbo 'quem' bate agora em 'linha'; vazio sem linha livre.
        [[nodiscard]] std::optional<float> AcimaDoAluno(const LinhaDeCarimbo& linha, const void* quem);

        /// O snapshot diz onde esta o titulo da janela da VM, e se ela esta restaurando: o mostrador
        /// do overclock nao fica por cima de um nem aparece na outra.
        std::optional<Vector2> tituloDaVm;
        bool restaurando = false;

        /// Quantas Duvidas saem por vez no foco (o SIMD): o lote, que nele nao atira, enche tantas vezes mais
        /// depressa.
        int pistas = 1;

        /// O HLT deste aluno parou o clock: os tiros do professor estao congelados.
        bool clockParado = false;
        /// Leva 'tiro' 'dx' px para o lado. O HLT deste aluno segura cada tiro congelado no lugar dele, e le daqui
        /// quanto o lugar mudou no quadro (Empurrao).
        void Empurrar(BossProjectile& tiro, float dx);
        [[nodiscard]] float Empurrao(const BossProjectile& tiro) const {
            const auto it = mEmpurrados.find(&tiro);
            return it != mEmpurrados.end() ? it->second : 0.0f;
        }
        void EsquecerEmpurroes() { mEmpurrados.clear(); }

        /// As Duvidas que um poder segura - a promessa no ar, a que gira no CSS -, pelo Id: os outros nao
        /// mexem no rumo delas, e a divisao espera. Uma Duvida tem um dono so: Prender devolve se ela ficou
        /// com quem pediu. Quem prende solta, quando larga a Duvida ou quando ela some.
        bool Prender(std::uint64_t id) { return mPresas.insert(id).second; }
        void Soltar(std::uint64_t id) { mPresas.erase(id); }
        [[nodiscard]] bool Presa(std::uint64_t id) const { return mPresas.count(id) > 0; }

        /// As Duvidas que o lote soltou, pelo Id: o aluno deixou de as atirar para as juntar. Os poderes que fazem uma
        /// Duvida seguir o professor as contam como as do gatilho; os que multiplicam, nao. O Id nao se repete, e sao
        /// poucas por luta: ninguem precisa esquece-las.
        void MarcarDoLote(std::uint64_t id) { mDoLote.insert(id); }
        [[nodiscard]] bool DoLote(std::uint64_t id) const { return mDoLote.count(id) > 0; }
        [[nodiscard]] bool ContaParaSeguir(const PlayerProjectile& duvida) const;

        /// O que um poder fez no quadro e uma conexao pode querer saber (Aprendizados::Conexoes): o
        /// poder avisa, e quem nao tem conexao nenhuma nao muda nada. O AprendizadosEmCampo esquece os
        /// avisos depois que as conexoes os leram.
        enum class Feito {
            Barrou,         ///< os guardrails barraram um tiro, em 'onde'
            Rejeitou,       ///< o automato rejeitou um tiro, em 'onde'
            Retropropagou,  ///< a retropropagacao comecou a devolver um acerto, de 'onde'
            ClockParou,     ///< o HLT comecou
            ClockVoltou,    ///< o HLT acabou
            Disparou,       ///< o neuronio chegou ao limiar
            Consultou,      ///< o SELECT leu a coluna de 'onde'
            CorredorAbriu,  ///< a particao comecou
            CorredorFechou, ///< a particao acabou
            Ordenou,        ///< o ORDER BY arrumou os tiros em colunas
            Devolveu,       ///< a pilha devolveu a Duvida 'duvida', de 'onde'
            Vazou,          ///< um malloc sem free comecou a vazar
            Desviou,        ///< o outlier desviou 'tiro'
            DesviosAcabaram,///< o outlier acabou
            TiroParou,      ///< o breakpoint parou 'tiro'
            TiroSeguiu,     ///< a parada do breakpoint acabou
            Restaurou,      ///< o snapshot desfez um acerto, que pegou em 'onde'
            Borbulhou,      ///< a bolha chegou ao professor, em 'onde'
            Gastou          ///< o aluno gastou um Ponto Extra
        };
        struct Aviso {
            Feito feito = Feito::Barrou;
            Vector2 onde;
            /// O tiro do professor de que se fala. So vale no quadro do aviso: quem o guarda guarda tambem a
            /// idade dele, porque o pool recicla o endereco.
            BossProjectile* tiro = nullptr;
            std::uint64_t duvida = 0;
        };
        void Avisar(const Feito feito, const Vector2 onde, BossProjectile* tiro = nullptr, const std::uint64_t duvida = 0) {
            mAvisos.push_back({feito, onde, tiro, duvida});
            if (mParceiro) mParceiro->mAvisosDoParceiro.push_back(mAvisos.back());
        }
        [[nodiscard]] const std::vector<Aviso>& Avisos() const { return mAvisos; }
        void EsquecerAvisos() {
            mAvisos.clear();
            mAvisosDoParceiro.clear();
        }

        /// O campo do outro aluno, quando os dois tem conexoes juntos (Conexoes::EntreOsDois); nulo sem nenhuma.
        /// Cada um recebe uma copia dos avisos do outro, e a esquece depois de a ler: os dois campos andam um
        /// depois do outro, e ler os do outro direto perderia os que ele ja esqueceu.
        void Ligar(Campo& parceiro) { mParceiro = &parceiro; }
        [[nodiscard]] const Campo* Parceiro() const { return mParceiro; }
        [[nodiscard]] const std::vector<Aviso>& AvisosDoParceiro() const { return mAvisosDoParceiro; }

        /// O contrario do aviso: o que uma conexao pede a um poder. O poder atende no quadro seguinte
        /// (Atender devolve quanto foi pedido, e zera), sem saber de quem veio, e o que ele faz por um
        /// pedido nao vira aviso: conexao nao dispara conexao.
        enum class Pedido {
            LerCasas,     ///< a maquina de Turing: ler tantas casas ja
            Prever,       ///< a predicao: as proximas tantas Duvidas preveem
            Descarregar,  ///< o swap: tudo o que esta no disco sai ja, em leque
            Notificar,    ///< o observer: os olhos atiram ja
            Retornar,     ///< o return: o retorno que espera volta ja, ou sai uma chamada
            Quantos
        };
        void Pedir(const Pedido pedido, const int quanto) { mPedidos[static_cast<std::size_t>(pedido)] += quanto; }
        [[nodiscard]] int Atender(const Pedido pedido) {
            return std::exchange(mPedidos[static_cast<std::size_t>(pedido)], 0);
        }

        /// Uma conexao fez 'poder' agir ou o encheu: a vez que comeca logo depois nao foi dele, e nao dispara
        /// outra conexao.
        void Puxar(const Poder& poder) { mPuxados[&poder] = mRelogio; }
        [[nodiscard]] bool Puxado(const Poder& poder) const {
            const auto it = mPuxados.find(&poder);
            return it != mPuxados.end() && mRelogio - it->second < kPuxado;
        }

    private:
        /// O nome de uma conexao nunca bate mais perto do aluno que isto (px): os carimbos de quem desenha uma
        /// figura em volta dele vao ate 70 px (o do automato que rejeita).
        static constexpr float kNomeDaConexao = 96.0f;
        /// Por quanto tempo depois do puxao a vez ainda e dele (s): o de ritmo age no quadro seguinte.
        static constexpr float kPuxado = 0.25f;
        std::unordered_map<const Poder*, float> mPuxados;
        float mAcertosAContar = 0.0f;
        float mOnda = 0.0f;
        std::array<int, static_cast<std::size_t>(Pedido::Quantos)> mPedidos{};
        /// Quanto cada tiro foi empurrado no quadro (px): o ponteiro so serve de chave.
        std::unordered_map<const BossProjectile*, float> mEmpurrados;
        std::vector<Aviso> mAvisos;
        std::vector<Aviso> mAvisosDoParceiro;
        Campo* mParceiro = nullptr;
        DrawLinhasComponent* mLinhas = nullptr;
        std::unordered_set<std::uint64_t> mPresas;
        std::unordered_set<std::uint64_t> mDoLote;
        Aprendizados::Andares mEmCima;
        Aprendizados::Andares mAEsquerda;
        Aprendizados::Andares mADireita;
        std::vector<Reserva> mReservas;
        /// Os cantos do que cada um declarou (Livrar, EmVolta, DesenhaLonge), a partir do aluno.
        std::vector<Aprendizados::DesenhosPresos::Traco> mProprios;
        std::vector<const DrawTextComponent*> mTextos;
        /// As linhas dos nomes das conexoes, uma por nome que ainda se le.
        Aprendizados::Andares mNomesDasConexoes{0.0f, 0.0f, 0.0f};
        int mOrdem = 0;
        float mRelogio = 0.0f;
    };

    /// O carimbo do momento (V5): quando o poder age, um texto curto na lingua do conceito pula e
    /// some em menos de um segundo. Um por poder.
    class Carimbo {
    public:
        explicit Carimbo(Campo& campo);
        /// O de quem nao e um poder (MelhoriasEmCampo): 'texto' vem escondido.
        explicit Carimbo(DrawTextComponent* texto) : mTexto(texto) {}
        /// Num ponto do campo: no professor, num tiro.
        void Bater(const std::string& texto, const Vector2& onde, SDL_Color cor);
        /// Em cima do aluno, e anda com ele. Com carimbos demais ao mesmo tempo, nao aparece: iria longe dele.
        void Bater(const std::string& texto, const Campo::LinhaDeCarimbo& linha, SDL_Color cor);
        /// O mesmo, a 'acima' px do centro do aluno de 'campo'.
        void Bater(const std::string& texto, const Campo& campo, float acima, SDL_Color cor);
        void Andar(float deltaTime);
        static constexpr float kVida = 0.8f;

    private:
        DrawTextComponent* mTexto = nullptr;
        float mIdade = -1.0f;
        /// Onde ele bateu: no campo, ou, com 'mCampo', a partir do centro do aluno de la.
        Vector2 mOnde;
        const Campo* mCampo = nullptr;
    };

    /// Esquece, das Duvidas que um poder ja viu ('vistas'), as que nao estao mais entre as 'vivas' do quadro.
    template <typename Vivas>
    void SoAsVivas(std::unordered_set<std::uint64_t>& vistas, const Vivas& vivas) {
        for (auto it = vistas.begin(); it != vistas.end();) it = vivas.count(*it) ? std::next(it) : vistas.erase(it);
    }

    /// A velocidade do professor medida pelos passos dele (Aprendizados::Predicao::Media): para mirar em onde
    /// ele vai estar. Troca de professor, a conta recomeca.
    class PassoDoProfessor {
    public:
        void Medir(const Boss* professor, float deltaTime);
        [[nodiscard]] const Vector2& Velocidade() const { return mVelocidade; }

    private:
        const Boss* mProfessor = nullptr;
        bool mTemUltimo = false;
        Vector2 mUltimo;
        Vector2 mVelocidade;
    };

    /// Um aprendizado valendo na luta.
    class Poder {
    public:
        virtual ~Poder() = default;
        /// A cada quadro de luta valendo, antes das colisoes.
        virtual void Atualizar(Campo& campo, float deltaTime) = 0;
        /// Logo antes das colisoes do quadro: o que barra tiro barra aqui, antes de ele acertar.
        virtual void AntesDasColisoes(Campo& /*campo*/) {}
        /// No fim do quadro, nas linhas do campo.
        virtual void Desenhar(Campo& campo) = 0;
        /// O acerto que viria no aluno (Battle::AlunoAcertado): devolve se o desfez.
        virtual bool DesfazerOAcerto(Campo& /*campo*/) { return false; }
        /// Se a vez de desfazer um acerto volta logo: este gasta a dele antes de quem demora ou so tem uma
        /// (AprendizadosEmCampo::DesfazerOAcerto). A do de ritmo volta.
        [[nodiscard]] virtual bool VoltaLogo() const { return SeuRitmo() != nullptr; }
        /// O aluno foi acertado de verdade.
        virtual void AoSerAcertado(Campo& /*campo*/) {}
        /// Uma Duvida do aluno acertou o professor, e ele a ouviu (o escudo nao ouve).
        virtual void AoAcertarOProfessor(Campo& /*campo*/) {}
        /// Uma Duvida do aluno derrubou um projetil do professor, em 'onde'.
        virtual void AoDerrubar(Campo& /*campo*/, Vector2 /*onde*/) {}
        /// O aluno passou de raspao em 'tiro' (Regras/Raspao.h). Vem no meio das colisoes: aqui o poder so
        /// conta, e age no Atualizar do quadro seguinte.
        virtual void AoRaspar(Campo& /*campo*/, const BossProjectile& /*tiro*/,
                              const Aprendizados::Raspoes::TiroRente& /*rente*/) {}

        // ---- O Ponto Extra ----

        /// O aluno pegou uma estrela. 'coube': falso com o bolso cheio.
        virtual void AoPegarPontoExtra(Campo& /*campo*/, bool /*coube*/) {}
        /// O aluno gastou um Ponto Extra (o Botao 2). O bolso ja tem um a menos, e nada
        /// foi limpo ainda: no semestre, gastar so faz o que os poderes daqui fazem. A onda em volta do aluno se
        /// pede (Campo::AlargarAOnda), e sai uma so, depois de todos.
        virtual void AoGastarPontoExtra(Campo& /*campo*/) {}
        /// Quanto cada acerto do aluno no professor conta a mais para a proxima estrela. Os dos poderes somam.
        [[nodiscard]] virtual float AMaisPorAcerto(const Campo& /*campo*/) const { return 0.0f; }
        /// Fechou uma estrela: devolve se este poder a guarda, em vez de ela cair do professor.
        virtual bool GuardarEstrela(Campo& /*campo*/) { return false; }

        /// A barra dele na grade do canto (S8, V6).
        [[nodiscard]] virtual Aprendizados::Recarga Recarga(const Campo& campo) const = 0;

        // ---- O relogio do poder e as alavancas dos combos (S12) ----

        /// O tempo do poder (Aprendizados::RelogioDoPoder): o relogio da luta valendo, que os combos
        /// aceleram, alongam e pulam. E por ele que o poder sabe quando age; o que se mede contra o
        /// mundo - a idade de um tiro do professor - fica no relogio da luta (Campo::Relogio).
        [[nodiscard]] float Agora() const { return mRelogio.t; }
        [[nodiscard]] Aprendizados::RelogioDoPoder& Relogio() { return mRelogio; }
        /// O ritmo dele, se age de tempos em tempos: por ele as alavancas pulam e adiantam o relogio, e
        /// as vezes dele se contam.
        [[nodiscard]] virtual const Aprendizados::Ritmo* SeuRitmo() const { return nullptr; }
        /// Se a vez dele nao se gasta com os tiros congelados (Campo::clockParado): o que ele faz neles so serve
        /// quando o clock volta.
        [[nodiscard]] virtual bool EsperaOClock() const { return false; }
        /// Agir agora (a compilacao e a interrupcao): o de ritmo pula o relogio ate a proxima vez, no quadro
        /// seguinte (RelogioDoPoder::Puxar); os outros dizem o que e agir.
        virtual void AgirAgora(Campo& campo);
        /// Encher 'fracao' (0 a 1) da recarga (a redundancia): o de ritmo adianta o relogio, tambem no
        /// quadro seguinte; os outros dizem o que e encher.
        virtual void Encher(Campo& campo, float fracao);
        /// Quantas vezes ele ja agiu: as vezes do ritmo, ou as que ele contou (Agiu).
        [[nodiscard]] int Vezes() const;
        /// Quantas vezes ele foi util: barrou, apagou ou desfez. O de ritmo tambem conta, com Agiu: a vez
        /// que passa sem tiro nenhum nao e util. A redundancia ve um poder de defesa por aqui.
        [[nodiscard]] int Uteis() const { return mUteis; }
        /// Se encher ainda muda alguma coisa nele: quem esta na vez, ou ja cheio, nao.
        [[nodiscard]] virtual bool CabeMais(const Campo& campo) const;
        /// Comecar a conta em 1, e nao em zero (o off-by-one): so os de raspao tem o que contar.
        virtual void ComecarDeUm() {}
        /// O que ele conta com o foco segurado anda 'vezes' mais depressa (o modo kernel): so os da classe Foco
        /// contam nele.
        virtual void AcelerarNoFoco(float /*vezes*/) {}
        /// O combo recebe os poderes de materia da classe dele, para puxar as alavancas (S12): so o
        /// combo faz alguma coisa.
        virtual void Reger(Campo& /*campo*/, const std::vector<Poder*>& /*classe*/) {}

    protected:
        /// O poder agiu e serviu: barrou, extraiu ou desfez um acerto. No de ritmo, as Vezes seguem as do
        /// ritmo, e isto conta so as uteis.
        void Agiu() {
            ++mVezes;
            ++mUteis;
        }
        /// O poder agiu, e nao tinha em que: a vez conta, e a utilidade nao.
        void AgiuEmVao() { ++mVezes; }

    private:
        Aprendizados::RelogioDoPoder mRelogio;
        int mVezes = 0;
        int mUteis = 0;
    };

    /// O poder do aprendizado 'id', de quem tem 'caderno'.
    std::unique_ptr<Poder> Criar(Aprendizados::Id id, Campo& campo, const Aprendizados::Caderno& caderno);

    // Um por aprendizado, cada um no seu arquivo.
    std::unique_ptr<Poder> CriarArvoreDeBusca(Campo& campo);
    std::unique_ptr<Poder> CriarOverclock(Campo& campo);
    std::unique_ptr<Poder> CriarAgentes(Campo& campo);
    std::unique_ptr<Poder> CriarRetropropagacao(Campo& campo);
    std::unique_ptr<Poder> CriarNeuronio(Campo& campo);
    std::unique_ptr<Poder> CriarGuardrails(Campo& campo);
    std::unique_ptr<Poder> CriarAlucinacao(Campo& campo);
    std::unique_ptr<Poder> CriarSnapshot(Campo& campo);
    std::unique_ptr<Poder> CriarSelect(Campo& campo);
    std::unique_ptr<Poder> CriarOrderBy(Campo& campo);
    std::unique_ptr<Poder> CriarRollback(Campo& campo);
    std::unique_ptr<Poder> CriarDistinct(Campo& campo);
    std::unique_ptr<Poder> CriarLimit(Campo& campo);
    std::unique_ptr<Poder> CriarAvl(Campo& campo);
    std::unique_ptr<Poder> CriarLista(Campo& campo);
    std::unique_ptr<Poder> CriarHeap(Campo& campo);
    std::unique_ptr<Poder> CriarPilha(Campo& campo);
    std::unique_ptr<Poder> CriarPipeline(Campo& campo);
    std::unique_ptr<Poder> CriarPredicao(Campo& campo);
    std::unique_ptr<Poder> CriarEcc(Campo& campo);
    std::unique_ptr<Poder> CriarHlt(Campo& campo);
    std::unique_ptr<Poder> CriarTuring(Campo& campo);
    std::unique_ptr<Poder> CriarKleene(Campo& campo);
    std::unique_ptr<Poder> CriarNaoDeterminismo(Campo& campo);
    std::unique_ptr<Poder> CriarRejeita(Campo& campo);
    std::unique_ptr<Poder> CriarEstadoMorto(Campo& campo);
    std::unique_ptr<Poder> CriarDivisao(Campo& campo);
    std::unique_ptr<Poder> CriarGuloso(Campo& campo);
    std::unique_ptr<Poder> CriarFechoConvexo(Campo& campo);
    std::unique_ptr<Poder> CriarNRainhas(Campo& campo);
    std::unique_ptr<Poder> CriarParticao(Campo& campo);
    std::unique_ptr<Poder> CriarCss(Campo& campo);
    std::unique_ptr<Poder> CriarPromise(Campo& campo);
    std::unique_ptr<Poder> CriarBolha(Campo& campo);
    std::unique_ptr<Poder> CriarNaoEncontrado(Campo& campo);
    std::unique_ptr<Poder> CriarRedirecionado(Campo& campo);
    std::unique_ptr<Poder> CriarReturn(Campo& campo);
    std::unique_ptr<Poder> CriarPonteiro(Campo& campo);
    std::unique_ptr<Poder> CriarMalloc(Campo& campo);
    std::unique_ptr<Poder> CriarBreakpoint(Campo& campo);
    std::unique_ptr<Poder> CriarErroDeCompilacao(Campo& campo);
    std::unique_ptr<Poder> CriarFork(Campo& campo);
    std::unique_ptr<Poder> CriarRpc(Campo& campo);
    std::unique_ptr<Poder> CriarDeadlock(Campo& campo);
    std::unique_ptr<Poder> CriarCondicaoDeCorrida(Campo& campo);
    std::unique_ptr<Poder> CriarSemaforo(Campo& campo);
    std::unique_ptr<Poder> CriarRegressao(Campo& campo);
    std::unique_ptr<Poder> CriarCorrelacao(Campo& campo);
    std::unique_ptr<Poder> CriarOutlier(Campo& campo);
    std::unique_ptr<Poder> CriarKMedias(Campo& campo);
    std::unique_ptr<Poder> CriarHistograma(Campo& campo);
    std::unique_ptr<Poder> CriarObserver(Campo& campo);
    std::unique_ptr<Poder> CriarBalaDePrata(Campo& campo);
    std::unique_ptr<Poder> CriarCasoDeBorda(Campo& campo);
    std::unique_ptr<Poder> CriarTestes(Campo& campo);
    std::unique_ptr<Poder> CriarKanban(Campo& campo);
    std::unique_ptr<Poder> CriarSwap(Campo& campo);
    std::unique_ptr<Poder> CriarChmod(Campo& campo);
    std::unique_ptr<Poder> CriarKill9(Campo& campo);
    std::unique_ptr<Poder> CriarRoundRobin(Campo& campo);
    std::unique_ptr<Poder> CriarPreguicosa(Campo& campo);
    std::unique_ptr<Poder> CriarDuckTyping(Campo& campo);
    std::unique_ptr<Poder> CriarTryCatch(Campo& campo);
    std::unique_ptr<Poder> CriarColetorDeLixo(Campo& campo);
    std::unique_ptr<Poder> CriarEscopo(Campo& campo);
    // Os da classe Ponto Extra (D16), um por materia.
    std::unique_ptr<Poder> CriarTrigger(Campo& campo);
    std::unique_ptr<Poder> CriarVetorDinamico(Campo& campo);
    /// 'transborda': com o overflow, a estrela que nao cabe no bolso tambem serve.
    std::unique_ptr<Poder> CriarDma(Campo& campo, bool transborda);
    std::unique_ptr<Poder> CriarBombeamento(Campo& campo);
    std::unique_ptr<Poder> CriarMochila(Campo& campo);
    std::unique_ptr<Poder> CriarLocalStorage(Campo& campo);
    std::unique_ptr<Poder> CriarSobrecarga(Campo& campo);
    std::unique_ptr<Poder> CriarAcumulador(Campo& campo);
    std::unique_ptr<Poder> CriarProdutor(Campo& campo);
    std::unique_ptr<Poder> CriarReforco(Campo& campo);
    std::unique_ptr<Poder> CriarBootstrap(Campo& campo);
    std::unique_ptr<Poder> CriarEntregaContinua(Campo& campo);
    std::unique_ptr<Poder> CriarOvercommit(Campo& campo);
    // Os da classe Foco (D20), um por materia.
    std::unique_ptr<Poder> CriarJoin(Campo& campo);
    std::unique_ptr<Poder> CriarRecursao(Campo& campo);
    std::unique_ptr<Poder> CriarSimd(Campo& campo);
    std::unique_ptr<Poder> CriarPalavraVazia(Campo& campo);
    std::unique_ptr<Poder> CriarBuscaBinaria(Campo& campo);
    std::unique_ptr<Poder> CriarPolling(Campo& campo);
    std::unique_ptr<Poder> CriarGerador(Campo& campo);
    std::unique_ptr<Poder> CriarWhile(Campo& campo);
    std::unique_ptr<Poder> CriarMutex(Campo& campo);
    std::unique_ptr<Poder> CriarLote(Campo& campo);
    std::unique_ptr<Poder> CriarAmostragem(Campo& campo);
    std::unique_ptr<Poder> CriarCodeFreeze(Campo& campo);
    std::unique_ptr<Poder> CriarSleep(Campo& campo);
    // Os combos (S12): o caderno inteiro, para contar a classe.
    std::unique_ptr<Poder> CriarCompilacao(Campo& campo, const Aprendizados::Caderno& caderno);
    std::unique_ptr<Poder> CriarOffByOne(Campo& campo);
    std::unique_ptr<Poder> CriarRedundancia(Campo& campo);
    std::unique_ptr<Poder> CriarInterrupcao(Campo& campo);
    std::unique_ptr<Poder> CriarOverflow(Campo& campo);
    std::unique_ptr<Poder> CriarModoKernel(Campo& campo);

    /// A conexao 'id' (Aprendizados::Conexoes), valendo na luta: um Poder sem barra na grade, que le
    /// os avisos do Campo e age sobre o que as duas pecas fizeram. 'linha': em que altura o nome dela
    /// aparece no comeco da luta, para duas nao se cobrirem. 'a' e 'b': as duas pecas, na ordem da
    /// Conexoes::Descricao; vivem tanto quanto ela. 'daDupla': uma peca e de cada aluno (Conexoes::EntreOsDois), e
    /// 'campo' e o de quem responde, ja ligado ao do outro (Campo::Ligar). Nos Conexoes.cpp.
    std::unique_ptr<Poder> CriarConexao(Aprendizados::Conexao id, Campo& campo, int linha, Poder& a, Poder& b,
                                        bool daDupla = false);

    /// O centro de um aluno: o do colisor.
    Vector2 CentroDoAluno(const Player& aluno);

    // ---- Os tracos que os poderes dividem ----

    /// A cor com o alfa vezes 'alfa' (0 a 1).
    SDL_Color ComAlfa(SDL_Color c, float alfa);
    void Circulo(DrawLinhasComponent& l, Vector2 centro, float raio, SDL_Color cor, int lados = 16);
    void Retangulo(DrawLinhasComponent& l, Vector2 de, Vector2 ate, SDL_Color cor);
    /// Um traco cheio de 'a' a 'b', com 'largura' px.
    void Grossa(DrawLinhasComponent& l, Vector2 a, Vector2 b, float largura, SDL_Color cor);
    /// O tracejado de 'a' a 'b', cada traco e cada vao com 'traco' px, andando para 'b' com 'fase' (px).
    void Tracejado(DrawLinhasComponent& l, Vector2 a, Vector2 b, float traco, float fase, float largura, SDL_Color cor);
    /// A ponta cheia de uma seta, em 'ponta', para 'rumo' (unitario), com 'tamanho' px de comprido.
    void PontaDeSeta(DrawLinhasComponent& l, Vector2 ponta, Vector2 rumo, float tamanho, SDL_Color cor);
    /// Um disco cheio.
    void Disco(DrawLinhasComponent& l, Vector2 centro, float raio, SDL_Color cor);
    /// A estrela do Ponto Extra, de quatro pontas, com 'raio' px: 'cheia', com o miolo; senao, so o contorno
    /// (o lugar dela, no bolso ou no vetor).
    void Estrela(DrawLinhasComponent& l, Vector2 centro, float raio, SDL_Color cor, bool cheia = true);
    /// O X de quem sumiu: 'meio' px do centro a cada ponta.
    void Xis(DrawLinhasComponent& l, Vector2 centro, float meio, SDL_Color cor);
    /// O clarao de onde um poder agiu: um anel que abre ate 'raio' e uma luz que apaga; 'u' vai de 0 a 1.
    void Clarao(DrawLinhasComponent& l, Vector2 centro, float raio, float u, SDL_Color cor);
    /// A onda quadrada de 'x0' a 'x1' em volta de 'y': cada meio periodo com 'meio' px, andando com
    /// 'fase' (px).
    void OndaQuadrada(DrawLinhasComponent& l, float x0, float x1, float y, float meio, float altura, float fase,
                      SDL_Color cor);
    /// O aluno em contorno: a cabeca e os ombros, para a janela da VM.
    void Contorno(DrawLinhasComponent& l, Vector2 c, SDL_Color cor);

    /// O branco do que esquenta e do texto, e o verde de quem restaura (o da aprovada).
    constexpr SDL_Color kBranco{255, 255, 255, 255};
    constexpr SDL_Color kVerde{130, 215, 150, 255};
    /// O dourado das conexoes: o do anuncio do nome no comeco da luta, das setas e dos dados delas.
    constexpr SDL_Color kDouradoDaConexao{255, 214, 0, 255};
    /// O amarelo da estrela do Ponto Extra: o do item que cai do professor.
    constexpr SDL_Color kAmareloDaEstrela{255, 232, 84, 255};
}
