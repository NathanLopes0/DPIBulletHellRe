//
// A formatura nas Quatro Pilastras: a cena de quem passa no TCC, entre a luta e a nota.
//

#pragma once

#include <vector>

#include "Transicao.h"
#include "../Motor/Math.h"

class Progresso;
namespace Materias { struct Lista; }

/// As Quatro Pilastras sao o portal do campus da UFV, em Vicosa: cada uma tem uma palavra do lema e uma
/// luminaria em cima. Quem passa no TCC as atravessa, e do outro lado os professores o esperam:
///   - a luta some em blocos, como numa troca de tela, e a avenida aparece;
///   - a caminhada: o aluno (na dupla, os dois, lado a lado) sobe a avenida, e a cada duas batidas da marcha
///     uma das pilastras acende;
///   - o capelo: o professor do TCC o joga, e ele cai na cabeca;
///   - o diploma: quem orientou o joga (sem orientador, o da primeira materia aprovada), e o aluno o ergue;
///   - a festa: os professores pulam de bracos para cima, com papel picado, e o resultado abre por cima.
/// Tudo e funcao do tempo, em poucos pixels por vez, e as batidas sao as da marcha (formatura.wav, de
/// Ferramentas/gerar_sons.py). Puro: so numeros. Quem desenha e a Scenes/Battle/FormaturaNasPilastras.h.
namespace NasPilastras {

    constexpr int kPilastras = 4;
    /// O lado de um pixel do cenario (px da tela do jogo): o mesmo do desenho dos professores.
    constexpr int kPixel = 2;

    // ---- Os tempos (segundos desde que a luta acabou) ----
    constexpr float kMarcha = 0.35f;                          ///< a musica comeca, com a avenida quase inteira
    constexpr float kBatida = 0.275f;
    constexpr float kChega = kMarcha + 8.0f * kBatida;        ///< dois compassos de caminhada
    constexpr float kCapelo = kChega + 2.0f * kBatida;        ///< ele pousa na cabeca
    constexpr float kDiploma = kCapelo + 2.0f * kBatida;      ///< ele chega nas maos, e a festa comeca
    constexpr float kFim = kDiploma + 5.5f * kBatida;         ///< o resultado abre por cima
    /// O botao pula para o fim daqui em diante: antes, seria o tiro de quem ainda lutava.
    constexpr float kPodePular = 0.8f;

    /// Quanto dos blocos da troca de tela cobre (0 a 1, Transicao::Coberto).
    float Cobertura(float t);
    /// A avenida ja esta por baixo dos blocos: antes, ainda e a luta.
    bool NaAvenida(float t);

    // ---- As pilastras ----
    /// O meio de cada pilastra (x) e o chao delas (y).
    constexpr float kMeioDaTela = 600.0f;
    constexpr float kChaoDasPilastras = 610.0f;
    float XDaPilastra(int k);
    /// Quando a luminaria da pilastra 'k' acende.
    float Acende(int k);
    /// Como ela esta: quem acaba de acender passa um instante num clarao. Na ordem das linhas da folha.
    enum class Luminaria { Apagada, Acesa, Clarao };
    Luminaria LuminariaDe(int k, float t);
    constexpr int kLuminarias = 3;

    // ---- O aluno ----
    /// Onde os pes do aluno 'quem', de 'quantos', estao.
    Vector2 PesDoAluno(int quem, int quantos, float t);
    [[nodiscard]] constexpr bool Andando(const float t) { return t < kChega; }
    /// Quanto ele esta fora do chao: pula com os professores, na batida.
    float PuloDoAluno(float t);

    /// Uma coisa que um professor joga: sai da mao dele em 'sai' e chega em 'chega'.
    struct Arremesso {
        bool voando = false;
        bool chegou = false;
        Vector2 onde;
    };
    Arremesso CapeloEm(float t, const Vector2& mao, const Vector2& cabeca);
    Arremesso DiplomaEm(float t, const Vector2& mao, const Vector2& erguido);

    // ---- Os professores ----
    /// Quem vem: o que joga o capelo (o do TCC), o que joga o diploma (quem orientou) e os outros, pelo
    /// indice da materia, na ordem do curso.
    struct Convidados {
        int capelo = -1;
        int diploma = -1;
        std::vector<int> outros;
    };
    /// Os das materias em que ja passaram: na dupla, basta um dos dois. O de uma materia secreta so vem se todos
    /// passaram nela: a festa nao conta o segredo. Quem orientou vem sempre, porque ja lutou ao lado deles. Sem
    /// orientador ('orientador' < 0), quem joga o diploma e o da primeira materia aprovada, na ordem do curso; quem
    /// so passou no TCC recebe os dois do professor dele ('diploma' igual a 'capelo').
    Convidados Convidar(const Materias::Lista& materias, const std::vector<const Progresso*>& alunos, int tcc,
                        int orientador);

    /// O lugar de um professor: os pes, e se e na fila de tras (desenhada antes).
    struct Lugar {
        Vector2 pes;
        bool atras = false;
    };
    /// Os dois que entregam, dos lados da avenida.
    Lugar LugarDoCapelo();
    Lugar LugarDoDiploma();
    /// O do convidado 'k' (Convidados::outros): do meio para as beiradas, um de cada lado, sem ficar atras
    /// de uma pilastra. Cabem kOutros.
    constexpr int kOutros = 16;
    Lugar LugarDoConvidado(int k);

    /// O que o professor faz: espera, acena para quem vem ou comemora, de bracos para cima.
    enum class Gesto { Esperando, Acenando, Comemorando };
    /// 'k' e o do convidado; os que entregam tem os deles.
    Gesto GestoDoConvidado(int k, float t);
    /// 'osDois': ele joga tambem o diploma.
    Gesto GestoDoCapelo(float t, bool osDois);
    Gesto GestoDoDiploma(float t);
    /// Quanto o professor 'k' esta fora do chao na festa: cada um no tempo dele.
    float PuloDoProfessor(int k, float t);
    constexpr float kMaiorPulo = 30.0f;

    // ---- O papel picado ----
    struct Papel {
        Vector2 onde;
        bool deLado = false;   ///< girando: mais fino
        int cor = 0;           ///< uma de kCoresDoPapel
    };
    constexpr int kPapeis = 90;
    constexpr int kCoresDoPapel = 5;
    /// O que cai na tela aos 't' segundos, numa tela de 'largura' x 'altura'. Comeca com a festa, e nao para
    /// enquanto a cena estiver aberta.
    std::vector<Papel> PapelPicado(float t, float largura, float altura);
}
