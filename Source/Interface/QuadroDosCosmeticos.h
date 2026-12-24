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

    /// A linha do botao das melhorias, em cima da grade.
    inline constexpr int kNoBotao = -1;
    /// A celula da grade: a coluna e o lugar (Cosmeticos::kLugares), e a linha, o item dele, ou kNoBotao.
    struct Cursor {
        int coluna = 0;
        int linha = 0;
    };
    /// Anda 'lado' colunas e 'altura' linhas, dando a volta e passando pelo botao entre o fim e o comeco. Numa
    /// coluna mais curta, para na ultima linha dela.
    Cursor Mover(const Cosmeticos::Catalogo& catalogo, Cursor c, int lado, int altura);

    /// As linhas da coluna mais comprida.
    int Linhas(const Cosmeticos::Catalogo& catalogo);
    /// Quanto a grade rola (px) para a 'linha' do cursor aparecer inteira, com um pedaco ('espia') da vizinha a
    /// mostra: e ele que diz que ha mais. Rola o minimo a partir de 'atual', e nunca passa das pontas.
    float Rolagem(float atual, int linha, int linhas, float alturaDaLinha, float janela, float espia);
    /// O item do cursor; nulo numa coluna vazia.
    const Cosmeticos::Item* NoCursor(const Cosmeticos::Catalogo& catalogo, Cursor c);
}
