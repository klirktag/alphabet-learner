/* ABC App — minimal GTK4 + WebKitGTK wrapper around the alphabet-learner
 * web app.
 *
 * The page is loaded from file:// (not a custom URI scheme): WebKitGTK's
 * media player cannot fetch <audio> from custom schemes and fails with
 * FormatError. file:// media works, and localStorage still persists for the
 * file origin (selected audio source / "Visa ord" toggle).
 *
 * The behaviour deliberately mirrors the old Electron wrapper: always
 * fullscreen, no window decorations, and quitting only through a confirm
 * dialog (Ctrl+Escape, Alt+F4 or the window manager's close action).
 */

#include <gtk/gtk.h>
#include <webkit/webkit.h>

#define APP_ID      "se.ekirprivat.abcapp"
#define ASSET_DIR   "/app/share/abc-app"

static GtkWidget *window;
static gboolean allow_close = FALSE;

/* ---- Quit confirmation ------------------------------------------------ */

static void
quit_dialog_response(GObject *source, GAsyncResult *result, gpointer user_data)
{
    GtkAlertDialog *dialog = GTK_ALERT_DIALOG(source);
    GError *error = NULL;
    int choice;

    choice = gtk_alert_dialog_choose_finish(dialog, result, &error);
    if (error != NULL) {
        g_error_free(error);
    } else if (choice == 1) {
        allow_close = TRUE;
        gtk_window_destroy(GTK_WINDOW(window));
    }

    g_object_unref(dialog);
}

static gboolean
confirm_quit(GtkWindow *win)
{
    GtkAlertDialog *dialog;

    if (allow_close)
        return FALSE;

    dialog = gtk_alert_dialog_new("Quit ABC App?");
    gtk_alert_dialog_set_buttons(dialog, (const char *[]) { "Cancel", "Quit", NULL });
    gtk_alert_dialog_set_cancel_button(dialog, 0);
    gtk_alert_dialog_set_default_button(dialog, 0);
    gtk_alert_dialog_choose(dialog, win, NULL, quit_dialog_response, NULL);

    return TRUE;
}

static gboolean
on_close_request(GtkWindow *win, gpointer user_data)
{
    return confirm_quit(win);
}

/* ---- Keyboard --------------------------------------------------------- */

static gboolean
on_key_pressed(GtkEventControllerKey *controller,
               guint keyval,
               guint keycode,
               GdkModifierType state,
               gpointer user_data)
{
    gboolean ctrl  = (state & GDK_CONTROL_MASK) != 0;
    gboolean shift = (state & GDK_SHIFT_MASK) != 0;

    /* Deliberately awkward quit chord, unlikely for a toddler to mash. */
    if (ctrl && keyval == GDK_KEY_Escape) {
        confirm_quit(GTK_WINDOW(window));
        return TRUE;
    }

    /* Swallow keys that could reload, leave fullscreen or open devtools. */
    if (!ctrl && !shift &&
        (keyval == GDK_KEY_F5 || keyval == GDK_KEY_F11 || keyval == GDK_KEY_F12))
        return TRUE;

    if (ctrl && (keyval == GDK_KEY_r || keyval == GDK_KEY_R ||
                 keyval == GDK_KEY_w || keyval == GDK_KEY_W))
        return TRUE;

    if (ctrl && shift && (keyval == GDK_KEY_i || keyval == GDK_KEY_I))
        return TRUE;

    return FALSE;
}

/* ---- Application ------------------------------------------------------ */

static void
activate(GtkApplication *app, gpointer user_data)
{
    WebKitWebView *web_view;
    WebKitSettings *settings;
    GtkCssProvider *css;
    GdkRGBA background = { 1.0, 0.905882, 0.701961, 1.0 }; /* #FFE7B3 */

    window = gtk_application_window_new(app);
    gtk_window_set_title(GTK_WINDOW(window), "ABC App");
    gtk_window_set_decorated(GTK_WINDOW(window), FALSE);
    gtk_window_set_default_size(GTK_WINDOW(window), 1280, 800);

    css = gtk_css_provider_new();
    gtk_css_provider_load_from_string(css, "window { background-color: #FFE7B3; }");
    gtk_style_context_add_provider_for_display(
        gdk_display_get_default(),
        GTK_STYLE_PROVIDER(css),
        GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
    g_object_unref(css);

    web_view = WEBKIT_WEB_VIEW(webkit_web_view_new());
    settings = webkit_web_view_get_settings(web_view);

    /* Allow the file:// page to load its bundled subresources (JS, CSS,
     * audio, SVG images). */
    webkit_settings_set_allow_file_access_from_file_urls(settings, TRUE);

    /* Audio is triggered from pointerdown and, later, from an "ended" event
     * that is not a user gesture — so the gesture requirement must be off. */
    webkit_settings_set_media_playback_requires_user_gesture(settings, FALSE);
    webkit_settings_set_enable_media(settings, TRUE);
    webkit_settings_set_enable_webaudio(settings, TRUE);

    /* The UI is flat-coloured divs; software rendering avoids the GPU
     * initialisation problems seen inside the sandbox. */
    webkit_settings_set_hardware_acceleration_policy(
        settings, WEBKIT_HARDWARE_ACCELERATION_POLICY_NEVER);

    webkit_web_view_set_background_color(web_view, &background);

    gtk_window_set_child(GTK_WINDOW(window), GTK_WIDGET(web_view));

    g_signal_connect(window, "close-request", G_CALLBACK(on_close_request), NULL);

    {
        GtkEventController *keys = gtk_event_controller_key_new();
        g_signal_connect(keys, "key-pressed", G_CALLBACK(on_key_pressed), NULL);
        gtk_widget_add_controller(window, keys);
    }

    {
        gchar *uri = g_filename_to_uri(ASSET_DIR "/index.html", NULL, NULL);
        webkit_web_view_load_uri(web_view, uri);
        g_free(uri);
    }

    gtk_window_present(GTK_WINDOW(window));
    gtk_window_fullscreen(GTK_WINDOW(window));
}

int
main(int argc, char *argv[])
{
    GtkApplication *app;
    int status;

    g_set_prgname(APP_ID);
    g_set_application_name("ABC App");

    app = gtk_application_new(APP_ID, G_APPLICATION_DEFAULT_FLAGS);
    g_signal_connect(app, "activate", G_CALLBACK(activate), NULL);
    status = g_application_run(G_APPLICATION(app), argc, argv);
    g_object_unref(app);

    return status;
}
