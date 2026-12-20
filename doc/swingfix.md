# Swing Applications (XWayland)

Java AWT/Swing applications running under XWayland, such as IBKR TWS,
require separate configuration.

## Summary

Combine this with the main fix to use Retina style scaling in Java Swing apps.
Note that on laptops, this works as long as at least one monitor uses 2x scale.
Thus maybe just don't disable your internal display if you are connected to a
1x box.

## Native XWayland Scaling

Inspect the existing Mutter features:

```sh
gsettings get org.gnome.mutter experimental-features
```

Enable both features, preserving any additional existing entries:

```sh
gsettings set org.gnome.mutter experimental-features \
    "['scale-monitor-framebuffer', 'xwayland-native-scaling']"
```

## Java2D Configuration

OpenJDK's X11 implementation reads J2D_UISCALE and then GDK_SCALE
rather than querying Mutter's XWayland scale directly.

Set the following in /etc/environment or, for per-user configuration,
~/.config/environment.d/90-java-hidpi.conf:

```ini
J2D_UISCALE=2
```

An export in /etc/profile also works if the graphical session inherits
the login shell environment. Log out and log back in.

This applies to Swing applications universally without modifying
individual JVM options. Avoid setting GDK_SCALE globally, as this also
affects GTK applications.

## Multimonitor Support

Mutter uses the ceiling of the highest active logical monitor scale
as the common XWayland buffer scale, while retaining independent
output scaling.

At 139.535% display scaling, a 2x Swing buffer is downsampled to 69.77%
of its original linear dimensions.

J2D_UISCALE must match the common XWayland buffer scale. If the monitor
configuration changes this value to 1x or 3x, adjust the variable
accordingly. Java2D does not track these changes automatically.

## Application-Specific Overrides

Applications that explicitly override Java2D scaling may require
individual configuration. For IBKR TWS, locate tws.vmoptions:

```sh
find ~/Jts -name 'tws*.vmoptions'
```

Add the following below the "### keep on update" marker, if present:

```text
-Dsun.java2d.uiScale.enabled=true
-Dsun.java2d.uiScale=2
```

This is only necessary if the session-wide configuration is ineffective.

## Reversal

Remove the environment variable and any application-specific JVM
options, restore the previous Mutter experimental features, and log
out and back in. UNINSTALL.sh does not modify these settings.

## References

- OpenJDK: systemScale.c (verified in versions 17, 21 and 25).
- Mutter 49.4: meta_xwayland_get_effective_scale in meta-xwayland.c.
