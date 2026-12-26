//
// Created by Claude on 17/11/2026.
//

#include "Manches.h"

#include <algorithm>
#include <fstream>
#include <sstream>

#include "Controles.h"

namespace {
    /// Que controle e este: o SDL diz, e o nome e o fabricante completam o que ele nao sabe. O gabinete
    /// compila com um SDL mais velho, que conhece menos tipos.
    Painel::Jeito JeitoDoControle(const int indice, SDL_Joystick* j) {
        using Painel::Jeito;
#if SDL_VERSION_ATLEAST(2, 0, 12)
        switch (SDL_GameControllerTypeForIndex(indice)) {
            case SDL_CONTROLLER_TYPE_XBOX360: return Jeito::Xbox360;
            case SDL_CONTROLLER_TYPE_XBOXONE: return Jeito::Xbox;
            case SDL_CONTROLLER_TYPE_PS3: return Jeito::PS3;
            case SDL_CONTROLLER_TYPE_PS4: return Jeito::PS4;
            case SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_PRO: return Jeito::Nintendo;
#if SDL_VERSION_ATLEAST(2, 0, 14)
            case SDL_CONTROLLER_TYPE_PS5: return Jeito::PS5;
#endif
            default: break;
        }
#else
        (void)indice;
#endif
        const char* nome = SDL_JoystickName(j);
        return Controles::Reconhecer(SDL_JoystickGetVendor(j), SDL_JoystickGetProduct(j), nome ? nome : "");
    }

    /// O direcional do controle, como um hat.
    Uint8 Direcional(SDL_GameController* c) {
        const auto lado = [&](const SDL_GameControllerButton b, const int bit) { return SDL_GameControllerGetButton(c, b) ? bit : 0; };
        return static_cast<Uint8>(lado(SDL_CONTROLLER_BUTTON_DPAD_UP, SDL_HAT_UP) | lado(SDL_CONTROLLER_BUTTON_DPAD_DOWN, SDL_HAT_DOWN) |
                                  lado(SDL_CONTROLLER_BUTTON_DPAD_LEFT, SDL_HAT_LEFT) |
                                  lado(SDL_CONTROLLER_BUTTON_DPAD_RIGHT, SDL_HAT_RIGHT));
    }

    /// O L2, a partir da metade do curso.
    Uint8 GatilhoApertado(SDL_GameController* c) {
        return SDL_GameControllerGetAxis(c, SDL_CONTROLLER_AXIS_TRIGGERLEFT) > SDL_JOYSTICK_AXIS_MAX / 2 ? 1 : 0;
    }

    const char* NomeDoJeito(const Painel::Jeito jeito) {
        switch (jeito) {
            case Painel::Jeito::PS3:      return "PlayStation 3";
            case Painel::Jeito::PS4:      return "PlayStation 4";
            case Painel::Jeito::PS5:      return "PlayStation 5";
            case Painel::Jeito::Xbox360:  return "Xbox 360";
            case Painel::Jeito::Xbox:     return "Xbox";
            case Painel::Jeito::Nintendo: return "Nintendo";
            case Painel::Jeito::SoOPainel:
            case Painel::Jeito::ComATecla:
                break;
        }
        return "sem marca";
    }
}

void Manches::Carregar(const std::string& caminho, const bool noGabinete) {
    mNoGabinete = noGabinete;
    std::ifstream arquivo(caminho);
    if (!arquivo) {
        SDL_Log("MANCHE: sem %s; o primeiro joystick e o jogador 1 e o segundo, o jogador 2.", caminho.c_str());
        mConfiguracao = MapaDoManche::Padrao();
        return;
    }
    std::stringstream texto;
    texto << arquivo.rdbuf();
    std::vector<std::string> problemas;
    mConfiguracao = MapaDoManche::Ler(texto.str(), &problemas);
    for (const std::string& p : problemas) SDL_Log("MANCHE: %s: %s; fica o padrao.", caminho.c_str(), p.c_str());
}

int Manches::Indice(const SDL_JoystickID id) const {
    for (size_t i = 0; i < mAbertos.size(); ++i) {
        if (mAbertos[i].id == id) return static_cast<int>(i);
    }
    return -1;
}

int Manches::DonoDe(const int dispositivo) const {
    for (size_t p = 0; p < mConfiguracao.posicoes.size(); ++p) {
        if (mConfiguracao.posicoes[p].dispositivo == dispositivo) return static_cast<int>(p);
    }
    return -1;
}

void Manches::Usou(const int dispositivo) {
    if (const int dono = DonoDe(dispositivo); dono >= 0) mNoControle[static_cast<size_t>(dono)] = true;
}

void Manches::UsouOTeclado(const SDL_Scancode tecla) {
    for (size_t p = 0; p < mNoControle.size(); ++p) {
        const Painel::Jogador quem = Painel::kJogadores[p];
        bool dele = tecla == Painel::TeclaDoFoco(quem);
        for (const Painel::Direcao d : Painel::kDirecoes) dele = dele || tecla == Painel::Tecla(quem, d);
        for (const Painel::Botao b : Painel::kBotoes) dele = dele || tecla == Painel::Tecla(quem, b);
        for (const Painel::Sistema s : Painel::kSistemas) dele = dele || tecla == Painel::Tecla(quem, s);
        if (dele) mNoControle[p] = false;
    }
}

Painel::Jeito Manches::JeitoDe(const Painel::Jogador quem) const {
    const size_t p = quem == Painel::Jogador::Dois ? 1 : 0;
    const int dispositivo = mConfiguracao.posicoes[p].dispositivo;
    if (!mNoControle[p] || dispositivo < 0 || static_cast<size_t>(dispositivo) >= mAbertos.size()) return Painel::Jeito::ComATecla;
    return mAbertos[static_cast<size_t>(dispositivo)].jeito;
}

void Manches::AoEvento(const SDL_Event& evento) {
    switch (evento.type) {
        case SDL_KEYDOWN:
            if (evento.key.repeat == 0) UsouOTeclado(evento.key.keysym.scancode);
            return;
        case SDL_JOYDEVICEADDED: {
            SDL_Joystick* j = SDL_JoystickOpen(evento.jdevice.which);
            if (!j) {
                SDL_Log("MANCHE: nao consegui abrir o joystick %d: %s", evento.jdevice.which, SDL_GetError());
                return;
            }
            const SDL_JoystickID id = SDL_JoystickInstanceID(j);
            if (Indice(id) >= 0) return;
            Aberto a;
            a.joystick = j;
            a.id = id;
            // Sem o mapa dos botoes no SDL seguem os numeros do painel.json, e a tela nao promete um botao que
            // pode ser outro.
            if (!mNoGabinete && SDL_IsGameController(evento.jdevice.which)) {
                a.controle = SDL_GameControllerOpen(evento.jdevice.which);
                if (a.controle) a.jeito = JeitoDoControle(evento.jdevice.which, j);
            }
            a.lados.assign(static_cast<size_t>(std::max(0, SDL_JoystickNumAxes(j))), 0);
            mAbertos.push_back(a);
            const char* nome = SDL_JoystickName(j);
            SDL_Log("MANCHE: joystick %d ligado: \"%s\" (%d eixos, %d direcionais, %d botoes)",
                    static_cast<int>(mAbertos.size()) - 1, nome ? nome : "sem nome", SDL_JoystickNumAxes(j),
                    SDL_JoystickNumHats(j), SDL_JoystickNumButtons(j));
            SDL_Log("MANCHE: joystick %d e um controle %s", static_cast<int>(mAbertos.size()) - 1, NomeDoJeito(a.jeito));
            if (a.controle) Usou(static_cast<int>(mAbertos.size()) - 1);
            return;
        }
        case SDL_JOYDEVICEREMOVED: {
            const int i = Indice(evento.jdevice.which);
            if (i < 0) return;
            if (SDL_GameController* c = mAbertos[static_cast<size_t>(i)].controle) SDL_GameControllerClose(c);
            SDL_JoystickClose(mAbertos[static_cast<size_t>(i)].joystick);
            mAbertos.erase(mAbertos.begin() + i);
            SDL_Log("MANCHE: joystick %d desligado", i);
            return;
        }
        case SDL_JOYBUTTONDOWN: {
            const int dispositivo = Indice(evento.jbutton.which);
            const int botao = evento.jbutton.button;
            const bool diagnostico = Diagnosticar();
            if (diagnostico) SDL_Log("MANCHE: joystick %d, botao %d", dispositivo, botao);
            Usou(dispositivo);
            // No controle reconhecido o numero cru do botao nao diz nada: o START e o SELECT saem da leitura.
            if (dispositivo >= 0 && Reconhecido(mAbertos[static_cast<size_t>(dispositivo)])) return;
            for (const Painel::Sistema s : Painel::kSistemas) {
                const int dono = MapaDoManche::DonoDoSistema(mConfiguracao, dispositivo, botao, s);
                if (dono < 0) continue;
                mPulsos.push_back(Pulso{Painel::Tecla(Painel::kJogadores[dono], s), kQuadrosDoPulso});
                if (diagnostico) {
                    SDL_Log("MANCHE: o botao %d do joystick %d e o %s do jogador %d", botao, dispositivo,
                            Painel::Nome(s), dono + 1);
                }
            }
            return;
        }
        case SDL_JOYHATMOTION: {
            if (evento.jhat.value != SDL_HAT_CENTERED) Usou(Indice(evento.jhat.which));
            if (evento.jhat.value != SDL_HAT_CENTERED && Diagnosticar()) {
                SDL_Log("MANCHE: joystick %d, direcional %d = %s%s%s%s", Indice(evento.jhat.which), evento.jhat.hat,
                        (evento.jhat.value & SDL_HAT_UP) ? "cima " : "", (evento.jhat.value & SDL_HAT_DOWN) ? "baixo " : "",
                        (evento.jhat.value & SDL_HAT_LEFT) ? "esquerda " : "", (evento.jhat.value & SDL_HAT_RIGHT) ? "direita " : "");
            }
            return;
        }
        case SDL_JOYAXISMOTION: {
            // So quando o eixo atravessa a zona morta: um eixo analogico mandaria centenas por segundo.
            const int i = Indice(evento.jaxis.which);
            if (i < 0) return;
            std::vector<int>& lados = mAbertos[static_cast<size_t>(i)].lados;
            if (evento.jaxis.axis >= lados.size()) return;
            const float v = static_cast<float>(evento.jaxis.value) / 32767.0f;
            const int lado = v >= mConfiguracao.zonaMorta ? 1 : (v <= -mConfiguracao.zonaMorta ? -1 : 0);
            if (lado == lados[evento.jaxis.axis]) return;
            lados[evento.jaxis.axis] = lado;
            // So os eixos do manche: o gatilho de um controle em repouso ja esta numa ponta.
            if (const int dono = DonoDe(i); lado != 0 && dono >= 0) {
                const MapaDoManche::Posicao& p = mConfiguracao.posicoes[static_cast<size_t>(dono)];
                if (evento.jaxis.axis == p.eixoX || evento.jaxis.axis == p.eixoY) Usou(i);
            }
            if (lado != 0 && Diagnosticar()) SDL_Log("MANCHE: joystick %d, eixo %d %s", i, evento.jaxis.axis, lado > 0 ? "+" : "-");
            return;
        }
        default:
            return;
    }
}

bool Manches::Diagnosticar() {
    if (mDiagnosticos >= kDiagnosticosNoMaximo) return false;
    ++mDiagnosticos;
    if (mDiagnosticos == kDiagnosticosNoMaximo) {
        SDL_Log("MANCHE: %d toques no log; o diagnostico para aqui ate o jogo abrir de novo.", kDiagnosticosNoMaximo);
    }
    return true;
}

MapaDoManche::Leitura Manches::Ler(const Aberto& aberto) const {
    MapaDoManche::Leitura l;
    SDL_GameController* c = aberto.controle;
    if (Reconhecido(aberto)) {
        // Na ordem de MapaDoManche::DoControle.
        for (const auto e : {SDL_CONTROLLER_AXIS_LEFTX, SDL_CONTROLLER_AXIS_LEFTY}) l.eixos.push_back(SDL_GameControllerGetAxis(c, e));
        for (int b = SDL_CONTROLLER_BUTTON_A; b <= SDL_CONTROLLER_BUTTON_START; ++b) {
            l.botoes.push_back(SDL_GameControllerGetButton(c, static_cast<SDL_GameControllerButton>(b)));
        }
        l.hats.push_back(Direcional(c));
        l.botoes.push_back(GatilhoApertado(c));
        return l;
    }
    SDL_Joystick* j = aberto.joystick;
    for (int e = 0; e < SDL_JoystickNumAxes(j); ++e) l.eixos.push_back(SDL_JoystickGetAxis(j, e));
    for (int h = 0; h < SDL_JoystickNumHats(j); ++h) l.hats.push_back(SDL_JoystickGetHat(j, h));
    for (int b = 0; b < SDL_JoystickNumButtons(j); ++b) l.botoes.push_back(SDL_JoystickGetButton(j, b));
    return l;
}

void Manches::Apertar(Uint8* teclado, const int quantasTeclas) {
    for (Pulso& p : mPulsos) {
        if (teclado && p.tecla > SDL_SCANCODE_UNKNOWN && p.tecla < quantasTeclas) teclado[p.tecla] = 1;
        --p.quadros;
    }
    mPulsos.erase(std::remove_if(mPulsos.begin(), mPulsos.end(), [](const Pulso& p) { return p.quadros <= 0; }),
                  mPulsos.end());
    if (mAbertos.empty()) return;
    for (size_t p = 0; p < mConfiguracao.posicoes.size(); ++p) {
        const MapaDoManche::Posicao& posicao = mConfiguracao.posicoes[p];
        if (posicao.dispositivo < 0 || static_cast<size_t>(posicao.dispositivo) >= mAbertos.size()) continue;
        const Aberto& aberto = mAbertos[static_cast<size_t>(posicao.dispositivo)];
        const bool reconhecido = Reconhecido(aberto);
        // Um controle e de um jogador so, mesmo que o painel.json de as duas posicoes ao mesmo encoder.
        if (reconhecido && DonoDe(posicao.dispositivo) != static_cast<int>(p)) continue;
        MapaDoManche::Leitura leitura = Ler(aberto);
        MapaDoManche::Posicao daqui = reconhecido ? MapaDoManche::DoControle(posicao.dispositivo) : posicao;
        if (aberto.controle && !reconhecido) {
            // O controle sem marca, com os numeros do painel.json: o direcional e o L2 vem do mapa do SDL.
            daqui.hat = static_cast<int>(leitura.hats.size());
            leitura.hats.push_back(static_cast<Uint8>(Direcional(aberto.controle) |
                                                      (posicao.hat >= 0 && posicao.hat < daqui.hat ? leitura.hats[static_cast<size_t>(posicao.hat)] : 0)));
            daqui.focoTambem = static_cast<int>(leitura.botoes.size());
            leitura.botoes.push_back(GatilhoApertado(aberto.controle));
        }
        // O gatilho e um eixo, e nao passa pelo evento de botao.
        if (daqui.focoTambem >= 0 && leitura.botoes[static_cast<size_t>(daqui.focoTambem)] != 0) mNoControle[p] = true;
        MapaDoManche::Apertar(leitura, daqui, mConfiguracao.zonaMorta, Painel::kJogadores[p], teclado, quantasTeclas);
    }
}

void Manches::Fechar() {
    for (const Aberto& a : mAbertos) {
        if (a.controle) SDL_GameControllerClose(a.controle);
        SDL_JoystickClose(a.joystick);
    }
    mAbertos.clear();
}
