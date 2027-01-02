//
// O idioma do jogo.
//

#include "Idioma.h"

#include <algorithm>
#include <unordered_set>

#include "../Motor/Json.h"

namespace {
    using Idioma::Lingua;

    struct Estado {
        Lingua lingua = Lingua::Portugues;
        Idioma::Dicionario traducoes;
        int versao = 0;
        /// O que ja se traduziu: a mesma frase volta a cada redesenho.
        std::unordered_map<std::string, std::string> feitas;
        bool anotar = false;
        std::unordered_set<std::string> faltas;
        std::vector<std::string> faltasNovas;
    };
    Estado& Agora() {
        static Estado e;
        return e;
    }

    /// Acima disto o cache recomeca: um placar que muda a cada quadro nao pode crescer sem fim.
    constexpr std::size_t kMaximoDeFeitas = 4096;

    bool ENumero(const std::string& s) {
        bool digito = false;
        for (const char c : s) {
            if (c >= '0' && c <= '9') digito = true;
            else if (c != '.' && c != ',' && c != '-' && c != '+') return false;
        }
        return digito;
    }

    /// Se ha o que traduzir: numero, seta e sinal sao iguais em toda lingua.
    bool TemLetra(const std::string& s) {
        return std::any_of(s.begin(), s.end(), [](const char c) {
            return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
        });
    }

    /// O texto entre os espacos das pontas.
    std::string SemPontas(const std::string& s) {
        const auto ini = s.find_first_not_of(' ');
        if (ini == std::string::npos) return "";
        return s.substr(ini, s.find_last_not_of(' ') - ini + 1);
    }
}

namespace Idioma {

const char* Nome(const Lingua l) { return l == Lingua::Ingles ? "English" : "Português"; }

const char* NomeNoArquivo(const Lingua l) { return l == Lingua::Ingles ? "ingles" : "portugues"; }

bool DoArquivo(const std::string& nome, Lingua& saida) {
    for (int i = 0; i < kLinguas; ++i) {
        if (nome != NomeNoArquivo(static_cast<Lingua>(i))) continue;
        saida = static_cast<Lingua>(i);
        return true;
    }
    return false;
}

Lingua Mover(const Lingua l, const int passo) {
    const int i = (static_cast<int>(l) + passo) % kLinguas;
    return static_cast<Lingua>(i < 0 ? i + kLinguas : i);
}

bool Dicionario::LerMolde(const std::string& chave, Molde& molde) {
    std::string letras;
    for (std::size_t i = 0; i < chave.size(); ++i) {
        const bool marca = chave[i] == '{' && i + 2 < chave.size() && chave[i + 2] == '}' &&
                           std::string("ntlpv").find(chave[i + 1]) != std::string::npos;
        if (!marca) {
            letras += chave[i];
            continue;
        }
        molde.peso += letras.size();
        molde.letras.push_back(letras);
        molde.marcas += chave[i + 1];
        letras.clear();
        i += 2;
    }
    molde.peso += letras.size();
    molde.letras.push_back(letras);
    return !molde.marcas.empty();
}

void Dicionario::Juntar(const std::string& json, const std::string& onde, std::vector<std::string>& problemas) {
    nlohmann::ordered_json raiz;
    try {
        raiz = nlohmann::ordered_json::parse(json, nullptr, true, /*ignore_comments=*/true);
    } catch (const std::exception& e) {
        problemas.push_back(onde + ": nao e JSON valido: " + e.what());
        return;
    }
    if (!raiz.is_object()) {
        problemas.push_back(onde + ": deveria ser um objeto com os grupos de frases");
        return;
    }
    for (const auto& [grupo, frases] : raiz.items()) {
        if (!frases.is_object()) {
            problemas.push_back(onde + ": o grupo \"" + grupo + "\" nao e um objeto, e ficou de fora");
            continue;
        }
        for (const auto& [chave, valor] : frases.items()) {
            const std::string qual = onde + ", \"" + chave + "\": ";
            if (!valor.is_string() || valor.get<std::string>().empty()) {
                problemas.push_back(qual + "a traducao precisa ser um texto; ficou de fora");
                continue;
            }
            const auto traducao = valor.get<std::string>();
            Molde molde;
            if (!LerMolde(chave, molde)) {
                const auto [onde2, nova] = mFrases.emplace(chave, traducao);
                if (!nova && onde2->second != traducao) {
                    problemas.push_back(qual + "ja tinha outra traducao, e vale a primeira");
                }
                continue;
            }
            // So marca, sem letra: pegaria qualquer texto, e o pedaco dele seria ele mesmo.
            if (molde.peso == 0) {
                problemas.push_back(qual + "o molde precisa de alguma letra fixa; ficou de fora");
                continue;
            }
            // Cada pedaco entra na traducao, e ela nao pede nenhum a mais.
            bool certos = true;
            for (std::size_t k = 1; k <= 9; ++k) {
                const bool pede = traducao.find("{" + std::to_string(k) + "}") != std::string::npos;
                if (pede != (k <= molde.marcas.size())) certos = false;
            }
            if (!certos) {
                problemas.push_back(qual + "a traducao precisa de {1} a {" + std::to_string(molde.marcas.size()) +
                                    "}, e so deles; ficou de fora");
                continue;
            }
            molde.traducao = traducao;
            // O de mais letra primeiro; entre iguais, o que veio antes.
            const auto lugar = std::upper_bound(mMoldes.begin(), mMoldes.end(), molde,
                                                [](const Molde& a, const Molde& b) { return a.peso > b.peso; });
            mMoldes.insert(lugar, std::move(molde));
        }
    }
}

bool Dicionario::PeloMolde(const Molde& molde, const std::string& texto, std::string& saida,
                           std::vector<std::string>* faltas) const {
    const std::size_t n = molde.marcas.size();
    if (texto.size() < molde.peso + n || texto.compare(0, molde.letras[0].size(), molde.letras[0]) != 0) return false;

    // Cada marca leva o menor pedaco que serve, e cresce se o resto nao encaixar.
    std::vector<std::string> pedacos(n);
    const auto encaixar = [&](const auto& eu, const std::size_t k, const std::size_t comeco) -> bool {
        if (k == n) return comeco == texto.size();
        const std::string& depois = molde.letras[k + 1];
        const bool ultima = k + 1 == n;
        // Depois da ultima marca, o que sobra tem de ser o fim do texto.
        std::size_t fim = comeco + 1;
        if (ultima) {
            if (texto.size() < comeco + 1 + depois.size()) return false;
            fim = texto.size() - depois.size();
        }
        for (; fim + depois.size() <= texto.size(); ++fim) {
            if (!depois.empty()) {
                fim = texto.find(depois, fim);
                if (fim == std::string::npos) return false;
            }
            pedacos[k] = texto.substr(comeco, fim - comeco);
            const char marca = molde.marcas[k];
            const bool serve = marca == 'n' ? ENumero(pedacos[k])
                             : marca == 'p' ? pedacos[k].find(' ') == std::string::npos : true;
            if (serve) {
                if (eu(eu, k + 1, fim + depois.size())) return true;
            }
            if (ultima) return false;
        }
        return false;
    };
    if (!encaixar(encaixar, 0, molde.letras[0].size())) return false;

    for (std::size_t k = 0; k < n; ++k) {
        std::string traduzido;
        if (molde.marcas[k] == 'n') {
            // A virgula decimal e do portugues: fora dele, ponto.
            std::replace(pedacos[k].begin(), pedacos[k].end(), ',', '.');
        } else if (molde.marcas[k] == 't') {
            if (Traduzir(pedacos[k], traduzido, faltas)) pedacos[k] = traduzido;
            else if (faltas && TemLetra(pedacos[k])) faltas->push_back(pedacos[k]);
        } else if (molde.marcas[k] == 'l') {
            std::string lista;
            for (std::size_t i = 0; i <= pedacos[k].size();) {
                const std::size_t virgula = std::min(pedacos[k].find(", ", i), pedacos[k].size());
                const std::string item = pedacos[k].substr(i, virgula - i);
                const bool deu = Traduzir(item, traduzido, faltas);
                if (!deu && faltas && TemLetra(item)) faltas->push_back(item);
                lista += (i > 0 ? ", " : "") + (deu ? traduzido : item);
                i = virgula + 2;
            }
            pedacos[k] = lista;
        }
    }
    saida.clear();
    for (std::size_t i = 0; i < molde.traducao.size(); ++i) {
        const std::string& t = molde.traducao;
        if (t[i] == '{' && i + 2 < t.size() && t[i + 2] == '}' && t[i + 1] >= '1' && t[i + 1] <= '9') {
            saida += pedacos[static_cast<std::size_t>(t[i + 1] - '1')];
            i += 2;
        } else {
            saida += t[i];
        }
    }
    return true;
}

bool Dicionario::AosPedacos(const std::string& texto, std::string& saida, std::vector<std::string>* faltas) const {
    static const std::string kPonto = " · ";
    std::string feito;
    std::vector<std::string> semTraducao;
    bool algum = false, separou = false;
    std::size_t comeco = 0;
    const auto fechar = [&](const std::size_t fim, const std::string& separador) {
        const std::string pedaco = texto.substr(comeco, fim - comeco);
        std::string traduzido;
        if (Traduzir(pedaco, traduzido, &semTraducao)) {
            algum = true;
        } else {
            traduzido = pedaco;
            if (TemLetra(pedaco)) semTraducao.push_back(pedaco);
        }
        feito += traduzido + separador;
        comeco = fim + separador.size();
    };
    for (std::size_t i = 0; i < texto.size();) {
        std::string separador;
        if (texto[i] == '\n') separador = "\n";
        else if (texto.compare(i, kPonto.size(), kPonto) == 0) separador = kPonto;
        else if (texto.compare(i, 2, "  ") == 0) separador = texto.substr(i, texto.find_first_not_of(' ', i) - i);
        if (separador.empty() || i + separador.size() >= texto.size()) {
            ++i;
            continue;
        }
        separou = true;
        fechar(i, separador);
        i = comeco;
    }
    if (!separou) return false;
    fechar(texto.size(), "");
    if (!algum) return false;
    saida = feito;
    if (faltas) faltas->insert(faltas->end(), semTraducao.begin(), semTraducao.end());
    return true;
}

bool Dicionario::Traduzir(const std::string& texto, std::string& saida, std::vector<std::string>* faltas) const {
    if (const auto it = mFrases.find(texto); it != mFrases.end()) {
        saida = it->second;
        return true;
    }
    // O espaco das pontas fica onde estava.
    if (const std::string miolo = SemPontas(texto); miolo.size() != texto.size()) {
        if (miolo.empty() || !Traduzir(miolo, saida, faltas)) return false;
        const auto antes = texto.find_first_not_of(' ');
        saida = texto.substr(0, antes) + saida + texto.substr(antes + miolo.size());
        return true;
    }
    if (!TemLetra(texto)) return false;
    // Os pedacos antes dos moldes: um {t} nao pode levar junto o que vem depois do espaco dobrado.
    if (AosPedacos(texto, saida, faltas)) return true;
    return std::any_of(mMoldes.begin(), mMoldes.end(), [&](const Molde& m) { return PeloMolde(m, texto, saida, faltas); });
}

Lingua Atual() { return Agora().lingua; }

void Definir(const Lingua l, Dicionario traducoes) {
    Estado& e = Agora();
    e.lingua = l;
    e.traducoes = std::move(traducoes);
    e.feitas.clear();
    ++e.versao;
}

int Versao() { return Agora().versao; }

std::string NaTela(const std::string& texto) {
    Estado& e = Agora();
    if (e.lingua == Lingua::Portugues) return texto;
    if (const auto it = e.feitas.find(texto); it != e.feitas.end()) return it->second;

    std::string traduzido;
    std::vector<std::string> faltas;
    if (!e.traducoes.Traduzir(texto, traduzido, &faltas)) {
        traduzido = texto;
        faltas = {texto};
    }
    for (const std::string& f : faltas) {
        if (e.anotar && f.size() > 1 && TemLetra(f) && e.faltas.insert(f).second) e.faltasNovas.push_back(f);
    }
    if (e.feitas.size() >= kMaximoDeFeitas) e.feitas.clear();
    e.feitas.emplace(texto, traduzido);
    return traduzido;
}

void AnotarFaltas(const bool anotar) { Agora().anotar = anotar; }

std::vector<std::string> RetirarFaltas() { return std::exchange(Agora().faltasNovas, {}); }

}
