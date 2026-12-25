//
// O que o Atualizador pede ao Windows.
//

#if defined(_WIN32)

#include "SistemaDoAtualizador.h"

#include <SDL_log.h>

#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <winhttp.h>

namespace {
    /// Onde a versao publicada esta: a mesma pagina do atualizar.ps1.
    constexpr const wchar_t* kServidor = L"github.com";
    constexpr const wchar_t* kVersaoPublicada =
        L"/NathanLopes0/DPIBulletHellRe/releases/download/teste-semestre/versao.txt";

    /// O versao.txt tem menos de 200 bytes; uma pagina de verdade nao e ele.
    constexpr size_t kMaiorResposta = 4096;

    /// Fecha um handle do WinHTTP ao sair.
    struct Conexao {
        HINTERNET h;
        explicit Conexao(const HINTERNET aberto) : h(aberto) {}
        ~Conexao() { if (h) WinHttpCloseHandle(h); }
        Conexao(const Conexao&) = delete;
        Conexao& operator=(const Conexao&) = delete;
    };

    /// O versao.txt publicado, ou vazio se nao deu.
    std::string Buscar(const int limite) {
        const Conexao sessao(WinHttpOpen(L"DPIBulletHellRe", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,
                                         WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0));
        if (!sessao.h) return {};
        WinHttpSetTimeouts(sessao.h, limite, limite, limite, limite);
        const Conexao servidor(WinHttpConnect(sessao.h, kServidor, INTERNET_DEFAULT_HTTPS_PORT, 0));
        if (!servidor.h) return {};
        const Conexao pedido(WinHttpOpenRequest(servidor.h, L"GET", kVersaoPublicada, nullptr, WINHTTP_NO_REFERER,
                                                WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE | WINHTTP_FLAG_REFRESH));
        if (!pedido.h) return {};
        if (!WinHttpSendRequest(pedido.h, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0)) return {};
        if (!WinHttpReceiveResponse(pedido.h, nullptr)) return {};

        DWORD codigo = 0, tamanho = sizeof(codigo);
        if (!WinHttpQueryHeaders(pedido.h, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                                 WINHTTP_HEADER_NAME_BY_INDEX, &codigo, &tamanho, WINHTTP_NO_HEADER_INDEX)) return {};
        if (codigo != 200) return {};

        std::string texto;
        char pedaco[1024];
        for (;;) {
            DWORD lidos = 0;
            if (!WinHttpReadData(pedido.h, pedaco, sizeof(pedaco), &lidos)) return {};
            if (lidos == 0) return texto;
            texto.append(pedaco, lidos);
            if (texto.size() > kMaiorResposta) return {};
        }
    }
}

namespace SistemaDoAtualizador {

const char* NomeDoScript() { return "atualizar.ps1"; }
const char* NomeDoDownload() { return "jogo.zip"; }

std::string BuscarAPublicada(const fs::path&, const int milissegundos) { return Buscar(milissegundos); }

fs::path PastaDoJogo() {
    std::wstring caminho(32768, L'\0');
    const DWORD n = GetModuleFileNameW(nullptr, caminho.data(), static_cast<DWORD>(caminho.size()));
    if (n == 0 || n >= caminho.size()) return {};
    caminho.resize(n);
    return fs::path(caminho).parent_path();
}

Processo AbrirScript(const fs::path& script, const fs::path& pasta, const char* fase, const bool semestre) {
    wchar_t sistema[MAX_PATH];
    const UINT n = GetSystemDirectoryW(sistema, MAX_PATH);
    if (n == 0 || n >= MAX_PATH) return kNenhum;
    const std::wstring powershell = std::wstring(sistema, n) + L"\\WindowsPowerShell\\v1.0\\powershell.exe";
    // Na raiz de uma unidade ("D:\") a barra final escaparia as aspas que a seguem.
    std::wstring onde = pasta.wstring();
    if (!onde.empty() && onde.back() == L'\\') onde += L'\\';
    const std::string nomeDaFase(fase);
    std::wstring linha = L"\"" + powershell + L"\" -NoProfile -NonInteractive -ExecutionPolicy Bypass -File \"" +
                         script.wstring() + L"\" -Fase " + std::wstring(nomeDaFase.begin(), nomeDaFase.end()) +
                         L" -Pasta \"" + onde + L"\" -Processo " +
                         std::to_wstring(GetCurrentProcessId());
    if (semestre) linha += L" -Semestre";

    STARTUPINFOW inicio{};
    inicio.cb = sizeof(inicio);
    PROCESS_INFORMATION processo{};
    if (!CreateProcessW(powershell.c_str(), linha.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr,
                        pasta.c_str(), &inicio, &processo)) {
        SDL_Log("ATUALIZACAO: o atualizador nao abriu (erro %lu).", GetLastError());
        return kNenhum;
    }
    CloseHandle(processo.hThread);
    return reinterpret_cast<Processo>(processo.hProcess);
}

std::optional<int> CodigoDeSaida(const Processo processo) {
    const auto h = reinterpret_cast<HANDLE>(processo);
    if (WaitForSingleObject(h, 0) == WAIT_TIMEOUT) return std::nullopt;
    DWORD codigo = 1;
    GetExitCodeProcess(h, &codigo);
    return static_cast<int>(codigo);
}

void Parar(const Processo processo) {
    const auto h = reinterpret_cast<HANDLE>(processo);
    TerminateProcess(h, 1);
    WaitForSingleObject(h, 2000);
}

void Soltar(const Processo processo) { CloseHandle(reinterpret_cast<HANDLE>(processo)); }

void PassarAFrente() { AllowSetForegroundWindow(ASFW_ANY); }

long long Tamanho(const fs::path& arquivo) {
    // Pelo arquivo aberto: o tamanho que a pasta mostra so muda quando quem escreve o fecha.
    const HANDLE h = CreateFileW(arquivo.c_str(), FILE_READ_ATTRIBUTES, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                                 nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return 0;
    LARGE_INTEGER tamanho{};
    const bool leu = GetFileSizeEx(h, &tamanho) != 0;
    CloseHandle(h);
    return leu ? tamanho.QuadPart : 0;
}

}

#endif
