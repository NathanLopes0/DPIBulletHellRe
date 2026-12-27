//
// A pausa da batalha, no computador: o menu e a contagem da volta.
//

#pragma once

#include <map>
#include <memory>
#include <vector>

#include <SDL.h>

#include "ExtrasDaPausa.h"
#include "LeitorDoMenu.h"
#include "../../Entrada/Painel.h"
#include "../../Interface/Pausa.h"

class Actor;
class DrawLinhasComponent;
class Font;
class PainelDeMenu;
class PainelDeOpcoes;
class Scene;

/// O menu da pausa (Pausa.h) e o numero da contagem 3-2-1 no meio do campo. Quem congela e solta a
/// luta, e para e solta a musica, e a batalha: isto mostra o menu, le o que o aluno escolhe e conta.
/// O chefe pode por linhas depois das de sempre (ExtrasDaPausa): as com valor se ajustam pelos lados
/// do manche (e o confirmar as abaixa), com a barra do volume e o cadeado; a que abre leva a um
/// submenu, com o "Voltar" no fim. As Opcoes da maquina (PainelDeOpcoes) abrem por cima do menu, e a
/// volta delas e para ele.
class PausaDaBatalha {
public:
    /// O que o aluno pediu no menu, alem de continuar (que a pausa resolve sozinha).
    enum class Pedido { Nada, Recomecar, Sair };

    /// 'campo': a contagem fica no meio dele.
    /// 'noSemestre': sem o Recomecar (a prova do semestre nao se refaz), e o Sair tranca o semestre. 'naFinal': e a
    /// prova final, e o Sair so desiste dela.
    PausaDaBatalha(Scene& cena, Font* fonte, const SDL_FRect& campo, bool noSemestre = false,
                   bool naFinal = false);
    ~PausaDaBatalha();

    /// Abre o menu com o foco no Continuar. A contagem, se corria, para: ao fechar de novo ela
    /// recomeca do 3. 'extras': as linhas do chefe (nullptr: so as de sempre).
    void Abrir(ExtrasDaPausa* extras = nullptr);

    /// Abre as opcoes da maquina por cima do menu, que ja esta aberto (o SELECT, ou a linha dele).
    void AbrirAsOpcoes();

    /// Le o menu neste quadro. Nas opcoes, o ESC volta ao menu; nele, o ESC e o Continuar fecham o menu e comecam a contagem.
    Pedido Processar(const Uint8* keyState, bool escNovo, bool selectNovo);

    /// Anda a contagem (e o desenho das linhas do chefe); true no quadro em que ela acaba e a luta volta.
    bool Avancar(float deltaTime);

    [[nodiscard]] bool Aberta() const { return mMenu.aberto; }
    /// O menu aberto ou a contagem correndo: a luta esta parada.
    [[nodiscard]] bool Parada() const { return mMenu.aberto || Retomando(); }

private:
    [[nodiscard]] bool Retomando() const { return mRetomada > 0.0f; }
    /// Fecha o menu e comeca a contagem: a luta segue parada ate ela acabar.
    void Fechar();
    void MostrarNumero(bool visivel);

    // ---- As linhas do chefe ----

    /// O painel da pausa com 'extras' linhas a mais (o de sempre e o de zero), criado na primeira vez.
    PainelDeMenu& PainelCom(size_t extras);
    PainelDeMenu& SubmenuCom(size_t linhas);
    /// Le as linhas do chefe de novo e as escreve no painel aberto (e no submenu, se aberto).
    void LerAsLinhas();
    void AbrirOSubmenu(int linha);
    void FecharOSubmenu();
    void FecharAsOpcoes();
    void ProcessarOSubmenu(const LeitorDoMenu::Batidas& b);
    void Ajustar(int linha, int sub, int passo);
    void Desenhar();
    void Tocar(const char* som) const;
    /// O texto do numero ao lado da barra 'k' (criado na primeira vez).
    Actor* NumeroDaBarra(size_t k);

    /// As opcoes de sempre (Pausa::kOpcoes), ou as do semestre; e o nome do Sair.
    [[nodiscard]] int Quantas() const { return static_cast<int>(mOpcoes.size()); }
    [[nodiscard]] Pausa::Opcao Escolhida() const;

    Scene& mCena;
    Font* mFonte = nullptr;
    std::vector<Pausa::Opcao> mOpcoes;
    std::string mTextoDoSair;
    ExtrasDaPausa* mExtras = nullptr;
    std::vector<ExtrasDaPausa::Linha> mLinhas;
    /// O submenu aberto: a linha da pausa que o abriu (-1: nenhum), o foco e as linhas dele.
    int mSubmenu = -1;
    int mFocoNoSub = 0;
    std::vector<ExtrasDaPausa::Linha> mOpcoesDoSub;
    std::map<size_t, std::unique_ptr<PainelDeMenu>> mPaineis;
    std::map<size_t, std::unique_ptr<PainelDeMenu>> mSubmenus;
    PainelDeMenu* mAberto = nullptr;
    PainelDeMenu* mSubAberto = nullptr;
    /// As opcoes da maquina, criadas na primeira vez que se abrem.
    std::unique_ptr<PainelDeOpcoes> mOpcoesDaMaquina;
    bool mNasOpcoes = false;
    /// As barras, as setas e o cadeado, por cima do painel; e o numero de cada barra.
    DrawLinhasComponent* mDesenho = nullptr;
    std::vector<Actor*> mNumerosDasBarras;
    /// O arco-iris anda; o cadeado em que o aluno bateu treme ('mTremor' segundos, na linha 'mTremeEm'
    /// - do submenu, se 'mTremeNoSub').
    float mBrilho = 0.0f;
    float mTremor = 0.0f;
    int mTremeEm = -1;
    bool mTremeNoSub = false;

    Pausa::Menu mMenu;
    LeitorDoMenu mLeitor;
    /// A contagem da volta (Pausa::kRetomada): segundos que faltam, e 0 fora dela.
    float mRetomada = 0.0f;
    Actor* mNumero = nullptr;

    /// Por cima de tudo: a faixa da nota vai ate 304.
    static constexpr int kOrdem = 900;
    static constexpr float kTremorDoCadeado = 0.35f;
};
