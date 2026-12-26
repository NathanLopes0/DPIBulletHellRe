//
// Que controle e este.
//

#include "Controles.h"

#include <algorithm>
#include <cctype>

namespace {
    // Os numeros de fabricante do USB.
    constexpr int kSony = 0x054C;
    constexpr int kMicrosoft = 0x045E;
    constexpr int kNintendo = 0x057E;
}

namespace Controles {

    Painel::Jeito Reconhecer(const int fabricante, const int produto, const std::string& nome) {
        using Painel::Jeito;
        std::string n = nome;
        std::transform(n.begin(), n.end(), n.begin(), [](const unsigned char c) { return static_cast<char>(std::tolower(c)); });
        const auto diz = [&](const char* trecho) { return n.find(trecho) != std::string::npos; };

        if (fabricante == kSony) {
            if (produto == 0x0268) return Jeito::PS3;
            if (produto == 0x0CE6 || produto == 0x0DF2) return Jeito::PS5;   // o DualSense e o Edge
            if (produto == 0x05C4 || produto == 0x09CC || produto == 0x0BA0) return Jeito::PS4;   // e o adaptador sem fio
        }
        if (fabricante == kNintendo) {
            // Um Joy-Con sozinho, deitado, nao tem as letras no lugar.
            return produto == 0x2006 || produto == 0x2007 ? Jeito::SoOPainel : Jeito::Nintendo;
        }
        if (diz("dualsense") || diz("ps5")) return Jeito::PS5;
        if (diz("dualshock 4") || diz("ps4")) return Jeito::PS4;
        if (diz("dualshock 3") || diz("sixaxis") || diz("ps3") || diz("playstation(r)3")) return Jeito::PS3;
        if (diz("xbox 360") || diz("x-box 360")) return Jeito::Xbox360;
        if (diz("xbox") || diz("x-box")) return Jeito::Xbox;
        if (diz("nintendo") || diz("switch pro")) return Jeito::Nintendo;
        if (fabricante == kSony) return Jeito::PS4;
        if (fabricante == kMicrosoft) return diz("controller") || diz("gamepad") ? Jeito::Xbox : Jeito::SoOPainel;
        return Jeito::SoOPainel;
    }
}
