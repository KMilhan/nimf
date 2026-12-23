/* -*- Mode: C++; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * im-nimf-qt6.cpp
 * This file is part of Nimf.
 *
 * Copyright (C) 2015-2019 Hodong Kim <hodong@nimfsoft.art>
 * Copyright (C) 2020-2024 Kevin Kim <chaeya@gmail.com>
 *
 * Nimf is free software: you can redistribute it and/or modify it
 * under the terms of the GNU Lesser General Public License as published
 * by the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * Nimf is distributed in the hope that it will be useful, but
 * WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See the GNU Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public License
 * along with this program;  If not, see <http://www.gnu.org/licenses/>.
 */

#include <QGuiApplication>
#include <QInputMethodEvent>
#include <QKeyEvent>
#include <QPointer>
#include <QTextFormat>
#include <QWindow>
#include <QtGui/qpa/qplatforminputcontext.h>
#include <QtGui/qpa/qplatforminputcontextplugin_p.h>
#include <QtWidgets/QApplication>
#include "nimf-im.h"
#include "nimf-qt-text.h"
#include <gio/gio.h>

// Qt6 compatibility includes
#include <QtCore/qglobal.h>

// Ensure compatibility with Qt6.9+
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
#include <QtCore/qobjectdefs.h>
#endif

#ifdef USE_DLFCN

#include <QMutex>
#include <QMutexLocker>
#include <dlfcn.h>

typedef struct
{
  NimfIM * (* im_new)                 (void);
  void     (* im_focus_in)            (NimfIM              *im);
  void     (* im_focus_out)           (NimfIM              *im);
  void     (* im_reset)               (NimfIM              *im);
  gboolean (* im_filter_event)        (NimfIM              *im,
                                       NimfEvent           *event);
  void     (* im_get_preedit_string)  (NimfIM              *im,
                                       gchar              **str,
                                       NimfPreeditAttr   ***attrs,
                                       gint                *cursor_pos);
  void     (* im_set_cursor_location) (NimfIM              *im,
                                       const NimfRectangle *area);
  void     (* im_set_use_preedit)     (NimfIM              *im,
                                       gboolean             use_preedit);
  void     (* im_set_surrounding)     (NimfIM              *im,
                                       const char          *text,
                                       gint                 len,
                                       gint                 cursor_index);
  NimfEvent * (* event_new)           (NimfEventType     type);
  void        (* event_free)          (NimfEvent        *event);
  void        (* preedit_attr_freev)  (NimfPreeditAttr **attrs);
} NimfAPI;

typedef struct
{
  void (* free) (gpointer mem);
} GLibAPI;

typedef struct
{
  gulong (* signal_connect_data) (gpointer       instance,
                                  const gchar   *detailed_signal,
                                  GCallback      c_handler,
                                  gpointer       data,
                                  GClosureNotify destroy_data,
                                  GConnectFlags  connect_flags);
  void   (* signal_emit_by_name) (gpointer       instance,
                                  const gchar   *detailed_signal,
                                  ...);
  guint  (* signal_handlers_disconnect_matched) (gpointer, GSignalMatchType, guint,
                                                 GQuark, GClosure *, gpointer, gpointer);
  void   (* object_unref)        (gpointer       object);
} GObjectAPI;

typedef struct
{
  GSettings * (* settings_new_full)    (GSettingsSchema       *schema,
                                        GSettingsBackend      *backend,
                                        const gchar           *path);
  gboolean    (* settings_get_boolean) (GSettings             *settings,
                                        const gchar           *key);
  GSettingsSchemaSource *
              (* settings_schema_source_get_default) (void);
  GSettingsSchema *
              (* settings_schema_source_lookup)
                                       (GSettingsSchemaSource *source,
                                        const gchar           *schema_id,
                                        gboolean               recursive);
  void        (* settings_schema_unref)(GSettingsSchema       *schema);
} GIOAPI;

static QMutex      g_dl_mutex;
static int         g_dl_refcount = 0;
static void       *libnimf       = NULL;
static void       *libglib       = NULL;
static void       *libgobject    = NULL;
static void       *libgio        = NULL;
static NimfAPI    *nimf_api      = NULL;
static GLibAPI    *glib_api      = NULL;
static GObjectAPI *gobject_api   = NULL;
static GIOAPI     *gio_api       = NULL;

template <typename T>
static bool
load_symbol (void *handle, const char *name, T *out)
{
  void *symbol = dlsym (handle, name);

  if (!symbol)
    return false;

  *out = reinterpret_cast<T> (symbol);
  return true;
}

static bool
acquire_nimf_apis ()
{
  QMutexLocker locker (&g_dl_mutex);

  if (g_dl_refcount > 0)
  {
    g_dl_refcount++;
    return true;
  }

  void *new_libnimf    = dlopen ("libnimf.so.1",        RTLD_LAZY);
  void *new_libglib    = dlopen ("libglib-2.0.so.0",    RTLD_LAZY);
  void *new_libgobject = dlopen ("libgobject-2.0.so.0", RTLD_LAZY);
  void *new_libgio     = dlopen ("libgio-2.0.so.0",     RTLD_LAZY);

  NimfAPI    *new_nimf_api    = new_libnimf    ? new NimfAPI    () : NULL;
  GLibAPI    *new_glib_api    = new_libglib    ? new GLibAPI    () : NULL;
  GObjectAPI *new_gobject_api = new_libgobject ? new GObjectAPI () : NULL;
  GIOAPI     *new_gio_api     = new_libgio     ? new GIOAPI     () : NULL;

  bool ok = new_nimf_api && new_glib_api && new_gobject_api && new_gio_api;

  if (ok)
  {
    ok = load_symbol (new_libnimf, "nimf_im_new",                 &new_nimf_api->im_new) &&
         load_symbol (new_libnimf, "nimf_im_focus_in",            &new_nimf_api->im_focus_in) &&
         load_symbol (new_libnimf, "nimf_im_focus_out",           &new_nimf_api->im_focus_out) &&
         load_symbol (new_libnimf, "nimf_im_reset",               &new_nimf_api->im_reset) &&
         load_symbol (new_libnimf, "nimf_im_filter_event",        &new_nimf_api->im_filter_event) &&
         load_symbol (new_libnimf, "nimf_im_get_preedit_string",  &new_nimf_api->im_get_preedit_string) &&
         load_symbol (new_libnimf, "nimf_im_set_cursor_location", &new_nimf_api->im_set_cursor_location) &&
         load_symbol (new_libnimf, "nimf_im_set_use_preedit",     &new_nimf_api->im_set_use_preedit) &&
         load_symbol (new_libnimf, "nimf_im_set_surrounding",     &new_nimf_api->im_set_surrounding) &&
         load_symbol (new_libnimf, "nimf_event_new",              &new_nimf_api->event_new) &&
         load_symbol (new_libnimf, "nimf_event_free",             &new_nimf_api->event_free) &&
         load_symbol (new_libnimf, "nimf_preedit_attr_freev",     &new_nimf_api->preedit_attr_freev) &&
         load_symbol (new_libglib, "g_free",                      &new_glib_api->free) &&
         load_symbol (new_libgobject, "g_signal_connect_data",                &new_gobject_api->signal_connect_data) &&
         load_symbol (new_libgobject, "g_signal_emit_by_name",                &new_gobject_api->signal_emit_by_name) &&
         load_symbol (new_libgobject, "g_signal_handlers_disconnect_matched", &new_gobject_api->signal_handlers_disconnect_matched) &&
         load_symbol (new_libgobject, "g_object_unref",                       &new_gobject_api->object_unref) &&
         load_symbol (new_libgio, "g_settings_new_full",                  &new_gio_api->settings_new_full) &&
         load_symbol (new_libgio, "g_settings_get_boolean",               &new_gio_api->settings_get_boolean) &&
         load_symbol (new_libgio, "g_settings_schema_source_get_default", &new_gio_api->settings_schema_source_get_default) &&
         load_symbol (new_libgio, "g_settings_schema_source_lookup",      &new_gio_api->settings_schema_source_lookup) &&
         load_symbol (new_libgio, "g_settings_schema_unref",              &new_gio_api->settings_schema_unref);
  }

  if (!ok)
  {
    delete new_nimf_api;
    delete new_glib_api;
    delete new_gobject_api;
    delete new_gio_api;

    if (new_libnimf)
      dlclose (new_libnimf);
    if (new_libglib)
      dlclose (new_libglib);
    if (new_libgobject)
      dlclose (new_libgobject);
    if (new_libgio)
      dlclose (new_libgio);

    return false;
  }

  libnimf       = new_libnimf;
  libglib       = new_libglib;
  libgobject    = new_libgobject;
  libgio        = new_libgio;
  nimf_api      = new_nimf_api;
  glib_api      = new_glib_api;
  gobject_api   = new_gobject_api;
  gio_api       = new_gio_api;
  g_dl_refcount = 1;
  return true;
}

static void
release_nimf_apis ()
{
  QMutexLocker locker (&g_dl_mutex);

  if (g_dl_refcount <= 0)
    return;

  g_dl_refcount--;
  if (g_dl_refcount > 0)
    return;

  delete nimf_api;
  delete glib_api;
  delete gobject_api;
  delete gio_api;

  nimf_api    = NULL;
  glib_api    = NULL;
  gobject_api = NULL;
  gio_api     = NULL;

  if (libnimf)
  {
    dlclose (libnimf);
    libnimf = NULL;
  }

  if (libglib)
  {
    dlclose (libglib);
    libglib = NULL;
  }

  if (libgobject)
  {
    dlclose (libgobject);
    libgobject = NULL;
  }

  if (libgio)
  {
    dlclose (libgio);
    libgio = NULL;
  }
}

#endif

static const char *NIMF_QT6_SCHEMA_ID = "org.nimf.clients.qt6";

class NimfEventHandler : public QObject
{
  Q_OBJECT

public:
  NimfEventHandler(NimfIM *im)
  {
    m_im = im;
  };

  ~NimfEventHandler()
  {};

protected:
  bool eventFilter(QObject *obj, QEvent *event);

private:
  NimfIM *m_im;
};

bool NimfEventHandler::eventFilter(QObject *obj, QEvent *event)
{
  if (event->type() == QEvent::MouseButtonPress && m_im)
  {
#ifndef USE_DLFCN
    nimf_im_reset (m_im);
#else
    if (nimf_api)
      nimf_api->im_reset (m_im);
#endif
  }

  return QObject::eventFilter(obj, event);
}

class NimfInputContext : public QPlatformInputContext
{
  Q_OBJECT
public:
   NimfInputContext ();
  ~NimfInputContext ();

  virtual bool isValid () const;
  virtual void reset ();
  virtual void commit ();
  virtual void update (Qt::InputMethodQueries);
  virtual void invokeAction (QInputMethod::Action, int cursorPosition);
  virtual bool filterEvent (const QEvent *event);
  virtual QRectF keyboardRect () const;
  virtual bool isAnimating () const;
  virtual void showInputPanel ();
  virtual void hideInputPanel ();
  virtual bool isInputPanelVisible () const;
  virtual QLocale locale () const;
  virtual Qt::LayoutDirection inputDirection() const;
  virtual void setFocusObject (QObject *object);

  // nimf signal callbacks
  static void     on_preedit_start        (NimfIM      *im,
                                           gpointer     user_data);
  static void     on_preedit_end          (NimfIM      *im,
                                           gpointer     user_data);
  static void     on_preedit_changed      (NimfIM      *im,
                                           gpointer     user_data);
  static void     on_commit               (NimfIM      *im,
                                           const gchar *text,
                                           gpointer     user_data);
  static gboolean on_retrieve_surrounding (NimfIM      *im,
                                           gpointer     user_data);
  static gboolean on_delete_surrounding   (NimfIM      *im,
                                           gint         offset,
                                           gint         n_chars,
                                           gpointer     user_data);
  static void     on_beep                 (NimfIM      *im,
                                           gpointer     user_data);
  // settings
  static void on_changed_reset_on_mouse_button_press (GSettings *settings,
                                                      gchar     *key,
                                                      gpointer   user_data);
private:
  NimfIM           *m_im;
  GSettings        *m_settings;
  NimfEventHandler *m_handler;
  QPointer<QObject> m_focus_object;
  bool              m_has_focus;
  quint64           m_focus_generation;
#ifdef USE_DLFCN
  bool              m_apis_acquired;
#endif
};

/* nimf signal callbacks */
void
NimfInputContext::on_preedit_start (G_GNUC_UNUSED NimfIM *im, G_GNUC_UNUSED gpointer user_data)
{
#ifndef USE_DLFCN
  g_debug (G_STRLOC ": %s", G_STRFUNC);
#endif
}

void
NimfInputContext::on_preedit_end (G_GNUC_UNUSED NimfIM *im, G_GNUC_UNUSED gpointer user_data)
{
#ifndef USE_DLFCN
  g_debug (G_STRLOC ": %s", G_STRFUNC);
#endif
}

void
NimfInputContext::on_preedit_changed (NimfIM *im, gpointer user_data)
{
#ifndef USE_DLFCN
  g_debug (G_STRLOC ": %s", G_STRFUNC);
#endif

  NimfInputContext *context = static_cast<NimfInputContext *> (user_data);

  if (!context || !im)
    return;
#ifdef USE_DLFCN
  if (!nimf_api || !glib_api)
    return;
#endif

  QObject *object = context->m_focus_object.data ();

  if (!object)
    return;

  NimfPreeditAttr **preedit_attrs = NULL;
  gchar            *str           = NULL;
  gint              cursor_pos    = 0;

#ifndef USE_DLFCN
  nimf_im_get_preedit_string (im, &str, &preedit_attrs, &cursor_pos);
#else
  nimf_api->im_get_preedit_string (im, &str, &preedit_attrs, &cursor_pos);
#endif

  QString preeditText = str ? QString::fromUtf8 (str) : QString ();
#ifndef USE_DLFCN
  g_free (str);
#else
  glib_api->free (str);
#endif

  QList<QInputMethodEvent::Attribute> attrs;
  const int    text_len  = nimf_qt_clamped_length (preeditText);
  const QChar *data      = preeditText.constData ();
  int          utf16_pos = 0;
  int          cp_pos    = 0;

  while (utf16_pos < text_len)
  {
    const int       attr_len = nimf_qt_is_surrogate_pair (data, text_len, utf16_pos) ? 2 : 1;
    QTextCharFormat format;

    if (preedit_attrs)
    {
      for (int j = 0; preedit_attrs[j]; j++)
      {
        const NimfPreeditAttr *preedit_attr = preedit_attrs[j];

        if (preedit_attr->start_index <= static_cast<guint> (cp_pos) &&
            preedit_attr->end_index   >  static_cast<guint> (cp_pos))
        {
          switch (preedit_attr->type)
          {
            case NIMF_PREEDIT_ATTR_HIGHLIGHT:
              format.setBackground (Qt::green);
              format.setForeground (Qt::black);
              break;
            case NIMF_PREEDIT_ATTR_UNDERLINE:
              format.setUnderlineStyle (QTextCharFormat::DashUnderline);
              break;
            default:
              break;
          }
        }
      }
    }

    attrs << QInputMethodEvent::Attribute (QInputMethodEvent::TextFormat,
                                           utf16_pos, attr_len, format);
    utf16_pos += attr_len;
    cp_pos++;
  }

#ifndef USE_DLFCN
  nimf_preedit_attr_freev (preedit_attrs);
#else
  nimf_api->preedit_attr_freev (preedit_attrs);
#endif

  const int cursor_utf16 = nimf_qt_codepoint_to_utf16_offset (preeditText, cursor_pos);
  attrs << QInputMethodEvent::Attribute (QInputMethodEvent::Cursor,
                                         cursor_utf16, true, 0);

  QInputMethodEvent event (preeditText, attrs);
  QCoreApplication::sendEvent (object, &event);
}

void
NimfInputContext::on_commit (G_GNUC_UNUSED NimfIM *im,
                             const gchar          *text,
                             gpointer              user_data)
{
#ifndef USE_DLFCN
  g_debug (G_STRLOC ": %s", G_STRFUNC);
#endif

  NimfInputContext *context = static_cast<NimfInputContext *> (user_data);

  if (!context || !text)
    return;

  QObject *obj = context->m_focus_object.data ();

  if (!obj)
    return;

  QString str = QString::fromUtf8 (text);
  QInputMethodEvent event;
  event.setCommitString (str);
  QCoreApplication::sendEvent (obj, &event);
}

gboolean
NimfInputContext::on_retrieve_surrounding (G_GNUC_UNUSED NimfIM *im, gpointer user_data)
{
#ifndef USE_DLFCN
  g_debug (G_STRLOC ": %s", G_STRFUNC);
#endif

  NimfInputContext *context = static_cast<NimfInputContext *> (user_data);

  if (!context || !context->m_im)
    return FALSE;
#ifdef USE_DLFCN
  if (!nimf_api)
    return FALSE;
#endif

  QObject *object = context->m_focus_object.data ();

  if (!object)
    return FALSE;

  QInputMethodQueryEvent surrounding_query (Qt::ImSurroundingText);
  QInputMethodQueryEvent position_query    (Qt::ImCursorPosition);

  QCoreApplication::sendEvent (object, &surrounding_query);
  QCoreApplication::sendEvent (object, &position_query);

  const QVariant surrounding_value = surrounding_query.value (Qt::ImSurroundingText);
  const QVariant position_value    = position_query.value (Qt::ImCursorPosition);

  if (!surrounding_value.isValid () || !position_value.isValid ())
    return FALSE;

  bool ok = false;
  const int pos = position_value.toInt (&ok);

  if (!ok)
    return FALSE;

  const QString    string    = surrounding_value.toString ();
  const int        cursor_cp = nimf_qt_utf16_to_codepoint_offset (string, pos);
  const QByteArray utf8      = string.toUtf8 ();

  if (static_cast<gsize> (utf8.size ()) > G_MAXUINT16 - 1 - 2 * sizeof (gint))
    return FALSE;

#ifndef USE_DLFCN
  nimf_im_set_surrounding (context->m_im,
                           utf8.constData (),
                           static_cast<gint> (utf8.size ()),
                           cursor_cp);
#else
  nimf_api->im_set_surrounding (context->m_im,
                                utf8.constData (),
                                static_cast<gint> (utf8.size ()),
                                cursor_cp);
#endif

  return TRUE;
}

gboolean
NimfInputContext::on_delete_surrounding (G_GNUC_UNUSED NimfIM *im,
                                         gint                  offset,
                                         gint                  n_chars,
                                         gpointer              user_data)
{
#ifndef USE_DLFCN
  g_debug (G_STRLOC ": %s", G_STRFUNC);
#endif

  if (n_chars <= 0)
    return FALSE;

  NimfInputContext *context = static_cast<NimfInputContext *> (user_data);

  if (!context)
    return FALSE;

  QObject *object = context->m_focus_object.data ();

  if (!object)
    return FALSE;

  QInputMethodQueryEvent surrounding_query (Qt::ImSurroundingText);
  QInputMethodQueryEvent position_query    (Qt::ImCursorPosition);

  QCoreApplication::sendEvent (object, &surrounding_query);
  QCoreApplication::sendEvent (object, &position_query);

  const QVariant surrounding_value = surrounding_query.value (Qt::ImSurroundingText);
  const QVariant position_value    = position_query.value (Qt::ImCursorPosition);

  if (!surrounding_value.isValid () || !position_value.isValid ())
    return FALSE;

  bool ok = false;
  const int pos = position_value.toInt (&ok);

  if (!ok)
    return FALSE;

  const QString    string = surrounding_value.toString ();
  NimfQtUtf16Range range  = { 0, 0 };

  if (!nimf_qt_surrounding_delete_range (string, pos, offset, n_chars, &range))
    return FALSE;

  QInputMethodEvent event;
  event.setCommitString (QString (), range.replace_from, range.replace_length);
  QCoreApplication::sendEvent (object, &event);

  return TRUE;
}

void
NimfInputContext::on_beep (G_GNUC_UNUSED NimfIM *im, G_GNUC_UNUSED gpointer user_data)
{
#ifndef USE_DLFCN
  g_debug (G_STRLOC ": %s", G_STRFUNC);
#endif

  if (qobject_cast<QApplication *> (QCoreApplication::instance ()))
    QApplication::beep ();
}

void
NimfInputContext::on_changed_reset_on_mouse_button_press (GSettings *settings,
                                                          gchar     *key,
                                                          gpointer   user_data)
{
#ifndef USE_DLFCN
  g_debug (G_STRLOC ": %s", G_STRFUNC);
#endif

  NimfInputContext *context = static_cast<NimfInputContext *> (user_data);

  if (!settings || !key || !context)
    return;
#ifdef USE_DLFCN
  if (!gio_api)
    return;
#endif

  QCoreApplication *app = QCoreApplication::instance ();

#ifndef USE_DLFCN
  const gboolean enabled = g_settings_get_boolean (settings, key);
#else
  const gboolean enabled = gio_api->settings_get_boolean (settings, key);
#endif

  if (enabled)
  {
    if (context->m_im && context->m_handler == NULL && app)
    {
      context->m_handler = new NimfEventHandler (context->m_im);
      app->installEventFilter (context->m_handler);
    }
  }
  else
  {
    if (context->m_handler)
    {
      if (app)
        app->removeEventFilter (context->m_handler);
      delete context->m_handler;
      context->m_handler = NULL;
    }
  }
}

NimfInputContext::NimfInputContext ()
{
#ifndef USE_DLFCN
  g_debug (G_STRLOC ": %s", G_STRFUNC);
#endif

  m_im               = NULL;
  m_settings         = NULL;
  m_handler          = NULL;
  m_has_focus        = false;
  m_focus_generation = 0;
#ifdef USE_DLFCN
  m_apis_acquired    = false;
#endif

#ifndef USE_DLFCN
  m_im = nimf_im_new ();

  if (!m_im)
    return;

  g_signal_connect (m_im, "preedit-start",
                    G_CALLBACK (NimfInputContext::on_preedit_start), this);
  g_signal_connect (m_im, "preedit-end",
                    G_CALLBACK (NimfInputContext::on_preedit_end), this);
  g_signal_connect (m_im, "preedit-changed",
                    G_CALLBACK (NimfInputContext::on_preedit_changed), this);
  g_signal_connect (m_im, "commit",
                    G_CALLBACK (NimfInputContext::on_commit), this);
  g_signal_connect (m_im, "retrieve-surrounding",
                    G_CALLBACK (NimfInputContext::on_retrieve_surrounding),
                    this);
  g_signal_connect (m_im, "delete-surrounding",
                    G_CALLBACK (NimfInputContext::on_delete_surrounding),
                    this);
  g_signal_connect (m_im, "beep",
                    G_CALLBACK (NimfInputContext::on_beep), this);

  GSettingsSchemaSource *source = g_settings_schema_source_get_default ();
  GSettingsSchema       *schema = source
      ? g_settings_schema_source_lookup (source, NIMF_QT6_SCHEMA_ID, TRUE)
      : NULL;

  if (schema)
  {
    m_settings = g_settings_new_full (schema, NULL, NULL);
    g_settings_schema_unref (schema);
  }
  else
  {
    qWarning ("org.nimf.clients.qt6 schema is not found.");
  }

  if (m_settings)
  {
    g_signal_connect (m_settings, "changed::reset-on-mouse-button-press",
                      G_CALLBACK (NimfInputContext::on_changed_reset_on_mouse_button_press), this);
    g_signal_emit_by_name (m_settings, "changed::reset-on-mouse-button-press",
                           "reset-on-mouse-button-press");
  }
#else
  m_apis_acquired = acquire_nimf_apis ();

  if (!m_apis_acquired)
  {
    qWarning ("The libraries for nimf are not ready.");
    return;
  }

  m_im = nimf_api->im_new ();

  if (!m_im)
    return;

  gobject_api->signal_connect_data (m_im, "preedit-start",
                                    G_CALLBACK (NimfInputContext::on_preedit_start), this, NULL, (GConnectFlags) 0);
  gobject_api->signal_connect_data (m_im, "preedit-end",
                                    G_CALLBACK (NimfInputContext::on_preedit_end), this, NULL, (GConnectFlags) 0);
  gobject_api->signal_connect_data (m_im, "preedit-changed",
                                    G_CALLBACK (NimfInputContext::on_preedit_changed), this, NULL, (GConnectFlags) 0);
  gobject_api->signal_connect_data (m_im, "commit",
                                    G_CALLBACK (NimfInputContext::on_commit), this, NULL, (GConnectFlags) 0);
  gobject_api->signal_connect_data (m_im, "retrieve-surrounding",
                                    G_CALLBACK (NimfInputContext::on_retrieve_surrounding),
                                    this, NULL, (GConnectFlags) 0);
  gobject_api->signal_connect_data (m_im, "delete-surrounding",
                                    G_CALLBACK (NimfInputContext::on_delete_surrounding),
                                    this, NULL, (GConnectFlags) 0);
  gobject_api->signal_connect_data (m_im, "beep",
                                    G_CALLBACK (NimfInputContext::on_beep), this, NULL, (GConnectFlags) 0);

  GSettingsSchemaSource *source = gio_api->settings_schema_source_get_default ();
  GSettingsSchema       *schema = source
      ? gio_api->settings_schema_source_lookup (source, NIMF_QT6_SCHEMA_ID, TRUE)
      : NULL;

  if (schema)
  {
    m_settings = gio_api->settings_new_full (schema, NULL, NULL);
    gio_api->settings_schema_unref (schema);
  }
  else
  {
    qWarning ("org.nimf.clients.qt6 schema is not found.");
  }

  if (m_settings)
  {
    gobject_api->signal_connect_data (m_settings, "changed::reset-on-mouse-button-press",
                                      G_CALLBACK (NimfInputContext::on_changed_reset_on_mouse_button_press), this, NULL, (GConnectFlags) 0);
    gobject_api->signal_emit_by_name (m_settings, "changed::reset-on-mouse-button-press",
                                      "reset-on-mouse-button-press");
  }
#endif
}

NimfInputContext::~NimfInputContext ()
{
#ifndef USE_DLFCN
  g_debug (G_STRLOC ": %s", G_STRFUNC);
#endif

  if (m_handler)
  {
    if (QCoreApplication *app = QCoreApplication::instance ())
      app->removeEventFilter (m_handler);
    delete m_handler;
    m_handler = NULL;
  }

  if (m_im)
  {
#ifndef USE_DLFCN
    g_signal_handlers_disconnect_by_data (m_im, this);
    g_object_unref (m_im);
#else
    if (gobject_api)
    {
      gobject_api->signal_handlers_disconnect_matched (m_im, G_SIGNAL_MATCH_DATA, 0, 0, nullptr, nullptr, this);
      gobject_api->object_unref (m_im);
    }
#endif
    m_im = NULL;
  }

  if (m_settings)
  {
#ifndef USE_DLFCN
    g_signal_handlers_disconnect_by_data (m_settings, this);
    g_object_unref (m_settings);
#else
    if (gobject_api)
    {
      gobject_api->signal_handlers_disconnect_matched (m_settings, G_SIGNAL_MATCH_DATA, 0, 0, nullptr, nullptr, this);
      gobject_api->object_unref (m_settings);
    }
#endif
    m_settings = NULL;
  }

#ifdef USE_DLFCN
  if (m_apis_acquired)
  {
    release_nimf_apis ();
    m_apis_acquired = false;
  }
#endif
}

bool
NimfInputContext::isValid () const
{
#ifndef USE_DLFCN
  g_debug (G_STRLOC ": %s", G_STRFUNC);
#endif

  return m_im != NULL;
}

void
NimfInputContext::reset ()
{
#ifndef USE_DLFCN
  g_debug (G_STRLOC ": %s", G_STRFUNC);
#endif

  if (!m_im)
    return;

#ifndef USE_DLFCN
  nimf_im_reset (m_im);
#else
  if (nimf_api)
    nimf_api->im_reset (m_im);
#endif
}

void
NimfInputContext::commit ()
{
#ifndef USE_DLFCN
  g_debug (G_STRLOC ": %s", G_STRFUNC);
#endif

  if (!m_im)
    return;

#ifndef USE_DLFCN
  nimf_im_reset (m_im);
#else
  if (nimf_api)
    nimf_api->im_reset (m_im);
#endif
}

void
NimfInputContext::update (Qt::InputMethodQueries queries)
{
#ifndef USE_DLFCN
  g_debug (G_STRLOC ": %s", G_STRFUNC);
#endif

  if (!(queries & Qt::ImCursorRectangle) || !m_im)
    return;
#ifdef USE_DLFCN
  if (!nimf_api)
    return;
#endif

  QWindow *window = QGuiApplication::focusWindow ();

  if (!window)
    return;

  QInputMethod *input_method = QGuiApplication::inputMethod ();

  if (!input_method)
    return;

  /* QInputMethod::cursorRectangle() is in logical window coordinates, and
   * nimf expects logical global coordinates (matching GTK3/GTK4). */
  const QRect  rect  = input_method->cursorRectangle ().toRect ();
  const QPoint point = window->mapToGlobal (rect.topLeft ());

  NimfRectangle cursor_area;
  cursor_area.x      = point.x ();
  cursor_area.y      = point.y ();
  cursor_area.width  = rect.width ();
  cursor_area.height = rect.height ();

#ifndef USE_DLFCN
  nimf_im_set_cursor_location (m_im, &cursor_area);
#else
  nimf_api->im_set_cursor_location (m_im, &cursor_area);
#endif
}

void
NimfInputContext::invokeAction(QInputMethod::Action, G_GNUC_UNUSED int cursorPosition)
{
#ifndef USE_DLFCN
  g_debug (G_STRLOC ": %s", G_STRFUNC);
#endif
}

bool
NimfInputContext::filterEvent (const QEvent *event)
{
#ifndef USE_DLFCN
  g_debug (G_STRLOC ": %s", G_STRFUNC);
#endif

  if (G_UNLIKELY (!m_im || !m_focus_object || !inputMethodAccepted ()))
    return false;
#ifdef USE_DLFCN
  if (G_UNLIKELY (!nimf_api))
    return false;
#endif

  gboolean         retval;
  const QKeyEvent *key_event = static_cast<const QKeyEvent *>( event );
  NimfEvent       *nimf_event;
  NimfEventType    type = NIMF_EVENT_NOTHING;

  switch (event->type ())
  {
#undef KeyPress
    case QEvent::KeyPress:
      type = NIMF_EVENT_KEY_PRESS;
      break;
#undef KeyRelease
    case QEvent::KeyRelease:
      type = NIMF_EVENT_KEY_RELEASE;
      break;
    default:
      return false;
  }

#ifndef USE_DLFCN
  nimf_event = nimf_event_new (type);
#else
  nimf_event = nimf_api->event_new (type);
#endif

  if (!nimf_event)
    return false;

  nimf_event->key.state            = key_event->nativeModifiers  ();
  nimf_event->key.keyval           = key_event->nativeVirtualKey ();
  nimf_event->key.hardware_keycode = key_event->nativeScanCode   ();

#ifndef USE_DLFCN
  retval = nimf_im_filter_event (m_im, nimf_event);
  nimf_event_free (nimf_event);
#else
  retval = nimf_api->im_filter_event (m_im, nimf_event);
  nimf_api->event_free (nimf_event);
#endif

  return retval;
}

QRectF
NimfInputContext::keyboardRect() const
{
#ifndef USE_DLFCN
  g_debug (G_STRLOC ": %s", G_STRFUNC);
#endif
  return QRectF ();
}

bool
NimfInputContext::isAnimating() const
{
#ifndef USE_DLFCN
  g_debug (G_STRLOC ": %s", G_STRFUNC);
#endif
  return false;
}

void
NimfInputContext::showInputPanel()
{
#ifndef USE_DLFCN
  g_debug (G_STRLOC ": %s", G_STRFUNC);
#endif
}

void
NimfInputContext::hideInputPanel()
{
#ifndef USE_DLFCN
  g_debug (G_STRLOC ": %s", G_STRFUNC);
#endif
}

bool
NimfInputContext::isInputPanelVisible() const
{
#ifndef USE_DLFCN
  g_debug (G_STRLOC ": %s", G_STRFUNC);
#endif
  return false;
}

QLocale
NimfInputContext::locale() const
{
#ifndef USE_DLFCN
  g_debug (G_STRLOC ": %s", G_STRFUNC);
#endif
  return QLocale ();
}

Qt::LayoutDirection
NimfInputContext::inputDirection() const
{
#ifndef USE_DLFCN
  g_debug (G_STRLOC ": %s", G_STRFUNC);
#endif
  return Qt::LayoutDirection ();
}

void
NimfInputContext::setFocusObject (QObject *object)
{
#ifndef USE_DLFCN
  g_debug (G_STRLOC ": %s", G_STRFUNC);
#endif

  QObject          *prev_focus = m_focus_object.data ();
  QPointer<QObject> guarded_object (object);
  const bool        accepted   = object && inputMethodAccepted ();
  QPointer<QObject> next_focus (accepted ? object : nullptr);

  /* Keep m_focus_object pointing to the previous object during focus_out so
   * flushed preedit/commit/surrounding callbacks deliver to it. */
  if (m_has_focus && (!accepted || prev_focus != next_focus.data ()))
  {
    const quint64 generation = ++m_focus_generation;
    m_has_focus = false;

    if (m_im)
    {
#ifndef USE_DLFCN
      nimf_im_focus_out (m_im);
#else
      if (nimf_api)
        nimf_api->im_focus_out (m_im);
#endif
    }

    if (m_focus_generation != generation)
      return;
  }

  m_focus_object = next_focus;
  QPlatformInputContext::setFocusObject (guarded_object.data ());

  if (next_focus && !m_has_focus && m_im)
  {
#ifdef USE_DLFCN
    if (nimf_api)
    {
      m_has_focus = true;
      nimf_api->im_focus_in (m_im);
    }
#else
    m_has_focus = true;
    nimf_im_focus_in (m_im);
#endif
  }

  if (next_focus)
    update (Qt::ImCursorRectangle);
}

/*
 * class NimfInputContextPlugin
 */
class NimfInputContextPlugin : public QPlatformInputContextPlugin
{
  Q_OBJECT
#if QT_VERSION >= QT_VERSION_CHECK(6, 9, 0)
  Q_PLUGIN_METADATA(IID QPlatformInputContextFactoryInterface_iid FILE "./nimf.json")
#else
  Q_PLUGIN_METADATA(IID
    QPlatformInputContextFactoryInterface_iid
    FILE "./nimf.json")
#endif

public:
  NimfInputContextPlugin ()
  {
#ifndef USE_DLFCN
    g_debug (G_STRLOC ": %s", G_STRFUNC);
#endif

#ifdef USE_DLFCN
    m_apis_acquired = acquire_nimf_apis ();
#endif
  }

  ~NimfInputContextPlugin ()
  {
#ifndef USE_DLFCN
    g_debug (G_STRLOC ": %s", G_STRFUNC);
#endif

#ifdef USE_DLFCN
    if (m_apis_acquired)
    {
      release_nimf_apis ();
      m_apis_acquired = false;
    }
#endif
  }

  virtual QStringList keys () const
  {
#ifndef USE_DLFCN
    g_debug (G_STRLOC ": %s", G_STRFUNC);
#endif

    return QStringList () <<  "nimf";
  }

  virtual QPlatformInputContext *create (G_GNUC_UNUSED const QString     &key,
                                         G_GNUC_UNUSED const QStringList &paramList)
  {
#ifndef USE_DLFCN
    g_debug (G_STRLOC ": %s", G_STRFUNC);
#endif

    return new NimfInputContext ();
  }

#ifdef USE_DLFCN
private:
  bool m_apis_acquired;
#endif
};

#include "im-nimf-qt6.moc"
