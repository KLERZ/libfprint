/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Exercise the host matcher on synthetic texture and cropped fixture images.
 */
#include "fpi-custom-match.h"
#include <cairo.h>

G_DEFINE_AUTOPTR_CLEANUP_FUNC (FpiCustomFeatures, fpi_custom_features_free)

static void
test_match (void)
{
  guint8 texture[176 * 64];
  guint8 other_texture[176 * 64];
  guint8 flat[176 * 64] = { 0 };
  g_autoptr(GRand) rng = g_rand_new_with_seed (0xa921);
  g_autoptr(GRand) other_rng = g_rand_new_with_seed (0x1260);
  g_autoptr(FpiCustomFeatures) original = NULL;
  g_autoptr(FpiCustomFeatures) restored = NULL;
  g_autoptr(FpiCustomFeatures) other = NULL;
  g_autoptr(FpiCustomFeatures) blank = NULL;
  g_autoptr(GBytes) serialized = NULL;

  for (gsize i = 0; i < sizeof texture; i++)
    {
      texture[i] = (guint8) g_rand_int (rng);
      other_texture[i] = (guint8) g_rand_int (other_rng);
    }

  original = fpi_custom_extract_features (texture, 176, 64);
  g_assert_nonnull (original);
  g_assert_cmpuint (fpi_custom_features_get_count (original), >=, FPI_CUSTOM_MIN_FEATURES);
  serialized = fpi_custom_features_serialize (original);
  g_assert_nonnull (serialized);
  restored = fpi_custom_features_deserialize (serialized);
  g_assert_nonnull (restored);
  g_assert_cmpuint (fpi_custom_features_get_count (original), ==,
                    fpi_custom_features_get_count (restored));
  g_assert_cmpint (fpi_custom_match (original, restored), >=,
                   FPI_CUSTOM_MATCH_THRESHOLD);

  other = fpi_custom_extract_features (other_texture, 176, 64);
  g_assert_nonnull (other);
  g_assert_cmpint (fpi_custom_match (original, other), <,
                   FPI_CUSTOM_MATCH_THRESHOLD);

  blank = fpi_custom_extract_features (flat, 176, 64);
  g_assert_nonnull (blank);
  g_assert_cmpint (fpi_custom_match (original, blank), ==, 0);
}

/* A repeated enrollment texture has two identical candidates for every
 * descriptor. A forward-only test can still match the whole image, while
 * the reciprocal inlier check rejects the ambiguous pairs. */
static void
test_ambiguous (void)
{
  guint8 texture[176 * 64];
  guint8 repeated[352 * 64];
  g_autoptr(GRand) rng = g_rand_new_with_seed (0xa921);
  g_autoptr(FpiCustomFeatures) single = NULL;
  g_autoptr(FpiCustomFeatures) doubled = NULL;

  for (gsize i = 0; i < sizeof texture; i++)
    texture[i] = (guint8) g_rand_int (rng);
  for (int y = 0; y < 64; y++)
    for (int x = 0; x < 352; x++)
      repeated[y * 352 + x] = texture[y * 176 + x % 176];

  single = fpi_custom_extract_features (texture, 176, 64);
  doubled = fpi_custom_extract_features (repeated, 352, 64);
  g_assert_cmpuint (fpi_custom_features_get_count (single), >=, FPI_CUSTOM_MATCH_THRESHOLD);
  g_assert_cmpuint (fpi_custom_features_get_count (doubled), >=, FPI_CUSTOM_MATCH_THRESHOLD);
  gint score = fpi_custom_match (doubled, single);
  g_test_message ("Repeated texture score %d", score);
  g_assert_cmpint (score, <, FPI_CUSTOM_MATCH_THRESHOLD);
  g_assert_cmpint (fpi_custom_match (single, doubled), <, FPI_CUSTOM_MATCH_THRESHOLD);
}

/* Both source images come from other readers. The shifted crop checks
 * translation tolerance, not the accuracy of repeated A921 captures. */
static FpiCustomFeatures *
extract_crop (const char *fixture, int shift)
{
  g_autofree char *path = g_test_build_filename (G_TEST_DIST, fixture, "capture.png", NULL);
  cairo_surface_t *surface = cairo_image_surface_create_from_png (path);
  guint8 pixels[176 * 64];
  int stride, x0, y0;
  guchar *data;

  g_assert_cmpint (cairo_surface_status (surface), ==, CAIRO_STATUS_SUCCESS);
  g_assert_cmpint (cairo_image_surface_get_format (surface), ==, CAIRO_FORMAT_RGB24);
  stride = cairo_image_surface_get_stride (surface);
  data = cairo_image_surface_get_data (surface);
  x0 = (cairo_image_surface_get_width (surface) - 176) / 2;
  y0 = (cairo_image_surface_get_height (surface) - 64) / 2 + shift;
  g_assert_cmpint (x0, >=, 0);
  g_assert_cmpint (y0, >=, 0);
  g_assert_cmpint (y0 + 64, <=, cairo_image_surface_get_height (surface));
  for (int y = 0; y < 64; y++)
    for (int x = 0; x < 176; x++)
      pixels[y * 176 + x] = data[(y0 + y) * stride + (x0 + x) * 4 + 1];
  cairo_surface_destroy (surface);
  return fpi_custom_extract_features (pixels, 176, 64);
}

static void
test_crops (void)
{
  g_autoptr(FpiCustomFeatures) first = extract_crop ("vfs301", 0);
  g_autoptr(FpiCustomFeatures) shifted = extract_crop ("vfs301", 4);
  g_autoptr(FpiCustomFeatures) other = extract_crop ("upektc_img-tcs1s", 0);

  g_assert_cmpuint (fpi_custom_features_get_count (other), >=, FPI_CUSTOM_MIN_FEATURES);
  g_assert_cmpint (fpi_custom_match (first, shifted), >=, FPI_CUSTOM_MATCH_THRESHOLD);
  g_assert_cmpint (fpi_custom_match (first, other), <, FPI_CUSTOM_MATCH_THRESHOLD);
}

int
main (int argc, char **argv)
{
  g_test_init (&argc, &argv, NULL);
  g_test_add_func ("/a921/matcher/roundtrip", test_match);
  g_test_add_func ("/a921/matcher/ambiguous", test_ambiguous);
  g_test_add_func ("/a921/matcher/crops", test_crops);
  return g_test_run ();
}
