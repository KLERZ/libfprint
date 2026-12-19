/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Local check of the A921 driver. No fprintd, files or system enrollment.
 */
#include <glib-unix.h>
#include <libfprint/fprint.h>
#include <stdlib.h>
#include <sys/resource.h>

/* Only show the aggregate score, without enabling USB debug logging. */
static void
print_score (const gchar *domain, GLogLevelFlags level, const gchar *message, gpointer data)
{
  const gchar *score = g_strstr_len (message, -1, "Verify best score:");
  if (score)
    g_print ("%s\n", score);
}

static gboolean
cancel_check (gpointer data)
{
  g_cancellable_cancel (data);
  return G_SOURCE_CONTINUE;
}

static void
progress (FpDevice *device, int done, FpPrint *print, gpointer data, GError *error)
{
  if (error)
    g_print ("Retry (%s)\n", error->message);
  g_print ("Enroll %d/%d. Lift and place the same finger again.\n",
           done, fp_device_get_nr_enroll_stages (device));
}

static gboolean
verify_in_memory (FpDevice *device, GCancellable *cancel, gboolean compare, GError **error)
{
  g_autoptr(FpPrint) sample = g_object_ref_sink (fp_print_new (device));
  g_autoptr(FpPrint) enrolled = NULL;
  gboolean match = FALSE;

  g_print ("Place one finger on the reader. Ctrl+C cancels the test.\n");
  enrolled = fp_device_enroll_sync (device, sample, cancel, progress, NULL, error);
  if (!enrolled)
    return FALSE;
  if (compare)
    {
      guint accepted = 0, rejected = 0;
      g_autofree guchar *data = NULL;
      gsize length = 0;

      /* Exercise the same template format used by fprintd, entirely in memory. */
      if (!fp_print_serialize (enrolled, &data, &length, error))
        return FALSE;
      g_clear_object (&enrolled);
      enrolled = fp_print_deserialize (data, length, error);
      if (!enrolled)
        return FALSE;
      g_clear_pointer (&data, g_free);

      g_print ("Enroll OK. Lift your finger.\n");
      for (guint i = 0; i < 6; i++)
        {
          gboolean same = i % 2 == 1;
          const char *label = same ? "ENROLLED" : "OTHER";

          for (guint attempt = 1; ; attempt++)
            {
              g_print ("Lift your finger and wait for the prompt.\n");
              g_usleep (1500 * 1000);
              if (g_cancellable_set_error_if_cancelled (cancel, error))
                return FALSE;
              g_print ("%u/6. Touch with the %s finger now.\n", i + 1, label);
              if (fp_device_verify_sync (device, enrolled, cancel, NULL, NULL,
                                         &match, NULL, error))
                break;
              if (!*error || (*error)->domain != FP_DEVICE_RETRY || attempt >= 5)
                return FALSE;
              g_print ("Retry (%s)\n", (*error)->message);
              g_clear_error (error);
            }
          g_print ("%s finger: %s\n", label, match ? "MATCH" : "NO MATCH");
          if (same && match)
            accepted++;
          if (!same && !match)
            rejected++;
        }
      g_print ("Enrolled accepted %u/3, other rejected %u/3\n", accepted, rejected);
      return accepted == 3 && rejected == 3;
    }

  g_print ("Enroll OK. Lift your finger, then touch again to verify.\n");
  if (!fp_device_verify_sync (device, enrolled, cancel, NULL, NULL, &match, NULL, error))
    return FALSE;
  g_print ("Verify %s\n", match ? "MATCH" : "NO MATCH");
  return match;
}

/* Keep the reader untouched. Cancelling twice exercises reuse of the
 * same open device. The placeholder print is never compared or saved. */
static gboolean
check_verify_cancel (FpDevice *device, GCancellable *cancel, GError **error)
{
  g_autoptr(FpPrint) print = g_object_ref_sink (fp_print_new (device));

  for (guint round = 1; round <= 2; round++)
    {
      gboolean match = FALSE;
      gint64 started = g_get_monotonic_time ();
      guint timer = g_timeout_add (500, cancel_check, cancel);
      gboolean completed = fp_device_verify_sync (device, print, cancel, NULL, NULL,
                                                   &match, NULL, error);
      g_source_remove (timer);
      if (completed)
        {
          g_set_error_literal (error, G_IO_ERROR, G_IO_ERROR_FAILED,
                               "Verification finished before cancellation");
          return FALSE;
        }
      if (!g_error_matches (*error, G_IO_ERROR, G_IO_ERROR_CANCELLED))
        return FALSE;
      g_print ("Verify %u cancelled in %" G_GINT64_FORMAT " ms (including 500 ms wait)\n",
               round, (g_get_monotonic_time () - started) / 1000);
      g_clear_error (error);
      g_cancellable_reset (cancel);
    }
  return TRUE;
}

int
main (int argc, char **argv)
{
  g_autoptr(FpContext) context = NULL;
  g_autoptr(FpDevice) device = NULL;
  g_autoptr(GCancellable) cancel = NULL;
  g_autoptr(GError) error = NULL;
  const struct rlimit no_core = { 0, 0 };
  gboolean verify = argc == 2 && g_str_equal (argv[1], "--verify");
  gboolean compare = argc == 2 && g_str_equal (argv[1], "--compare");
  gboolean cancel_test = argc == 2 && g_str_equal (argv[1], "--cancel");
  gboolean ok;
  guint interrupt, timeout;
  GPtrArray *devices;

  if (argc != 1 && !verify && !compare && !cancel_test && !(argc == 2 && g_str_equal (argv[1], "--open")))
    {
      g_printerr ("Usage: %s [--open|--verify|--compare|--cancel]\n", argv[0]);
      return 2;
    }

  if (setrlimit (RLIMIT_CORE, &no_core) != 0)
    return EXIT_FAILURE;
  g_unsetenv ("FP_DEBUG_TRANSFER");
  g_setenv ("FP_DRIVERS_ALLOWLIST", "fpc_a921", TRUE);
  if (compare)
    g_log_set_handler ("libfprint-fpc_a921", G_LOG_LEVEL_DEBUG, print_score, NULL);
  context = fp_context_new ();
  devices = fp_context_get_devices (context);
  if (devices->len != 1)
    {
      g_printerr ("Expected one A921, found %u\n", devices->len);
      return EXIT_FAILURE;
    }
  device = g_object_ref (g_ptr_array_index (devices, 0));
  if (g_strcmp0 (fp_device_get_driver (device), "fpc_a921") != 0)
    return EXIT_FAILURE;
  g_print ("Driver fpc_a921, %d enrollment stages\n",
           fp_device_get_nr_enroll_stages (device));
  if (argc == 1)
    return EXIT_SUCCESS;

  cancel = g_cancellable_new ();
  interrupt = g_unix_signal_add (SIGINT, cancel_check, cancel);
  timeout = g_timeout_add_seconds (30, cancel_check, cancel);
  g_print ("Opening A921 (USB reset and TLS session setup)\n");
  ok = fp_device_open_sync (device, cancel, &error);
  g_source_remove (timeout);
  if (ok)
    {
      g_autoptr(GError) close_error = NULL;

      g_print ("OPEN OK (TLS established)\n");
      if (cancel_test)
        ok = check_verify_cancel (device, cancel, &error);
      if (verify || compare)
        {
          timeout = g_timeout_add_seconds (180, cancel_check, cancel);
          ok = verify_in_memory (device, cancel, compare, &error);
          g_source_remove (timeout);
        }
      if (!fp_device_close_sync (device, NULL, &close_error))
        {
          g_printerr ("Close failed: %s\n", close_error->message);
          ok = FALSE;
        }
      else
        g_print ("CLOSE OK\n");
    }
  g_source_remove (interrupt);
  if (error)
    g_printerr ("A921 check failed: %s\n", error->message);
  return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
