//
// A hora do sistema, isolada num lugar so.
//

#include "Relogio.h"

#include <cstdio>

namespace Relogio {

namespace {
    /// O instante em hora local; falso se o relogio do sistema nao responder.
    bool EmHoraLocal(const std::time_t instante, std::tm& local) {
#ifdef _WIN32
        return localtime_s(&local, &instante) == 0;
#else
        return localtime_r(&instante, &local) != nullptr;
#endif
    }
}

std::string Formatar(const std::time_t instante) {

    std::tm local{};
    if (!EmHoraLocal(instante, local)) return "";

    char buffer[32];
    const int escritos = std::snprintf(buffer, sizeof(buffer),
                                       "%04d-%02d-%02d %02d:%02d:%02d",
                                       local.tm_year + 1900, local.tm_mon + 1, local.tm_mday,
                                       local.tm_hour, local.tm_min, local.tm_sec);

    if (escritos <= 0 || escritos >= static_cast<int>(sizeof(buffer))) return "";
    return buffer;
}

std::string Agora() {
    return Formatar(std::time(nullptr));
}

int Mes(const std::time_t instante) {
    std::tm local{};
    return EmHoraLocal(instante, local) ? local.tm_mon + 1 : 0;
}

int Ano(const std::time_t instante) {
    std::tm local{};
    return EmHoraLocal(instante, local) ? local.tm_year + 1900 : 0;
}

int DiaDoMes(const std::time_t instante) {
    std::tm local{};
    return EmHoraLocal(instante, local) ? local.tm_mday : 0;
}

}
