//
// A musica das telas, fora da luta.
//

#include "MusicaDasTelas.h"

#include <SDL_log.h>

#include "../Curso/Materias.h"

namespace {
    /// Enquanto a prova final do semestre espera (Ferramentas/musicas/convite_gamer.py).
    constexpr const char* kDaProvaGamer = "convite_gamer.ogg";

    /// As telas em que ela comeca, se ainda nao toca.
    bool ComecaEm(const Scene::SceneType cena) {
        return cena == Scene::SceneType::StageSelect || cena == Scene::SceneType::Semestre ||
               cena == Scene::SceneType::Aprendizado || cena == Scene::SceneType::EscolhaLivre;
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
            case Scene::SceneType::Poderes:
                return true;
            default:
                return false;
        }
    }
}

void MusicaDasTelas::TrocarDeCena(const Scene::SceneType nova, const bool provaGamer) {
    const char* qual = provaGamer ? kDaProvaGamer : Materias::kMusicaDaSelecao;
    const bool comeca = ComecaEm(nova);
    if ((!comeca && !SegueEm(nova)) || mQual != qual) mMusica.Reset();
    mAudio.StopAllSounds(mMusica);
    if (comeca && !mAudio.NoAr(mMusica)) Tocar(qual);
}

void MusicaDasTelas::Calar() {
    if (mAudio.NoAr(mMusica)) mAudio.StopSound(mMusica);
    mMusica.Reset();
}

void MusicaDasTelas::TocarAProvaGamer() {
    Calar();
    Tocar(kDaProvaGamer);
}

void MusicaDasTelas::Tocar(const char* qual) {
    mQual = qual;
    mMusica = mAudio.PlaySound(qual, true);
    if (!mMusica.IsValid()) return;
    mAudio.SetSoundVolume(mMusica, kVolume);
    SDL_Log("TELAS: tocando %s.", qual);
}
