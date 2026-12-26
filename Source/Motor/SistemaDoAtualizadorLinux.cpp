//
// O que o Atualizador pede ao Linux.
//

#if defined(__linux__)

#include "SistemaDoAtualizador.h"

#include <array>
#include <cerrno>
#include <csignal>
#include <vector>

#include <SDL_log.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

namespace {
    namespace fs = std::filesystem;

    /// O versao.txt tem menos de 300 bytes; uma pagina de verdade nao e ele.
    constexpr size_t kMaiorResposta = 4096;

    /// Abre o bash com estes argumentos, num grupo de processos dele (Parar leva junto o download que o
    /// script abriu, e fechar o terminal nao o leva). 'saida' vira a saida padrao; -1, a do jogo.
    pid_t Abrir(std::vector<std::string> argumentos, const int saida) {
        std::vector<char*> crus;
        crus.reserve(argumentos.size() + 1);
        for (std::string& a : argumentos) crus.push_back(a.data());
        crus.push_back(nullptr);
        const pid_t pid = fork();
        if (pid != 0) return pid;
        setsid();
        if (saida >= 0) dup2(saida, STDOUT_FILENO);
        // Nada do que o jogo tem aberto (a janela, o som) vai junto.
        for (int fd = STDERR_FILENO + 1; fd < 1024; ++fd) close(fd);
        execvp(crus.front(), crus.data());
        _exit(127);
    }
}

namespace SistemaDoAtualizador {

const char* NomeDoScript() { return "atualizar.sh"; }
const char* NomeDoDownload() { return "jogo.tar.gz"; }

fs::path PastaDoJogo() {
    std::error_code ec;
    const fs::path executavel = fs::read_symlink("/proc/self/exe", ec);
    return ec ? fs::path() : executavel.parent_path();
}

std::string BuscarAPublicada(const fs::path& pasta, const int milissegundos) {
    // Pelo script, que usa o curl ou o wget da maquina: o jogo nao leva uma biblioteca de rede.
    std::array<int, 2> cano{};
    if (pipe2(cano.data(), O_CLOEXEC) != 0) return {};
    const std::string segundos = std::to_string((milissegundos + 999) / 1000);
    const pid_t pid = Abrir({"bash", (pasta / "Atualizador" / NomeDoScript()).string(), "--fase", "versao", "--pasta",
                             pasta.string(), "--limite", segundos}, cano[1]);
    close(cano[1]);
    std::string texto;
    if (pid > 0) {
        std::array<char, 1024> pedaco{};
        while (texto.size() <= kMaiorResposta) {
            const ssize_t n = read(cano[0], pedaco.data(), pedaco.size());
            if (n < 0 && errno == EINTR) continue;
            if (n <= 0) break;
            texto.append(pedaco.data(), static_cast<size_t>(n));
        }
    }
    close(cano[0]);
    if (pid <= 0) return {};
    int estado = 0;
    while (waitpid(pid, &estado, 0) < 0 && errno == EINTR) {}
    const bool certo = WIFEXITED(estado) && WEXITSTATUS(estado) == 0;
    return certo && texto.size() <= kMaiorResposta ? texto : std::string();
}

Processo AbrirScript(const fs::path& script, const fs::path& pasta, const char* fase, const bool semestre) {
    std::vector<std::string> argumentos{"bash", script.string(), "--fase", fase, "--pasta", pasta.string(),
                                        "--processo", std::to_string(getpid())};
    if (semestre) argumentos.emplace_back("--semestre");
    const pid_t pid = Abrir(std::move(argumentos), -1);
    if (pid > 0) return pid;
    SDL_Log("ATUALIZACAO: o atualizador nao abriu (erro %d).", errno);
    return kNenhum;
}

std::optional<int> CodigoDeSaida(const Processo processo) {
    // Sem recolher o processo: quem o recolhe e o Soltar, e ate la a pergunta pode se repetir.
    siginfo_t como{};
    if (waitid(P_PID, static_cast<id_t>(processo), &como, WEXITED | WNOHANG | WNOWAIT) != 0) return 1;
    if (como.si_pid == 0) return std::nullopt;
    return como.si_code == CLD_EXITED ? como.si_status : 1;
}

void Parar(const Processo processo) {
    const auto pid = static_cast<pid_t>(processo);
    if (kill(-pid, SIGKILL) != 0) kill(pid, SIGKILL);
    siginfo_t como{};
    while (waitid(P_PID, static_cast<id_t>(pid), &como, WEXITED | WNOWAIT) != 0 && errno == EINTR) {}
}

void Soltar(const Processo processo) { waitpid(static_cast<pid_t>(processo), nullptr, WNOHANG); }

void PassarAFrente() {}

long long Tamanho(const fs::path& arquivo) {
    std::error_code ec;
    const auto tamanho = fs::file_size(arquivo, ec);
    return ec ? 0 : static_cast<long long>(tamanho);
}

}

#endif
