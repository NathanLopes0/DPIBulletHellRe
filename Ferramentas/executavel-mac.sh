#!/usr/bin/env bash
# O JOGO PARA MAC, um aplicativo (.app) num .zip, sem instalar o SDL2 na maquina de quem joga.
#
#   bash Ferramentas/executavel-mac.sh
#
# So roda num Mac, com o Xcode (ou as Command Line Tools), cmake e ninja (brew install cmake ninja).
# Quem nao tem um usa o do GitHub (.github/workflows/versao-mac.yml).
#
# O executavel e universal: o mesmo arquivo serve aos Macs com chip Apple e aos com Intel, do macOS
# 10.15 em diante. O SDL2 e compilado aqui, com o mesmo minimo do executavel-linux.sh, em
# build-pacotes/sdl-mac/ (uns minutos na primeira vez).
#
# Saida: dist/DPIBulletHellRe-mac.zip, com
#   DPI Bullet Hell.app   Contents/MacOS o jogo, Contents/Frameworks o SDL2, Contents/Resources os Assets/
#   LEIA-ME.txt           como abrir da primeira vez
# e dist/versao.txt, o que se publica ao lado do pacote.
#
# A assinatura e a local (ad-hoc), a que o chip Apple exige para rodar. Ela nao identifica quem fez o
# jogo: isso pede a conta paga de desenvolvedor da Apple. Por isso o macOS bloqueia a primeira abertura.
#
# O jogo grava em ~/Library/Application Support/DPIBulletHellRe/Saves, fora do aplicativo
# (Caminhos::DentroDeUmApp), e trocar o .app por um novo nao mexe no progresso.

set -euo pipefail
RAIZ="$(cd "$(dirname "$0")/.." && pwd)"
OBRA="$RAIZ/build-pacotes"
DEPS="$OBRA/sdl-mac"
PREFIXO="$DEPS/instalado"
BUILD="$OBRA/mac"
DIST="$RAIZ/dist"
PACOTE="$DIST/DPIBulletHellRe-mac"
APP="$PACOTE/DPI Bullet Hell.app"
MINIMO=10.15

SDL=2.32.10; IMAGE=2.8.8; MIXER=2.8.1; TTF=2.24.0
# O freetype do SDL_ttf pede um minimo que o CMake 4 ja nao aceita: dai o CMAKE_POLICY_VERSION_MINIMUM.
PARA_MAC=(-G Ninja -DCMAKE_BUILD_TYPE=Release "-DCMAKE_OSX_ARCHITECTURES=arm64;x86_64"
    "-DCMAKE_OSX_DEPLOYMENT_TARGET=$MINIMO" "-DCMAKE_PREFIX_PATH=$PREFIXO"
    -DCMAKE_POLICY_VERSION_MINIMUM=3.5)

compilar() { # repositorio pacote versao opcoes...
    local repo="$1" nome="$2" versao="$3"; shift 3
    [ -f "$DEPS/$nome-$versao.feito" ] && return
    echo "== $nome $versao"
    if [ ! -d "$DEPS/$nome-$versao" ]; then
        curl -fsSL --retry 4 -o "$DEPS/$nome.tar.gz" \
            "https://github.com/libsdl-org/$repo/releases/download/release-$versao/$nome-$versao.tar.gz"
        tar -xzf "$DEPS/$nome.tar.gz" -C "$DEPS"
        rm -f "${DEPS:?}/${nome:?}.tar.gz"
    fi
    cmake -S "$DEPS/$nome-$versao" -B "$DEPS/$nome-$versao/obra" "${PARA_MAC[@]}" \
        -DCMAKE_INSTALL_PREFIX="$PREFIXO" -DCMAKE_INSTALL_LIBDIR=lib \
        -DCMAKE_INSTALL_NAME_DIR=@rpath "$@" >/dev/null
    cmake --build "$DEPS/$nome-$versao/obra"
    cmake --install "$DEPS/$nome-$versao/obra" >/dev/null
    rm -rf "${DEPS:?}/${nome:?}-${versao:?}/obra"
    touch "$DEPS/$nome-$versao.feito"
}

mkdir -p "$DEPS"
compilar SDL SDL2 "$SDL" -DSDL_SHARED=ON -DSDL_STATIC=OFF -DSDL_TEST=OFF
compilar SDL_image SDL2_image "$IMAGE" -DSDL2IMAGE_BACKEND_STB=ON -DSDL2IMAGE_BACKEND_IMAGEIO=OFF \
    -DSDL2IMAGE_VENDORED=OFF -DSDL2IMAGE_AVIF=OFF -DSDL2IMAGE_JXL=OFF -DSDL2IMAGE_TIF=OFF \
    -DSDL2IMAGE_WEBP=OFF -DSDL2IMAGE_SAMPLES=OFF -DSDL2IMAGE_TESTS=OFF
compilar SDL_mixer SDL2_mixer "$MIXER" -DSDL2MIXER_VENDORED=OFF -DSDL2MIXER_SAMPLES=OFF \
    -DSDL2MIXER_VORBIS=STB -DSDL2MIXER_FLAC_LIBFLAC=OFF -DSDL2MIXER_FLAC_DRFLAC=ON \
    -DSDL2MIXER_MP3_MPG123=OFF -DSDL2MIXER_MP3_MINIMP3=ON -DSDL2MIXER_OPUS=OFF \
    -DSDL2MIXER_MOD=OFF -DSDL2MIXER_MIDI=OFF -DSDL2MIXER_WAVPACK=OFF -DSDL2MIXER_GME=OFF
compilar SDL_ttf SDL2_ttf "$TTF" -DSDL2TTF_VENDORED=ON -DSDL2TTF_HARFBUZZ=ON \
    -DSDL2TTF_SAMPLES=OFF

echo "== compilando o jogo"
cmake -S "$RAIZ" -B "$BUILD" "${PARA_MAC[@]}" -DCMAKE_BUILD_WITH_INSTALL_RPATH=ON \
    -DCMAKE_INSTALL_RPATH=@executable_path/../Frameworks >/dev/null
cmake --build "$BUILD" --target DPIBulletHellRe

echo "== montando o aplicativo"
rm -rf "${DIST:?}/DPIBulletHellRe-mac" "${DIST:?}/DPIBulletHellRe-mac.zip"
mkdir -p "$APP/Contents/MacOS" "$APP/Contents/Frameworks" "$APP/Contents/Resources"
EXECUTAVEL="$APP/Contents/MacOS/DPIBulletHellRe"
cp "$BUILD/DPIBulletHellRe" "$EXECUTAVEL"
strip -x "$EXECUTAVEL"
# As bibliotecas que o executavel pede e as que elas pedem, com o nome pedido (@rpath/...).
pedidas() { otool -L "$1" | sed -n 's|^[[:space:]]*@rpath/\([^ ]*\).*|\1|p' | sort -u; }
levar() {
    local b
    for b in $(pedidas "$1"); do
        [ -f "$APP/Contents/Frameworks/$b" ] && continue
        cp -L "$PREFIXO/lib/$b" "$APP/Contents/Frameworks/$b"
        chmod u+w "$APP/Contents/Frameworks/$b"
        strip -x "$APP/Contents/Frameworks/$b"
        levar "$PREFIXO/lib/$b"
    done
}
levar "$EXECUTAVEL"
# Nada de fora do pacote alem do proprio macOS, e tudo para os dois processadores.
for b in "$EXECUTAVEL" "$APP/Contents/Frameworks/"*; do
    if otool -L "$b" | grep '^[[:space:]]' | grep -vE '^[[:space:]]+(@rpath/|/usr/lib/|/System/Library/)'; then
        echo "!!! $b pede bibliotecas de fora do pacote (acima)"; exit 1
    fi
    lipo "$b" -verify_arch arm64 x86_64 || { echo "!!! $b nao e universal"; exit 1; }
done

cp -R "$RAIZ/Assets" "$APP/Contents/Resources/"
# A licenca do jogo, os creditos e os avisos das bibliotecas e das fontes: dentro do aplicativo, que pode
# andar sozinho, e ao lado dele, onde se acha.
for onde in "$APP/Contents/Resources" "$PACOTE"; do
    cp -R "$RAIZ/Licencas" "$onde/"
    cp "$RAIZ/LICENSE" "$onde/Licencas/LICENSE.txt"
done
rm -f "${APP:?}/Contents/Resources/Assets/ideias.txt"
cp "$RAIZ/Ferramentas/icone/icone.icns" "$APP/Contents/Resources/"
commit="$(git -C "$RAIZ" rev-parse --short=7 HEAD)"
ordem="$(git -C "$RAIZ" rev-list --count HEAD)"
cat > "$APP/Contents/Info.plist" <<PLIST
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0">
<dict>
    <key>CFBundleName</key><string>DPI Bullet Hell</string>
    <key>CFBundleDisplayName</key><string>DPI Bullet Hell</string>
    <key>CFBundleIdentifier</key><string>io.github.nathanlopes0.dpibullethellre</string>
    <key>CFBundleExecutable</key><string>DPIBulletHellRe</string>
    <key>CFBundleIconFile</key><string>icone</string>
    <key>CFBundlePackageType</key><string>APPL</string>
    <key>CFBundleInfoDictionaryVersion</key><string>6.0</string>
    <key>CFBundleShortVersionString</key><string>${VERSAO:-0.0}</string>
    <key>CFBundleVersion</key><string>$ordem</string>
    <key>LSMinimumSystemVersion</key><string>$MINIMO</string>
    <key>LSApplicationCategoryType</key><string>public.app-category.games</string>
    <key>NSHighResolutionCapable</key><true/>
</dict>
</plist>
PLIST
plutil -lint "$APP/Contents/Info.plist"

# De dentro para fora: a assinatura do aplicativo cobre a das bibliotecas.
codesign --force --sign - "$APP/Contents/Frameworks/"*
codesign --force --sign - "$APP"
codesign --verify --deep --strict "$APP"

cat > "$PACOTE/LEIA-ME.txt" <<'TXT'
DPI Bullet Hell - Mac (chip Apple ou Intel, macOS 10.15 ou mais novo)

Da primeira vez, o macOS bloqueia o jogo, porque ele não tem a assinatura paga da Apple:

1. Arraste o DPI Bullet Hell para a pasta Aplicativos e dê dois cliques nele.
2. Feche o aviso que aparece. Não mova o jogo para o Lixo.
3. Abra Ajustes do Sistema > Privacidade e Segurança e desça até Segurança.
4. Clique em "Abrir Mesmo Assim" e confirme com a senha do Mac.

Dali em diante ele abre com dois cliques.

O progresso fica em ~/Library/Application Support/DPIBulletHellRe/Saves. Esta versão não se
atualiza sozinha: para atualizar, baixe a nova e troque o aplicativo. O progresso continua.
TXT
{
    echo "${VERSAO:-$commit}"
    TZ=America/Sao_Paulo git -C "$RAIZ" log -1 --date=format-local:'%d/%m/%Y %H:%M' --format='%cd'
    echo "commit: $commit"
    echo "ordem: $ordem"
} > "$DIST/versao.txt"
# O ditto guarda as permissoes e a assinatura, que o zip comum pode perder.
ditto -c -k --norsrc --keepParent "$PACOTE" "$PACOTE.zip"
{ echo "download: $(stat -f %z "$PACOTE.zip")"
  echo "sha256: $(shasum -a 256 "$PACOTE.zip" | cut -d' ' -f1)"; } >> "$DIST/versao.txt"
echo "== pronto: $PACOTE.zip ($(du -h "$PACOTE.zip" | cut -f1))"
