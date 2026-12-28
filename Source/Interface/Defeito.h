//
// O desenho com defeito: as faixas fora do lugar, as cores separadas, os pixels sem textura e o texto corrompido.
//

#pragma once

#include <cstdint>
#include <string>
#include <vector>

/// As copias de quem joga na Fase Final da INF 216 sairam erradas da area de transferencia, e e assim que elas se
/// desenham (DrawCopiaComponent). O que muda com 'forca' (0 a 1) e quanto; o que muda com a semente e como: a mesma
/// semente da sempre o mesmo defeito, sem tocar no sorteio da luta.
namespace Defeito {

    /// A semente da copia 'k' em 'relogio': outra kPorSegundo vezes por segundo.
    constexpr float kPorSegundo = 14.0f;
    std::uint32_t Semente(int k, float relogio);
    /// De quando em quando a copia 'k' falha sozinha: quanto, de 0 (inteira) a 1, em 'relogio'.
    float Tique(int k, float relogio);

    /// Uma faixa do desenho, do alto ('de') ao pe ('ate'), de 0 a 1, que sai 'fora' larguras dele para o lado.
    struct Faixa {
        enum class Cor { Desenho, Ciano, Magenta };
        float de = 0.0f;
        float ate = 1.0f;
        float fora = 0.0f;
        Cor cor = Cor::Desenho;   ///< as que perderam a textura sao so a silhueta, de uma cor
    };
    /// Juntas elas cobrem o desenho inteiro. A que passa pelo meio, onde esta o que machuca, quase nao sai do lugar.
    constexpr float kMaximoDeFora = 0.34f;
    constexpr float kForaNoMeio = 0.10f;
    std::vector<Faixa> Faixas(float forca, std::uint32_t semente);
    /// Quantas larguras o ciano vai para um lado, e o magenta para o outro.
    float Separacao(float forca, std::uint32_t semente);

    /// Um pedaco sem textura, o xadrez de magenta e preto: onde, de 0 a 1 do desenho, e o lado, em alturas dele.
    struct SemTextura {
        float x = 0.0f;
        float y = 0.0f;
        float lado = 0.0f;
    };
    std::vector<SemTextura> Buracos(float forca, std::uint32_t semente);

    /// O texto com algumas letras trocadas por lixo: 'quanto' e a chance de cada uma. O tamanho, em letras, nao muda.
    std::string Corromper(const std::string& texto, float quanto, std::uint32_t semente);
}
