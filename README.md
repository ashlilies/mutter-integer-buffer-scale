# Mutter Integer Buffer Scaling

## MacOS-style Retina/HiDPI rendering for Wayland + Gnome.

Copyright (c) Ashlee Tan, 2026

Tested on RHEL 10.3.

1. Take your ideal exact virtual resolution (see more info under Justification)
2. Multiply it by either 2x or 3x, an integer scale, whichever is the minimum
   to be equal to or greater than your current physical resolution
3. Render your application by default with 200%/300% integer scaling as
   appropriate.
4. Antialias-downsample the multiplied and integer-scaled viewport to your
   physical monitor's resolution.
5. Voila, Retina-grade rendering

## Technical Description

An LD_PRELOAD shim that disables Wayland's fractional scaling protocol,
allowing clients to use integer buffer scaling while preserving fractional
monitor scaling and mixed-DPI layouts. XWayland scaling is unchanged.

## Justification

A 14-inch 1920 × 1080 display presents a scaling problem for mobile UNIX
workstations requiring at least 768 effective vertical pixels. At 125%
scaling, text is unnecessarily small, while 150% reduces the effective
resolution to 1280 × 720. A custom scale of approximately 139.535% provides
1376 × 774 effective pixels at 113 effective DPI, satisfying both readability
and workspace requirements. However, Wayland's fractional scale quantization
can introduce rendering artifacts at this scale. Integer buffer scaling
followed by compositor downsampling improves text clarity while preserving
fractional display scaling and independent multimonitor support.

For me, I set the following for the respective eDP laptop monitor in my
`~/.config/monitors.xml`. Note that the exact floating point value must
be used, otherwise Gnome will not accept it:

```
<monitors version="2">
  <configuration>
    <layoutmode>logical</layoutmode>
    <logicalmonitor>
      <x>0</x>
      <y>0</y>
      <scale>1.3953487873077393</scale>
      <primary>yes</primary>
      <monitor>
        <monitorspec>
          <connector>eDP-1</connector>
          <vendor>CMN</vendor>
          <product>0x14d3</product>
          <serial>0x00000000</serial>
        </monitorspec>
        <mode>
          <width>1920</width>
          <height>1080</height>
          <rate>60.008</rate>
        </mode>
      </monitor>
    </logicalmonitor>
  </configuration>
  ...
</monitors>
```

## GTK 4.20++ note

On GNOME with GTK 4.20 or later, this shim is unnecessary for GTK
applications when `GDK_WAYLAND_DISABLE=wp_fractional_scale_manager_v1`
is set in /etc/environment or an equivalent session environment
configuration. EL10.3 ships GTK 4.16.7 and therefore lacks this workaround.
Non-GTK Wayland applications still require separate configuration or
the shim.

## Installation

Requires a systemd-managed GNOME Wayland session with fractional display
scaling enabled and no competing GNOME Shell LD_PRELOAD override.

Refer to doc/ for app-specific compatibility fixes and documentation.

### Dependencies
#### Enterprise Linux
```
sudo dnf install gcc glibc-devel pkgconf-pkg-config wayland-devel
```

If you are having problems with traditional X apps (commercial Unix type apps,
like BRL-CAD):
```
sudo dnf install xorg-x11-fonts-Type1 xorg-x11-fonts-100dpi
```

#### Debian
```
sudo apt install gcc libc6-dev pkg-config libwayland-dev
```

### Scripted installation
Run from the repository root as your regular user:
```
sh INSTALL.sh
```
