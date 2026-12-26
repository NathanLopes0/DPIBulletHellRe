# ATUALIZA O JOGO nesta pasta para a versao mais nova da master. Quem chama este script e o proprio
# jogo, ao abrir (Source/Motor/Atualizador.cpp), ou o Atualizar.bat.
#
# Compara o versao.txt daqui com o publicado; se forem diferentes, baixa o zip, extrai numa pasta
# de trabalho e troca so o que vem no pacote. A pasta Saves e o que mais houver aqui nao entram na
# troca. Se algo falhar no meio, os arquivos de antes voltam para o lugar.
#
# Roda no Windows PowerShell 5.1, o que ja vem no Windows. So ASCII: sem BOM, ele le o arquivo na
# pagina de codigo do Windows.
#
# O Atualizar.bat faz tudo de uma vez, com o jogo fechado. O jogo o chama em fases, sem janela:
#   baixar     com o jogo aberto: baixa e prepara tudo na pasta de trabalho, sem tocar no jogo;
#   trocar     espera o jogo sair, troca os arquivos e o abre de novo - na versao nova ou, se a
#              troca falhou, na de antes;
#   restaurar  espera o jogo sair, desfaz uma troca interrompida e o abre de novo.
#
# Codigos de saida: 0 atualizado, preparado (baixar) ou ja na mais nova; 1 nao deu.
param(
    # De onde baixar. Os testes (Ferramentas/testes/atualizador.ps1) passam um file:///.
    [string]$De = 'https://github.com/NathanLopes0/DPIBulletHellRe/releases/download/teste-semestre',
    [ValidateSet('tudo', 'baixar', 'trocar', 'restaurar')][string]$Fase = 'tudo',
    # A pasta do jogo: outra que nao a de cima so quando o script roda de dentro da pasta de trabalho.
    [string]$Pasta = (Split-Path -Parent $PSScriptRoot),
    # O jogo que chamou.
    [int]$Processo = 0,
    # O jogo foi aberto pelo atalho do Modo Semestre, e volta nele.
    [switch]$Semestre
)

$ErrorActionPreference = 'Stop'
$jogo     = $Pasta
$exe      = Join-Path $jogo 'DPIBulletHellRe.exe'
$trabalho = Join-Path $jogo '.atualizacao'
$antigo   = Join-Path $trabalho 'antigo'
$novo     = Join-Path $trabalho 'novo'
$pacote   = Join-Path $novo 'DPIBulletHellRe-windows'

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

function JogoAberto { @(Get-Process -Name DPIBulletHellRe -ErrorAction SilentlyContinue).Count -gt 0 }

# Move insistindo um pouco: o antivirus segura por um instante um arquivo que acabou de aparecer.
function Mover([string]$de, [string]$para) {
    for ($tentativa = 1; ; $tentativa++) {
        try { Move-Item -LiteralPath $de -Destination $para; return }
        catch { if ($tentativa -ge 8) { throw }; Start-Sleep -Milliseconds 250 }
    }
}

# Se os dois sao o mesmo arquivo. As DLLs quase nunca mudam, e ficar sem uma impede o jogo de abrir.
function Iguais([string]$um, [string]$outro) {
    if (-not (Test-Path -LiteralPath $um -PathType Leaf) -or -not (Test-Path -LiteralPath $outro -PathType Leaf)) { return $false }
    (Get-FileHash -LiteralPath $um).Hash -eq (Get-FileHash -LiteralPath $outro).Hash
}

# Espera o jogo que chamou sair. O executavel aberto nao pode ser trocado.
function EsperarOJogo {
    if ($Processo -gt 0) {
        $quem = Get-Process -Id $Processo -ErrorAction SilentlyContinue
        if ($quem -and -not $quem.WaitForExit(20000)) { throw 'O jogo nao se fechou.' }
    }
    if (JogoAberto) { throw 'O jogo esta aberto. Feche-o e tente de novo.' }
}

# Abre o jogo de volta, sem procurar versao nova outra vez. Sem o ShellExecute: por ele, o Windows
# poderia perguntar de novo se o programa e confiavel.
function AbrirOJogo {
    $como = New-Object Diagnostics.ProcessStartInfo
    $como.FileName = $exe
    $como.Arguments = '--sem-atualizar'
    if ($Semestre) { $como.Arguments = '--semestre --sem-atualizar' }
    $como.WorkingDirectory = $jogo
    $como.UseShellExecute = $false
    [Diagnostics.Process]::Start($como) | Out-Null
}

# Devolve os arquivos de antes. Serve a uma falha no meio da troca e a uma troca interrompida (a
# janela fechada, a luz que caiu): enquanto a pasta "antigo" existir, a troca nao terminou.
function Restaurar {
    if (-not (Test-Path -LiteralPath $antigo)) { return }
    foreach ($item in @(Get-ChildItem -LiteralPath $antigo -Force)) {
        $destino = Join-Path $jogo $item.Name
        if (Test-Path -LiteralPath $destino) { Remove-Item -LiteralPath $destino -Recurse -Force }
        Mover $item.FullName $destino
    }
    Remove-Item -LiteralPath $antigo -Recurse -Force
}

# Baixa e prepara a versao publicada em $pacote. Devolve $false se a daqui ja e ela.
function Baixar {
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
        return $false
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
    # O jogo acompanha o tamanho deste arquivo para encher a barra.
    $zip = Join-Path $trabalho 'jogo.zip'
    try { $rede.DownloadFile("$De/DPIBulletHellRe-windows.zip", $zip) }
    catch { throw 'O download falhou. Nada foi mudado; tente de novo daqui a alguns minutos.' }
    if ($publicada -match '(?m)^sha256: ([0-9a-f]{64})') {
        $certo = $Matches[1]
        if ((Get-FileHash -LiteralPath $zip -Algorithm SHA256).Hash -ne $certo) {
            throw 'O que foi baixado nao confere com o publicado. Nada foi mudado; tente de novo daqui a alguns minutos.'
        }
    }

    Write-Host 'Extraindo...'
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    try { [IO.Compression.ZipFile]::ExtractToDirectory($zip, $novo) }
    catch { throw "Nao consegui extrair o que foi baixado. Nada foi mudado; tente de novo. ($($_.Exception.Message))" }
    ConferirOPacote
    return $true
}

function ConferirOPacote {
    foreach ($obrigatorio in 'DPIBulletHellRe.exe', 'Assets', 'versao.txt') {
        if (-not (Test-Path -LiteralPath (Join-Path $pacote $obrigatorio))) {
            throw "O pacote baixado veio sem $obrigatorio. Nada foi mudado."
        }
    }
}

# Troca os arquivos do jogo pelos de $pacote.
function Trocar {
    ConferirOPacote
    Write-Host 'Trocando os arquivos...'
    New-Item -ItemType Directory -Path $antigo | Out-Null
    try {
        # O executavel por ultimo: se a luz cair no meio, ainda ha um para abrir, e ele desfaz a troca.
        $itens = @(Get-ChildItem -LiteralPath $pacote -Force | Sort-Object { $_.Name -eq 'DPIBulletHellRe.exe' })
        foreach ($item in $itens) {
            if ($item.Name -eq 'Saves') { continue }
            $destino = Join-Path $jogo $item.Name
            if (Iguais $item.FullName $destino) { continue }
            if (Test-Path -LiteralPath $destino) { Mover $destino (Join-Path $antigo $item.Name) }
            Mover $item.FullName $destino
        }
        # A troca vale a partir daqui: renomear e um passo so, apagar nao.
        Rename-Item -LiteralPath $antigo -NewName 'lixo'
    } catch {
        $motivo = $_.Exception.Message
        Restaurar
        throw "Nao consegui trocar os arquivos, e a versao de antes foi mantida. Feche o que estiver usando a pasta do jogo e tente de novo. ($motivo)"
    }
    Remove-Item -LiteralPath $trabalho -Recurse -Force -ErrorAction SilentlyContinue
    Write-Host "Pronto: o jogo esta na versao $(Versao ([IO.File]::ReadAllText((Join-Path $jogo 'versao.txt')))). Os seus saves continuam na pasta Saves."
}

# Um atualizador por vez: dois jogos abertos juntos mexeriam na mesma pasta de trabalho.
$vez = New-Object Threading.Mutex($false, 'Local\DPIBulletHellRe-atualizar')
$minha = $false
try {
    $paciencia = 30000
    if ($Fase -eq 'baixar') { $paciencia = 0 }
    try { $minha = $vez.WaitOne($paciencia) }
    catch [Threading.AbandonedMutexException] { $minha = $true }
    if (-not $minha) { throw 'Outra atualizacao esta andando. Espere ela terminar.' }

    switch ($Fase) {
        'tudo' {
            if (JogoAberto) { throw 'O jogo esta aberto. Feche-o e tente de novo.' }
            Restaurar
            if (Baixar) { Trocar }
        }
        'baixar' {
            # Outro jogo aberto nao deixaria trocar nada depois.
            if (@(Get-Process -Name DPIBulletHellRe -ErrorAction SilentlyContinue | Where-Object { $_.Id -ne $Processo }).Count -gt 0) {
                throw 'Ha outro jogo aberto.'
            }
            # Uma troca pela metade guarda os arquivos de antes na pasta de trabalho, que o Baixar apaga.
            if (Test-Path -LiteralPath $antigo) { throw 'Ha uma troca interrompida.' }
            if (-not (Baixar)) { throw 'Nao ha o que trocar.' }
        }
        'trocar' {
            EsperarOJogo
            Trocar
        }
        'restaurar' {
            EsperarOJogo
            Restaurar
        }
    }
    $codigo = 0
} catch {
    Write-Host ''
    Write-Host $_.Exception.Message
    $codigo = 1
} finally {
    if ($minha) { $vez.ReleaseMutex() }
    $vez.Dispose()
}
# O jogo volta de qualquer jeito: na versao nova ou na de antes.
if ($Fase -in 'trocar', 'restaurar' -and -not (JogoAberto)) { AbrirOJogo }
exit $codigo
