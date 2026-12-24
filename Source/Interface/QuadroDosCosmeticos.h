//
// O que a loja dos cosmeticos diz, e por onde o cursor dela anda.
//

#pragma once

#include <string>

#include "../Aluno/Cosmeticos.h"

/// Os textos e o cursor da ListaDeCosmeticos, sem SDL: a cena desenha o que sai daqui, e os testes leem o
/// mesmo.
namespace QuadroDosCosmeticos {

    enum class Estado {
        FaltamHoras,   ///< nao tem, e as horas nao pagam
        Compravel,
        Guardado,      ///< tem, e nao usa
        EmUso,
    };
    Estado EstadoDe(const Cosmeticos::Item& item, int horas, const Cosmeticos::Armario& armario);

    /// O que vai ao lado do icone: "3 h", "tem" ou "usa".
    std::string NaCelula(const Cosmeticos::Item& item, Estado estado);
    /// O recado embaixo da piada: "Custa 3 h.", "Faltam 2 h.", "É seu. Confirme para usar."...
    std::string Recado(const Cosmeticos::Item& item, Estado estado, int horas);

    /// A celula da grade: a coluna e o lugar (Cosmeticos::kLugares), e a linha, o item dele.
    struct Cursor {
        int coluna = 0;
        int linha = 0;
    };
    /// Anda 'lado' colunas e 'altura' linhas, dando a volta. Numa coluna mais curta, para na ultima linha dela.
    Cursor Mover(const Cosmeticos::Catalogo& catalogo, Cursor c, int lado, int altura);

    /// Quantas linhas a loja mostra de cada vez: uma prateleira. Passar da ultima linha troca a prateleira
    /// das cinco colunas.
    inline constexpr int kLinhasPorPrateleira = 3;
    [[nodiscard]] constexpr int PrateleiraDe(const int linha) { return linha / kLinhasPorPrateleira; }
    /// Quantas prateleiras a coluna mais comprida enche; no minimo uma.
    int Prateleiras(const Cosmeticos::Catalogo& catalogo);
    /// O que vai embaixo da grade: qual e, de quantas, e para onde ha mais. Vazio com uma so.
    std::string AvisoDaPrateleira(int prateleira, int quantas);
    /// O item do cursor; nulo numa coluna vazia.
    const Cosmeticos::Item* NoCursor(const Cosmeticos::Catalogo& catalogo, Cursor c);
}
