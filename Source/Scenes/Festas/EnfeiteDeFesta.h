//
// O enfeite de uma data do ano: um por festa, cada um no seu arquivo.
//

#pragma once

#include <memory>

#include "Palco.h"

/// Uma festa desenhada no palco. As contas de onde cada coisa esta vem de Interface/Festejo.h, e aqui fica so
/// o desenho. O construtor poe os textos parados e pede o canto; Desenhar refaz o resto a cada quadro.
class EnfeiteDeFesta {
public:
    explicit EnfeiteDeFesta(Palco& palco) : mPalco(palco) {}
    virtual ~EnfeiteDeFesta() = default;
    EnfeiteDeFesta(const EnfeiteDeFesta&) = delete;
    EnfeiteDeFesta& operator=(const EnfeiteDeFesta&) = delete;

    /// 't': segundos desde que a cena abriu.
    virtual void Desenhar(double t) = 0;

protected:
    Palco& mPalco;
};

/// O enfeite da festa; nulo para o Natal, que e a neve (NeveDeCena).
std::unique_ptr<EnfeiteDeFesta> CriarEnfeite(DatasDoAno::Festa festa, Palco& palco);

std::unique_ptr<EnfeiteDeFesta> CriarAnoNovo(Palco& palco);
std::unique_ptr<EnfeiteDeFesta> CriarCarnaval(Palco& palco);
std::unique_ptr<EnfeiteDeFesta> CriarPascoa(Palco& palco);
std::unique_ptr<EnfeiteDeFesta> CriarPrimeiroDeAbril(Palco& palco);
std::unique_ptr<EnfeiteDeFesta> CriarFestaJunina(Palco& palco);
std::unique_ptr<EnfeiteDeFesta> CriarTuring(Palco& palco);
std::unique_ptr<EnfeiteDeFesta> CriarAniversarioDaUfv(Palco& palco);
std::unique_ptr<EnfeiteDeFesta> CriarDiaDoProgramador(Palco& palco);
std::unique_ptr<EnfeiteDeFesta> CriarDiaDoProfessor(Palco& palco);
std::unique_ptr<EnfeiteDeFesta> CriarHalloween(Palco& palco);
