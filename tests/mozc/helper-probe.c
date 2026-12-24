#include "nimfx-mozc-helper.h"
#include "nimfx-mozc-protocol.h"

static NimfxMozcSexp *
send_key (NimfxMozcHelper *helper, const char *key)
{
  GError *error = NULL;
  NimfxMozcSexp *reply = nimfx_mozc_helper_send_key (helper, key, &error);
  g_assert_no_error (error);
  g_assert_nonnull (reply);
  return reply;
}

int
main (void)
{
  NimfxMozcHelper *helper = nimfx_mozc_helper_new ("mozc_emacs_helper", 3000, 30000);
  NimfxMozcSexp *reply = NULL;
  const char *input = "nihongo";
  for (const char *key = input; *key; key++)
  {
    char token[4];
    g_snprintf (token, sizeof token, "%u", (unsigned char) *key);
    nimfx_mozc_sexp_free (reply);
    reply = send_key (helper, token);
  }
  const NimfxMozcSexp *output = nimfx_mozc_sexp_lookup (reply, "output");
  const NimfxMozcSexp *preedit = nimfx_mozc_sexp_lookup (output, "preedit");
  const NimfxMozcSexp *segments = nimfx_mozc_sexp_lookup (preedit, "segment");
  GString *text = g_string_new (NULL);
  for (guint i = 1; i < nimfx_mozc_sexp_length (segments); i++)
    g_string_append (text, nimfx_mozc_sexp_get_text (nimfx_mozc_sexp_item (segments, i), "value"));
  g_assert_cmpstr (text->str, ==, "にほんご");
  g_string_free (text, TRUE);
  nimfx_mozc_sexp_free (reply);

  reply = send_key (helper, "space");
  output = nimfx_mozc_sexp_lookup (reply, "output");
  g_assert_nonnull (nimfx_mozc_sexp_lookup (output, "all-candidate-words"));
  nimfx_mozc_sexp_free (reply);
  reply = send_key (helper, "space");
  output = nimfx_mozc_sexp_lookup (reply, "output");
  const NimfxMozcSexp *candidates = nimfx_mozc_get_candidate_window (output);
  int status = 0;
  if (nimfx_mozc_sexp_get_int (candidates, "size", 0) <= 0)
  {
    g_printerr ("FAIL engine protocol: missing candidate window\n");
    status = 1;
  }
  nimfx_mozc_sexp_free (reply);

  reply = send_key (helper, "up");
  nimfx_mozc_sexp_free (reply);

  reply = send_key (helper, "enter");
  output = nimfx_mozc_sexp_lookup (reply, "output");
  const NimfxMozcSexp *result = nimfx_mozc_sexp_lookup (output, "result");
  g_assert_cmpstr (nimfx_mozc_sexp_get_text (result, "value"), ==, "日本語");
  nimfx_mozc_sexp_free (reply);
  nimfx_mozc_helper_free (helper);
  g_print ("PASS real helper preedit and commit\n");
  return status;
}
