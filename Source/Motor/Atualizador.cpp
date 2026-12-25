//
// A atualizacao ao abrir o jogo: a rede, o download e a troca dos arquivos.
//

#include "Atualizador.h"

#if defined(_WIN32) && !defined(DPI_GABINETE)

#include <algorithm>
#include <chrono>
#include <condition_variable>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <sstream>
#include <thread>

#include <SDL_log.h>

#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <winhttp.h>

namespace {
    namespace fs = std::filesystem;

    /// Onde a versao publicada esta: a mesma pagina do atualizar.ps1.
    constexpr const wchar_t* kServidor = L"github.com";
    constexpr const wchar_t* kVersaoPublicada =
        L"/NathanLopes0/DPIBulletHellRe/releases/download/teste-semestre/versao.txt";

    /// Quanto a abertura do jogo espera pela resposta, ao todo. O carregamento corre junto.
    constexpr auto kEspera = std::chrono::milliseconds(3000);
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
    std::string BuscarAPublicada() {
        const Conexao sessao(WinHttpOpen(L"DPIBulletHellRe", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,
                                         WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0));
        if (!sessao.h) return {};
        const int limite = static_cast<int>(kEspera.count());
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

    /// A pasta do executavel; vazia se o Windows nao disse.
    fs::path PastaDoJogo() {
        std::wstring caminho(32768, L'\0');
        const DWORD n = GetModuleFileNameW(nullptr, caminho.data(), static_cast<DWORD>(caminho.size()));
        if (n == 0 || n >= caminho.size()) return {};
        caminho.resize(n);
        return fs::path(caminho).parent_path();
    }

    fs::path Trabalho(const fs::path& pasta) { return pasta / L".atualizacao"; }
    /// Enquanto ela existe, uma troca nao terminou (atualizar.ps1).
    fs::path Antigo(const fs::path& pasta) { return Trabalho(pasta) / L"antigo"; }
    fs::path Script(const fs::path& pasta) { return pasta / L"Atualizador" / L"atualizar.ps1"; }

    bool Existe(const fs::path& caminho) {
        std::error_code ec;
        return fs::exists(caminho, ec);
    }

    bool NoSemestre(const std::vector<std::string>& argumentos) {
        return std::find(argumentos.begin(), argumentos.end(), "--semestre") != argumentos.end();
    }

    /// Abre o atualizar.ps1 numa das fases dele, sem janela. Devolve o processo, ou nulo.
    HANDLE AbrirScript(const fs::path& script, const fs::path& pasta, const wchar_t* fase, const bool semestre) {
        wchar_t sistema[MAX_PATH];
        const UINT n = GetSystemDirectoryW(sistema, MAX_PATH);
        if (n == 0 || n >= MAX_PATH) return nullptr;
        const std::wstring powershell = std::wstring(sistema, n) + L"\\WindowsPowerShell\\v1.0\\powershell.exe";
        std::wstring linha = L"\"" + powershell + L"\" -NoProfile -NonInteractive -ExecutionPolicy Bypass -File \"" +
                             script.wstring() + L"\" -Fase " + fase + L" -Pasta \"" + pasta.wstring() + L"\" -Processo " +
                             std::to_wstring(GetCurrentProcessId());
        if (semestre) linha += L" -Semestre";

        STARTUPINFOW inicio{};
        inicio.cb = sizeof(inicio);
        PROCESS_INFORMATION processo{};
        if (!CreateProcessW(powershell.c_str(), linha.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr,
                            pasta.c_str(), &inicio, &processo)) {
            SDL_Log("ATUALIZACAO: o atualizador nao abriu (erro %lu).", GetLastError());
            return nullptr;
        }
        CloseHandle(processo.hThread);
        return processo.hProcess;
    }

    /// Abre o script numa fase que termina abrindo o jogo de novo: este processo vai sair, e a janela
    /// da frente passa a ser a do proximo.
    bool PassarAVez(const fs::path& script, const fs::path& pasta, const wchar_t* fase, const bool semestre) {
        const HANDLE processo = AbrirScript(script, pasta, fase, semestre);
        if (!processo) return false;
        CloseHandle(processo);
        AllowSetForegroundWindow(ASFW_ANY);
        return true;
    }

    /// O que a thread da busca e o jogo dividem: ela pode terminar depois de o jogo desistir dela.
    struct Busca {
        std::mutex trava;
        std::condition_variable chegou;
        bool pronta = false;
        std::string texto;
    };
}

struct Atualizador::Dentro {
    fs::path pasta;
    bool semestre = false;
    std::chrono::steady_clock::time_point limite;
    std::shared_ptr<Busca> busca = std::make_shared<Busca>();
    HANDLE script = nullptr;
};

Atualizador::Atualizador(std::unique_ptr<Dentro> dentro) : mDentro(std::move(dentro)) {}

Atualizador::~Atualizador() { Desistir(); }

std::unique_ptr<Atualizador> Atualizador::Comecar(const std::vector<std::string>& argumentos) {
    if (!Atualizacao::DeveProcurar(argumentos)) return nullptr;
    auto dentro = std::make_unique<Dentro>();
    dentro->pasta = PastaDoJogo();
    if (dentro->pasta.empty() || !Existe(Script(dentro->pasta))) return nullptr;
    std::ifstream arquivo(dentro->pasta / L"versao.txt");
    if (!arquivo.is_open()) return nullptr;
    std::ostringstream texto;
    texto << arquivo.rdbuf();

    dentro->semestre = NoSemestre(argumentos);
    dentro->limite = std::chrono::steady_clock::now() + kEspera;
    try {
        std::thread([busca = dentro->busca] {
            std::string publicada = BuscarAPublicada();
            const std::lock_guard<std::mutex> guarda(busca->trava);
            busca->texto = std::move(publicada);
            busca->pronta = true;
            busca->chegou.notify_all();
        }).detach();
    } catch (const std::exception& e) {
        SDL_Log("ATUALIZACAO: nao deu para procurar uma versao nova (%s).", e.what());
        return nullptr;
    }

    std::unique_ptr<Atualizador> atualizador(new Atualizador(std::move(dentro)));
    atualizador->mDaPasta = Atualizacao::Ler(texto.str());
    return atualizador;
}

bool Atualizador::ConsertarTrocaInterrompida(const std::vector<std::string>& argumentos) {
    if (!Atualizacao::DeveProcurar(argumentos)) return false;
    const fs::path pasta = PastaDoJogo();
    if (pasta.empty() || !Existe(Antigo(pasta))) return false;
    // O proprio script pode ser um dos que ja sairam do lugar.
    fs::path script = Script(pasta);
    if (!Existe(script)) script = Script(Antigo(pasta));
    if (!Existe(script)) return false;
    return PassarAVez(script, pasta, L"restaurar", NoSemestre(argumentos));
}

bool Atualizador::HaVersaoNova() {
    {
        std::unique_lock<std::mutex> guarda(mDentro->busca->trava);
        if (!mDentro->busca->chegou.wait_until(guarda, mDentro->limite, [this] { return mDentro->busca->pronta; })) {
            SDL_Log("ATUALIZACAO: a resposta demorou; o jogo segue na versao %s.", mDaPasta.numero.c_str());
            return false;
        }
        mPublicada = Atualizacao::Ler(mDentro->busca->texto);
    }
    const bool nova = Atualizacao::HaNova(mDaPasta, mPublicada);
    SDL_Log("ATUALIZACAO: aqui %s, publicada %s.", mDaPasta.numero.c_str(),
            mPublicada.numero.empty() ? "(sem resposta)" : mPublicada.numero.c_str());
    return nova;
}

bool Atualizador::Baixar() {
    Desistir();
    mDentro->script = AbrirScript(Script(mDentro->pasta), mDentro->pasta, L"baixar", mDentro->semestre);
    return mDentro->script != nullptr;
}

Atualizador::Estado Atualizador::ComoEsta() const {
    if (!mDentro->script) return Estado::Falhou;
    if (WaitForSingleObject(mDentro->script, 0) == WAIT_TIMEOUT) return Estado::Baixando;
    DWORD codigo = 1;
    GetExitCodeProcess(mDentro->script, &codigo);
    return codigo == 0 ? Estado::Pronta : Estado::Falhou;
}

long long Atualizador::Baixados() const {
    // Pelo arquivo aberto: o tamanho que a pasta mostra so muda quando quem escreve o fecha.
    const fs::path zip = Trabalho(mDentro->pasta) / L"jogo.zip";
    const HANDLE arquivo = CreateFileW(zip.c_str(), FILE_READ_ATTRIBUTES, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                                       nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (arquivo == INVALID_HANDLE_VALUE) return 0;
    LARGE_INTEGER tamanho{};
    const bool leu = GetFileSizeEx(arquivo, &tamanho) != 0;
    CloseHandle(arquivo);
    return leu ? tamanho.QuadPart : 0;
}

void Atualizador::Desistir() {
    if (!mDentro->script) return;
    if (WaitForSingleObject(mDentro->script, 0) == WAIT_TIMEOUT) {
        TerminateProcess(mDentro->script, 1);
        WaitForSingleObject(mDentro->script, 2000);
    }
    CloseHandle(mDentro->script);
    mDentro->script = nullptr;
    // Nunca com uma troca pela metade ali dentro: os arquivos de antes estao nela.
    std::error_code ec;
    if (!Existe(Antigo(mDentro->pasta))) fs::remove_all(Trabalho(mDentro->pasta), ec);
}

bool Atualizador::Trocar() {
    if (ComoEsta() != Estado::Pronta) return false;
    if (!PassarAVez(Script(mDentro->pasta), mDentro->pasta, L"trocar", mDentro->semestre)) return false;
    // O que foi baixado agora e do script: o destrutor nao o apaga.
    CloseHandle(mDentro->script);
    mDentro->script = nullptr;
    return true;
}

#else

// Sem versao publicada para este sistema, ou sem rede (o gabinete): nada a procurar.
struct Atualizador::Dentro {};
Atualizador::Atualizador(std::unique_ptr<Dentro> dentro) : mDentro(std::move(dentro)) {}
Atualizador::~Atualizador() = default;
std::unique_ptr<Atualizador> Atualizador::Comecar(const std::vector<std::string>&) { return nullptr; }
bool Atualizador::ConsertarTrocaInterrompida(const std::vector<std::string>&) { return false; }
bool Atualizador::HaVersaoNova() { return false; }
bool Atualizador::Baixar() { return false; }
Atualizador::Estado Atualizador::ComoEsta() const { return Estado::Falhou; }
long long Atualizador::Baixados() const { return 0; }
void Atualizador::Desistir() {}
bool Atualizador::Trocar() { return false; }

#endif
