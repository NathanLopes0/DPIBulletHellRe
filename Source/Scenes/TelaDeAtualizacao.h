//
// A telinha que atualiza o jogo ao abrir.
//

#pragma once

#include <memory>
#include <string>

#include "Scene.h"
#include "../Entrada/Borda.h"
#include "../Motor/Gabinete.h"

class Actor;
class Atualizador;
class DrawRodapeComponent;
class Font;
class ProgressBarComponent;

/// Aparece antes do menu, so quando ha uma versao nova (Atualizador). Baixa, mostra quanto falta e, no
/// fim, fecha o jogo para o atualizador trocar os arquivos e abri-lo de novo. O Botao 2 e o ESC pulam
/// a atualizacao; se ela falha ou para no meio, o jogo segue na versao que tem.
class TelaDeAtualizacao : public Scene {
public:
    explicit TelaDeAtualizacao(Game* game);
    ~TelaDeAtualizacao() override;

    void Load() override;
    void OnProcessInput(const Uint8* keyState) override;
    void OnUpdate(float deltaTime) override;

private:
    enum class Fase { Baixando, Abrindo, Falhou, Saindo };

    void Baixar(float deltaTime);
    void Falhar();
    /// Para a primeira tela do jogo, na versao que esta na pasta.
    void Seguir();
    void Dizer(const std::string& texto);

    Atualizador& mAtualizador;
    std::unique_ptr<Font> mFonte;
    Actor* mAndamento = nullptr;
    ProgressBarComponent* mBarra = nullptr;
    DrawRodapeComponent* mRodape = nullptr;

    Fase mFase = Fase::Baixando;
    long long mBaixados = 0;
    /// Ha quanto tempo o download nao anda, e ha quanto tempo ele chegou inteiro e e preparado.
    Gabinete::Contagem mParado;
    Gabinete::Contagem mPreparando;
    /// O aviso que fica um instante na tela.
    Gabinete::Contagem mAviso;

    Borda mBordaPular{true};
};
