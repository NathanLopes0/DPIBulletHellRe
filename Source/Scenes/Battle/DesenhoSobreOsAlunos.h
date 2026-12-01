//
// O que se desenha por cima dos alunos: o feixe e o escudo do Ponto Extra, o sinal, o valeu, a mira
// presa e a hitbox.
//

#pragma once

#include <cstddef>
#include <vector>

#include <SDL_pixels.h>

#include "../../Motor/Math.h"

class DrawLinhasComponent;
class Player;
class Scene;

/// Linhas na frente do aluno (100): o escudo e o que se le, e nao o sprite. So a dupla tem feixe,
/// escudo, sinal e valeu - sozinho, so com a hitbox ligada ha o que desenhar, e o desenho nem nasce.
class DesenhoSobreOsAlunos {
public:
    explicit DesenhoSobreOsAlunos(Scene& cena);

    /// O feixe do Ponto Extra da dupla, de quem gastou ate o parceiro (PontoExtra::FeixeEm).
    void Feixe(const Player* de, const Player* ate);
    /// O sinal do Botao 3: um anel em volta de quem chamou, na cor da posicao 'cor' (Comunicacao.h).
    void Sinal(const Player* quem, std::size_t cor);
    /// O valeu: o coracao sobe de quem foi coberto, na cor da posicao de quem cobriu.
    void Valeu(const Player* coberto, std::size_t cor);
    /// O convite da sincronia (requisitos-coop-2.md, D17), so neste quadro: um anel dourado - a cor
    /// do Ponto Extra e da onda, e nao a do aluno, que se confundiria com o azul do escudo - em volta
    /// de 'quem', com 'resto' (de 1 a 0) ainda por fechar, e o Botao 2 piscando em cima dele. Quem
    /// chama, chama a cada quadro em que o convite vale.
    void Convite(const Player* quem, float resto);
    /// O branco (requisitos-coop-2.md, D19), so neste quadro. Em 'quem', da posicao 'cor': a nuvem com
    /// o "?", o Botao 1 riscado e o anel que se esvazia com 'resto' (o que falta para passar sozinho).
    /// Se 'parceiro' pode explicar, a linha tracejada dele ate 'quem' e o circulo do alcance, na cor de
    /// 'quem'; e 'explicado' (de 0 a 1), o anel que se enche na cor 'corDeQuemExplica'.
    void Branco(const Player* quem, std::size_t cor, float resto, const Player* parceiro, float explicado,
                std::size_t corDeQuemExplica);
    /// O fio da explicacao (Juntos.h), so neste quadro: a linha de 'um' (aluno 1) a 'outro' (aluno 2),
    /// cada metade na cor de um, grossa e pulsando.
    void Fio(const Player* um, const Player* outro);
    /// A turma (Juntos.h), so neste quadro: os pontinhos que ligam os dois, nas duas cores.
    void Turma(const Player* um, const Player* outro);
    /// Uma seta, so neste quadro: de 'quem' ate 'alvo', tracejada e correndo para la, na cor da posicao
    /// 'cor', e o botao 'botao' piscando em cima de 'quem' ('\0': nenhum). A prova oral mostra assim
    /// ao parceiro onde perguntar, e ao visado por onde sair (requisitos-coop-2.md, 2.7).
    void Seta(const Player* quem, Vector2 alvo, std::size_t cor, char botao);

    /// Um quadro: anda e redesenha tudo. 'foco': em quem a mira do professor esta presa (Papeis.h), -1
    /// se em ninguem. 'hitbox': a opcao da tela de Opcoes.
    void Atualizar(float deltaTime, const std::vector<Player*>& jogadores, int foco, bool hitbox);

    /// O relogio do pulso do escudo, que tambem pulsa o brilho dos projeteis a caminho de um aluno.
    [[nodiscard]] float Pulso() const { return mPulso; }

private:
    void DesenharComunicacao(float deltaTime);

    struct FeixeEmCampo {
        const Player* de = nullptr;
        const Player* ate = nullptr;
        float t = 0.0f;
    };
    struct SinalEmCampo {
        const Player* quem = nullptr;
        std::size_t cor = 0;             ///< a posicao de quem deu o sinal: a cor do anel
        float t = 0.0f;
    };
    struct ValeuEmCampo {
        const Player* coberto = nullptr;
        std::size_t cor = 0;             ///< a posicao de quem cobriu: a cor do coracao
        float t = 0.0f;
    };
    struct ConviteNoQuadro {
        const Player* quem = nullptr;
        float resto = 0.0f;
    };
    struct BrancoNoQuadro {
        const Player* quem = nullptr;
        std::size_t cor = 0;
        float resto = 0.0f;
        const Player* parceiro = nullptr;
        float explicado = 0.0f;
        std::size_t corDeQuemExplica = 0;
    };
    void DesenharBrancos();
    void DesenharJuntos();
    void DesenharSetas();
    struct SetaNoQuadro {
        const Player* quem = nullptr;
        Vector2 alvo;
        std::size_t cor = 0;
        char botao = '\0';
    };
    std::vector<SetaNoQuadro> mSetas;
    const Player* mFioDe = nullptr;
    const Player* mFioAte = nullptr;
    const Player* mTurmaDe = nullptr;
    const Player* mTurmaAte = nullptr;
    /// Um arco de 'fracao' de volta, a partir de cima e no sentido do relogio, com tres pixels de
    /// espessura em volta de 'raio'.
    void Arco(Vector2 centro, float raio, float fracao, SDL_Color cor);
    void DesenharConvites();
    /// Um botao do painel, pequeno, com o numero dele: aceso quando 'apertado' (Botoes.h).
    void BotaoPequeno(Vector2 centro, char numero, bool apertado);

    Scene& mCena;
    DrawLinhasComponent* mLinhas = nullptr;
    std::vector<FeixeEmCampo> mFeixes;
    std::vector<SinalEmCampo> mSinais;
    std::vector<ValeuEmCampo> mValeus;
    std::vector<ConviteNoQuadro> mConvites;
    std::vector<BrancoNoQuadro> mBrancos;
    float mPulso = 0.0f;

    /// Na frente do aluno (100) e atras dos efeitos (104).
    static constexpr int kOrdem = 102;
    /// O "v" da mira fica isto acima do centro do aluno: logo acima da cabeca (o desenho tem 64 px).
    static constexpr float kAlturaDaMira = 44.0f;
    /// O anel do convite, em volta do aluno, e o botao em cima dele: acima do "v" da mira.
    static constexpr float kRaioDoConvite = 40.0f;
    static constexpr float kAlturaDoBotao = 80.0f;
    static constexpr float kRaioDoBotao = 13.0f;
};
