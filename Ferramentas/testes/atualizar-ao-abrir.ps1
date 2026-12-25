# TESTA O JOGO SE ATUALIZANDO AO ABRIR (Source/Motor/Atualizador.cpp), com o executavel de verdade.
#
#   powershell -ExecutionPolicy Bypass -File Ferramentas/testes/atualizar-ao-abrir.ps1 -Publicado <pasta> -Fotos <pasta>
#
# <Publicado> tem o DPIBulletHellRe-windows.zip compilado agora. Ele e instalado como se fosse de uma
# versao antiga, e a versao que ele baixa e a da pagina teste-semestre. So roda no GitHub
# (.github/workflows/versao-de-teste.yml): para tirar a rede do jogo, muda o arquivo hosts da maquina.
param(
    [Parameter(Mandatory = $true)][string]$Publicado,
    [Parameter(Mandatory = $true)][string]$Fotos
)

$ErrorActionPreference = 'Stop'
if ($env:GITHUB_ACTIONS -ne 'true') { throw 'Este teste muda o arquivo hosts; so roda no GitHub.' }
Add-Type -AssemblyName System.IO.Compression.FileSystem, System.Drawing, System.Windows.Forms
$zip = (Resolve-Path -LiteralPath (Join-Path $Publicado 'DPIBulletHellRe-windows.zip')).Path
$raiz = Join-Path ([IO.Path]::GetTempPath()) ('dpi ao abrir ' + [Guid]::NewGuid().ToString('N'))
$hosts = Join-Path $env:SystemRoot 'System32\drivers\etc\hosts'
$hostsDeAntes = [IO.File]::ReadAllText($hosts)
$script:falhas = 0
[IO.Directory]::CreateDirectory($Fotos) | Out-Null
# A maquina do GitHub nao tem placa de video nem de som.
$env:SDL_RENDER_DRIVER = 'software'
$env:SDL_AUDIODRIVER = 'dummy'

function Conferir([bool]$certo, [string]$o_que) {
    if ($certo) { Write-Host "  ok     $o_que" } else { Write-Host "  FALHOU $o_que"; $script:falhas++ }
}
function Rede([bool]$ligada) {
    $texto = $hostsDeAntes
    if (-not $ligada) { $texto += "`r`n127.0.0.1 github.com`r`n" }
    [IO.File]::WriteAllText($hosts, $texto)
    ipconfig /flushdns | Out-Null
}
function Instalar([string]$nome) {
    $pasta = Join-Path $raiz $nome
    [IO.Compression.ZipFile]::ExtractToDirectory($zip, $pasta)
    $jogo = Join-Path $pasta 'DPIBulletHellRe-windows'
    [IO.File]::WriteAllText((Join-Path $jogo 'versao.txt'), "antes`r`njogo: 1`r`n")
    [IO.Directory]::CreateDirectory((Join-Path $jogo 'Saves')) | Out-Null
    [IO.File]::WriteAllText((Join-Path $jogo 'Saves/meu.txt'), 'antes')
    $jogo
}
function Versao([string]$jogo) {
    # No meio da troca o arquivo some por um instante.
    try { ([IO.File]::ReadAllText((Join-Path $jogo 'versao.txt')) -split "`r?`n")[0] } catch { '' }
}
function Abertos { @(Get-Process -Name DPIBulletHellRe -ErrorAction SilentlyContinue) }
function Abrir([string]$jogo, [string]$parametros = '') {
    $como = New-Object Diagnostics.ProcessStartInfo
    $como.FileName = Join-Path $jogo 'DPIBulletHellRe.exe'
    $como.Arguments = $parametros
    $como.WorkingDirectory = $jogo
    $como.UseShellExecute = $false
    [Diagnostics.Process]::Start($como)
}
function Fechar { Abertos | Stop-Process -Force; Start-Sleep -Milliseconds 500 }
function Fotografar([string]$nome) {
    $tela = [Windows.Forms.Screen]::PrimaryScreen.Bounds
    $foto = New-Object Drawing.Bitmap $tela.Width, $tela.Height
    $pincel = [Drawing.Graphics]::FromImage($foto)
    try { $pincel.CopyFromScreen(0, 0, 0, 0, $foto.Size); $foto.Save((Join-Path $Fotos "$nome.png")) }
    catch { Write-Host "  (sem foto: $($_.Exception.Message))" }
    finally { $pincel.Dispose(); $foto.Dispose() }
}
# Espera o jogo reabrir: outro processo, e nenhuma troca andando. Fotografa enquanto isso.
function EsperarReabrir([string]$jogo, [int]$primeiro, [string]$nome) {
    $relogio = [Diagnostics.Stopwatch]::StartNew()
    for ($i = 0; $relogio.Elapsed.TotalSeconds -lt 90; $i++) {
        if (@(Abertos | Where-Object { $_.Id -ne $primeiro }).Count -gt 0) {
            Start-Sleep -Seconds 4
            Fotografar "$nome-reaberto"
            Write-Host ("  reabriu em {0:0.0} s" -f ($relogio.Elapsed.TotalSeconds - 4))
            return $true
        }
        if ($i -lt 40) { Fotografar ("$nome-{0:00}" -f $i) }
        Start-Sleep -Milliseconds 300
    }
    $false
}
# O jogo abriu e continua o mesmo processo, sem mexer em nada.
function SegueNaDeAntes([string]$jogo, $processo) {
    Start-Sleep -Seconds 10
    Conferir (-not $processo.HasExited) 'o jogo abriu e continua aberto'
    Conferir ((Versao $jogo) -eq 'antes') 'a versao e a mesma'
    Conferir (-not (Test-Path -LiteralPath (Join-Path $jogo '.atualizacao'))) 'nao baixou nada'
}

try {
    Write-Host '== com internet e uma versao nova: atualiza e reabre'
    $jogo = Instalar 'com rede'
    $p = Abrir $jogo
    Conferir (EsperarReabrir $jogo $p.Id 'atualiza') 'o jogo reabriu'
    Conferir ((Versao $jogo) -match '^\d+\.\d+') "a versao agora e a publicada ($(Versao $jogo))"
    Conferir ([IO.File]::ReadAllText((Join-Path $jogo 'Saves/meu.txt')) -eq 'antes') 'o save ficou'
    Conferir (-not (Test-Path -LiteralPath (Join-Path $jogo '.atualizacao'))) 'a pasta de trabalho some'
    Conferir ((Abertos).Count -eq 1) 'so um jogo aberto'
    Fechar

    Write-Host '== a troca falha: volta na versao de antes'
    $jogo = Instalar 'preso'
    $preso = [IO.File]::Open((Join-Path $jogo 'versao.txt'), 'Open', 'Read', 'ReadWrite')
    try {
        $p = Abrir $jogo '--semestre'
        Conferir (EsperarReabrir $jogo $p.Id 'preso') 'o jogo reabriu'
    } finally { $preso.Close() }
    Conferir ((Versao $jogo) -eq 'antes') 'a versao de antes ficou'
    Conferir (Test-Path -LiteralPath (Join-Path $jogo 'Assets/semestre.json')) 'os Assets ficaram'
    $linha = (Get-CimInstance Win32_Process -Filter "Name = 'DPIBulletHellRe.exe'").CommandLine
    Conferir ($linha -match '--semestre --sem-atualizar') 'reabriu no Modo Semestre, sem procurar de novo'
    Fechar

    Write-Host '== dois jogos abertos juntos: nenhum fica pela metade'
    $jogo = Instalar 'dois'
    $a = Abrir $jogo
    $b = Abrir $jogo
    Start-Sleep -Seconds 45
    Fotografar 'dois'
    Conferir ((Abertos).Count -ge 1) 'sobrou um jogo aberto'
    Conferir ((Versao $jogo) -ne '') 'a pasta tem versao'
    Conferir ((Test-Path -LiteralPath (Join-Path $jogo 'Assets/semestre.json')) -and (Test-Path -LiteralPath (Join-Path $jogo 'DPIBulletHellRe.exe'))) 'o jogo esta inteiro'
    Conferir (-not (Test-Path -LiteralPath (Join-Path $jogo '.atualizacao/antigo'))) 'nenhuma troca ficou pela metade'
    Fechar

    Write-Host '== no gabinete: nem procura'
    $jogo = Instalar 'gabinete'
    $p = Abrir $jogo '--arcade'
    SegueNaDeAntes $jogo $p
    Fechar

    Rede $false
    Write-Host '== sem internet: abre na versao que tem'
    $jogo = Instalar 'sem rede'
    $p = Abrir $jogo
    SegueNaDeAntes $jogo $p
    Fotografar 'sem-rede'
    Fechar

    Write-Host '== uma troca interrompida: desfaz e abre'
    $antigo = Join-Path $jogo '.atualizacao/antigo'
    [IO.Directory]::CreateDirectory($antigo) | Out-Null
    foreach ($nome in 'Assets', 'Atualizador') { [IO.Directory]::Move((Join-Path $jogo $nome), (Join-Path $antigo $nome)) }
    $p = Abrir $jogo
    Conferir (EsperarReabrir $jogo $p.Id 'interrompida') 'o jogo reabriu'
    Conferir (Test-Path -LiteralPath (Join-Path $jogo 'Assets/semestre.json')) 'os Assets voltaram'
    Conferir (Test-Path -LiteralPath (Join-Path $jogo 'Atualizador/atualizar.ps1')) 'o atualizador voltou'
    Conferir (-not (Test-Path -LiteralPath $antigo)) 'nao sobra nada para desfazer'
    Fechar
} finally {
    Fechar
    [IO.File]::WriteAllText($hosts, $hostsDeAntes)
    Remove-Item -LiteralPath $raiz -Recurse -Force -ErrorAction SilentlyContinue
}
if ($script:falhas) { Write-Host "$($script:falhas) falha(s)"; exit 1 }
Write-Host 'tudo certo'
exit 0
