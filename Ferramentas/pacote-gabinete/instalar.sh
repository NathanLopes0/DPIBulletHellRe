#!/bin/sh
# Poe o DPI Bullet Hell no menu de aplicativos e na area de trabalho.
#   ./instalar.sh                    o icone
#   ./instalar.sh --abrir-ao-ligar   o icone, e o jogo abre sozinho quando a sessao comeca
#   ./instalar.sh --nao-abrir-ao-ligar   desfaz isso (o icone fica)
# Nao precisa de internet nem de senha de administrador.
set -e
AQUI="$(cd "$(dirname "$(readlink -f "$0")")" && pwd)"
chmod +x "$AQUI/jogar.sh" "$AQUI/DPIBulletHellRe"
ENTRADA="[Desktop Entry]
Type=Application
Name=DPI Bullet Hell
Comment=O jogo do gabinete do DPI
Exec=\"$AQUI/jogar.sh\"
Path=$AQUI
Icon=$AQUI/Assets/DPIBHTitleMainMenu.png
Terminal=false
Categories=Game;
X-GNOME-Autostart-enabled=true"
mkdir -p "$HOME/.local/share/applications"
printf '%s\n' "$ENTRADA" > "$HOME/.local/share/applications/dpibullethell.desktop"
DESKTOP="$(xdg-user-dir DESKTOP 2>/dev/null || echo "$HOME/Desktop")"
if [ -d "$DESKTOP" ]; then
    printf '%s\n' "$ENTRADA" > "$DESKTOP/dpibullethell.desktop"
    chmod +x "$DESKTOP/dpibullethell.desktop"
    # O GNOME do 20.04 so abre o atalho da area de trabalho marcado como confiavel.
    gio set "$DESKTOP/dpibullethell.desktop" metadata::trusted true 2>/dev/null || true
fi
if [ "${1:-}" = "--abrir-ao-ligar" ]; then
    mkdir -p "$HOME/.config/autostart"
    printf '%s\n' "$ENTRADA" > "$HOME/.config/autostart/dpibullethell.desktop"
    echo "O jogo vai abrir sozinho quando a sessao comecar."
elif [ "${1:-}" = "--nao-abrir-ao-ligar" ]; then
    rm -f "$HOME/.config/autostart/dpibullethell.desktop"
    echo "O jogo nao abre mais sozinho quando a sessao comeca."
fi
echo "Pronto: procure \"DPI Bullet Hell\" no menu ou na area de trabalho."
