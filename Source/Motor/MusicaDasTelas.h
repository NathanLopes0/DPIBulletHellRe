//
// A musica das telas, fora da luta: a da selecao de fases e a de entre as provas do semestre.
//

#pragma once

#include <string>

#include "AudioSystem.h"
#include "../Scenes/Scene.h"

/// A musica calma comeca na selecao de fases - e, no Modo Semestre, na tela das provas ou na escolha do aprendizado,
/// a que vier primeiro depois da luta - e segue nas telas que se abrem dela (o boletim, o ranking, a
/// troca de alunos...), sem recomecar a cada ida e volta. Ela nunca comeca numa dessas: quem chega ao ranking
/// pelo menu ainda o ve em silencio. Nas outras telas ela para, e a luta toca a sua (Battle).
class MusicaDasTelas {
public:
    explicit MusicaDasTelas(AudioSystem& audio) : mAudio(audio) {}

    /// A cena vai trocar para 'nova': todos os sons param, menos a musica, se ela segue la. 'provaGamer': a prova final
    /// do semestre ja se abriu nele, e a musica das telas e a dela.
    void TrocarDeCena(Scene::SceneType nova, bool provaGamer);
    /// Ela para ja: a abertura da prova final (AberturaDaProvaFinal) corta a musica no meio.
    void Calar();
    /// A da prova final comeca, no lugar da outra.
    void TocarAProvaGamer();

private:
    void Tocar(const char* qual);

    /// O volume dela (de 128). Ela ja sai baixa do gerador (Ferramentas/gerar_musicas.py).
    static constexpr int kVolume = 100;

    AudioSystem& mAudio;
    SoundHandle mMusica;
    /// O arquivo dela.
    std::string mQual;
};
