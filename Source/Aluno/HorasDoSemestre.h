//
// As horas complementares do Modo Semestre: quanto cada semestre rende e as melhorias que elas compram.
//

#pragma once

#include <array>
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

/// Todo semestre rende horas, o reprovado tambem, e o aluno as gasta em melhorias que ficam na ficha dele
/// e so valem no Modo Semestre (requisitos-semestre.md, S14). Os numeros vem de Assets/semestre.json
/// (Semestre::Regras::horas); quem credita, cobra e aplica e o Game. Puro: nao conhece disco nem SDL.
namespace HorasDoSemestre {

    enum class Melhoria {
        Monitoria,      ///< mais trocas de carta no semestre
        Substitutiva,   ///< refaz uma prova reprovada, uma vez por semestre
        Bolsa,          ///< cada duvida respondida vale um pouco mais
        Atestado,       ///< os primeiros acertos sofridos em cada prova nao tiram nota
        Veterano,       ///< escolhe poder antes da primeira prova
    };
    /// Na ordem da tela.
    constexpr std::array<Melhoria, 5> kTodas{Melhoria::Monitoria, Melhoria::Substitutiva, Melhoria::Bolsa,
                                             Melhoria::Atestado, Melhoria::Veterano};
    constexpr int kNiveis = 3;

    /// A chave, na ficha e no JSON: "monitoria", "substitutiva", "bolsa", "atestado", "veterano".
    const char* Chave(Melhoria m);
    /// A melhoria dessa chave; vazio se nenhuma tem esse nome.
    std::optional<Melhoria> PelaChave(const std::string& chave);
    /// O nome, na tela: "Monitoria", "Prova Substitutiva", "Bolsa de Pesquisa"...
    const char* Nome(Melhoria m);

    /// O nivel do aluno em cada melhoria, de 0 (nao tem) a kNiveis.
    class Niveis {
    public:
        [[nodiscard]] int De(const Melhoria m) const { return mNiveis[static_cast<std::size_t>(m)]; }
        /// Fora de 0 a kNiveis, o mais perto.
        void Por(Melhoria m, int nivel);
        /// Os niveis todos somados: quantas compras ele fez. Zero, joga como quem nunca comprou.
        [[nodiscard]] int Soma() const;

    private:
        std::array<int, kTodas.size()> mNiveis{};
    };

    /// Tudo no ultimo nivel: nao ha mais o que comprar.
    bool TemTodas(const Niveis& niveis);

    /// O que a ficha guarda: as horas por gastar e o que elas ja compraram.
    struct Carteira {
        int horas = 0;
        Niveis niveis;
    };

    // ---- Os numeros (Assets/semestre.json) ----

    /// Um nivel de uma melhoria.
    struct Nivel {
        int preco = 0;
        /// Quanto ela da, de cada uma: as trocas a mais, ate que prova a substitutiva vale, os por cento da
        /// bolsa, quantos acertos o atestado perdoa e quantos poderes o veterano escolhe.
        int valor = 0;
        /// Do Veterano: entre quantas cartas sai cada poder.
        int cartas = 0;
    };

    /// Uma faixa da nota da prova aprovada: de 'de' ate a proxima faixa, a prova rende 'horas' a mais (ou a
    /// menos, se negativo) do que diz o porProva.
    struct Faixa {
        float de = 0.0f;
        int horas = 0;
    };

    /// Os blocos "horas" e "melhorias". Vazia - um arquivo sem eles -, os semestres nao rendem nada.
    struct Tabela {
        std::vector<int> porProva;     ///< quanto rende cada prova aprovada, na ordem do semestre
        int reprovada = 0;             ///< quanto rende a que reprovou sem zerar a nota
        std::vector<Faixa> porNota;    ///< o que a nota da aprovada muda, da menor para a maior; vazio, nada
        int daFinal = 0;               ///< passar na prova final (Semestre::Final), seja com que nota for
        std::array<std::array<Nivel, kNiveis>, kTodas.size()> niveis{};

        [[nodiscard]] bool Vazia() const { return porProva.empty(); }
        /// O nivel 'nivel' (1 a kNiveis) de 'm'; fora disso, um nivel que nao da nada.
        [[nodiscard]] Nivel De(Melhoria m, int nivel) const;
    };

    // ---- Ganhar e gastar ----

    /// Quanto rende a prova 'prova' (0, 1, 2...) com esta nota: a aprovada, as horas dela mais as da faixa da
    /// nota (Tabela::porNota), e sempre mais que a reprovada. A zerada, nada: e a unica que acaba antes do
    /// tempo, e com horas nela perder de proposito renderia mais que jogar. A depois da ultima e a prova final, que
    /// so rende para quem passa.
    int DaProva(const Tabela& tabela, int prova, float nota);
    /// Quanto rende um semestre com estas notas.
    int DoSemestre(const Tabela& tabela, const std::vector<float>& notas);
    /// Quantas dessas perder na prova final leva: metade, e a hora que sobra na divisao fica com quem joga.
    int Perdidas(const Tabela& tabela, const std::vector<float>& notas);

    /// O preco do proximo nivel de 'm'; zero no ultimo, que nao tem proximo.
    int Preco(const Tabela& tabela, const Niveis& niveis, Melhoria m);
    /// Ha proximo nivel, e as horas pagam.
    bool PodeComprar(const Tabela& tabela, const Carteira& carteira, Melhoria m);
    /// As horas ja pagam o proximo nivel de alguma.
    bool PodeComprarAlguma(const Tabela& tabela, const Carteira& carteira);
    /// Compra o proximo nivel de 'm'. Devolve quantas horas custou; zero, sem mudar nada, se nao da.
    int Comprar(const Tabela& tabela, Carteira& carteira, Melhoria m);

    // ---- O que elas fazem ----

    /// O que as melhorias de um aluno valem no semestre dele. Zerado, o semestre de quem nao tem nenhuma.
    struct Efeitos {
        int trocas = 0;            ///< de carta, no semestre inteiro, alem da de cada escolha
        int substitutivaAte = 0;   ///< a ultima prova (1, 2, 3...) que da para refazer; zero, nenhuma
        int bolsa = 0;             ///< por cento a mais no que cada duvida respondida vale
        int perdoados = 0;         ///< em cada prova, quantos dos primeiros acertos sofridos nao tiram nota
        int poderes = 0;           ///< quantos ele escolhe antes da primeira prova
        int cartas = 0;            ///< entre quantas cartas sai cada um deles

        /// O fator do ganho de cada duvida respondida: 1 sem bolsa.
        [[nodiscard]] float Ganho() const { return 1.0f + static_cast<float>(bolsa) / 100.0f; }
        /// Se alguma delas muda a luta, e nao so o que ha entre as provas.
        [[nodiscard]] bool NaLuta() const { return bolsa > 0 || perdoados > 0; }
    };
    Efeitos EfeitosDe(const Tabela& tabela, const Niveis& niveis);
    /// O contrario: os niveis que dao estes efeitos. O semestre guarda so os efeitos, e o aluno pode ter comprado mais
    /// depois de ele comecar.
    Niveis NiveisDe(const Tabela& tabela, const Efeitos& efeitos);

    /// O que 'm' faz no nivel 'nivel' (1 a kNiveis), numa frase inteira, para o recado da tela das melhorias.
    std::string OQueFaz(const Tabela& tabela, Melhoria m, int nivel);
    /// O que 'm' muda, sem dizer quanto: "Trocas de carta a mais por semestre".
    const char* OQueMuda(Melhoria m);
    /// Quanto disso o nivel 'nivel' da, de 0 (quem nao tem) a kNiveis: "nenhuma", "2", "até a 4ª", "+8%".
    std::string Quanto(const Tabela& tabela, Melhoria m, int nivel);

    // ---- Como texto ----

    /// "monitoria:2,atestado:1", na ordem de kTodas; vazio sem nenhuma. E o --melhorias da simulacao.
    std::string Chaves(const Niveis& niveis);
    /// O contrario. "todas" e tudo no ultimo nivel, e uma chave sem numero, o primeiro. O que nao se
    /// entende vai para 'desconhecidas' e nao entra.
    Niveis LerChaves(const std::string& texto, std::vector<std::string>* desconhecidas = nullptr);

    /// "12 h", como a tela as escreve.
    std::string EmHoras(int horas);
}
