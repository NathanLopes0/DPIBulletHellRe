//
// Os andares em volta do aluno: o lugar de cada desenho e de cada carimbo dos poderes.
//

#pragma once

#include <cstddef>
#include <optional>
#include <vector>

namespace Aprendizados {

    /// Os poderes desenham em volta do aluno, e varios ao mesmo tempo: sem ordem, um ficaria por cima do outro; sem
    /// limite, iriam parar longe dele, onde ninguem os liga a ele. Cada desenho reserva um lugar quando o poder e
    /// criado. Os pequenos dividem a mesma fileira, lado a lado, e as fileiras se empilham do aluno para fora - para
    /// cima, ou para um dos lados. O que passaria do limite nao aparece: a barra dele na grade do canto continua. Os
    /// carimbos do momento se empilham depois da ultima fileira.
    /// Puro: so distancias (px), do centro do aluno.
    class Andares {
    public:
        /// Quem tem a preferencia, quando nao cabem todos, e em cima do aluno tambem o mais perto dele: o de quem solta
        /// Duvidas, que fica sozinho e no meio da fileira; o que fica a luta toda; e o que so aparece quando o poder age.
        enum class Vez { Colado, Sempre, SoAoAgir };

        /// Comecam a 'comeca' px do aluno e nao passam de 'limite'; cada fileira tem ate 'fileira' px de largo. Zero: um
        /// desenho por fileira, com os mais finos perto do aluno - o largo no caminho empurraria todos.
        Andares(float comeca, float limite, float fileira) : mComeca(comeca), mLimite(limite), mFileira(fileira) {}

        /// Reserva um lugar de 'largura' px ao longo da fileira por 'altura' px para fora, e devolve o numero dele.
        int Reservar(float largura, float altura, Vez vez);
        /// Ate 'ate' px do aluno ha outra coisa, que nao sai do lugar: as fileiras comecam depois dela.
        void Livrar(float ate);

        /// O lugar de um desenho: o meio dele ao longo da fileira, a partir do aluno, e onde ele comeca para fora.
        struct Lugar {
            float meio = 0.0f;
            float pe = 0.0f;
            float largura = 0.0f;
            float altura = 0.0f;
        };
        /// O lugar de numero 'andar'; vazio se ele nao cabe ate o limite.
        [[nodiscard]] std::optional<Lugar> Onde(int andar) const { return mLugares.at(static_cast<std::size_t>(andar)); }
        /// Onde acaba a ultima fileira que cabe.
        [[nodiscard]] float Topo() const;
        [[nodiscard]] float Comeca() const { return mComeca; }
        [[nodiscard]] float Limite() const { return mLimite; }

        /// A linha do carimbo de 'quem' batido em 'agora', que se le por 'dura' (s): a dele, se o de antes ainda se le,
        /// ou a primeira sem outro. Vazia com todas tomadas: um carimbo a mais ja iria longe do aluno.
        std::optional<int> Linha(const void* quem, float agora, float dura);
        /// Quantas linhas os carimbos que ainda se leem em 'agora' ocupam, ate a mais alta.
        [[nodiscard]] int Linhas(float agora) const;
        static constexpr std::size_t kLinhas = 3;

        /// O vao entre dois desenhos da mesma fileira (px).
        static constexpr float kVao = 8.0f;

    private:
        struct Andar {
            float largura;
            float altura;
            Vez vez;
        };
        /// Acha o lugar de cada um, na vez dele: quem faria algum passar do limite fica sem.
        void Arrumar();
        /// Os lugares so dos que estao em 'quem', na ordem em que foram reservados.
        [[nodiscard]] std::vector<Lugar> Empilhar(const std::vector<bool>& quem) const;

        float mComeca;
        float mLimite;
        float mFileira;
        std::vector<Andar> mAndares;
        std::vector<std::optional<Lugar>> mLugares;
        /// De quem e cada linha de carimbo, e ate quando (s).
        struct Tomada {
            const void* quem = nullptr;
            float ate = 0.0f;
        };
        std::vector<Tomada> mTomadas;
    };
}
