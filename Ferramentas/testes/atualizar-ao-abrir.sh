#!/usr/bin/env bash
# TESTA O JOGO SE ATUALIZANDO AO ABRIR no Linux, com o executavel de verdade.
#
#   bash Ferramentas/testes/atualizar-ao-abrir.sh <pasta>
#
# <pasta> tem o DPIBulletHellRe-linux.tar.gz e o versao.txt do executavel-linux.sh. Cada caso instala o
# pacote como se fosse de uma versao antiga, e o endereco de onde ele baixa vira uma pasta desta
# maquina: nao usa a rede. Sem janela nem som. O par do Windows e o atualizar-ao-abrir.ps1.
set -uo pipefail

PUBLICADO="$(cd "$1" && pwd)"
RAIZ="$(mktemp -d "${TMPDIR:-/tmp}/dpi ao abrir XXXXXX")"
# Sem espacos: vira um endereco file://.
PAGINAS="$(mktemp -d /tmp/dpi-paginas-XXXXXX)"
JOGO=DPIBulletHellRe
LIB=libSDL2_ttf-2.0.so.0
FALHAS=0
export SDL_VIDEODRIVER=offscreen SDL_RENDER_DRIVER=software SDL_AUDIODRIVER=dummy

conferir() { # o que se espera; o comando que tem de dar certo
    local o_que="$1"; shift
    if "$@"; then echo "  ok     $o_que"; else echo "  FALHOU $o_que"; FALHAS=$((FALHAS + 1)); fi
}
nao() { ! "$@"; }
abertos() { # os pids dos jogos da pasta $1
    local p
    for p in /proc/[0-9]*; do
        case "$(readlink "$p/exe" 2>/dev/null)" in "$1/$JOGO"|"$1/$JOGO (deleted)") echo "${p#/proc/}" ;; esac
    done
}
fechar() { local p; for p in $(abertos "$1"); do kill -9 "$p" 2>/dev/null; done; sleep 0.3; }
trap 'for d in "$RAIZ"/*/; do fechar "${d%/}"; done; chmod -R u+w "$RAIZ"; rm -rf "$RAIZ" "$PAGINAS"' EXIT

endereco() { # aponta o atualizador da pasta $1 para $2
    sed -i "s|^DE=.*|DE='$2'|" "$1/Atualizador/atualizar.sh"
}
instalar() { # nome; a pasta sai em $PASTA
    PASTA="$RAIZ/$1"
    mkdir "$PASTA"
    tar -xzf "$PUBLICADO/DPIBulletHellRe-linux.tar.gz" -C "$PASTA" --strip-components=1
    printf 'antes\nordem: 1\n' > "$PASTA/versao.txt"
    echo velho > "$PASTA/Assets/velho.txt"
    # Uma lib de outra versao: um byte a mais no fim nao a impede de carregar.
    printf 'x' >> "$PASTA/lib/$LIB"
    LIB_DE_ANTES="$(sha256sum < "$PASTA/lib/$LIB")"
    mkdir "$PASTA/Saves"
    echo antes > "$PASTA/Saves/meu.txt"
    endereco "$PASTA" "file://$PAGINAS/publicado"
}
abrir() { # parametros; o pid sai em $PID
    "$PASTA/$JOGO" "$@" > "$PASTA/log.txt" 2>&1 &
    PID=$!
    disown
}
reabriu() { # espera um jogo que nao e o $PID, com a versao no lugar
    local p ate=$((SECONDS + 40))
    while [ "$SECONDS" -lt "$ate" ]; do
        for p in $(abertos "$PASTA"); do
            [ "$p" = "$PID" ] || { NOVO_PID="$p"; sleep 2; return 0; }
        done
        sleep 0.1
    done
    return 1
}
versao() { [ "$(head -1 "$PASTA/versao.txt")" = "$1" ]; }
um_aberto() { [ "$(abertos "$PASTA" | wc -l)" = 1 ]; }
lib_de_antes() { [ "$(sha256sum < "$PASTA/lib/$LIB")" = "$LIB_DE_ANTES" ]; }
vivo() { [ -n "$(abertos "$PASTA" | grep -x "$PID")" ]; }
segue_na_de_antes() {
    sleep 6
    conferir 'o jogo abriu e continua aberto' vivo
    conferir 'a versao e a mesma' versao antes
    conferir 'nao baixou nada' nao test -e "$PASTA/.atualizacao"
}

mkdir "$PAGINAS/publicado"
cp "$PUBLICADO/DPIBulletHellRe-linux.tar.gz" "$PUBLICADO/versao.txt" "$PAGINAS/publicado/"
PUBLICADA="$(head -1 "$PUBLICADO/versao.txt")"

echo '== uma versao nova: atualiza e reabre'
instalar atualiza
abrir --semestre
conferir 'o jogo reabriu' reabriu
conferir "a versao agora e a publicada ($PUBLICADA)" versao "$PUBLICADA"
conferir 'so um jogo aberto' um_aberto
conferir 'reabriu com --semestre, sem procurar de novo' grep -qz -- '--sem-atualizar' "/proc/${NOVO_PID:-0}/cmdline"
conferir 'com o --semestre de antes' grep -qz -- '--semestre' "/proc/${NOVO_PID:-0}/cmdline"
conferir 'um Asset que saiu do jogo nao fica' nao test -e "$PASTA/Assets/velho.txt"
conferir 'a lib e a nova' nao lib_de_antes
conferir 'o save ficou' grep -qx antes "$PASTA/Saves/meu.txt"
conferir 'a pasta de trabalho some' nao test -e "$PASTA/.atualizacao"
fechar "$PASTA"

echo '== sem internet: abre na versao que tem'
instalar 'sem rede'
endereco "$PASTA" "file://$PAGINAS/nenhuma"
abrir
segue_na_de_antes
fechar "$PASTA"

echo '== a rede nao responde: abre depois da espera'
instalar lenta
printf '#!/bin/sh\nsleep 60\n' > "$RAIZ/curl"; chmod +x "$RAIZ/curl"
PATH="$RAIZ:$PATH" abrir
segue_na_de_antes
fechar "$PASTA"
rm "$RAIZ/curl"

echo '== um pacote a frente do publicado nao volta para tras'
instalar 'a frente'
printf 'antes\nordem: 99999999\n' > "$PASTA/versao.txt"
abrir
segue_na_de_antes
fechar "$PASTA"

echo '== no gabinete: nem procura'
instalar gabinete
abrir --arcade
segue_na_de_antes
fechar "$PASTA"

echo '== o que foi baixado nao confere: fica na de antes'
instalar estragado
mkdir "$PAGINAS/estragado"
cp "$PAGINAS/publicado/"* "$PAGINAS/estragado/"
printf 'x' | dd of="$PAGINAS/estragado/DPIBulletHellRe-linux.tar.gz" bs=1 seek=1000000 conv=notrunc status=none
endereco "$PASTA" "file://$PAGINAS/estragado"
abrir
sleep 8
conferir 'o jogo continua aberto' vivo
conferir 'a versao e a mesma' versao antes
conferir 'os Assets ficaram' test -e "$PASTA/Assets/velho.txt"
fechar "$PASTA"

echo '== a troca falha: volta na versao de antes'
instalar falha
# Um mv que se recusa a por o versao.txt novo no lugar.
mkdir "$RAIZ/falso"
printf '#!/bin/sh\ncase "$*" in *novo*versao.txt*) exit 1 ;; esac\nexec %s "$@"\n' "$(command -v mv)" > "$RAIZ/falso/mv"
chmod +x "$RAIZ/falso/mv"
PATH="$RAIZ/falso:$PATH" abrir
conferir 'o jogo reabriu' reabriu
conferir 'a versao de antes ficou' versao antes
conferir 'os Assets de antes ficaram' test -e "$PASTA/Assets/velho.txt"
conferir 'a lib de antes ficou' lib_de_antes
conferir 'nao sobra nada para desfazer' nao test -e "$PASTA/.atualizacao/antigo"
fechar "$PASTA"

echo '== uma troca interrompida: desfaz e abre'
instalar interrompida
endereco "$PASTA" "file://$PAGINAS/nenhuma"
mkdir -p "$PASTA/.atualizacao/antigo"
mv "$PASTA/Assets" "$PASTA/Atualizador" "$PASTA/.atualizacao/antigo/"
cp -r "$PASTA/lib" "$PASTA/.atualizacao/antigo/"
tar -xzf "$PUBLICADO/DPIBulletHellRe-linux.tar.gz" -C "$PASTA" --strip-components=1 "DPIBulletHellRe-linux/lib/$LIB"
abrir
conferir 'o jogo reabriu' reabriu
conferir 'a lib voltou' lib_de_antes
conferir 'os Assets voltaram' test -e "$PASTA/Assets/velho.txt"
conferir 'o atualizador voltou' test -e "$PASTA/Atualizador/atualizar.sh"
conferir 'nao sobra nada para desfazer' nao test -e "$PASTA/.atualizacao/antigo"
fechar "$PASTA"

[ "$FALHAS" = 0 ] || { echo "$FALHAS falha(s)"; exit 1; }
echo 'tudo certo'
