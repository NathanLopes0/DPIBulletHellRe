#!/usr/bin/env bash
# AS FOTOS DO README, tiradas do proprio jogo.
#
#   bash Ferramentas/fotos-do-readme.sh              # todas, em Documentacao/imagens/
#   SO='^prof-' bash Ferramentas/fotos-do-readme.sh  # so as que casam com a expressao
#
# Cada foto e o jogo rodando sozinho, sem tela (o modo de simulacao: --fotos), com a semente presa e
# o passo de tempo fixo: a mesma linha da tabela abaixo da sempre a mesma imagem. Quando uma fase
# ou uma tela muda, rode de novo e o README acompanha. Para trocar o momento de uma foto, troque o
# quadro (60 quadros por segundo de jogo, mais o carregamento) e confira a imagem.
#
# Precisa do jogo compilado (JOGO=... para outro executavel), do Python 3 com o Pillow (para passar
# o BMP do jogo a PNG) e do EGL do Mesa para o SDL desenhar sem tela (libegl1 e libegl-mesa0, como
# na linha de base).

set -uo pipefail
RAIZ="$(cd "$(dirname "$0")/.." && pwd)"
JOGO="${JOGO:-}"
if [ -z "$JOGO" ]; then
    for c in "$RAIZ/build/DPIBulletHellRe" "$RAIZ/cmake-build-debug/DPIBulletHellRe" "$RAIZ/../build/DPIBulletHellRe"; do
        [ -x "$c" ] && { JOGO="$c"; break; }
    done
fi
[ -x "${JOGO:-}" ] || { echo "!!! nao achei o executavel; diga qual com JOGO=..."; exit 2; }
JOGO="$(cd "$(dirname "$JOGO")" && pwd)/$(basename "$JOGO")"
python3 -c 'import PIL' 2>/dev/null || { echo "!!! falta o Pillow: pip install pillow"; exit 2; }

DESTINO="$RAIZ/Documentacao/imagens"
SO="${SO:-.}"
PARALELO="${PARALELO:-3}"
trabalho="$(mktemp -d)"
trap 'rm -rf "$trabalho"' EXIT
mkdir -p "$DESTINO"

# Quem passou em quais materias, nas telas do curso (a primeira com 100, cada uma 8 a menos).
CURSO="INF110,INF213,INF250,INF220,INF340,INF331,INF332,INF420,INF221"

# nome | quadro | argumentos do jogo (alem da semente, do passo e do piloto, iguais em todas)
fotos() {
cat <<EOF
menu|400|
menu-natal|400|--natal
mapa-do-curso|400|--batalha 7 --candidatos $CURSO --cena selecao
optativa|400|--batalha 13 --candidatos $CURSO --cena selecao --atividades desafio-mira@INF110,desafio-mira@INF213,desafio-mira@INF250
boletim|150|--batalha 0 --candidatos $CURSO --cena boletim
horas|150|--batalha 0 --candidatos $CURSO,TCC --cena melhorias --horas 14 --melhorias monitoria:1,atestado:2
semestre-entrada|150|--batalha 0 --candidatos INF110,TCC,INF213,INF250 --cena dificuldade --atividades revelado@semestre --horas 14
semestre|60|--semestre --etapa 4 --aprendizados piloto
semestre-escolha|1495|--semestre --etapa 4 --aprendizados piloto --fim-em 1300 --fim-aprovado --fim-nota 91
semestre-luta|1500|--semestre --etapa 7 --aprendizados montador
cosmeticos|150|--batalha 0 --candidatos $CURSO,TCC --cena cosmeticos --horas 14 --cosmeticos bandeja,vaca,pao-de-queijo,contas,plateia,barra-de-doce
personagem|60|--batalha 0 --candidatos INF110 --cena personagem --teclas Down@20
orientador|400|--batalha 10 --candidatos INF110,INF420,INF321,INF425
tutorial|900|--batalha 17
resultado|1100|--batalha 3 --fim-em 900 --fim-aprovado --fim-nota 87.4
resultado-dupla|1100|--batalha 3 --jogadores 2 --fim-em 900 --fim-aprovado --fim-nota 91.2
dificil|1200|--batalha 8 --dificil
dupla-cadeado|650|--batalha 1 --jogadores 2
dupla-estudo-em-grupo|3420|--batalha 17 --jogadores 2 --tutorial dupla
prof-andre|1900|--batalha 0
prof-salles|1900|--batalha 1
prof-ricardo|700|--batalha 2
prof-thiago|700|--batalha 3
prof-luizinho|3100|--batalha 4
prof-vladimir|700|--batalha 5
prof-julio|700|--batalha 6
prof-marialucia|2050|--batalha 7
prof-lucas|1900|--batalha 8
prof-vitor|700|--batalha 9
prof-hugo|4600|--batalha 10 --orientador INF213 --poder
prof-arroyo|440|--batalha 11
prof-goulart|1900|--batalha 12
prof-daniel|700|--batalha 13
prof-michel|3100|--batalha 14
prof-sabrina|1900|--batalha 15
prof-mauro|650|--batalha 18
prof-ferreira-camera|2200|--batalha 16
prof-ferreira-fps|7400|--batalha 16
EOF
}

tirar() {
    local nome="$1" quadro="$2" resto="$3"
    local pasta="$trabalho/$nome"
    mkdir -p "$pasta"
    # shellcheck disable=SC2086  # os argumentos da tabela se separam por espaco de proposito
    SDL_VIDEODRIVER=offscreen SDL_AUDIODRIVER=dummy "$JOGO" --semente 11 --passo 0.016 \
        --piloto esquiva --atira --imortal --fotos "$quadro" --fotos-em "$pasta" $resto \
        > "$pasta/log.txt" 2>&1
    local bmp
    bmp="$(printf '%s/foto_%05d.bmp' "$pasta" "$quadro")"
    if [ ! -f "$bmp" ]; then
        echo "!!! $nome: o jogo nao fotografou (veja $pasta/log.txt)"
        return 1
    fi
    # 256 cores bastam para a pixel art e cortam o PNG pela metade (os fundos de foto das telas de menu
    # pesavam 700 KB). Escolhidas pela cobertura, e nao pela mediana: ela gastava todas no fundo, e um icone
    # pequeno perdia a cor.
    python3 -c 'import sys; from PIL import Image; Image.open(sys.argv[1]).convert("RGB").quantize(256, method=Image.Quantize.MAXCOVERAGE, kmeans=4, dither=Image.Dither.FLOYDSTEINBERG).save(sys.argv[2], optimize=True)' \
        "$bmp" "$DESTINO/$nome.png" && echo "ok  $nome.png"
}
export -f tirar
export JOGO DESTINO trabalho

fotos | awk -F'|' -v so="$SO" '$1 ~ so' | while IFS='|' read -r nome quadro resto; do
    printf '%s\0%s\0%s\0' "$nome" "$quadro" "$resto"
done | xargs -0 -n 3 -P "$PARALELO" bash -c 'tirar "$@"' _
