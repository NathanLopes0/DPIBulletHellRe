# ATUALIZA O JOGO nesta pasta para a versao de teste mais nova (o Atualizar.bat chama este script).
#
# Compara o versao.txt daqui com o publicado; se forem diferentes, baixa o zip, extrai numa pasta
# de trabalho e troca so o que vem no pacote. A pasta Saves e o que mais houver aqui nao entram na
# troca. Se algo falhar no meio, os arquivos de antes voltam para o lugar.
#
# Roda no Windows PowerShell 5.1, o que ja vem no Windows. So ASCII: sem BOM, ele le o arquivo na
# pagina de codigo do Windows.
#
# Codigos de saida: 0 atualizado ou ja na mais nova; 1 nao deu.
param(
    # De onde baixar. Os testes (Ferramentas/testes/atualizador.ps1) passam um file:///.
    [string]$De = 'https://github.com/NathanLopes0/DPIBulletHellRe/releases/download/teste-semestre'
)

$ErrorActionPreference = 'Stop'
$jogo     = Split-Path -Parent $PSScriptRoot
$trabalho = Join-Path $jogo '.atualizacao'
$antigo   = Join-Path $trabalho 'antigo'
$novo     = Join-Path $trabalho 'novo'

function Versao([string]$texto) { ($texto -split "`r?`n")[0].Trim() }

# Os tamanhos do versao.txt, em bytes: "jogo" e a pasta extraida, "download" e o zip (so no
# publicado). Sem a linha, devolve $null.
function Tamanho([string]$texto, [string]$qual) {
    if ($texto -match "(?m)^${qual}: (\d+)") { return [long]$Matches[1] }
}
function Legivel([long]$bytes) {
    $brasil = [Globalization.CultureInfo]::GetCultureInfo('pt-BR')
    if ([Math]::Abs($bytes) -ge 1MB) { return ($bytes / 1MB).ToString('0.0', $brasil) + ' MB' }
    if ([Math]::Abs($bytes) -ge 1KB) { return ($bytes / 1KB).ToString('0', $brasil) + ' KB' }
    "$bytes bytes"
}
function Diferenca([long]$bytes) {
    if ($bytes -eq 0) { return 'mesmo tamanho' }
    if ($bytes -gt 0) { return "+$(Legivel $bytes)" }
    Legivel $bytes
}

# Devolve os arquivos de antes. Serve a uma falha no meio da troca e a uma troca interrompida (a
# janela fechada, a luz que caiu): enquanto a pasta "antigo" existir, a troca nao terminou.
function Restaurar {
    if (-not (Test-Path -LiteralPath $antigo)) { return }
    foreach ($item in @(Get-ChildItem -LiteralPath $antigo -Force)) {
        $destino = Join-Path $jogo $item.Name
        if (Test-Path -LiteralPath $destino) { Remove-Item -LiteralPath $destino -Recurse -Force }
        Move-Item -LiteralPath $item.FullName -Destination $destino
    }
    Remove-Item -LiteralPath $antigo -Recurse -Force
}

try {
    $exe = Join-Path $jogo 'DPIBulletHellRe.exe'
    if (@(Get-Process -Name DPIBulletHellRe -ErrorAction SilentlyContinue).Count -gt 0) {
        throw 'O jogo esta aberto. Feche-o e tente de novo.'
    }
    Restaurar

    [Net.ServicePointManager]::SecurityProtocol = [Net.ServicePointManager]::SecurityProtocol -bor [Net.SecurityProtocolType]::Tls12
    $rede = New-Object Net.WebClient

    Write-Host 'Procurando uma versao nova...'
    try { $publicada = $rede.DownloadString("$De/versao.txt") }
    catch { throw 'Nao consegui ver a versao publicada. Confira a internet; se ela estiver boa, uma versao nova pode estar sendo publicada agora: tente daqui a alguns minutos.' }

    $aqui = ''
    $arquivoDaVersao = Join-Path $jogo 'versao.txt'
    if (Test-Path -LiteralPath $arquivoDaVersao) { $aqui = [IO.File]::ReadAllText($arquivoDaVersao) }
    if ((Test-Path -LiteralPath $exe) -and (Versao $aqui) -eq (Versao $publicada)) {
        Write-Host "Voce ja esta na versao mais nova ($(Versao $aqui))."
        exit 0
    }

    if (Test-Path -LiteralPath $trabalho) { Remove-Item -LiteralPath $trabalho -Recurse -Force }
    New-Item -ItemType Directory -Path $trabalho | Out-Null

    $tamanhoAqui  = Tamanho $aqui 'jogo'
    $tamanhoNovo  = Tamanho $publicada 'jogo'
    $tamanhoDoZip = Tamanho $publicada 'download'
    if ($null -ne $tamanhoAqui) { Write-Host "A sua versao:  $(Versao $aqui), $(Legivel $tamanhoAqui)" }
    if ($null -ne $tamanhoNovo) {
        $comparada = ''
        if ($null -ne $tamanhoAqui) { $comparada = " ($(Diferenca ($tamanhoNovo - $tamanhoAqui)))" }
        Write-Host "A versao nova: $(Versao $publicada), $(Legivel $tamanhoNovo)$comparada"
    }
    $doZip = ''
    if ($null -ne $tamanhoDoZip) { $doZip = " ($(Legivel $tamanhoDoZip), compactado)" }
    Write-Host "Baixando o jogo inteiro$doZip..."
    $zip = Join-Path $trabalho 'jogo.zip'
    try { $rede.DownloadFile("$De/DPIBulletHellRe-windows.zip", $zip) }
    catch { throw 'O download falhou. Nada foi mudado; tente de novo daqui a alguns minutos.' }

    Write-Host 'Extraindo...'
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    try { [IO.Compression.ZipFile]::ExtractToDirectory($zip, $novo) }
    catch { throw "Nao consegui extrair o que foi baixado. Nada foi mudado; tente de novo. ($($_.Exception.Message))" }
    $pacote = Join-Path $novo 'DPIBulletHellRe-windows'
    foreach ($obrigatorio in 'DPIBulletHellRe.exe', 'Assets', 'versao.txt') {
        if (-not (Test-Path -LiteralPath (Join-Path $pacote $obrigatorio))) {
            throw "O pacote baixado veio sem $obrigatorio. Nada foi mudado."
        }
    }

    Write-Host 'Trocando os arquivos...'
    New-Item -ItemType Directory -Path $antigo | Out-Null
    try {
        foreach ($item in @(Get-ChildItem -LiteralPath $pacote -Force)) {
            if ($item.Name -eq 'Saves') { continue }
            $destino = Join-Path $jogo $item.Name
            if (Test-Path -LiteralPath $destino) {
                Move-Item -LiteralPath $destino -Destination (Join-Path $antigo $item.Name)
            }
            Move-Item -LiteralPath $item.FullName -Destination $destino
        }
        # A troca vale a partir daqui: renomear e um passo so, apagar nao.
        Rename-Item -LiteralPath $antigo -NewName 'lixo'
    } catch {
        $motivo = $_.Exception.Message
        Restaurar
        throw "Nao consegui trocar os arquivos, e a versao de antes foi mantida. Feche o que estiver usando a pasta do jogo e tente de novo. ($motivo)"
    }
    Remove-Item -LiteralPath $trabalho -Recurse -Force -ErrorAction SilentlyContinue

    Write-Host "Pronto: o jogo esta na versao $(Versao ([IO.File]::ReadAllText($arquivoDaVersao))). Os seus saves continuam na pasta Saves."
    exit 0
} catch {
    Write-Host ''
    Write-Host $_.Exception.Message
    exit 1
}
