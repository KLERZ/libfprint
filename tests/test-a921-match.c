/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Exercise the host matcher on synthetic texture, without a USB device.
 */
#include "fpi-custom-match.h"

G_DEFINE_AUTOPTR_CLEANUP_FUNC (FpiCustomFeatures, fpi_custom_features_free)

static void
test_match (void)
{
  guint8 texture[176 * 64];
  guint8 flat[176 * 64] = { 0 };
  g_autoptr(GRand) rng = g_rand_new_with_seed (0xa921);
  g_autoptr(FpiCustomFeatures) original = NULL;
  g_autoptr(FpiCustomFeatures) restored = NULL;
  g_autoptr(FpiCustomFeatures) blank = NULL;
  g_autoptr(GBytes) serialized = NULL;

  for (gsize i = 0; i < sizeof texture; i++)
    texture[i] = (guint8) g_rand_int (rng);

  original = fpi_custom_extract_features (texture, 176, 64);
  g_assert_nonnull (original);
  g_assert_cmpuint (fpi_custom_features_get_count (original), >=, FPI_CUSTOM_MIN_FEATURES);
  serialized = fpi_custom_features_serialize (original);
  g_assert_nonnull (serialized);
  restored = fpi_custom_features_deserialize (serialized);
  g_assert_nonnull (restored);
  g_assert_cmpuint (fpi_custom_features_get_count (original), ==,
                    fpi_custom_features_get_count (restored));
  g_assert_cmpint (fpi_custom_match (original, restored), >=, 10);

  blank = fpi_custom_extract_features (flat, 176, 64);
  g_assert_nonnull (blank);
  g_assert_cmpint (fpi_custom_match (original, blank), ==, 0);
}

int
main (int argc, char **argv)
{
  g_test_init (&argc, &argv, NULL);
  g_test_add_func ("/a921/matcher/roundtrip", test_match);
  return g_test_run ();
}
