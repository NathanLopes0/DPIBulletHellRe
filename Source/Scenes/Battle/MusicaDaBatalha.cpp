//
// A musica de fundo da luta.
//

#include "MusicaDaBatalha.h"

#include <SDL_log.h>

#include "../../Attacks/FasesDeAtaqueArquivo.h"
#include "../../Curso/Materias.h"
#include "../../Curso/Semestre.h"

void MusicaDaBatalha::Comecar(const Materias::Materia* materia, const Semestre::Etapa* etapa) {
    if (!mAudio) return;
    const bool daEtapa = etapa && !etapa->musica.empty();
    const std::string musica = Materias::MusicaDaBatalha(materia, daEtapa ? etapa->musica : "");
    mMusica = mAudio->PlaySound(musica, true);
    if (mMusica.IsValid()) {
        SDL_Log("BATALHA: tocando %s.", musica.c_str());
        mAcompanha = materia && (daEtapa ? etapa->musicaPorFase : !materia->musica.empty());
        if (mAcompanha) mUltimoAcorde = DuracaoDaLutaInteira(materia->chefe, etapa ? etapa->fasesExtras : 0);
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

void MusicaDaBatalha::SeguirORelogio(const float deltaTime, const bool parado) {
    if (mAcompanha) mAudio->Ritmo(mMusica, mRitmo.Andar(deltaTime, parado));
}

void MusicaDaBatalha::Soltar() {
    if (mAcompanha) mAudio->Ritmo(mMusica, 1.0);
}
