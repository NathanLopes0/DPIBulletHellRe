//
// A leitura de JSON dos arquivos de dados do jogo.
//

#pragma once

#include <algorithm>
#include <string>
#include <vector>

#include "Json.h"

/// Interpreta o texto de um arquivo de dados do jogo.
inline nlohmann::json LerJsonDeDados(const std::string& texto) {
    // Callback excecoes ignora comentarios.
    return nlohmann::json::parse(texto, nullptr, true, /*ignore_comments*/ true);
}

/// O campo 'nome' de 'j', se ele existe e e do tipo certo; senao, 'padrao'.
namespace LeituraDeJson {

    inline std::string Texto(const nlohmann::json& j, const char* nome, const std::string& padrao = "") {
        return (j.contains(nome) && j[nome].is_string()) ? j[nome].get<std::string>() : padrao;
    }

    inline float Numero(const nlohmann::json& j, const char* nome, const float padrao) {
        return (j.contains(nome) && j[nome].is_number()) ? j[nome].get<float>() : padrao;
    }

    inline int Inteiro(const nlohmann::json& j, const char* nome, const int padrao) {
        return (j.contains(nome) && j[nome].is_number_integer()) ? j[nome].get<int>() : padrao;
    }

    inline bool Booleano(const nlohmann::json& j, const char* nome, const bool padrao) {
        return (j.contains(nome) && j[nome].is_boolean()) ? j[nome].get<bool>() : padrao;
    }

    /// Se 'v' e um dos nomes de 'lista': os que o arquivo pode escrever.
    inline bool Contem(const std::vector<std::string>& lista, const std::string& v) {
        return std::find(lista.begin(), lista.end(), v) != lista.end();
    }
}
