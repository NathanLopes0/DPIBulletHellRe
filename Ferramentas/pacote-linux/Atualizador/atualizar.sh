#!/usr/bin/env bash
# ATUALIZA O JOGO nesta pasta para a versao mais nova da master. Quem chama este script e o proprio
# jogo, ao abrir (Source/Motor/Atualizador.cpp); e o par do atualizar.ps1 do Windows.
#
#   --fase versao      escreve o versao.txt publicado;
#   --fase baixar      com o jogo aberto: baixa e prepara tudo na pasta de trabalho, sem tocar no jogo;
#   --fase trocar      espera o jogo sair, troca os arquivos e o abre de novo - na versao nova ou, se
#                      a troca falhou, na de antes;
#   --fase restaurar   espera o jogo sair, desfaz uma troca interrompida e o abre de novo.
#
#   --pasta <pasta>    a do jogo        --processo <pid>   o jogo que chamou
#   --limite <s>       a espera da fase versao
#   --semestre         o jogo foi aberto com --semestre, e volta com ele
#
# A troca so mexe no que vem no pacote: a pasta Saves e o que mais houver ali ficam. Pede o curl ou o
# wget; sem nenhum dos dois, o jogo segue na versao que tem. Sai com 0 se deu, 1 se nao deu.
set -euo pipefail

DE='https://github.com/NathanLopes0/DPIBulletHellRe/releases/download/linux-master'
PACOTE=DPIBulletHellRe-linux
JOGO=DPIBulletHellRe

FASE='' PASTA='' PROCESSO=0 LIMITE=10 SEMESTRE=()
while [ $# -gt 0 ]; do
    case "$1" in
        --fase) FASE="$2"; shift 2 ;;
        --pasta) PASTA="$2"; shift 2 ;;
        --processo) PROCESSO="$2"; shift 2 ;;
        --limite) LIMITE="$2"; shift 2 ;;
        --semestre) SEMESTRE=(--semestre); shift ;;
        *) echo "parametro desconhecido: $1" >&2; exit 1 ;;
    esac
done
[ -d "$PASTA" ] || { echo 'falta a --pasta do jogo' >&2; exit 1; }

TRABALHO="$PASTA/.atualizacao"
ANTIGO="$TRABALHO/antigo"
NOVO="$TRABALHO/novo"

falhar() { echo "ATUALIZACAO: $*" >&2; exit 1; }

# A versao publicada, na saida padrao. $1: a espera, em segundos.
publicada() {
    if command -v curl >/dev/null; then curl -fsSL --max-time "$1" "$DE/versao.txt"
    elif command -v wget >/dev/null; then wget -q --tries=1 --timeout="$1" -O - "$DE/versao.txt"
    else falhar 'sem curl nem wget para procurar uma versao nova.'
    fi
}
# $1: o endereco; $2: o arquivo. Um download que para no meio quem corta e o jogo.
baixar_arquivo() {
    if command -v curl >/dev/null; then curl -fsSL --connect-timeout 10 -o "$2" "$1"
    else wget -q --tries=1 --timeout=20 -O "$2" "$1"
    fi
}

# Se algum jogo desta pasta esta aberto, fora o processo $1.
jogo_aberto() {
    local p
    for p in /proc/[0-9]*; do
        [ "${p#/proc/}" != "$1" ] || continue
        [ "$(readlink "$p/exe" 2>/dev/null)" != "$PASTA/$JOGO" ] || return 0
    done
    return 1
}

# Se o processo $1 ainda roda; um que ja saiu e ninguem recolheu (zumbi) nao conta.
rodando() {
    local estado
    estado="$(sed -n 's/^State:[[:space:]]*\(.\).*/\1/p' "/proc/$1/status" 2>/dev/null)" || return 1
    [ -n "$estado" ] && [ "$estado" != Z ]
}
esperar_o_jogo() {
    local vez
    for ((vez = 0; vez < 200; vez++)); do
        rodando "$PROCESSO" || break
        sleep 0.1
    done
    ! jogo_aberto 0 || falhar 'o jogo nao se fechou.'
}

# Abre o jogo de volta, sem procurar versao nova outra vez. O 9 e a trava: ela e deste script.
abrir_o_jogo() {
    cd "$PASTA"
    exec 9<&-
    exec "./$JOGO" "${SEMESTRE[@]+"${SEMESTRE[@]}"}" --sem-atualizar
}

# Poe os arquivos da pasta $1 por cima dos da $2, um a um: em nenhum instante falta algum.
por_cima() {
    local arquivo
    for arquivo in "$1"/*; do
        [ ! -e "$arquivo" ] || mv -f -- "$arquivo" "$2/${arquivo##*/}" || return 1
    done
}
# Guarda uma copia de $1 na "antigo", sem tirar o original do lugar.
guardar_copia() {
    cp -a -- "$PASTA/$1" "$TRABALHO/$1" && mv -- "$TRABALHO/$1" "$ANTIGO/$1"
}

# Devolve os arquivos de antes. Enquanto a pasta "antigo" existir, a troca nao terminou.
restaurar() {
    [ -d "$ANTIGO" ] || return 0
    local item nome
    for item in "$ANTIGO"/*; do
        [ -e "$item" ] || continue
        nome="${item##*/}"
        if [ "$nome" = lib ]; then por_cima "$item" "$PASTA/lib" && rmdir "$item" || return 1
        elif [ -d "$item" ]; then rm -rf -- "${PASTA:?}/$nome" && mv -- "$item" "$PASTA/$nome" || return 1
        else mv -f -- "$item" "$PASTA/$nome" || return 1
        fi
    done
    rmdir "$ANTIGO"
}

conferir_o_pacote() {
    local obrigatorio
    for obrigatorio in "$JOGO" lib Assets versao.txt; do
        [ -e "$NOVO/$PACOTE/$obrigatorio" ] || falhar "o pacote baixado veio sem $obrigatorio."
    done
}

baixar() {
    ! jogo_aberto "$PROCESSO" || falhar 'ha outro jogo aberto.'
    # Uma troca pela metade guarda os arquivos de antes na pasta de trabalho.
    [ ! -e "$ANTIGO" ] || falhar 'ha uma troca interrompida.'
    rm -rf "$TRABALHO"
    mkdir -p "$NOVO"
    local texto certo
    texto="$(publicada 10)" || falhar 'nao consegui ver a versao publicada.'
    certo="$(sed -n 's/^sha256: \([0-9a-f]\{64\}\).*/\1/p' <<< "$texto")"
    [ -n "$certo" ] || falhar 'a versao publicada veio sem o sha256.'
    # O jogo acompanha o tamanho deste arquivo para encher a barra.
    baixar_arquivo "$DE/$PACOTE.tar.gz" "$TRABALHO/jogo.tar.gz" || falhar 'o download falhou.'
    echo "$certo  $TRABALHO/jogo.tar.gz" | sha256sum -c --status || falhar 'o que foi baixado nao confere com o publicado.'
    tar -xzf "$TRABALHO/jogo.tar.gz" -C "$NOVO" --no-same-owner || falhar 'nao consegui extrair o que foi baixado.'
    conferir_o_pacote
}

# Poe cada item do pacote no lugar, e guarda o de antes. O executavel (por ultimo) e a lib/ nunca saem
# do lugar: se a luz cair no meio, ainda ha um jogo que abre, e ele desfaz a troca.
por_no_lugar() {
    local item nome
    for item in "$NOVO/$PACOTE"/*; do
        nome="${item##*/}"
        case "$nome" in Saves|"$JOGO") continue ;; esac
        # O que nao mudou (o SDL, quase sempre) nao sai do lugar.
        ! diff -rq "$item" "$PASTA/$nome" >/dev/null 2>&1 || continue
        if [ "$nome" = lib ]; then
            guardar_copia lib && por_cima "$item" "$PASTA/lib" || return 1
            continue
        fi
        if [ -e "$PASTA/$nome" ]; then mv -- "$PASTA/$nome" "$ANTIGO/$nome" || return 1; fi
        mv -- "$item" "$PASTA/$nome" || return 1
    done
    guardar_copia "$JOGO" || return 1
    mv -f -- "$NOVO/$PACOTE/$JOGO" "$PASTA/$JOGO" || return 1
    # A troca vale a partir daqui: renomear e um passo so, apagar nao.
    mv -- "$ANTIGO" "$TRABALHO/lixo"
}
trocar() {
    conferir_o_pacote
    mkdir "$ANTIGO"
    if ! por_no_lugar; then
        restaurar || falhar 'nao consegui trocar os arquivos nem devolver todos os de antes; o jogo tenta de novo ao abrir.'
        falhar 'nao consegui trocar os arquivos; a versao de antes foi mantida.'
    fi
    rm -rf "$TRABALHO"
}

if [ "$FASE" = versao ]; then
    publicada "$LIMITE"
    exit
fi

# Um atualizador por vez, com a propria pasta de trava: dois jogos abertos juntos mexeriam na mesma
# pasta de trabalho.
exec 9<"$PASTA"
espera=(-w 30)
[ "$FASE" != baixar ] || espera=(-n)
flock "${espera[@]}" 9 || falhar 'outra atualizacao esta andando.'

case "$FASE" in
    baixar) baixar ;;
    trocar|restaurar)
        # Num subshell: uma falha nao impede o jogo de voltar.
        (esperar_o_jogo; "$FASE") || true
        # Se o jogo que chamou nao saiu, ele ja esta aberto.
        jogo_aberto 0 || abrir_o_jogo
        ;;
    *) falhar "fase desconhecida: $FASE" ;;
esac
