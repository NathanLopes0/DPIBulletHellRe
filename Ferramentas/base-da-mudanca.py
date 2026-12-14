#!/usr/bin/env python3
"""
A PARTIR DE QUE COMMIT O CI CONTA "O QUE MUDOU".

O passo "Escolher as batalhas" do .github/workflows/testes.yml chama este script e passa o commit
que ele escolhe ao Ferramentas/batalhas-afetadas.py, que classifica os arquivos mudados entre esse
commit e o HEAD. Este script so escolhe o ponto de partida; o que rodar e escolha do outro.

    python3 Ferramentas/base-da-mudanca.py      # le o evento do ambiente (abaixo)

Le do ambiente: EVENTO (github.event_name), REF (github.ref), ANTES (github.event.before),
BASE_DO_PR (github.event.pull_request.base.sha), PRINCIPAL (a branch padrao, a master), INTEGRACAO
(as branches que juntam passos, separadas por espaco) e TODAS (o "todas" do workflow_dispatch).

Escreve uma linha, "<commit> <de onde>", ou "- <por que>" quando tudo deve rodar. As explicacoes de
uma escolha conservadora vao para a saida de erro, e aparecem no log do passo.

  pull request          o ponto em que ele sai da branch de destino: todas as mudancas do PR (o PR
                        da feat/modo-semestre para a master e o semestre inteiro).
  push na master        o commit de antes do push; se ele nao existe (push forcado), tudo.
  push numa branch de   o commit de antes do push, se ele existe e e ancestral do HEAD: o que aquele
  integracao            push trouxe, inclusive o que um merge de outra branch trouxe. Os passos ja
                        testados num push anterior nao rodam de novo. Se o commit de antes nao serve
                        (branch nova, push forcado, historia reescrita), o ponto em que ela saiu da
                        master: a branch inteira, como antes - nunca menos.
  push noutra branch    o ponto em que ela saiu da master ou de uma branch de integracao, o mais
                        recente: uma branch de passo testa so o passo.
  workflow_dispatch     tudo; com "todas" desmarcado, como num push noutra branch.
  schedule e o resto    tudo.

O incremental da branch de integracao so e seguro se cada push dela tiver a sua execucao: o
concurrency do workflow da a cada push dela um grupo proprio (github.run_id), para um push novo nao
cancelar o anterior. Uma execucao que falhou tem de ser rodada de novo (Re-run), e nao deixada para
o proximo push, que so testa o que ele trouxe.
"""

import os
import subprocess
import sys

ZEROS = '0' * 40


def _git(args, raiz):
    r = subprocess.run(['git'] + args, cwd=raiz, capture_output=True, text=True)
    return r.returncode, r.stdout.strip()


def _commit(ref, raiz):
    """O sha do commit, ou None se ele nao existe neste clone."""
    if not ref or ref.strip('0') == '':
        return None
    rc, sha = _git(['rev-parse', '-q', '--verify', f'{ref}^{{commit}}'], raiz)
    return sha if rc == 0 and sha else None


def _ancestral(a, b, raiz):
    return _git(['merge-base', '--is-ancestor', a, b], raiz)[0] == 0


def _merge_base(a, b, raiz):
    rc, sha = _git(['merge-base', a, b], raiz)
    return sha if rc == 0 and sha else None


def base_da_branch(principal, integracao, ref, raiz):
    """O ponto em que a branch saiu da master ou de uma branch de integracao, o mais recente.
    Uma branch de integracao nao conta para ela mesma: ela compara com a master."""
    base = _merge_base(f'origin/{principal}', 'HEAD', raiz)
    if base is None:
        return None, ''
    de = principal
    for b in integracao:
        if ref == f'refs/heads/{b}' or _commit(f'origin/{b}', raiz) is None:
            continue
        mb = _merge_base(f'origin/{b}', 'HEAD', raiz)
        if mb and mb != base and _ancestral(base, mb, raiz):
            base, de = mb, b
    return base, de


def escolher(evento, ref='', antes='', base_do_pr='', principal='master', integracao=(), todas='',
             raiz='.', avisar=lambda m: None):
    """(base, de): base None quer dizer tudo."""
    integracao = list(integracao)
    if evento == 'pull_request':
        base = _merge_base(base_do_pr, 'HEAD', raiz) if _commit(base_do_pr, raiz) else None
        return base, 'a branch de destino'
    if evento == 'push':
        if ref == f'refs/heads/{principal}':
            # Num push forcado o commit de antes pode nem existir mais.
            return _commit(antes, raiz), 'o push anterior'
        if any(ref == f'refs/heads/{b}' for b in integracao):
            sha = _commit(antes, raiz)
            topo = _commit('HEAD', raiz)
            if sha is None:
                avisar('o commit de antes do push nao existe aqui (branch nova ou push forcado): '
                       'a branch inteira, desde a master')
            elif sha == topo:
                avisar('o commit de antes do push e o proprio HEAD: a branch inteira, desde a master')
            elif not _ancestral(sha, 'HEAD', raiz):
                avisar('o commit de antes do push nao e ancestral do HEAD (historia reescrita): '
                       'a branch inteira, desde a master')
            else:
                return sha, 'o push anterior nesta branch de integracao'
            return _merge_base(f'origin/{principal}', 'HEAD', raiz), principal
        return base_da_branch(principal, integracao, ref, raiz)
    if evento == 'workflow_dispatch' and todas == 'false':
        base, de = base_da_branch(principal, integracao, ref, raiz)
        if base is not None and base == _commit('HEAD', raiz):
            base = _commit('HEAD~1', raiz)
        return base, de
    return None, 'pedido' if evento == 'workflow_dispatch' else evento


def main(env=os.environ, raiz='.'):
    base, de = escolher(env.get('EVENTO', ''), env.get('REF', ''), env.get('ANTES', ''),
                        env.get('BASE_DO_PR', ''), env.get('PRINCIPAL', '') or 'master',
                        env.get('INTEGRACAO', '').split(), env.get('TODAS', ''), raiz,
                        avisar=lambda m: print(f'base-da-mudanca: {m}', file=sys.stderr))
    linha = f'{base} {de}' if base else f'- {de or "sem ponto de partida"}'
    print(linha)
    return linha


if __name__ == '__main__':
    main()
