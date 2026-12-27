//
// A musica de fundo da luta.
//

#pragma once

#include <string>

#include "../../Motor/AudioSystem.h"
#include "../../Regras/PartesDaMusica.h"

namespace Materias {
    struct Materia;
    struct Musica;
}
struct FasesDaProva;

/// Toca a musica da luta. A que a materia traz ("musica" no materias.json) e a da ultima prova do semestre
/// ("musicaPorFase" no semestre.json) foram compostas para a luta, com uma parte para cada fase, e as duas andam
/// juntas: ela segue o relogio da fase, e a troca de fase a poe no lugar, se um engasgo do computador as separou.
class MusicaDaBatalha {
public:
    /// 'audio' nulo: a maquina nao tem som, e ela nao faz nada.
    explicit MusicaDaBatalha(AudioSystem* audio) : mAudio(audio) {}

    /// Comeca a musica: a que a prova do semestre pede ('daProva'), a da materia ou a de sempre
    /// (Materias::MusicaDaBatalha). 'fases': as que o professor joga nela.
    void Comecar(const Materias::Materia* materia, const Materias::Musica& daProva, const FasesDaProva& fases);

    void Pausar();
    void Retomar();
    /// Tira da pausa, do comeco: depois da marcha da formatura.
    void Recomecar();
    /// Vai para o ultimo acorde, que vem depois da ultima fase: a luta acabou, mesmo sem chegar a ela. E o da
    /// formatura e o de quem passa na ultima prova do semestre. Se ela ja esta nele, segue: o motor do jogo o pede
    /// antes, no break (FerreiraMotor.cpp).
    void TocarOUltimoAcorde();

    /// Comecou uma fase de 'duracao' s.
    void AoMudarDeFase(float duracao);

    /// Mais um quadro, em que o relogio da fase ficou parado (Boss::Congelado) ou andou.
    void SeguirORelogio(float deltaTime, bool parado);
    /// Nao ha mais relogio para seguir: a luta acabou, e ela volta ao ritmo dela.
    void Soltar();

private:
    /// O volume dela (de 128): acima do disparo do chefe, que e limitado (LimiteDeSom.h). As musicas saem do
    /// gerador a uns -11 LUFS (Ferramentas/gerar_musicas.py), e aqui descem 3,7 dB.
    static constexpr int kVolume = 84;

    AudioSystem* mAudio;
    SoundHandle mMusica;
    bool mAcompanha = false;      ///< foi composta para esta luta
    double mUltimoAcorde = 0.0;   ///< em que segundo dela ele esta
    bool mNoUltimoAcorde = false; ///< ja foi para ele
    PartesDaMusica mPartes;
    RitmoDaMusica mRitmo;
};
