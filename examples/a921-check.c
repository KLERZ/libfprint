/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Local check of the A921 driver. No fprintd, files or system enrollment.
 */
#include <glib-unix.h>
#include <libfprint/fprint.h>
#include <stdlib.h>
#include <sys/resource.h>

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
verify_in_memory (FpDevice *device, GCancellable *cancel, GError **error)
{
  g_autoptr(FpPrint) sample = g_object_ref_sink (fp_print_new (device));
  g_autoptr(FpPrint) enrolled = NULL;
  gboolean match = FALSE;

  g_print ("Place one finger on the reader. Ctrl+C cancels the test.\n");
  enrolled = fp_device_enroll_sync (device, sample, cancel, progress, NULL, error);
  if (!enrolled)
    return FALSE;
  g_print ("Enroll OK. Lift your finger, then touch again to verify.\n");
  if (!fp_device_verify_sync (device, enrolled, cancel, NULL, NULL, &match, NULL, error))
    return FALSE;
  g_print ("Verify %s\n", match ? "MATCH" : "NO MATCH");
  return match;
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
  gboolean ok;
  guint interrupt, timeout;
  GPtrArray *devices;

  if (argc != 1 && !verify && !(argc == 2 && g_str_equal (argv[1], "--open")))
    {
      g_printerr ("Usage: %s [--open|--verify]\n", argv[0]);
      return 2;
    }

  if (setrlimit (RLIMIT_CORE, &no_core) != 0)
    return EXIT_FAILURE;
  g_unsetenv ("FP_DEBUG_TRANSFER");
  g_setenv ("FP_DRIVERS_ALLOWLIST", "fpc_a921", TRUE);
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
      if (verify)
        {
          timeout = g_timeout_add_seconds (180, cancel_check, cancel);
          ok = verify_in_memory (device, cancel, &error);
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
