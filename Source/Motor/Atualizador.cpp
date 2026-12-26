//
// A atualizacao ao abrir o jogo: a rede, o download e a troca dos arquivos.
//

#include "Atualizador.h"

#ifndef DPI_GABINETE

#include <algorithm>
#include <chrono>
#include <condition_variable>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <sstream>
#include <thread>

#include <SDL_log.h>

#include "SistemaDoAtualizador.h"

namespace {
    namespace fs = std::filesystem;
    namespace Sistema = SistemaDoAtualizador;

    /// Quanto a abertura do jogo espera pela resposta, ao todo. O carregamento corre junto.
    constexpr auto kEspera = std::chrono::milliseconds(3000);

    fs::path Trabalho(const fs::path& pasta) { return pasta / ".atualizacao"; }
    /// Enquanto ela existe, uma troca nao terminou (o script a cria e a desfaz).
    fs::path Antigo(const fs::path& pasta) { return Trabalho(pasta) / "antigo"; }
    fs::path Script(const fs::path& pasta) { return pasta / "Atualizador" / Sistema::NomeDoScript(); }

    bool Existe(const fs::path& caminho) {
        std::error_code ec;
        return fs::exists(caminho, ec);
    }

    bool NoSemestre(const std::vector<std::string>& argumentos) {
        return std::find(argumentos.begin(), argumentos.end(), "--semestre") != argumentos.end();
    }

    /// Abre o script numa fase que termina abrindo o jogo de novo: este processo vai sair.
    bool PassarAVez(const fs::path& script, const fs::path& pasta, const char* fase, const bool semestre) {
        const Sistema::Processo processo = Sistema::AbrirScript(script, pasta, fase, semestre);
        if (processo == Sistema::kNenhum) return false;
        Sistema::Soltar(processo);
        Sistema::PassarAFrente();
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
    Sistema::Processo script = Sistema::kNenhum;
};

Atualizador::Atualizador(std::unique_ptr<Dentro> dentro) : mDentro(std::move(dentro)) {}

Atualizador::~Atualizador() { Desistir(); }

std::unique_ptr<Atualizador> Atualizador::Comecar(const std::vector<std::string>& argumentos) {
    if (!Atualizacao::DeveProcurar(argumentos)) return nullptr;
    auto dentro = std::make_unique<Dentro>();
    dentro->pasta = Sistema::PastaDoJogo();
    if (dentro->pasta.empty() || !Existe(Script(dentro->pasta))) return nullptr;
    std::ifstream arquivo(dentro->pasta / "versao.txt");
    if (!arquivo.is_open()) return nullptr;
    std::ostringstream texto;
    texto << arquivo.rdbuf();

    dentro->semestre = NoSemestre(argumentos);
    dentro->limite = std::chrono::steady_clock::now() + kEspera;
    try {
        std::thread([busca = dentro->busca, pasta = dentro->pasta] {
            std::string publicada = Sistema::BuscarAPublicada(pasta, static_cast<int>(kEspera.count()));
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
    const fs::path pasta = Sistema::PastaDoJogo();
    if (pasta.empty() || !Existe(Antigo(pasta))) return false;
    // O proprio script pode ser um dos que ja sairam do lugar.
    fs::path script = Script(pasta);
    if (!Existe(script)) script = Script(Antigo(pasta));
    if (!Existe(script)) return false;
    return PassarAVez(script, pasta, "restaurar", NoSemestre(argumentos));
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
    mDentro->script = Sistema::AbrirScript(Script(mDentro->pasta), mDentro->pasta, "baixar", mDentro->semestre);
    return mDentro->script != Sistema::kNenhum;
}

Atualizador::Estado Atualizador::ComoEsta() const {
    if (mDentro->script == Sistema::kNenhum) return Estado::Falhou;
    const std::optional<int> codigo = Sistema::CodigoDeSaida(mDentro->script);
    if (!codigo) return Estado::Baixando;
    return *codigo == 0 ? Estado::Pronta : Estado::Falhou;
}

long long Atualizador::Baixados() const {
    return Sistema::Tamanho(Trabalho(mDentro->pasta) / Sistema::NomeDoDownload());
}

void Atualizador::Desistir() {
    if (mDentro->script == Sistema::kNenhum) return;
    if (!Sistema::CodigoDeSaida(mDentro->script)) Sistema::Parar(mDentro->script);
    Sistema::Soltar(mDentro->script);
    mDentro->script = Sistema::kNenhum;
}

bool Atualizador::Trocar() {
    if (ComoEsta() != Estado::Pronta) return false;
    if (!PassarAVez(Script(mDentro->pasta), mDentro->pasta, "trocar", mDentro->semestre)) return false;
    Sistema::Soltar(mDentro->script);
    mDentro->script = Sistema::kNenhum;
    return true;
}

#else

// O gabinete nao tem rede: nada a procurar.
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
