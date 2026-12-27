//
// Os aprendizados do Modo Semestre valendo na luta.
//

#pragma once

#include <memory>
#include <string>
#include <vector>

#include "OuvinteDaBatalha.h"
#include "../../Curso/Aprendizados/Caderno.h"
#include "../../Curso/Aprendizados/Conexoes.h"
#include "../../Curso/Aprendizados/Ritmo.h"

class Battle;
class MedidaDoSemestre;
class Player;

namespace PoderesDoAluno {
    class Campo;
    class FaixaDoRaspao;
    class VisorDoFoco;
    class Poder;
    class SinaisEmCampo;
    class ConferenciaDosDesenhos;
}

/// O que o aluno aprendeu no semestre, valendo na luta (requisitos-semestre.md, S3). E um ouvinte da
/// batalha que cria um poder por aprendizado do caderno (PoderesDoAluno::Criar) e os chama a cada
/// quadro: cada um le o aluno e o campo e mexe neles pelos ganchos do Player e da batalha - o molde
/// dos poderes da INF 216 (FerreiraPoderes.cpp) - e se desenha com a cara dele (secao 5.1), em tracos
/// finos, por baixo das Duvidas e dos tiros do professor. Os ritmos andam com o relogio da luta
/// valendo: na pausa, no carregamento e no fim, nada age.
/// Com algum da classe Ponto Extra, tambem conta os acertos do aluno e solta as estrelas dele
/// (Aprendizados::Estrelas): no semestre, o professor nao as solta sozinho (Battle::ProfessorSoltaPontoExtra).
/// So existe no semestre e com algum aprendizado: fora dele, a luta e a de sempre (P1). Na dupla, um
/// por aluno, cada um com o caderno e a cor dele (S11).
class AprendizadosEmCampo : public OuvinteDaBatalha {
public:
    /// 'doParceiro': na dupla, o caderno do primeiro aluno, para o segundo - os poderes que os dois tem
    /// se revezam (Ritmo::ComecoDoSegundo). Nulo para o primeiro e para quem joga sozinho.
    AprendizadosEmCampo(Battle& batalha, Player& aluno, const Aprendizados::Caderno& caderno,
                        const Aprendizados::Caderno* doParceiro = nullptr);
    ~AprendizadosEmCampo() override;

    /// As conexoes entre os dois alunos da dupla (Conexoes::EntreOsDois): cada uma vale no de quem tem a peca que
    /// responde. Uma vez, com os dois prontos e antes da luta; sem nenhuma, nada muda.
    static void Ligar(AprendizadosEmCampo& um, AprendizadosEmCampo& outro);

    /// O acerto que viria em 'aluno' (Battle::AlunoAcertado pergunta antes de tirar a nota): o
    /// snapshot o desfaz - a VM restaura, e o aluno volta pelo caminho que fez. Devolve se desfez.
    bool DesfazerOAcerto(const Player& aluno);

    /// A barra de cada aprendizado, na ordem do caderno: o que a grade do canto mostra (S8, V6).
    [[nodiscard]] std::vector<Aprendizados::Recarga> Recargas() const;

    /// Na simulacao com relatorio, 'medida' conta o que cada poder faz (MedidaDoSemestre.h); nula, nada.
    void Medir(MedidaDoSemestre* medida) { mMedida = medida; }

    void AoPassarOTempo(Battle& b, float deltaTime, bool emPausa) override;
    void AoAntesDasColisoes(Battle& b) override;
    void AoFimDoQuadro(Battle& b) override;
    void AoSerAcertado(Battle& b, const Player& aluno, bool porUmTiro) override;
    void AoAcertarOProfessor(Battle& b, const Actor* quemAtirou, bool ouviu) override;
    void AoRaspar(Battle& b, const Player& aluno, const BossProjectile& projetil) override;
    void AoDerrubar(Battle& b, const Actor* quemAtirou, const Vector2& onde) override;
    void AoPegarPontoExtra(Battle& b, const Player& aluno, bool coube) override;
    void AoUsarPontoExtra(Battle& b, const Player& aluno) override;

    /// A ordem de desenho dos efeitos: em cima do fundo do campo, embaixo das Duvidas (50) e dos
    /// tiros do professor (100) - nada esconde o perigo (V4).
    static constexpr int kOrdem = 30;

private:
    /// Chama 'agir' por conta de 'poder', de nome 'quem', e a medida, se ha, conta o que mudou no campo e
    /// se ele serviu (Poder::Uteis).
    template <typename F>
    void Medindo(const std::string& quem, const PoderesDoAluno::Poder& poder, F&& agir);
    /// Soma os acertos do quadro na conta das estrelas, e cada uma que fechou cai do professor mais perto -
    /// ou fica com o poder que a guarda.
    void SoltarAsEstrelas();
    /// O poder do aprendizado 'id'; nulo se o aluno nao o tem.
    [[nodiscard]] PoderesDoAluno::Poder* Peca(Aprendizados::Id id) const;
    /// A conexao 'd' passa a valer neste aluno, com as pecas 'a' e 'b': uma e do outro se ela e 'daDupla'.
    void Conectar(const Aprendizados::Conexoes::Descricao& d, PoderesDoAluno::Poder& a, PoderesDoAluno::Poder& b, bool daDupla);

    Player& mAluno;
    Aprendizados::Caderno mCaderno;
    MedidaDoSemestre* mMedida = nullptr;
    /// O aprendizado de cada poder, na ordem de mPoderes.
    std::vector<Aprendizados::Id> mIds;
    /// A chave de cada poder, na ordem de mPoderes: o nome dele na medida.
    std::vector<std::string> mChaves;
    std::unique_ptr<PoderesDoAluno::Campo> mCampo;
    /// Um por aprendizado, na ordem do caderno.
    std::vector<std::unique_ptr<PoderesDoAluno::Poder>> mPoderes;
    /// Uma por conexao que o caderno fecha (Aprendizados::Conexoes), na ordem da lista, e as da dupla que valem
    /// neste aluno: agem depois dos
    /// poderes, com o que eles avisaram no quadro, e nao tem barra na grade.
    std::vector<std::unique_ptr<PoderesDoAluno::Poder>> mConexoes;
    /// O nome de cada uma, na ordem de mConexoes: o que a medida escreve.
    std::vector<std::string> mNomesDasConexoes;
    /// O que todos mostram igual: a onda de quem agiu ou ficou pronto, e o rastro das Duvidas mudadas.
    std::unique_ptr<PoderesDoAluno::SinaisEmCampo> mSinais;
    /// A faixa do raspao em volta do aluno; so com algum poder de raspao no caderno.
    std::unique_ptr<PoderesDoAluno::FaixaDoRaspao> mFaixa;
    /// O visor em volta de quem segura o foco; nulo sem nenhum poder da classe Foco.
    std::unique_ptr<PoderesDoAluno::VisorDoFoco> mVisor;
    /// Na simulacao com --conferir-desenhos, acusa o que se desenha fora do lugar; nula, nada. Ve os poderes, na ordem de
    /// mPoderes, e depois as conexoes, na de mConexoes.
    std::unique_ptr<PoderesDoAluno::ConferenciaDosDesenhos> mConferencia;
};
