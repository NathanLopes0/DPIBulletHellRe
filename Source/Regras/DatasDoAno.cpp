//
// As datas do ano em que o jogo se enfeita.
//

#include "DatasDoAno.h"

#include <algorithm>
#include <cstdio>

namespace DatasDoAno {

namespace {
    bool Bissexto(const int ano) { return (ano % 4 == 0 && ano % 100 != 0) || ano % 400 == 0; }

    int DiasDoMes(const int ano, const int mes) {
        constexpr int kDias[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
        return mes == 2 && Bissexto(ano) ? 29 : kDias[mes - 1];
    }

    /// De um dia a outro do mesmo mes, os dois contando.
    bool Entre(const Dia& hoje, const int mes, const int de, const int ate) {
        return hoje.mes == mes && hoje.dia >= de && hoje.dia <= ate;
    }

    /// Do Carnaval, em dias a partir da Pascoa: a terca e 47 dias antes. Comeca na sexta que abre o fim de
    /// semana anterior, o do pre-carnaval, e acaba na quarta de cinzas.
    constexpr int kComecoDoCarnaval = -58;
    constexpr int kQuartaDeCinzas = -46;
    constexpr int kDomingoDeRamos = -7;

    constexpr int kDiaDoProgramador = 256;

    // Os chapeus (Assets/Festas): a faixa da cabeca e a altura de cada desenho.
    constexpr Natal::Chapeu kCartola{"Festas/ChapeuCartola.png", 4.0f, 28.0f, 29.0f};
    constexpr Natal::Chapeu kBobo{"Festas/ChapeuBobo.png", 9.0f, 37.0f, 31.0f};
    constexpr Natal::Chapeu kOrelhas{"Festas/ChapeuOrelhasDeCoelho.png", 3.0f, 29.0f, 36.0f};
    constexpr Natal::Chapeu kHelice{"Festas/ChapeuHelice.png", 3.0f, 29.0f, 26.0f};
    constexpr Natal::Chapeu kCaipira{"Festas/ChapeuCaipira.png", 9.0f, 37.0f, 24.0f};
    constexpr Natal::Chapeu kDeFesta{"Festas/ChapeuDeFesta.png", 2.0f, 30.0f, 32.0f};
    constexpr Natal::Chapeu kCafe{"Festas/ChapeuCafe.png", 3.0f, 29.0f, 36.0f};
    constexpr Natal::Chapeu kMaca{"Festas/ChapeuMaca.png", 3.0f, 29.0f, 27.0f};
    constexpr Natal::Chapeu kBruxa{"Festas/ChapeuBruxa.png", 10.0f, 38.0f, 36.0f};
}

std::optional<Dia> Ler(const std::string& texto) {
    Dia d;
    int lidos = 0;
    if (std::sscanf(texto.c_str(), "%4d-%2d-%2d%n", &d.ano, &d.mes, &d.dia, &lidos) != 3) return std::nullopt;
    if (static_cast<size_t>(lidos) != texto.size()) return std::nullopt;
    if (d.ano < 1900 || d.mes < 1 || d.mes > 12 || d.dia < 1 || d.dia > DiasDoMes(d.ano, d.mes)) return std::nullopt;
    return d;
}

int Numero(const Dia& d) {
    // O ano comeca em marco, para o 29 de fevereiro ser o ultimo dia dele.
    const int a = d.mes <= 2 ? d.ano - 1 : d.ano;
    const int m = d.mes <= 2 ? d.mes + 9 : d.mes - 3;
    return 365 * a + a / 4 - a / 100 + a / 400 + (153 * m + 2) / 5 + d.dia - 1;
}

Dia Somar(const Dia& d, const int dias) {
    Dia r = d;
    r.dia += dias;
    while (r.dia < 1) {
        if (--r.mes < 1) { r.mes = 12; --r.ano; }
        r.dia += DiasDoMes(r.ano, r.mes);
    }
    while (r.dia > DiasDoMes(r.ano, r.mes)) {
        r.dia -= DiasDoMes(r.ano, r.mes);
        if (++r.mes > 12) { r.mes = 1; ++r.ano; }
    }
    return r;
}

int DoAno(const Dia& d) {
    return Numero(d) - Numero(Dia{d.ano, 1, 1}) + 1;
}

Dia Pascoa(const int ano) {
    const int a = ano % 19;
    const int b = ano / 100;
    const int c = ano % 100;
    const int d = b / 4;
    const int e = b % 4;
    const int f = (b + 8) / 25;
    const int g = (b - f + 1) / 3;
    const int h = (19 * a + b - d - g + 15) % 30;
    const int i = c / 4;
    const int k = c % 4;
    const int l = (32 + 2 * e + 2 * i - h - k) % 7;
    const int m = (a + 11 * h + 22 * l) / 451;
    const int soma = h + l - 7 * m + 114;
    return {ano, soma / 31, soma % 31 + 1};
}

std::vector<Festa> Do(const Dia& hoje) {
    std::vector<Festa> festas;
    // As de um dia so vem antes: quando caem dentro de outra, mandam nela.
    if (Entre(hoje, 4, 1, 1)) festas.push_back(Festa::PrimeiroDeAbril);
    if (Entre(hoje, 6, 23, 23)) festas.push_back(Festa::Turing);
    if (Entre(hoje, 12, 31, 31) || Entre(hoje, 1, 1, 6)) festas.push_back(Festa::AnoNovo);

    const int daPascoa = Numero(hoje) - Numero(Pascoa(hoje.ano));
    if (daPascoa >= kComecoDoCarnaval && daPascoa <= kQuartaDeCinzas) festas.push_back(Festa::Carnaval);
    if (daPascoa >= kDomingoDeRamos && daPascoa <= 0) festas.push_back(Festa::Pascoa);

    if (hoje.mes == 6) festas.push_back(Festa::FestaJunina);
    if (Entre(hoje, 8, 25, 31)) festas.push_back(Festa::Ufv);
    if (DoAno(hoje) == kDiaDoProgramador) festas.push_back(Festa::Programador);
    if (Entre(hoje, 10, 11, 17)) festas.push_back(Festa::Professor);
    if (Entre(hoje, 10, 18, 31)) festas.push_back(Festa::Halloween);
    if (hoje.mes == 12) festas.push_back(Festa::Natal);
    return festas;
}

std::vector<Festa> Ativas(const Dia& hoje, const bool pedido, const std::optional<bool> natal, const bool simulando) {
    if (natal.value_or(false)) return {Festa::Natal};
    if (!pedido && (simulando || hoje.ano < kPrimeiroAno)) return {};
    std::vector<Festa> festas = Do(hoje);
    // Aqui so chega o --sem-natal, ou nada: o --natal ja saiu.
    if (natal) festas.erase(std::remove(festas.begin(), festas.end(), Festa::Natal), festas.end());
    return festas;
}

const char* Nome(const Festa festa) {
    switch (festa) {
        case Festa::AnoNovo:         return "Ano-Novo";
        case Festa::Carnaval:        return "Carnaval";
        case Festa::Pascoa:          return "Pascoa";
        case Festa::PrimeiroDeAbril: return "1o de abril";
        case Festa::FestaJunina:     return "festa junina";
        case Festa::Turing:          return "aniversario do Turing";
        case Festa::Ufv:             return "aniversario da UFV";
        case Festa::Programador:     return "Dia do Programador";
        case Festa::Professor:       return "Dia do Professor";
        case Festa::Halloween:       return "Halloween";
        case Festa::Natal:           return "Natal";
    }
    return "";
}

const Natal::Chapeu& Chapeu(const Festa festa) {
    switch (festa) {
        case Festa::AnoNovo:         return kCartola;
        case Festa::Carnaval:        return kBobo;
        case Festa::Pascoa:          return kOrelhas;
        case Festa::PrimeiroDeAbril: return kHelice;
        case Festa::FestaJunina:
        case Festa::Turing:          return kCaipira;
        case Festa::Ufv:             return kDeFesta;
        case Festa::Programador:     return kCafe;
        case Festa::Professor:       return kMaca;
        case Festa::Halloween:       return kBruxa;
        case Festa::Natal:           break;
    }
    return Natal::kGorro;
}

int AnoQueComeca(const Dia& hoje) {
    return hoje.mes == 12 ? hoje.ano + 1 : hoje.ano;
}

std::string Frase(const Festa festa, const Dia& hoje) {
    switch (festa) {
        case Festa::AnoNovo:         return "Feliz " + std::to_string(AnoQueComeca(hoje)) + ", DPI!";
        case Festa::Carnaval:        return "É carnaval no DPI!";
        case Festa::Pascoa:          return "Feliz Páscoa, DPI!";
        case Festa::PrimeiroDeAbril: return "Tudo funcionando normalmente.";
        case Festa::FestaJunina:     return "Arraiá do DPI!";
        case Festa::Turing:          return "Alan Turing, " + std::to_string(hoje.ano - kAnoDoTuring) + " anos!";
        case Festa::Ufv:             return "Parabéns, UFV! " + std::to_string(hoje.ano - kAnoDaUfv) + " anos!";
        case Festa::Programador:     return "Feliz dia de quem programa!";
        case Festa::Professor:       return "Feliz dia, profs do DPI!";
        case Festa::Halloween:       return "Feliz Halloween, DPI!";
        case Festa::Natal:           return "Boas festas, DPI!";
    }
    return "";
}

}
