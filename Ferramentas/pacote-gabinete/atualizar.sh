#!/bin/bash
# Atualiza o DPI Bullet Hell do gabinete, sem internet, guardando os saves, o ranking e o painel.
#   bash atualizar.sh                     acha sozinho a pasta do jogo
#   bash atualizar.sh /caminho/da/pasta   usa a pasta dita
# A versao de antes fica inteira numa pasta ao lado, com "-antigo-" no nome.
set -euo pipefail
NOME=DPIBulletHellRe-gabinete
AQUI="$(cd "$(dirname "$(readlink -f "$0")")" && pwd)"
PACOTE="$AQUI/$NOME.tar.gz"
erro() { echo; echo "!!! $*"; echo "Nada foi mudado no jogo que ja estava aqui."; exit 1; }

[ -f "$PACOTE" ] || erro "Falta o $NOME.tar.gz ao lado deste arquivo."
(cd "$AQUI" && sha256sum -c --quiet "$NOME.tar.gz.sha256") || erro "O pacote chegou estragado no pendrive. Copie de novo."
if pgrep -x DPIBulletHellRe >/dev/null; then
    erro "O jogo esta aberto. Segure Ctrl + Esc por 2 segundos para sair e rode de novo."
fi

# A pasta do jogo: a dita, a do atalho que o instalar.sh criou, ou a unica que aparecer na pasta pessoal.
e_o_jogo() { [ -n "$1" ] && [ -x "$1/DPIBulletHellRe" ] && [ -d "$1/Assets" ]; }
JOGO=""
if [ $# -ge 1 ]; then
    JOGO="$(readlink -f "$1")"
    e_o_jogo "$JOGO" || erro "Nao achei o jogo em $1."
else
    for atalho in "$HOME/.config/autostart/dpibullethell.desktop" "$HOME/.local/share/applications/dpibullethell.desktop"; do
        [ -f "$atalho" ] || continue
        p="$(sed -n 's/^Path=//p' "$atalho" | head -1)"
        if e_o_jogo "$p"; then JOGO="$p"; break; fi
    done
    if [ -z "$JOGO" ]; then
        mapfile -t achadas < <(find "$HOME" -maxdepth 5 -type f -name DPIBulletHellRe -not -path '*-antigo-*' -printf '%h\n' 2>/dev/null)
        if [ "${#achadas[@]}" -eq 1 ]; then JOGO="${achadas[0]}"
        elif [ "${#achadas[@]}" -gt 1 ]; then
            printf '  %s\n' "${achadas[@]}"
            erro "Achei mais de uma pasta do jogo (acima). Rode: bash atualizar.sh /caminho/da/pasta"
        else erro "Nao achei a pasta do jogo. Rode: bash atualizar.sh /caminho/da/pasta"; fi
    fi
fi
JOGO="$(readlink -f "$JOGO")"
echo "Jogo encontrado em: $JOGO"

MAE="$(dirname "$JOGO")"
[ -w "$MAE" ] || erro "Sem permissao para escrever em $MAE."
NOVO="$(mktemp -d "$MAE/.dpi-novo-XXXXXX")"
trap 'rm -rf "$NOVO"' EXIT
echo "Abrindo o pacote..."
tar -xzf "$PACOTE" -C "$NOVO" || erro "Nao consegui abrir o pacote (falta espaco em disco?)."
if [ -d "$JOGO/Saves" ]; then
    echo "Copiando os saves..."
    cp -a "$JOGO/Saves" "$NOVO/$NOME/Saves" || erro "Nao consegui copiar os saves."
    diff -r "$JOGO/Saves" "$NOVO/$NOME/Saves" >/dev/null || erro "A copia dos saves saiu diferente."
else
    echo "(esta instalacao nao tinha saves)"
fi
if [ -f "$JOGO/Assets/painel.json" ]; then
    cp -a "$JOGO/Assets/painel.json" "$NOVO/$NOME/Assets/painel.json" || erro "Nao consegui copiar o painel.json."
fi

ANTIGO="$JOGO-antigo-$(date +%Y%m%d-%H%M%S)"
mv "$JOGO" "$ANTIGO" || erro "Nao consegui trocar a pasta."
if ! mv "$NOVO/$NOME" "$JOGO"; then mv "$ANTIGO" "$JOGO"; erro "Nao consegui trocar a pasta; a de antes voltou."; fi
echo
echo "Pronto! O jogo foi atualizado, com os saves e o painel de antes."
echo "A versao de antes esta guardada em: $ANTIGO"
echo "Para abrir: \"$JOGO/jogar.sh\", ou o icone de sempre."
