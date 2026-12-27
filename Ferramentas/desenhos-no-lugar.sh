#!/usr/bin/env bash
#
# Os desenhos dos poderes no lugar: nenhum poder do aluno desenha por cima do de outro, nem longe dele.
#
#   bash Ferramentas/desenhos-no-lugar.sh
#   SO=realloc,turing bash Ferramentas/desenhos-no-lugar.sh
#
# Joga lutas do semestre com --conferir-desenhos, em grupos de poderes, ate passar por todos os do
# catalogo (Source/Curso/Aprendizados/Catalogo.cpp) e por todas as conexoes: um poder novo entra sozinho. O jogo acusa o que
# anda com o aluno fora do lugar que o poder reservou (Campo::Reservar) e que ele nao declarou como
# figura em volta do aluno (Campo::EmVolta). Os lugares de poderes diferentes nunca se cruzam nem
# passam do limite de distancia: disso cuida o tests/test_desenhos_dos_poderes.cpp.
#
# Sai com 1 se algum desenho esta fora do lugar, ou se alguma luta nao terminou. No fim, diz os poderes
# que nao desenharam nada preso ao aluno: a maioria e assim mesmo (desenha no professor ou nos tiros),
# mas um poder novo que desenha nele e aparece ali nao foi conferido.
#
# Variaveis: JOGO (o executavel), PARALELO (3), SO (so estes, separados por virgula), POR_LUTA (6).

set -uo pipefail
RAIZ="$(cd "$(dirname "$0")/.." && pwd)"
JOGO="${JOGO:-$RAIZ/build/DPIBulletHellRe}"
[ -x "$JOGO" ] || { echo "!!! nao achei o executavel; diga qual com JOGO=..."; exit 2; }
SAIDA="${SAIDA:-$(mktemp -d)}"; mkdir -p "$SAIDA"
PARALELO="${PARALELO:-3}"
POR_LUTA="${POR_LUTA:-6}"

poderes() {
    if [ -n "${SO:-}" ]; then tr ',' '\n' <<< "$SO"; return; fi
    grep -oE '\{Id::[A-Za-z0-9]+, "[^"]+"' "$RAIZ/Source/Curso/Aprendizados/Catalogo.cpp" | sed 's/.*"\(.*\)"/\1/'
}
quantos=$(poderes | wc -l)
[ -n "${SO:-}" ] || [ "$quantos" -ge 90 ] || { echo "!!! so achei $quantos poderes no Catalogo.cpp"; exit 2; }

# Os pares que fecham uma conexao (Conexoes.cpp): ela so existe com os dois na mesma luta.
pares() {
    awk 'match($0, /\{Id::[A-Za-z0-9]+, "[^"]+"/) { split(substr($0, RSTART + 5, RLENGTH - 6), p, ", \""); chave[p[1]] = p[2] }
         match($0, /\{Conexao::[A-Za-z0-9]+, Id::[A-Za-z0-9]+, Id::[A-Za-z0-9]+/) {
             split(substr($0, RSTART, RLENGTH), p, /, Id::/); print chave[p[2]] "," chave[p[3]] }' \
        "$RAIZ/Source/Curso/Aprendizados/Catalogo.cpp" "$RAIZ/Source/Curso/Aprendizados/Conexoes.cpp"
}
# Cada linha, os poderes de uma luta: todos os do catalogo e, de novo, as conexoes, tres por luta.
grupos() {
    poderes | xargs -n "$POR_LUTA" | tr ' ' ','
    [ -n "${SO:-}" ] || pares | xargs -n 3 | tr ' ' ','
}

# O foco vai e volta, para os poderes dele agirem; o piloto cata as estrelas, para os do Ponto Extra; e a
# nota a zero nao encerra a luta.
rodar() {  # o numero da luta, e os poderes, separados por virgula
    ( cd "$RAIZ" && SDL_RENDER_DRIVER=software SDL_VIDEODRIVER=offscreen SDL_AUDIODRIVER=dummy timeout 300 "$JOGO" \
        --semestre --semente 3 --etapa 4 --aprendizados "$2" --janela 150x100 --passo 0.016 --piloto caca --atira \
        --foco-em-ciclos 2,1 --imortal --conferir-desenhos --relatorio --sair-no-fim 2>/dev/null ) \
        | tr -d '\r' | grep -E '^(DESENHO|FIM)' > "$SAIDA/$1.txt"
    grep -q '^FIM' "$SAIDA/$1.txt" || echo "!!! sem FIM: a luta com $2" > "$SAIDA/$1.txt"
}
export -f rodar; export JOGO RAIZ SAIDA

echo "conferindo os desenhos de $quantos poderes em $(grupos | wc -l) lutas ($PARALELO por vez)..."
grupos | nl -ba | xargs -P "$PARALELO" -L 1 bash -c 'rodar "$@"' _

erros=0
if grep -h '^!!!' "$SAIDA"/*.txt; then erros=$(grep -h '^!!!' "$SAIDA"/*.txt | wc -l); fi
vistos=$(grep -hoE '^DESENHO visto .*' "$SAIDA"/*.txt | cut -d' ' -f3- | sort -u)
fora=$(grep -hE '^DESENHO fora ' "$SAIDA"/*.txt | sort -u)
if [ -n "$fora" ]; then
    sed 's/^DESENHO fora /!!! fora do lugar: /' <<< "$fora"
    echo "    (px, a partir do centro do aluno; reserve o lugar com Campo::Reservar, ou declare a figura com Campo::EmVolta)"
    erros=$((erros + $(wc -l <<< "$fora")))
fi
echo "nada preso ao aluno: $(poderes | grep -vxF -f <(echo "$vistos") | tr '\n' ' ')"
[ "$erros" = 0 ] || { echo "$erros problema(s)"; exit 1; }
echo "todos no lugar"
