//
// Created by nslop on 04/04/2024.
//

#pragma once

#include <SDL_stdinc.h>
#include <memory>
#include <SDL_rect.h>
#include <vector>

class Actor;
class Game;
class DrawComponent;
class ColliderComponent;

class Scene {
public:
    enum class SceneType
    {
        None,
        MainMenu,
        Identificacao,
        CriacaoDePersonagem,
        EscolhaDoComeco,
        Opcoes,     ///< por cima de qualquer outra, sem troca de cena (Game::AbrirOpcoes)
        Ranking,
        Boletim,
        ComoJogar,
        Atracao,
        EscolhaDaDificuldade,
        StageSelect,
        TrocaDeAlunos,
        EscolhaDoOrientador,
        Battle,
        Semestre,   ///< o Modo Semestre entre as provas, e o fim dele (TelaDoSemestre)
        Poderes,    ///< o que o aluno tem no semestre, em detalhe (TelaDosPoderes)
        Aprendizado,///< a escolha do aprendizado depois de cada prova aprovada (EscolhaDoAprendizado)
        EscolhaLivre,///< a de antes da prova final: um qualquer dos que ainda nao tem (EscolhaLivre)
        Melhorias,  ///< onde se gastam as horas complementares do semestre (TelaDasMelhorias)
        Cosmeticos, ///< e a loja dos cosmeticos, ao lado (TelaDosCosmeticos)
        Atualizacao ///< a versao nova sendo baixada, antes do menu (TelaDeAtualizacao)
    };

    explicit Scene(Game* game, SceneType sceneType);
    virtual ~Scene() = default;
    Scene(const Scene&) = delete;
    Scene& operator=(const Scene&) = delete;

    void ProcessInput(const Uint8* keyState);
    void Update(float deltaTime);

    virtual void Load() = 0;

    [[nodiscard]] Game* GetGame() const { return mGame; }
    [[nodiscard]] SceneType GetType() const { return mType; }
    [[nodiscard]] const std::vector<DrawComponent*>& GetDrawables() const { return mDrawables; }

    Actor* AddActor(std::unique_ptr<Actor> actor);

    void AddDrawable(DrawComponent* drawable);
    void RemoveDrawable(DrawComponent* drawable);

    [[nodiscard]] virtual SDL_FRect GetPlayfieldBounds() const;

    /// A janela do jogo perdeu o foco (alguem foi para outra janela). Por padrao nada acontece; a
    /// batalha pausa (Battle::AoPerderOFoco).
    virtual void AoPerderOFoco() {}

    /// Se a cena esta parada num menu de pausa. No gabinete, uma batalha pausada pode voltar ao
    /// menu sozinha, como as outras telas (Game::AtualizarGabinete).
    [[nodiscard]] virtual bool Pausada() const { return false; }

    /// Se a cena cuida ela mesma do SELECT agora: a luta valendo, que pausa antes de abrir as opcoes
    /// (Battle). Nas outras, o Game abre as opcoes por cima.
    [[nodiscard]] virtual bool CuidaDoSelect() const { return false; }

    /// Quanto a tela inteira esta fora do lugar neste quadro, em px do jogo (Game::GenerateOutput): o tremor do
    /// dano, na batalha.
    [[nodiscard]] virtual SDL_Point TremorDaTela() const { return {0, 0}; }

    /// A ociosidade do gabinete vai tirar o jogo desta cena: o que ela precisa fechar antes.
    virtual void AoSairPorOciosidade() {}

protected:
    // As classes filhas vão dar override nestas para adicionar
    // sua lógica específica. Elas têm um corpo vazio por padrão.
    virtual void OnProcessInput(const Uint8* keyState);
    virtual void OnUpdate(float deltaTime);

    void RemoveDeadActors();

    /// A cena congelada: os atores nao recebem input nem quadro. E a pausa da batalha (Pausa.h).
    bool mAtoresCongelados = false;

    Game* mGame;
    SceneType mType;

    // Atencao a ordem de declaracao abaixo.

    // Lista de observadores para desenho.
    std::vector<DrawComponent*> mDrawables;

    // A cena é dona de todos os atores que vivem nela.
    std::vector<std::unique_ptr<Actor>> mActors;
    std::vector<std::unique_ptr<Actor>> mPendingActors;

    bool mIsUpdatingActors{};
};
