//
// O limite dos efeitos sonoros: quantas copias de um som tocam juntas, e de quanto em quanto. E as
// variacoes do que toca muitas vezes.
//

#pragma once

#include <cstdint>
#include <string>
#include <unordered_map>

/// Um som que toca muitas vezes seguidas - o disparo do professor, o tiro do aluno - vira um
/// barulho continuo que cobre a musica: um chefe que solta uma gota a cada 0,06 s empilharia uma
/// copia na outra. Cada grupo de sons tem um maximo de copias tocando juntas e um intervalo minimo
/// entre dois comecos; o que passa disso nao toca. A musica (o som em laco) nao entra na conta.
namespace LimiteDeSom {
    struct Regra {
        int simultaneos = 3;           ///< copias do grupo tocando juntas, no maximo
        std::uint32_t intervaloMs = 30;   ///< o minimo entre dois comecos do grupo
    };

    /// O padrao de qualquer som: so nao deixa o mesmo som empilhar no mesmo instante.
    constexpr Regra kPadrao{3, 30};
    /// O disparo do professor: duas copias, no maximo, e ao menos 0,11 s entre elas.
    constexpr Regra kDisparo{2, 110};
    /// O tiro do aluno: duas copias (a dupla atira junto), ao menos 0,06 s entre elas.
    constexpr Regra kTiro{2, 60};

    // ---- As variacoes ----

    /// O tiro do aluno e o disparo do professor: em Assets/Sounds, cada um e quatro arquivos quase
    /// iguais, de "tiro1.wav" a "tiro4.wav" (Ferramentas/gerar_sons.py).
    constexpr const char* kSomDoTiro = "tiro";
    constexpr const char* kSomDoDisparo = "disparo";
    constexpr int kVariacoes = 4;

    /// Escolhe a variacao da vez: a mesma amostra, repetida oito vezes por segundo, soa como uma maquina.
    class Rodizio {
    public:
        /// O arquivo da vez de 'nome', de 1 a 'quantas'. Nunca o mesmo duas vezes seguidas.
        std::string Proximo(const std::string& nome, int quantas);

    private:
        struct Vez {
            std::uint32_t sorteio = 0;
            int ultima = 0;
        };
        std::unordered_map<std::string, Vez> mVezes;
    };

    class Controle {
    public:
        /// Se o 'grupo' pode comecar um som em 'agoraMs', com 'tocando' copias dele ainda tocando,
        /// pela 'regra'. Se puder, marca o comeco.
        bool PodeTocar(const std::string& grupo, std::uint32_t agoraMs, int tocando, const Regra& regra);

    private:
        std::unordered_map<std::string, std::uint32_t> mUltimoComeco;
    };
}
