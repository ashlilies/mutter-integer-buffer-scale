#!/bin/sh
set -eu
[ "$(id -u)" -ne 0 ] || {
	echo "Run as your regular user." >&2; exit 1;
}

lib="$HOME/.local/lib/libmutter-integer-scale.so"
unit=org.gnome.Shell@wayland.service
dropin="${XDG_CONFIG_HOME:-$HOME/.config}/systemd/user/$unit.d"

rm -f "$dropin/90-mutter-integer-scale.conf" "$lib"
rmdir "$dropin" 2>/dev/null || true
systemctl --user daemon-reload
echo "Log out and log back in to restore default scaling behavior."

