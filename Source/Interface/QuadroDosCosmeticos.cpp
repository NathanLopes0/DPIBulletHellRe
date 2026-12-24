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

Cursor Mover(const Cosmeticos::Catalogo& catalogo, Cursor c, int lado, const int altura) {
    const int colunas = static_cast<int>(Cosmeticos::kLugares.size());
    if (c.linha == kNoBotao) lado = 0;
    c.coluna = ((c.coluna + lado) % colunas + colunas) % colunas;
    const int linhas = static_cast<int>(catalogo.Do(Cosmeticos::kLugares[static_cast<std::size_t>(c.coluna)]).size());
    // Uma coluna vazia conta como de uma linha, em que nao ha nada.
    const int casas = std::max(linhas, 1) + 1;
    const int casa = std::min(c.linha, casas - 2) - kNoBotao;
    c.linha = ((casa + altura) % casas + casas) % casas + kNoBotao;
    return c;
}

int Linhas(const Cosmeticos::Catalogo& catalogo) {
    std::size_t maior = 0;
    for (const Cosmeticos::Lugar l : Cosmeticos::kLugares) maior = std::max(maior, catalogo.Do(l).size());
    return static_cast<int>(maior);
}

float Rolagem(const float atual, const int linha, const int linhas, const float alturaDaLinha, const float janela,
              const float espia) {
    const float topo = static_cast<float>(std::max(linha, 0)) * alturaDaLinha;
    const float rolada = std::clamp(atual, topo + alturaDaLinha + espia - janela, topo - espia);
    return std::clamp(rolada, 0.0f, std::max(0.0f, static_cast<float>(linhas) * alturaDaLinha - janela));
}

const Cosmeticos::Item* NoCursor(const Cosmeticos::Catalogo& catalogo, const Cursor c) {
    if (c.coluna < 0 || c.coluna >= static_cast<int>(Cosmeticos::kLugares.size())) return nullptr;
    const auto dela = catalogo.Do(Cosmeticos::kLugares[static_cast<std::size_t>(c.coluna)]);
    return c.linha >= 0 && c.linha < static_cast<int>(dela.size()) ? dela[static_cast<std::size_t>(c.linha)] : nullptr;
}

}
