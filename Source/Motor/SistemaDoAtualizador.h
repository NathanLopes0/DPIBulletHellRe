//
// O que o Atualizador pede ao sistema: a rede, os processos e a pasta do jogo.
//

#pragma once

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>

/// Um .cpp por sistema (SistemaDoAtualizadorWindows.cpp e SistemaDoAtualizadorLinux.cpp).
namespace SistemaDoAtualizador {
    namespace fs = std::filesystem;

    /// O script aberto: um HANDLE no Windows, o pid no Linux.
    using Processo = std::intptr_t;
    constexpr Processo kNenhum = 0;

    /// O script dentro de Atualizador/, e o arquivo que ele baixa na pasta de trabalho.
    const char* NomeDoScript();
    const char* NomeDoDownload();

    /// A pasta do executavel; vazia se o sistema nao disse.
    fs::path PastaDoJogo();

    /// O versao.txt publicado, ou vazio se nao deu. Demora: e para uma thread propria.
    std::string BuscarAPublicada(const fs::path& pasta, int milissegundos);

    /// Abre o script numa das fases dele, sem janela. kNenhum se nao abriu.
    Processo AbrirScript(const fs::path& script, const fs::path& pasta, const char* fase, bool semestre);
    /// O codigo com que o script terminou, ou nullopt enquanto ele anda.
    std::optional<int> CodigoDeSaida(Processo processo);
    void Parar(Processo processo);
    /// Esquece o processo; se ele ainda anda, continua sozinho.
    void Soltar(Processo processo);

    /// Este jogo vai sair, e a janela da frente passa a ser a do proximo.
    void PassarAFrente();

    /// O tamanho de um arquivo que outro processo esta escrevendo; zero se ele nao existe.
    long long Tamanho(const fs::path& arquivo);
}
