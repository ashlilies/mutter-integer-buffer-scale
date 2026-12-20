#!/bin/sh
set -eu
[ "$(id -u)" -ne 0 ] || {
	echo "Run as your regular user." >&2; exit 1;
}
cd "$(dirname "$0")"

lib="$HOME/.local/lib/libmutter-integer-scale.so"
unit=org.gnome.Shell@wayland.service
dropin="${XDG_CONFIG_HOME:-$HOME/.config}/systemd/user/$unit.d"
systemctl --user cat "$unit" >/dev/null

dpi=${XWAYLAND_DPI:-}
if [ -z "$dpi" ]; then
	scale=$(busctl --user get-property \
		org.gnome.Mutter.X11 /org/gnome/Mutter/X11 \
		org.gnome.Mutter.X11 UiScalingFactor) || {
			echo "Run from GNOME Wayland or set XWAYLAND_DPI." >&2;
			exit 1;
		}
		dpi=$((96 * ${scale#i }))
fi
case "$dpi" in
	''|0*|*[!0-9]*)
		echo "Invalid XWAYLAND_DPI." >&2; exit 1 ;;
esac

flags=$(pkg-config --cflags --libs wayland-server)
mkdir -p "$(dirname "$lib")" "$dropin"
tmp=$(mktemp "$lib.XXXXXX")
trap 'rm -f "$tmp"' EXIT

cc -O2 -shared -fPIC -o "$tmp" main.c $flags -ldl
chmod 755 "$tmp"
mv -f "$tmp" "$lib"
printf '%s\n' '[Service]' \
	'Environment="LD_PRELOAD=%h/.local/lib/libmutter-integer-scale.so"' \
	"Environment=\"XWAYLAND_DPI=$dpi\"" \
	> "$dropin/90-mutter-integer-scale.conf"
	systemctl --user daemon-reload
echo "XWayland DPI: $dpi. Log out and log back in to activate."
