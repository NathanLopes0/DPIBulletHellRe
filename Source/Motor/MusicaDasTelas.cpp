//
// A musica das telas, fora da luta.
//

#include "MusicaDasTelas.h"

#include <SDL_log.h>

#include "../Curso/Materias.h"

namespace {
    /// As telas que se abrem da selecao de fases, ou de uma destas, e voltam para ela.
    bool AbreDaSelecao(const Scene::SceneType cena) {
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
                return true;
            default:
                return false;
        }
    }
}

void MusicaDasTelas::TrocarDeCena(const Scene::SceneType nova) {
    const bool naSelecao = nova == Scene::SceneType::StageSelect;
    if (!naSelecao && !AbreDaSelecao(nova)) mMusica.Reset();
    mAudio.StopAllSounds(mMusica);
    if (!naSelecao || mAudio.NoAr(mMusica)) return;

    mMusica = mAudio.PlaySound(Materias::kMusicaDaSelecao, true);
    if (!mMusica.IsValid()) return;
    mAudio.SetSoundVolume(mMusica, kVolume);
    SDL_Log("TELAS: tocando %s.", Materias::kMusicaDaSelecao);
}
