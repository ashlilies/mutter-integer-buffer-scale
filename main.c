
#define _GNU_SOURCE
#include <dlfcn.h>
#include <errno.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include <wayland-server-core.h>

struct filter_chain {
	wl_display_global_filter_func_t original;
	void *data;
	struct wl_listener destroy;
};

/*
 * Prevent inheritance by applications launched by GNOME Shell.
 */
__attribute__((constructor))
static void 
stop_inheritance(void)
{
	unsetenv("LD_PRELOAD");
}

static bool
integer_filter(const struct wl_client *client,
	       const struct wl_global *global, void *data)
{
	struct filter_chain *chain = data;

	if (strcmp(wl_global_get_interface(global)->name,
		   "wp_fractional_scale_manager_v1") == 0)
		return(false);

	if (!chain->original)
		return(false);

	return(chain->original(client, global, chain->data));
}

static void
free_chain(struct wl_listener *listener, void *unused)
{
	struct filter_chain *chain = wl_container_of(listener, chain, destroy);
	(void) unused;
	free(chain);
}

void
wl_display_set_global_filter(struct wl_display *display,
			     wl_display_global_filter_func_t filter,
			     void *data)
{
	void (*real) (struct wl_display *,
		      wl_display_global_filter_func_t,
		      void *)
			= dlsym(RTLD_NEXT, "wl_display_set_global_filter");

	struct filter_chain *chain = malloc(sizeof *chain);
	if (!real || !chain)
		abort();

	*chain = (struct filter_chain) {
		.original = filter,
		.data = data,
		.destroy = {
			.notify = free_chain
		}
	};

	wl_display_add_destroy_listener(display, &chain->destroy);
	real(display, integer_filter, chain);
}

/*
 * GIO's opaque types avoid a build-time dependency on GLib headers.
 */
typedef struct _GSubprocess GSubprocess;
typedef struct _GSubprocessLauncher GSubprocessLauncher;
typedef struct _GError GError;

GSubprocess *
g_subprocess_launcher_spawnv(GSubprocessLauncher *launcher,
			    const char *const *argv, GError **error)
{
	GSubprocess *(*real)(GSubprocessLauncher *, const char *const *,
			     GError **) = dlsym(RTLD_NEXT,
					       "g_subprocess_launcher_spawnv");
	const char *dpi = getenv("XWAYLAND_DPI");
	const char *name;
	char *end;
	long value;
	size_t n;

	if (!real)
		abort();

	if (!dpi || !argv || !argv[0])
		return(real(launcher, argv, error));

	name = strrchr(argv[0], '/');
	if (strcmp(name ? name + 1 : argv[0], "Xwayland") != 0)
		return(real(launcher, argv, error));

	errno = 0;
	value = strtol(dpi, &end, 10);
	if (errno || end == dpi || *end || value <= 0 || value > INT_MAX)
		return(real(launcher, argv, error));

	for (n = 0; argv[n]; n++)
		if (strcmp(argv[n], "-dpi") == 0)
			return(real(launcher, argv, error));

	const char *args[n + 3];
	memcpy(args, argv, n * sizeof *args);
	args[n++] = "-dpi";
	args[n++] = dpi;
	args[n] = NULL;

	return(real(launcher, args, error));
}
