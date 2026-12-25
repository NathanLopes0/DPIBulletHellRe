//
// A musica de fundo da luta.
//

#include "MusicaDaBatalha.h"

#include <SDL_log.h>

#include "../../Attacks/FasesDeAtaqueArquivo.h"
#include "../../Curso/Materias.h"

void MusicaDaBatalha::Comecar(const Materias::Materia* materia, const std::string& daProva) {
    if (!mAudio) return;
    const std::string musica = Materias::MusicaDaBatalha(materia, daProva);
    mMusica = mAudio->PlaySound(musica, true);
    if (mMusica.IsValid()) {
        SDL_Log("BATALHA: tocando %s.", musica.c_str());
        mAcompanha = materia && musica == materia->musica;
        if (mAcompanha) mUltimoAcorde = DuracaoDaLutaInteira(materia->chefe);
    } else if (musica != Materias::kMusicaPadrao) {
        SDL_Log("BATALHA: a musica %s nao tocou; vai a de sempre.", musica.c_str());
        mMusica = mAudio->PlaySound(Materias::kMusicaPadrao, true);
    }
    mAudio->SetSoundVolume(mMusica, kVolume);
}

void MusicaDaBatalha::Pausar() {
    if (mAudio) mAudio->PauseSound(mMusica);
}

void MusicaDaBatalha::Retomar() {
    if (mAudio) mAudio->ResumeSound(mMusica);
}

void MusicaDaBatalha::Recomecar() {
    if (mAudio) mAudio->LevarA(mMusica, 0.0);
    Retomar();
}

void MusicaDaBatalha::TocarOUltimoAcorde() {
    if (mAcompanha) mAudio->LevarA(mMusica, mUltimoAcorde);
}

void MusicaDaBatalha::AoMudarDeFase(const float duracao) {
    if (!mAcompanha) return;
    const auto onde = mAudio->Onde(mMusica);
    if (!onde) return;
    if (const auto certo = mPartes.Entrar(duracao, *onde)) mAudio->LevarA(mMusica, *certo);
}

void MusicaDaBatalha::SeguirORelogio(const bool parado) {
    if (mAcompanha) mAudio->Segurar(mMusica, parado);
}
