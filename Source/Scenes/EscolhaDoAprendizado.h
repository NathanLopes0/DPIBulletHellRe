//
// Entre as provas do semestre: o que o aluno leva da que passou.
//

#pragma once

#include <memory>
#include <string>
#include <vector>

#include "../Entrada/Painel.h"
#include "Scene.h"
#include "MesaDeCartas.h"

class DrawTextComponent;
class Font;

/// A escolha do Modo Semestre depois de cada prova aprovada (requisitos-semestre.md, S4): as cartas
/// dos aprendizados da materia em que o aluno passou (Aprendizados::Cartas) - a de tiro, a de defesa
/// e a de campo -, cada uma com o tipo, o nome, o poder funcionando num campo em miniatura
/// (Aprendizados::Previa), o que ele faz numa frase e os numeros dele, com icones, no molde das cartas do orientador. O manche escolhe e o
/// Botao 1 aprende - ou, no botao embaixo da carta, a troca por outra da materia, uma vez por escolha; depois, a
/// tela do semestre.
/// O Botao 3 abre, por cima das cartas, os poderes que o aluno ja tem (#125), e o 2 ou o 3 volta para elas.
/// Em dupla a tela se divide: cada um escolhe o seu na metade dele, com o proprio controle, e ela so
/// segue quando os dois confirmarem (S11). As cartas, o cursor e o anuncio de cada um sao da
/// MesaDeCartas.
/// No gabinete a escolha tem tempo (D13), com a contagem no canto de cima: quando ele acaba, quem ainda nao
/// escolheu fica com a carta do cursor. Por isso a ociosidade do gabinete nao vale nesta tela.
class EscolhaDoAprendizado : public Scene {
public:
    explicit EscolhaDoAprendizado(Game* game);
    ~EscolhaDoAprendizado() override = default;

    void Load() override;
    void OnProcessInput(const Uint8* keyState) override;
    void OnUpdate(float deltaTime) override;

private:
    /// Quantos alunos escolhem: uma mesa para cada um.
    [[nodiscard]] std::size_t Alunos() const;
    void CriarTitulo();
    void CriarMesas();
    void CriarRodapes();
    /// Os controles da mesa 'quem': o que o Botao 1 faz depende de onde esta o cursor.
    [[nodiscard]] std::vector<Painel::Acao> Acoes(std::size_t quem) const;
    void AtualizarRodapes();
    void CriarRelogio();
    /// A contagem do gabinete, e a escolha de quem deixou o tempo acabar.
    void AtualizarRelogio(float deltaTime);

    std::unique_ptr<Font> mFonte;
    std::unique_ptr<Font> mFonteDosRotulos;
    std::vector<std::unique_ptr<MesaDeCartas>> mMesas;
    /// O que o rodape de uma mesa diz depende disto.
    struct EstadoDoRodape {
        bool naTroca = false;       ///< o Botao 1 troca a carta
        bool temPoderes = false;    ///< o Botao 3 os abre
        bool vendoPoderes = false;  ///< o manche anda neles
        [[nodiscard]] bool operator==(const EstadoDoRodape& o) const {
            return naTroca == o.naTroca && temPoderes == o.temPoderes && vendoPoderes == o.vendoPoderes;
        }
    };
    [[nodiscard]] EstadoDoRodape EstadoDe(std::size_t quem) const;

    /// O rodape de cada mesa, e o que ele diz agora.
    std::vector<class DrawRodapeComponent*> mRodapes;
    std::vector<EstadoDoRodape> mNoRodape;
    /// A contagem da escolha; nulo fora do gabinete.
    DrawTextComponent* mRelogio = nullptr;
    std::string mRelogioEscrito;
    /// Desde que a tela abriu (s).
    float mTempo = 0.0f;
    bool mSaindo = false;
};
