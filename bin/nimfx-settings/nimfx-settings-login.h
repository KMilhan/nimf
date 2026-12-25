/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * nimfx-settings-login.h
 * This file is part of Nimfx.
 *
 * Nimfx is free software: you can redistribute it and/or modify it
 * under the terms of the GNU Lesser General Public License as published
 * by the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * Nimfx is distributed in the hope that it will be useful, but
 * WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See the GNU Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public License
 * along with this program;  If not, see <http://www.gnu.org/licenses/>.
 */

#ifndef __NIMFX_SETTINGS_LOGIN_H__
#define __NIMFX_SETTINGS_LOGIN_H__

#include <glib.h>

/* The files in the home directory that select Nimfx for new login sessions.
 * system_root is the prefix of the system files: "" except in tests. */
gboolean nimfx_settings_login_is_selected (const gchar *system_root);
gboolean nimfx_settings_login_select      (const gchar *system_root);
void     nimfx_settings_login_deselect    (const gchar *system_root);

#endif /* __NIMFX_SETTINGS_LOGIN_H__ */
