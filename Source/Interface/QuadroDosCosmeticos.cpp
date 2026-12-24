//
// O que a loja dos cosmeticos diz, e por onde o cursor dela anda.
//

#include "QuadroDosCosmeticos.h"

#include <algorithm>

#include "../Aluno/HorasDoSemestre.h"

namespace QuadroDosCosmeticos {

using HorasDoSemestre::EmHoras;

Estado EstadoDe(const Cosmeticos::Item& item, const int horas, const Cosmeticos::Armario& armario) {
    if (armario.Tem(item.chave)) return armario.Usando(item.lugar) == item.chave ? Estado::EmUso : Estado::Guardado;
    return horas >= item.preco ? Estado::Compravel : Estado::FaltamHoras;
}

std::string NaCelula(const Cosmeticos::Item& item, const Estado estado) {
    if (estado == Estado::EmUso) return "usa";
    if (estado == Estado::Guardado) return "tem";
    return EmHoras(item.preco);
}

std::string Recado(const Cosmeticos::Item& item, const Estado estado, const int horas) {
    switch (estado) {
        case Estado::EmUso:     return "Você está usando. Confirme para tirar.";
        case Estado::Guardado:  return "É seu. Confirme para usar.";
        case Estado::Compravel: return "Custa " + EmHoras(item.preco) + ". Só aparência: não muda a prova.";
        case Estado::FaltamHoras: break;
    }
    const int falta = item.preco - horas;
    return (falta == 1 ? "Falta " : "Faltam ") + EmHoras(falta) + ". Provar é de graça.";
}

Cursor Mover(const Cosmeticos::Catalogo& catalogo, Cursor c, const int lado, const int altura) {
    const int colunas = static_cast<int>(Cosmeticos::kLugares.size());
    c.coluna = ((c.coluna + lado) % colunas + colunas) % colunas;
    const int linhas = static_cast<int>(catalogo.Do(Cosmeticos::kLugares[static_cast<std::size_t>(c.coluna)]).size());
    if (linhas == 0) {
        c.linha = 0;
        return c;
    }
    c.linha = std::min(c.linha, linhas - 1);
    c.linha = ((c.linha + altura) % linhas + linhas) % linhas;
    return c;
}

int Prateleiras(const Cosmeticos::Catalogo& catalogo) {
    std::size_t maior = 1;
    for (const Cosmeticos::Lugar l : Cosmeticos::kLugares) maior = std::max(maior, catalogo.Do(l).size());
    return PrateleiraDe(static_cast<int>(maior) - 1) + 1;
}

std::string AvisoDaPrateleira(const int prateleira, const int quantas) {
    if (quantas <= 1) return "";
    return "Prateleira " + std::to_string(prateleira + 1) + " de " + std::to_string(quantas) +
           (prateleira + 1 < quantas ? ": desça para ver mais" : ": suba para voltar");
}

const Cosmeticos::Item* NoCursor(const Cosmeticos::Catalogo& catalogo, const Cursor c) {
    if (c.coluna < 0 || c.coluna >= static_cast<int>(Cosmeticos::kLugares.size())) return nullptr;
    const auto dela = catalogo.Do(Cosmeticos::kLugares[static_cast<std::size_t>(c.coluna)]);
    return c.linha >= 0 && c.linha < static_cast<int>(dela.size()) ? dela[static_cast<std::size_t>(c.linha)] : nullptr;
}

}
