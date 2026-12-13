#!/usr/bin/env bash
# O SEMESTRE INTEIRO: as seis provas seguidas, com o piloto, passando pelas telas entre elas
# (TelaDoSemestre) e pela escolha do aprendizado (EscolhaDoAprendizado) - o que a linha de base do
# semestre pula, porque ela vai direto a uma prova (--etapa). Nao compara a nota com gravada nenhuma:
# confere so que o semestre chega ao fim (a linha SEMESTRE) sem o jogo quebrar. Uns 2,5 minutos por
# semente (143 s numa maquina de 4 nucleos, em 13/12/2026).
#
#   bash Ferramentas/semestre-inteiro.sh                    # a semente 1
#   SEMENTES="1 7" bash Ferramentas/semestre-inteiro.sh     # uma depois da outra
#
# JOGO e SAIDA como na linha-de-base.sh. O desenho das telas o script nao ve: so que nao quebram.

set -uo pipefail
RAIZ="$(cd "$(dirname "$0")/.." && pwd)"
SEMENTES="${SEMENTES:-1}"

JOGO="${JOGO:-}"
if [ -z "$JOGO" ]; then
    for c in "$RAIZ/build/DPIBulletHellRe" "$RAIZ/cmake-build-debug/DPIBulletHellRe" "$RAIZ/../build/DPIBulletHellRe"; do
        [ -x "$c" ] && { JOGO="$c"; break; }
    done
fi
[ -x "${JOGO:-}" ] || { echo "!!! nao achei o executavel; diga qual com JOGO=..."; exit 2; }
JOGO="$(cd "$(dirname "$JOGO")" && pwd)/$(basename "$JOGO")"
SAIDA="${SAIDA:-$(mktemp -d)}"; mkdir -p "$SAIDA"

falhas=0
for S in $SEMENTES; do
    log="$SAIDA/semestre_$S.log"
    ( cd "$RAIZ" && SDL_VIDEODRIVER=offscreen SDL_AUDIODRIVER=dummy timeout 1500 "$JOGO" --semestre --semente "$S" \
        --passo 0.016 --piloto segue --atira --relatorio --sair-no-fim > "$log" 2>&1 )
    rc=$?
    fim=$(grep -E '^SEMESTRE ' "$log" | tr -d '\r')
    if [ $rc = 0 ] && [ -n "$fim" ]; then
        echo "semente $S: $fim"
    else
        echo "!!! semente $S: o semestre nao chegou ao fim (rc=$rc); o fim do log:"
        tail -5 "$log" | sed 's/^/    /'
        falhas=$((falhas+1))
    fi
    grep -E '^FIM|aprendeu' "$log" | tr -d '\r' | sed 's/^/    /'
done
echo "semestres=$(echo $SEMENTES | wc -w) quebrados=$falhas (saidas em $SAIDA)"
[ $falhas = 0 ]
