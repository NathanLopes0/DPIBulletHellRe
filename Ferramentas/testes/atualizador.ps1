# TESTA O ATUALIZADOR do pacote de teste (Ferramentas/pacote-de-teste/) com o zip de verdade.
#
#   powershell -ExecutionPolicy Bypass -File Ferramentas/testes/atualizador.ps1 -Publicado <pasta>
#
# <pasta> tem o DPIBulletHellRe-windows.zip e o versao.txt, como na pagina da versao do Windows.
# Roda no GitHub (.github/workflows/versao-de-teste.yml), no Windows PowerShell 5.1.
param([Parameter(Mandatory = $true)][string]$Publicado)

$ErrorActionPreference = 'Stop'
$Publicado = (Resolve-Path -LiteralPath $Publicado).Path
$noWindows = $env:OS -eq 'Windows_NT'
$shell = (Get-Process -Id $PID).Path
$raiz = Join-Path ([IO.Path]::GetTempPath()) ('dpi atualizador ' + [Guid]::NewGuid().ToString('N'))
$modelo = Join-Path $PSScriptRoot '../pacote-de-teste'
$script:falhas = 0

function Conferir([bool]$certo, [string]$o_que) {
    if ($certo) { Write-Host "  ok     $o_que" } else { Write-Host "  FALHOU $o_que"; $script:falhas++ }
}
function Endereco([string]$pasta) { 'file:///' + $pasta.Replace('\', '/').Trim('/') }
function Ler([string]$jogo, [string]$nome) {
    $c = Join-Path $jogo $nome
    if (Test-Path -LiteralPath $c) { [IO.File]::ReadAllText($c).Trim() } else { '(nao existe)' }
}
# Uma instalacao antiga, numa pasta com espaco e colchetes no nome.
function Instalar([string]$nome) {
    $jogo = Join-Path $raiz "$nome [jogo]"
    foreach ($d in 'Assets', 'Saves', 'Atualizador') { [IO.Directory]::CreateDirectory((Join-Path $jogo $d)) | Out-Null }
    foreach ($f in 'DPIBulletHellRe.exe', 'versao.txt', 'Assets/velho.txt', 'Saves/aluno.json', 'meu.txt') {
        [IO.File]::WriteAllText((Join-Path $jogo $f), "antes")
    }
    [IO.File]::Copy((Join-Path $modelo 'Atualizar.bat'), (Join-Path $jogo 'Atualizar.bat'))
    [IO.File]::Copy((Join-Path $modelo 'Atualizador/atualizar.ps1'), (Join-Path $jogo 'Atualizador/atualizar.ps1'))
    $jogo
}
function Atualizar([string]$jogo, [string]$de) {
    & $shell -NoProfile -ExecutionPolicy Bypass -File (Join-Path $jogo 'Atualizador/atualizar.ps1') -De $de | Tee-Object -Variable linhas | Out-Host
    $script:saida = $linhas -join "`n"
    $script:codigo = $LASTEXITCODE
}
function Intacta([string]$jogo) {
    Conferir ($script:codigo -eq 1) 'avisa que nao deu'
    Conferir ((Ler $jogo 'DPIBulletHellRe.exe') -eq 'antes') 'o executavel de antes ficou'
    Conferir ((Ler $jogo 'versao.txt') -eq 'antes') 'a versao de antes ficou'
    Conferir ((Ler $jogo 'Assets/velho.txt') -eq 'antes') 'os Assets de antes ficaram'
    Conferir ((Ler $jogo 'Saves/aluno.json') -eq 'antes') 'o save ficou'
}

$versao = [IO.File]::ReadAllText((Join-Path $Publicado 'versao.txt')).Trim()
$bom = Endereco $Publicado
try {
    Write-Host '== atualiza uma versao antiga'
    $jogo = Instalar 'antiga'
    # 300 KB a menos que a publicada.
    if ($versao -notmatch '(?m)^jogo: (\d+)') { throw 'O versao.txt publicado veio sem o tamanho do jogo.' }
    [IO.File]::WriteAllText((Join-Path $jogo 'versao.txt'), "antes`njogo: $([long]$Matches[1] - 300KB)`n")
    if ($noWindows) {
        # Pelo .bat, como quem joga. O "<nul" responde ao pause.
        $env:DPI_BAT = Join-Path $jogo 'Atualizar.bat'; $env:DPI_DE = $bom
        cmd /c '""%DPI_BAT%" -De "%DPI_DE%" <nul"' | Tee-Object -Variable linhas | Out-Host
        $script:saida = $linhas -join "`n"
    } else { Atualizar $jogo $bom }
    Conferir ($script:saida -match 'A versao nova: \d+\.\d+(\.\d+)?, .* MB \(\+300 KB\)') 'mostra o numero da versao nova e quanto ela cresce'
    Conferir ($script:saida -match 'jogo inteiro \(\d+,\d MB, compactado\)') 'mostra o tamanho do download'
    # O publicado tem uma linha a mais, a do tamanho do zip.
    Conferir ($versao.StartsWith((Ler $jogo 'versao.txt'))) 'a versao e a publicada'
    Conferir ((Get-Item -LiteralPath (Join-Path $jogo 'DPIBulletHellRe.exe')).Length -gt 1MB) 'o executavel e o novo'
    Conferir (Test-Path -LiteralPath (Join-Path $jogo 'Assets/semestre.json')) 'os Assets sao os novos'
    Conferir ((Ler $jogo 'Assets/velho.txt') -eq '(nao existe)') 'um Asset que saiu do jogo nao fica'
    Conferir ((Ler $jogo 'Saves/aluno.json') -eq 'antes') 'o save ficou'
    Conferir ((Ler $jogo 'meu.txt') -eq 'antes') 'um arquivo que nao e do jogo ficou'
    Conferir (-not (Test-Path -LiteralPath (Join-Path $jogo '.atualizacao'))) 'a pasta de trabalho some'

    Write-Host '== ja na mais nova: nao baixa de novo'
    [IO.File]::WriteAllText((Join-Path $jogo 'Assets/marca.txt'), 'antes')
    Atualizar $jogo $bom
    Conferir ($script:codigo -eq 0) 'termina bem'
    Conferir ((Ler $jogo 'Assets/marca.txt') -eq 'antes') 'nao trocou nada'

    Write-Host '== sem conexao'
    $jogo = Instalar 'sem conexao'
    Atualizar $jogo (Endereco (Join-Path $raiz 'nao existe'))
    Intacta $jogo

    Write-Host '== download pela metade'
    $ruim = Join-Path $raiz 'ruim'
    [IO.Directory]::CreateDirectory($ruim) | Out-Null
    [IO.File]::WriteAllText((Join-Path $ruim 'versao.txt'), 'outra')
    $bytes = [IO.File]::ReadAllBytes((Join-Path $Publicado 'DPIBulletHellRe-windows.zip'))
    $metade = New-Object byte[] ([int]($bytes.Length / 2))
    [Array]::Copy($bytes, $metade, $metade.Length)
    [IO.File]::WriteAllBytes((Join-Path $ruim 'DPIBulletHellRe-windows.zip'), $metade)
    $jogo = Instalar 'metade'
    Atualizar $jogo (Endereco $ruim)
    Intacta $jogo

    Write-Host '== download do tamanho certo, com um byte trocado'
    [IO.File]::WriteAllText((Join-Path $ruim 'versao.txt'), $versao)
    $bytes[[int]($bytes.Length / 2)] = $bytes[[int]($bytes.Length / 2)] -bxor 0xFF
    [IO.File]::WriteAllBytes((Join-Path $ruim 'DPIBulletHellRe-windows.zip'), $bytes)
    $jogo = Instalar 'byte trocado'
    Atualizar $jogo (Endereco $ruim)
    Intacta $jogo
    Conferir ($script:saida -match 'nao confere') 'diz que o download nao confere'

    if ($noWindows) {
        # So o Windows impede de mover um arquivo aberto.
        Write-Host '== um arquivo em uso no meio da troca'
        $jogo = Instalar 'em uso'
        $preso = [IO.File]::Open((Join-Path $jogo 'versao.txt'), 'Open', 'Read', 'Read')
        try { Atualizar $jogo $bom } finally { $preso.Close() }
        Intacta $jogo
    }

    Write-Host '== uma troca interrompida antes volta ao que era'
    $jogo = Instalar 'interrompida'
    $antigo = Join-Path $jogo '.atualizacao/antigo'
    [IO.Directory]::CreateDirectory($antigo) | Out-Null
    [IO.Directory]::Move((Join-Path $jogo 'Assets'), (Join-Path $antigo 'Assets'))
    Atualizar $jogo (Endereco (Join-Path $raiz 'nao existe'))
    Intacta $jogo
} finally {
    Remove-Item -LiteralPath $raiz -Recurse -Force -ErrorAction SilentlyContinue
}
if ($script:falhas) { Write-Host "$($script:falhas) falha(s)"; exit 1 }
Write-Host 'tudo certo'
exit 0
