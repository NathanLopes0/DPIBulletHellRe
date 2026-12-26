//
// A musica das telas, fora da luta.
//

#include "MusicaDasTelas.h"

#include <SDL_log.h>

#include "../Curso/Materias.h"

namespace {
    /// As telas em que ela comeca, se ainda nao toca.
    bool ComecaEm(const Scene::SceneType cena) {
        return cena == Scene::SceneType::StageSelect || cena == Scene::SceneType::Semestre ||
               cena == Scene::SceneType::Aprendizado;
    }

    /// As telas que se abrem da selecao de fases, ou da do semestre, ou de uma destas, e voltam para ela.
    bool SegueEm(const Scene::SceneType cena) {
        switch (cena) {
            case Scene::SceneType::Boletim:
            case Scene::SceneType::Ranking:
            case Scene::SceneType::CriacaoDePersonagem:
            case Scene::SceneType::EscolhaDaDificuldade:
            case Scene::SceneType::Melhorias:
            case Scene::SceneType::Cosmeticos:
            case Scene::SceneType::TrocaDeAlunos:
            case Scene::SceneType::EscolhaDoOrientador:
            case Scene::SceneType::Opcoes:
            case Scene::SceneType::Poderes:
                return true;
            default:
                return false;
        }
    }
}

void MusicaDasTelas::TrocarDeCena(const Scene::SceneType nova) {
    const bool comeca = ComecaEm(nova);
    if (!comeca && !SegueEm(nova)) mMusica.Reset();
    mAudio.StopAllSounds(mMusica);
    if (!comeca || mAudio.NoAr(mMusica)) return;

    mMusica = mAudio.PlaySound(Materias::kMusicaDaSelecao, true);
    if (!mMusica.IsValid()) return;
    mAudio.SetSoundVolume(mMusica, kVolume);
    SDL_Log("TELAS: tocando %s.", Materias::kMusicaDaSelecao);
}
