//
// A musica de fundo da luta.
//

#include "MusicaDaBatalha.h"

#include <SDL_log.h>

#include "../../Attacks/FasesDeAtaqueArquivo.h"
#include "../../Curso/Materias.h"

void MusicaDaBatalha::Comecar(const Materias::Materia* materia, const Materias::Musica& daProva,
                              const FasesDaProva& fases) {
    if (!mAudio) return;
    const Materias::Musica musica = Materias::MusicaDaBatalha(materia, daProva);
    mMusica = mAudio->PlaySound(musica.arquivo, true);
    if (mMusica.IsValid()) {
        SDL_Log("BATALHA: tocando %s.", musica.arquivo.c_str());
        mAcompanha = musica.porFase;
        if (mAcompanha && materia) mUltimoAcorde = DuracaoDaLutaInteira(materia->chefe, fases);
    } else if (musica.arquivo != Materias::kMusicaPadrao) {
        SDL_Log("BATALHA: a musica %s nao tocou; vai a de sempre.", musica.arquivo.c_str());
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
    if (!mAcompanha || mNoUltimoAcorde) return;
    mNoUltimoAcorde = true;
    mAudio->LevarA(mMusica, mUltimoAcorde);
}

void MusicaDaBatalha::AoMudarDeFase(const float duracao) {
    // Quem ja esta no ultimo acorde fica nele: a luta que acaba nao o recomeca.
    if (!mAcompanha || mNoUltimoAcorde) return;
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
