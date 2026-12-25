//
// O professor generico da fase tutorial (INF 191 - Introducao a Ciencia da Computacao).
//

#pragma once

#include <array>
#include <string>
#include <vector>

#include "../../../Entrada/Painel.h"
#include "../Boss.h"
#include "../../../Attacks/Tutorial.h"
#include "../../../Attacks/TutorialDaDupla.h"

class DrawLinhasComponent;
class EtiquetaDeCodigo;

/// A primeira prova de quem acabou de criar o perfil. Sem texto: o que cada etapa ensina e desenho
/// (Tutorial.h) - o manche ao lado do aluno enquanto a chuva cai, o Botao 1 e a linha ate o
/// professor, o "+" que voa ate a barra da nota a cada acerto e o "-" a cada tiro levado, o Botao 4
/// segurado nos aneis apertados. No fim, o visto verde, e a prova se encerra sozinha (Battle: o
/// tutorial nao tem tela de resultado nem vai para a ficha).
class Generico : public Boss {
public:
    explicit Generico(Scene* scene);
    ~Generico() override = default;

    void OnUpdate(float deltaTime) override;
    void AoTerminarABatalha() override;
    /// Cada acerto do aluno no professor conta para passar a etapa (Tutorial::Desempenho).
    void AoSerPerguntado() override;

    static constexpr const char* kFase = "StateOne";

protected:
    /// Na etapa da nota que sobe e desce, o leque sai mirado no aluno.
    void CustomizeAttackParams(AttackParams& params, const std::string& stateName) override;

private:
    // ---- O relogio do tutorial ----

    /// Os segundos do tutorial, que saltam para a etapa seguinte quando o aluno ja mostrou o que a
    /// de agora ensina (Tutorial::PodeAvancar). O relogio da fase so anda; este, nao.
    float mTempo = 0.0f;
    Tutorial::Etapa mEtapa = Tutorial::Etapa::Chegada;
    Tutorial::Desempenho mDesempenho;
    float mProximoTiro = Tutorial::kPrimeiroTiro;
    int mSofridosAntes = -1;
    std::vector<int> mExtrasAntes;
    /// Anda o relogio e o desempenho, passa a etapa quando da, e puxa o gatilho do ritmo dela.
    void AndarORelogio(float deltaTime);
    void ComecarEtapa(Tutorial::Etapa e);
    /// O que cada etapa ensina, em cima de cada aluno: o manche, o botao e (no computador) a tecla dele.
    void MostrarOsControles(Tutorial::Etapa etapa, float te, const Painel::Jeitos& jeitos, const std::vector<Player*>& alunos);
    /// A linha do aluno ao professor, tracejada e andando para cima: e para la que se atira.
    void LinhaAteOProfessor(Vector2 sobre, float te);
    /// A seta tracejada do aluno ate o Ponto Extra dele, que espera no campo.
    void SetaAteOPontoExtra(const Player* a, size_t i, float te);
    /// A nota que sobe e desce: cada sinal voa ate a ponta da barra, e a seta fica ao lado dela.
    void MostrarOsSinaisDaNota();
    /// O fim: o visto verde no meio do campo; e o letreiro, na chegada e no fim.
    void MostrarOFim(Tutorial::Etapa etapa, float te);

    // ---- O desenho (Boss::Linha e companhia) ----
    static constexpr int kOrdemDasLinhas = 120;
    /// O circulo do tutorial e mais redondo que o padrao.
    void Circulo(Vector2 centro, float raio, SDL_Color cor, int lados = 20) { Boss::Circulo(centro, raio, cor, lados); }
    void Seta(Vector2 de, Vector2 ate, SDL_Color cor, float ponta = 9.0f);
    /// O que esta impresso no botao: o algarismo no painel, a letra ou o simbolo no controle.
    void Simbolo(char d, Vector2 centro, float altura, SDL_Color cor);

    /// O manche, com a bola apontando para 'lado'.
    void Manche(Vector2 centro, Vector2 lado);
    /// O botao de um aluno no que ele tem na mao: o simbolo do disco (Botoes::Tracos), e no teclado a tecla.
    struct NaTela {
        char simbolo;
        const char* nomeDaTecla;   ///< nulo no que se desenha redondo
    };
    [[nodiscard]] static NaTela NaMao(Painel::Jogador quem, Painel::Botao botao, const Painel::Jeitos& jeitos);
    [[nodiscard]] static NaTela FocoNaMao(Painel::Jogador quem, const Painel::Jeitos& jeitos);
    /// Um botao do painel com o numero dele, ou o do controle, aceso quando apertado; no teclado, a tecla, que
    /// gasta a etiqueta 'k'.
    void Botao(Vector2 centro, const NaTela& botao, size_t& k, bool apertado);
    /// O botao segurado: aceso, com o anel pulsando - o Botao 1 (atira sem parar) e o 4 (o foco).
    void BotaoSegurado(Vector2 centro, const NaTela& botao, size_t& k, float te);
    [[nodiscard]] static float LarguraDaTecla(const std::string& nome);
    /// O "+" verde ou o "-" vermelho.
    void Sinal(Vector2 centro, bool mais, float tamanho);
    void Visto(Vector2 centro, float tamanho);

    // ---- A nota que sobe e desce ----
    struct Voo {
        Vector2 de;
        bool mais = true;
        float idade = 0.0f;
    };
    std::vector<Voo> mVoos;
    float mNotaAntes = -1.0f;
    /// O ultimo sinal na barra: a seta para cima ou para baixo ao lado da ponta dela.
    bool mUltimoMais = true;
    float mSetaNaBarra = 0.0f;
    void AcompanharANota(float deltaTime);

    // ---- As teclas, so fora do gabinete ----
    std::vector<EtiquetaDeCodigo*> mTeclas;
    EtiquetaDeCodigo* Tecla(size_t k);
    void EsconderTeclas();
    void EscreverTecla(size_t& k, const std::string& texto, Vector2 onde);

    bool mEtapasSemTexto = false;
    bool mEncerrou = false;
    bool mLimpouNoFim = false;
    /// O letreiro do comeco ("TUTORIAL") e o do fim ("TUTORIAL CONCLUIDO!"): sem eles, ninguem
    /// sabia que tinha entrado no tutorial, nem que tinha terminado.
    EtiquetaDeCodigo* mTitulo = nullptr;
    EtiquetaDeCodigo* mSubtitulo = nullptr;
    bool mTocouNoFim = false;
    void Letreiro(bool mostrar, const std::string& titulo = "", const std::string& subtitulo = "",
                  SDL_Color cor = SDL_Color{255, 255, 255, 255}, float y = 0.0f);
    /// Onde o Ponto Extra de cada aluno caiu, na etapa dele: a seta aponta para la.
    std::vector<Vector2> mOndeDoPontoExtra;

    // ---- A parte da dupla (TutorialDaDupla.h, requisitos-coop-2.md D25) ----
    /// As partes desta prova (Game::PartesDoTutorial), decididas no primeiro quadro de luta: so a de
    /// sempre, so a da dupla, ou as duas em seguida.
    bool mPartesDecididas = false;
    bool mComDupla = false;
    /// A parte da dupla esta correndo: o relogio dela, a etapa e o que a dupla fez desde que a etapa
    /// comecou (Battle::Feitos, menos o que ja tinha feito antes).
    bool mNaDupla = false;
    float mTempoDaDupla = 0.0f;
    TutorialDaDupla::Etapa mEtapaDaDupla = TutorialDaDupla::Etapa::Chegada;
    TutorialDaDupla::Desempenho mDesempenhoDaDupla;
    TutorialDaDupla::Desempenho mFeitosNoComeco;
    float mProximoTiroDaDupla = Tutorial::kPrimeiroTiro;
    /// Quando o professor puxa o momento da etapa - e de novo, se a dupla nao conseguiu.
    float mProximoMomento = TutorialDaDupla::kComecoDoMomento;
    /// Quem ficou sem Ponto Extra no presente e na resposta ganha outro depois disto.
    std::array<float, 2> mRecargaDoPresente{};
    bool mLimpouNaDupla = false;
    void DecidirAsPartes();
    void ComecarADupla();
    void ComecarEtapaDaDupla(TutorialDaDupla::Etapa e);
    void AndarADupla(float deltaTime);
    /// O branco e o cadeado: o professor os puxa na etapa deles.
    void PuxarOMomento();
    void MostrarADupla(float te, const Painel::Jeitos& jeitos, const std::vector<Player*>& alunos);
    /// O tracejado de 'de' a 'ate', andando para la, e a ponta.
    void Tracejado(Vector2 de, Vector2 ate, float te, SDL_Color cor);
    [[nodiscard]] TutorialDaDupla::Desempenho FeitosAgora() const;
};
