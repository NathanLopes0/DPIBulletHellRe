//
// A musica de fundo da luta.
//

#pragma once

#include <string>

#include "../../Motor/AudioSystem.h"
#include "../../Regras/PartesDaMusica.h"

namespace Materias {
    struct Materia;
}

/// Toca a musica da luta. A que a materia traz ("musica" no materias.json) foi composta para a luta dela, com uma
/// parte para cada fase, e as duas andam juntas: ela para com o relogio da fase, e a troca de fase a poe no lugar,
/// se um engasgo do computador as separou.
class MusicaDaBatalha {
public:
    /// 'audio' nulo: a maquina nao tem som, e ela nao faz nada.
    explicit MusicaDaBatalha(AudioSystem* audio) : mAudio(audio) {}

    /// Comeca a musica: a que a prova do semestre pede ('daProva'), a da materia ou a de sempre
    /// (Materias::MusicaDaBatalha).
    void Comecar(const Materias::Materia* materia, const std::string& daProva);

    void Pausar();
    void Retomar();
    /// Tira da pausa, do comeco: depois da marcha da formatura.
    void Recomecar();
    /// Vai para o ultimo acorde, que vem depois da ultima fase: a luta acabou, mesmo sem chegar a ela.
    void TocarOUltimoAcorde();

    /// Comecou uma fase de 'duracao' s.
    void AoMudarDeFase(float duracao);

    /// O relogio da fase parou (Boss::Congelado), ou anda.
    void SeguirORelogio(bool parado);

private:
    /// O volume dela (de 128): acima do disparo do chefe, que e limitado (LimiteDeSom.h). As musicas saem do
    /// gerador a uns -11 LUFS (Ferramentas/gerar_musicas.py), e aqui descem 3,7 dB.
    static constexpr int kVolume = 84;

    AudioSystem* mAudio;
    SoundHandle mMusica;
    bool mAcompanha = false;      ///< foi composta para esta luta
    double mUltimoAcorde = 0.0;   ///< em que segundo dela ele esta
    PartesDaMusica mPartes;
};
