//
// O que a tela das horas complementares diz.
//

#include "QuadroDasMelhorias.h"

#include <cctype>

namespace QuadroDasMelhorias {

using HorasDoSemestre::EmHoras;
using HorasDoSemestre::Melhoria;

namespace {
    /// "J1 20 h, J2 5 h"; sozinho, "20 h".
    std::string DeCadaUm(const std::vector<int>& saldos) {
        if (saldos.size() == 1) return EmHoras(saldos.front());
        std::string texto;
        for (std::size_t quem = 0; quem < saldos.size(); ++quem) {
            texto += (quem > 0 ? ", J" : "J") + std::to_string(quem + 1) + " " + EmHoras(saldos[quem]);
        }
        return texto;
    }

    /// "1 h complementar", "12 h complementares".
    std::string Complementares(const int horas) {
        return EmHoras(horas) + (horas == 1 ? " complementar" : " complementares");
    }

    /// A frase com a primeira letra minuscula, para o meio de outra. So as que comecam sem acento.
    std::string NoMeio(std::string frase) {
        if (!frase.empty()) frase[0] = static_cast<char>(std::tolower(static_cast<unsigned char>(frase[0])));
        return frase;
    }
}

std::vector<Linha> Linhas(const HorasDoSemestre::Tabela& tabela, const HorasDoSemestre::Carteira& carteira) {
    std::vector<Linha> linhas;
    for (const Melhoria m : HorasDoSemestre::kTodas) {
        Linha l;
        l.melhoria = m;
        l.nome = HorasDoSemestre::Nome(m);
        l.nivel = carteira.niveis.De(m);
        const bool completa = l.nivel >= HorasDoSemestre::kNiveis;
        l.estado = completa                                            ? Estado::Completa
                 : HorasDoSemestre::PodeComprar(tabela, carteira, m) ? Estado::Compravel
                                                                       : Estado::FaltamHoras;
        l.oQueFaz = HorasDoSemestre::OQueFaz(tabela, m, completa ? l.nivel : l.nivel + 1);
        l.preco = completa ? "completa" : EmHoras(HorasDoSemestre::Preco(tabela, carteira.niveis, m));
        linhas.push_back(std::move(l));
    }
    return linhas;
}

std::string Recado(const HorasDoSemestre::Tabela& tabela, const HorasDoSemestre::Carteira& carteira, const Melhoria m) {
    const int nivel = carteira.niveis.De(m);
    if (nivel >= HorasDoSemestre::kNiveis) return "No último nível: não há mais o que comprar aqui.";
    const int falta = HorasDoSemestre::Preco(tabela, carteira.niveis, m) - carteira.horas;
    std::string recado;
    if (falta > 0) {
        recado = (falta == 1 ? "Falta " : "Faltam ") + EmHoras(falta) + " para o nível " + std::to_string(nivel + 1) + ".";
    }
    if (nivel == 0) return recado.empty() ? "Vale do próximo semestre em diante." : recado;
    if (!recado.empty()) recado += " ";
    return recado + "Hoje: " + NoMeio(HorasDoSemestre::OQueFaz(tabela, m, nivel));
}

std::string Comprou(const Melhoria m, const int nivel) {
    return std::string(HorasDoSemestre::Nome(m)) + " no nível " + std::to_string(nivel) + "!";
}

int Mover(const int atual, const int passo) {
    constexpr int n = kNaVitrine + 1;
    return ((atual + passo) % n + n) % n;
}

std::string Saldo(const int horas) { return EmHoras(horas) + " para gastar"; }

std::string Botao(const std::vector<int>& saldos) { return "HORAS COMPLEMENTARES: " + DeCadaUm(saldos); }

std::string DaProva(const int horas, const std::optional<HorasDoSemestre::Proxima>& proxima) {
    if (horas <= 0) return "";
    const std::string ganhou = "+" + Complementares(horas);
    if (!proxima) return ganhou + ".";
    return ganhou + " (com nota " + std::to_string(static_cast<int>(proxima->nota)) + ", seriam " +
           EmHoras(proxima->horas) + ").";
}

std::string Substitutiva(const bool dupla) {
    return std::string("Prova Substitutiva: ") + (dupla ? "vocês fazem" : "você faz") + " esta prova de novo.";
}

std::string DoSemestre(const int horas, const std::vector<int>& saldos) {
    if (horas <= 0) return "";
    const std::string rendeu = "O semestre rendeu " + Complementares(horas);
    if (saldos.size() == 1) return rendeu + ": agora você tem " + DeCadaUm(saldos) + ".";
    return rendeu + " para cada pessoa: agora, " + DeCadaUm(saldos) + ".";
}

}
