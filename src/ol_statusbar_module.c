#include <string.h>
#include "ol_statusbar_module.h"
#include "ol_debug.h"

#define OL_STATUSBAR_MODULE_DBUS_BUSNAME "YBY1306.StatusbarLyrics"
#define OL_STATUSBAR_MODULE_DBUS_OBJECTPATH "/YBY1306/StatusbarLyrics"
#define OL_STATUSBAR_MODULE_DBUS_INTERFACE "YBY1306.StatusbarLyrics"

struct OlLrc;

typedef struct _OlStatusbarModule OlStatusbarModule;
struct _OlStatusbarModule {
    OlLrc *lrc;
    GDBusConnection *dbus;
};

static GError *_ol_statusbar_start(GDBusConnection *dbus) {
    GError *error = NULL;
    g_dbus_connection_call_sync(
            dbus,
            OL_STATUSBAR_MODULE_DBUS_BUSNAME,           // bus name
            OL_STATUSBAR_MODULE_DBUS_OBJECTPATH,          // object path
            OL_STATUSBAR_MODULE_DBUS_INTERFACE,           // interface
            "Start",                         // method
            g_variant_new("()"),
            NULL,                              // return type
            G_DBUS_CALL_FLAGS_NONE,
            -1,
            NULL,
            &error
    );
    return error;
}

static GError *_ol_statusbar_stop(GDBusConnection *dbus) {
    GError *error = NULL;
    g_dbus_connection_call_sync(
            dbus,
            OL_STATUSBAR_MODULE_DBUS_BUSNAME,           // bus name
            OL_STATUSBAR_MODULE_DBUS_OBJECTPATH,          // object path
            OL_STATUSBAR_MODULE_DBUS_INTERFACE,           // interface
            "Stop",                         // method
            g_variant_new("()"),
            NULL,                              // return type
            G_DBUS_CALL_FLAGS_NONE,
            -1,
            NULL,
            &error
    );
    return error;
}

static GError *_ol_statusbar_set_text(GDBusConnection *dbus, const char *lrc_text) {
    GError *error = NULL;
    g_dbus_connection_call_sync(
            dbus,
            OL_STATUSBAR_MODULE_DBUS_BUSNAME,           // bus name
            OL_STATUSBAR_MODULE_DBUS_OBJECTPATH,          // object path
            OL_STATUSBAR_MODULE_DBUS_INTERFACE,           // interface
            "SetText",                         // method
            g_variant_new("(s)", lrc_text),
            NULL,                              // return type
            G_DBUS_CALL_FLAGS_NONE,
            -1,
            NULL,
            &error
    );
    return error;
}

static void ol_statusbar_module_init_dbus(OlStatusbarModule *priv) {
    GError *error = NULL;
    priv->dbus = g_bus_get_sync(G_BUS_TYPE_SESSION, NULL, &error);
    if (!priv->dbus) {
        g_printerr("Failed to connect to session bus: %s\n", error->message);//todo
        g_error_free(error);
        return;
    }
    //Start
    error = _ol_statusbar_start(priv->dbus);
    if (error) {
        g_printerr("DBus call failed: %s\n", error->message);
        g_error_free(error);
        return;
    }
}

void *ol_statusbar_module_new(struct OlDisplayModule *module, OlPlayer *player) {
    ol_log_func ();
    OlStatusbarModule *data = g_new(OlStatusbarModule, 1);
    data->lrc = NULL;
    ol_statusbar_module_init_dbus(data);
    return data;
}

static void ol_statusbar_module_free(struct OlDisplayModule *module) {
    ol_log_func ();
    ol_assert (module != NULL);
    OlStatusbarModule *priv = ol_display_module_get_data(module);
    ol_assert (priv != NULL);
    if (priv->lrc) {
        g_object_unref(priv->lrc);
        priv->lrc = NULL;
    }
    if (priv->dbus != NULL) {
        GError *error = NULL;
        error = _ol_statusbar_stop(priv->dbus);
        //TODO 当kill -INT 时，这里的代码不会执行，导致状态栏没有恢复
        //只有从状态栏图标中点击退出才行
        if (error) {
            g_printerr("DBus call failed: %s\n", error->message);
            g_error_free(error);
            return;
        }
        priv->dbus = NULL;
    }
    g_free(priv);
}

static void ol_statusbar_module_set_lrc(struct OlDisplayModule *module, OlLrc *lrc_file) {
    ol_log_func ();
    ol_assert (module != NULL);
    OlStatusbarModule *priv = ol_display_module_get_data(module);
    ol_assert (priv != NULL);
    if (priv->lrc)
        g_object_unref(priv->lrc);
    if (lrc_file)
        g_object_ref(lrc_file);
    priv->lrc = lrc_file;
}

static void ol_statusbar_module_set_played_time(struct OlDisplayModule *module, guint64 played_time) {
    ol_log_func ();
    ol_assert (module != NULL);
    OlStatusbarModule *priv = ol_display_module_get_data(module);
    ol_assert (priv != NULL);

    OlLrcIter *iter = ol_lrc_iter_from_timestamp(priv->lrc, played_time);

    GError *error = NULL;
    error = _ol_statusbar_set_text(priv->dbus, ol_lrc_iter_get_text(iter));
    if (error) {
        g_printerr("DBus call failed: %s\n", error->message);
        g_error_free(error);
        return;
    }
}

struct OlDisplayClass *ol_statusbar_module_get_class() {
    struct OlDisplayClass *klass = ol_display_class_new("StatusBar",
                                                        (OlDisplayInitFunc) ol_statusbar_module_new,
                                                        ol_statusbar_module_free);
    klass->set_lrc = ol_statusbar_module_set_lrc;
    klass->set_played_time = ol_statusbar_module_set_played_time;
    return klass;
}
