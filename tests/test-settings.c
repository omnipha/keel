/*
 * Copyright (C) 2023 Phosh.mobi e.V.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * Author: Guido Günther <agx@sigxcpu.org>
 */

#include "settings.h"

#include "testlib.h"
#include <glib/gstdio.h>
#include <unistd.h>


static void
test_phoc_config_defaults (void)
{
  g_autoptr (PhocConfig) config = phoc_config_new_from_data ("");

  g_assert_true (config->xwayland);
  g_assert_true (config->xwayland_lazy);
  g_assert_cmpint (g_slist_length (config->outputs), ==, 0);
  g_assert_null (config->config_path);
}


static void
test_phoc_config_output (void)
{
  PhocOutputConfig *oc;

  g_autoptr (PhocConfig) config1 = phoc_config_new_from_data (
    "[output:X11-1]\n"
    "scale = 3\n"
    "adaptive-sync = enabled\n");

  g_autoptr (PhocConfig) config2 = phoc_config_new_from_data (
    "[output:X11-1]\n"
    "scale = 3\n"
    "[output:X11-2]\n"
    "scale = 3\n");

  oc = config1->outputs->data;
  g_assert_cmpint (g_slist_length (config1->outputs), ==, 1);
  g_assert_cmpfloat (oc->scale, ==, 3.0);
  g_assert_cmpint (oc->adaptive_sync, ==, PHOC_OUTPUT_ADAPTIVE_SYNC_ENABLED);
  g_assert_cmpint (g_slist_length (config1->outputs), ==, 1);


  g_assert_cmpint (g_slist_length (config2->outputs), ==, 2);
}


static void
test_phoc_config_modelines (void)
{
  PhocOutputConfig *oc;

  g_autoptr (PhocConfig) config = phoc_config_new_from_data (
    "[output:X11-1]\n"
    "modeline = 87.25  720 776 848 976  1440 1443 1453 1493 -hsync +vsync\n"
    "modeline = 87.25  720 776 848 976  1440 1443 1453 1493 -hsync +vsync\n"
    "scale = 3\n");

  oc = config->outputs->data;
  g_assert_cmpint (g_slist_length (config->outputs), ==, 1);
  g_assert_cmpfloat (oc->scale, ==, 3.0);
  g_assert_cmpint (oc->adaptive_sync, ==, PHOC_OUTPUT_ADAPTIVE_SYNC_NONE);
  g_assert_cmpint (g_slist_length (oc->modes), ==, 2);
}


static void
test_keel_config_ini_fallback (void)
{
  g_autoptr (GError) err = NULL;
  g_autofree char *tmpdir = g_dir_make_tmp ("keel-settings-XXXXXX", &err);
  g_autofree char *old_cwd = g_get_current_dir ();
  g_autofree char *phoc_ini = NULL;
  g_autofree char *keel_ini = NULL;

  g_assert_no_error (err);
  g_assert_cmpint (g_chdir (tmpdir), ==, 0);

  phoc_ini = g_build_filename (tmpdir, "phoc.ini", NULL);
  g_assert_true (g_file_set_contents (phoc_ini, "[output:X11-1]\nscale = 2\n", -1, &err));
  g_assert_no_error (err);

  {
    g_autoptr (PhocConfig) config = phoc_config_new_from_file (NULL);
    PhocOutputConfig *oc;

    g_assert_nonnull (config);
    g_assert_true (g_str_has_suffix (config->config_path, "/phoc.ini"));
    g_assert_cmpint (g_slist_length (config->outputs), ==, 1);
    oc = config->outputs->data;
    g_assert_cmpfloat (oc->scale, ==, 2.0);
  }

  keel_ini = g_build_filename (tmpdir, "keel.ini", NULL);
  g_assert_true (g_file_set_contents (keel_ini, "[output:X11-1]\nscale = 3\n", -1, &err));
  g_assert_no_error (err);

  {
    g_autoptr (PhocConfig) config = phoc_config_new_from_file (NULL);
    PhocOutputConfig *oc;

    g_assert_nonnull (config);
    g_assert_true (g_str_has_suffix (config->config_path, "/keel.ini"));
    g_assert_cmpint (g_slist_length (config->outputs), ==, 1);
    oc = config->outputs->data;
    g_assert_cmpfloat (oc->scale, ==, 3.0);
  }

  g_assert_cmpint (g_chdir (old_cwd), ==, 0);
  g_unlink (keel_ini);
  g_unlink (phoc_ini);
  g_rmdir (tmpdir);
}


int
main (int argc, char *argv[])
{
  g_test_init (&argc, &argv, NULL);

  g_test_add_func ("/phoc/config/simple", test_phoc_config_defaults);
  g_test_add_func ("/phoc/config/output", test_phoc_config_output);
  g_test_add_func ("/phoc/config/modelines", test_phoc_config_modelines);
  g_test_add_func ("/keel/config/ini-fallback", test_keel_config_ini_fallback);

  return g_test_run ();
}
