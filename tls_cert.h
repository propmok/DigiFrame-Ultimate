/* DigiFrame — Self-Signed ECDSA TLS Cert & esp_https_server (Port 443 for /cast) */
#pragma once

#include <esp_https_server.h>
#include <lwip/sockets.h>
#if __has_include(<esp_coexist.h>)
#include <esp_coexist.h>
#define DF_HAS_COEX 1
#else
#define DF_HAS_COEX 0
#endif
#include <mbedtls/build_info.h>
#include <mbedtls/pk.h>
#include <mbedtls/x509_crt.h>
#if MBEDTLS_VERSION_MAJOR >= 4
#include <psa/crypto.h>
#else
#include <mbedtls/ctr_drbg.h>
#include <mbedtls/ecp.h>
#include <mbedtls/entropy.h>
#endif

extern const char CAST_HTML[] PROGMEM;
void castSetFrame565(const uint8_t *data, size_t len, bool fromBgTask);

static httpd_handle_t httpsServer = nullptr;
static uint8_t *tlsCertBuf = nullptr;
static size_t   tlsCertLen = 0;
static uint8_t *tlsKeyBuf  = nullptr;
static size_t   tlsKeyLen  = 0;
static uint8_t *httpsCastRx = nullptr;

static bool tlsReadFilePsram(const char *path, uint8_t *&outBuf, size_t &outLen) {
  if (!LittleFS.exists(path)) return false;
  File f = LittleFS.open(path, "r");
  if (!f) return false;
  size_t sz = f.size();
  if (sz < 64 || sz > 2048) { f.close(); return false; }
  uint8_t *buf = (uint8_t *)heap_caps_malloc(sz, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  if (!buf) buf = (uint8_t *)malloc(sz);
  if (!buf) { f.close(); return false; }
  size_t got = f.read(buf, sz);
  f.close();
  if (got != sz) { free(buf); return false; }
  outBuf = buf;
  outLen = sz;
  return true;
}

static bool tlsWriteFile(const char *path, const uint8_t *data, size_t len) {
  File f = LittleFS.open(path, "w");
  if (!f) return false;
  size_t written = f.write(data, len);
  f.close();
  return written == len;
}

static bool tlsValidateLoaded() {
  if (!tlsCertBuf || !tlsKeyBuf) return false;
  mbedtls_x509_crt crt;
  mbedtls_pk_context pk;
  mbedtls_x509_crt_init(&crt);
  mbedtls_pk_init(&pk);
#if MBEDTLS_VERSION_MAJOR >= 4
  psa_crypto_init();
  bool ok = (mbedtls_x509_crt_parse(&crt, tlsCertBuf, tlsCertLen) == 0) &&
            (mbedtls_pk_parse_key(&pk, tlsKeyBuf, tlsKeyLen, nullptr, 0) == 0);
#else
  bool ok = (mbedtls_x509_crt_parse(&crt, tlsCertBuf, tlsCertLen) == 0) &&
            (mbedtls_pk_parse_key(&pk, tlsKeyBuf, tlsKeyLen, nullptr, 0, nullptr, nullptr) == 0);
#endif
  mbedtls_x509_crt_free(&crt);
  mbedtls_pk_free(&pk);
  return ok;
}

static bool tlsEnsureCert() {
  if (tlsCertBuf && tlsKeyBuf) return true;
  if (tlsReadFilePsram("/tls_cert.der", tlsCertBuf, tlsCertLen) &&
      tlsReadFilePsram("/tls_key.der", tlsKeyBuf, tlsKeyLen) &&
      tlsValidateLoaded()) {
    logLine("TLS cert loaded from FFat (" + String(tlsCertLen) + "B)");
    return true;
  }
  if (LittleFS.exists("/tls_cert.der") || LittleFS.exists("/tls_key.der")) {
    LittleFS.remove("/tls_cert.der");
    LittleFS.remove("/tls_key.der");
    logLine("TLS stale/invalid cert cleared, regenerating...");
  }
  free(tlsCertBuf); tlsCertBuf = nullptr; tlsCertLen = 0;
  free(tlsKeyBuf);  tlsKeyBuf  = nullptr; tlsKeyLen  = 0;

  logLine("TLS generating self-signed ECDSA P-256 cert...");
  mbedtls_pk_context key;
  mbedtls_x509write_cert crt;
#if MBEDTLS_VERSION_MAJOR >= 4
  psa_key_id_t psaKey = PSA_KEY_ID_NULL;
#else
  mbedtls_entropy_context entropy;
  mbedtls_ctr_drbg_context ctr_drbg;
  mbedtls_entropy_init(&entropy);
  mbedtls_ctr_drbg_init(&ctr_drbg);
#endif
  mbedtls_pk_init(&key);
  mbedtls_x509write_crt_init(&crt);

  const size_t tmpSize = 2048;
  uint8_t *tmp = (uint8_t *)heap_caps_malloc(tmpSize, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  if (!tmp) tmp = (uint8_t *)malloc(tmpSize);

  bool ok = false;
  do {
    if (!tmp) break;
#if MBEDTLS_VERSION_MAJOR >= 4
    if (psa_crypto_init() != PSA_SUCCESS) break;
    psa_key_attributes_t attr = PSA_KEY_ATTRIBUTES_INIT;
    psa_set_key_type(&attr, PSA_KEY_TYPE_ECC_KEY_PAIR(PSA_ECC_FAMILY_SECP_R1));
    psa_set_key_bits(&attr, 256);
    psa_set_key_usage_flags(&attr, PSA_KEY_USAGE_SIGN_HASH | PSA_KEY_USAGE_EXPORT);
    psa_set_key_algorithm(&attr, PSA_ALG_ECDSA(PSA_ALG_SHA_256));
    if (psa_generate_key(&attr, &psaKey) != PSA_SUCCESS) break;
    if (mbedtls_pk_copy_from_psa(psaKey, &key) != 0) break;
#else
    const char *pers = "digiframe_tls";
    if (mbedtls_ctr_drbg_seed(&ctr_drbg, mbedtls_entropy_func, &entropy,
                              (const uint8_t *)pers, strlen(pers)) != 0) break;
    if (mbedtls_pk_setup(&key, mbedtls_pk_info_from_type(MBEDTLS_PK_ECKEY)) != 0) break;
    if (mbedtls_ecp_gen_key(MBEDTLS_ECP_DP_SECP256R1, mbedtls_pk_ec(key),
                            mbedtls_ctr_drbg_random, &ctr_drbg) != 0) break;
#endif

    mbedtls_x509write_crt_set_version(&crt, MBEDTLS_X509_CRT_VERSION_3);
    mbedtls_x509write_crt_set_md_alg(&crt, MBEDTLS_MD_SHA256);
    mbedtls_x509write_crt_set_subject_key(&crt, &key);
    mbedtls_x509write_crt_set_issuer_key(&crt, &key);

    uint8_t serial[8];
    uint32_t r0 = esp_random(), r1 = esp_random();
    memcpy(serial, &r0, 4);
    memcpy(serial + 4, &r1, 4);
    serial[0] &= 0x7F;
    if (serial[0] == 0) serial[0] = 1;
    if (mbedtls_x509write_crt_set_serial_raw(&crt, serial, sizeof(serial)) != 0) break;

    if (mbedtls_x509write_crt_set_subject_name(&crt, "CN=digiframe.local") != 0) break;
    if (mbedtls_x509write_crt_set_issuer_name(&crt, "CN=digiframe.local") != 0) break;
    if (mbedtls_x509write_crt_set_validity(&crt, "20240101000000", "20361231235959") != 0) break;
    mbedtls_x509write_crt_set_basic_constraints(&crt, 0, -1);
    mbedtls_x509write_crt_set_key_usage(&crt, MBEDTLS_X509_KU_DIGITAL_SIGNATURE);

    int keyLen = mbedtls_pk_write_key_der(&key, tmp, tmpSize);
    if (keyLen <= 0) break;
    tlsKeyBuf = (uint8_t *)heap_caps_malloc((size_t)keyLen, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (!tlsKeyBuf) tlsKeyBuf = (uint8_t *)malloc((size_t)keyLen);
    if (!tlsKeyBuf) break;
    memcpy(tlsKeyBuf, tmp + tmpSize - keyLen, (size_t)keyLen);
    tlsKeyLen = (size_t)keyLen;

#if MBEDTLS_VERSION_MAJOR >= 4
    int certLen = mbedtls_x509write_crt_der(&crt, tmp, tmpSize);
#else
    int certLen = mbedtls_x509write_crt_der(&crt, tmp, tmpSize,
                                            mbedtls_ctr_drbg_random, &ctr_drbg);
#endif
    if (certLen <= 0) break;
    tlsCertBuf = (uint8_t *)heap_caps_malloc((size_t)certLen, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (!tlsCertBuf) tlsCertBuf = (uint8_t *)malloc((size_t)certLen);
    if (!tlsCertBuf) break;
    memcpy(tlsCertBuf, tmp + tmpSize - certLen, (size_t)certLen);
    tlsCertLen = (size_t)certLen;

    tlsWriteFile("/tls_cert.der", tlsCertBuf, tlsCertLen);
    tlsWriteFile("/tls_key.der", tlsKeyBuf, tlsKeyLen);
    ok = true;
    logLine("TLS cert generated (" + String(tlsCertLen) + "B cert, " + String(tlsKeyLen) + "B key)");
  } while (false);

  free(tmp);
  mbedtls_x509write_crt_free(&crt);
  mbedtls_pk_free(&key);
#if MBEDTLS_VERSION_MAJOR >= 4
  if (psaKey != PSA_KEY_ID_NULL) psa_destroy_key(psaKey);
#else
  mbedtls_ctr_drbg_free(&ctr_drbg);
  mbedtls_entropy_free(&entropy);
#endif

  if (!ok) {
    free(tlsCertBuf); tlsCertBuf = nullptr; tlsCertLen = 0;
    free(tlsKeyBuf);  tlsKeyBuf  = nullptr; tlsKeyLen  = 0;
    logLine("TLS cert generation FAILED");
  }
  return ok;
}

static esp_err_t httpsRootHandler(httpd_req_t *req) {
  httpd_resp_set_status(req, "302 Found");
  httpd_resp_set_hdr(req, "Location", "/cast");
  return httpd_resp_send(req, "", 0);
}

static esp_err_t httpsCastPageHandler(httpd_req_t *req) {
  httpd_resp_set_type(req, "text/html");
  return httpd_resp_send(req, CAST_HTML, HTTPD_RESP_USE_STRLEN);
}

static esp_err_t httpsCastPostHandler(httpd_req_t *req) {
  const size_t expected = PANEL_W * PANEL_H * 2;
  if (!httpsCastRx || req->content_len < (int)expected || req->content_len > (int)(expected + 64)) {
    httpd_resp_set_status(req, "400 Bad Request");
    return httpd_resp_sendstr(req, "need 8192 bytes RGB565");
  }
  size_t got = 0;
  while (got < expected) {
    int r = httpd_req_recv(req, (char *)(httpsCastRx + got), expected - got);
    if (r <= 0) {
      if (r == HTTPD_SOCK_ERR_TIMEOUT) continue;
      return ESP_FAIL;
    }
    got += (size_t)r;
  }
  // Drain any trailing bytes up to content_len
  char sink[32];
  size_t rem = (size_t)req->content_len - got;
  while (rem > 0) {
    int r = httpd_req_recv(req, sink, rem > sizeof(sink) ? sizeof(sink) : rem);
    if (r <= 0) break;
    rem -= (size_t)r;
  }
  castSetFrame565(httpsCastRx, expected, true);
  httpd_resp_set_type(req, "text/plain");
  return httpd_resp_sendstr(req, "ok");
}

static esp_err_t httpsFaviconHandler(httpd_req_t *req) {
  httpd_resp_set_status(req, "204 No Content");
  httpd_resp_set_hdr(req, "Connection", "close");
  return httpd_resp_send(req, "", 0);
}

static esp_err_t httpsStopPostHandler(httpd_req_t *req) {
  tgEnqueue(TGC_STOP);
  httpd_resp_set_type(req, "text/plain");
  return httpd_resp_sendstr(req, "ok");
}

static esp_err_t httpsCastNotifGetHandler(httpd_req_t *req) {
  char out[4];
  snprintf(out, sizeof(out), "%d", (int)cfgCastNotif);
  httpd_resp_set_type(req, "text/plain");
  return httpd_resp_sendstr(req, out);
}

static esp_err_t httpsCastNotifPostHandler(httpd_req_t *req) {
  char q[32] = "", v[8] = "";
  if (httpd_req_get_url_query_str(req, q, sizeof(q)) == ESP_OK &&
      httpd_query_key_value(q, "v", v, sizeof(v)) == ESP_OK) {
    tgEnqueue(TGC_CAST_NOTIF, constrain(atoi(v), 0, 2));
  }
  httpd_resp_set_type(req, "text/plain");
  return httpd_resp_sendstr(req, "ok");
}

static esp_err_t httpsOpenSocketCb(httpd_handle_t hd, int sockfd) {
  (void)hd;
  int one = 1;
  setsockopt(sockfd, IPPROTO_TCP, TCP_NODELAY, &one, sizeof(one));
  return ESP_OK;
}

void httpsStart() {
  if (httpsServer) return;
  if (!tlsEnsureCert()) return;

  if (!httpsCastRx) {
    httpsCastRx = (uint8_t *)heap_caps_malloc(PANEL_W * PANEL_H * 2, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (!httpsCastRx) httpsCastRx = (uint8_t *)malloc(PANEL_W * PANEL_H * 2);
    if (!httpsCastRx) { logLine("HTTPS cast rx alloc failed"); return; }
  }

  httpd_ssl_config_t cfg = HTTPD_SSL_CONFIG_DEFAULT();
  cfg.httpd.stack_size       = 10240;
  cfg.httpd.max_open_sockets = 3;
  cfg.httpd.max_uri_handlers = 8;
  cfg.httpd.lru_purge_enable = true;
  cfg.httpd.open_fn          = httpsOpenSocketCb;
  cfg.transport_mode         = HTTPD_SSL_TRANSPORT_SECURE;
  cfg.port_secure            = 443;
  cfg.servercert             = tlsCertBuf;
  cfg.servercert_len         = tlsCertLen;
  cfg.prvtkey_pem            = tlsKeyBuf;
  cfg.prvtkey_len            = tlsKeyLen;

  esp_err_t err = httpd_ssl_start(&httpsServer, &cfg);
  if (err != ESP_OK) {
    httpsServer = nullptr;
    logLine("HTTPS start FAILED: 0x" + String(err, HEX));
    return;
  }

  static const httpd_uri_t uRoot    = { "/",              HTTP_GET,  httpsRootHandler,          nullptr };
  static const httpd_uri_t uCast    = { "/cast",          HTTP_GET,  httpsCastPageHandler,      nullptr };
  static const httpd_uri_t uFav     = { "/favicon.ico",   HTTP_GET,  httpsFaviconHandler,       nullptr };
  static const httpd_uri_t uPost    = { "/api/cast",      HTTP_POST, httpsCastPostHandler,      nullptr };
  static const httpd_uri_t uStop    = { "/api/stop",      HTTP_POST, httpsStopPostHandler,      nullptr };
  static const httpd_uri_t uCnfGet  = { "/api/castnotif", HTTP_GET,  httpsCastNotifGetHandler,  nullptr };
  static const httpd_uri_t uCnfPost = { "/api/castnotif", HTTP_POST, httpsCastNotifPostHandler, nullptr };
  httpd_register_uri_handler(httpsServer, &uRoot);
  httpd_register_uri_handler(httpsServer, &uCast);
  httpd_register_uri_handler(httpsServer, &uFav);
  httpd_register_uri_handler(httpsServer, &uPost);
  httpd_register_uri_handler(httpsServer, &uStop);
  httpd_register_uri_handler(httpsServer, &uCnfGet);
  httpd_register_uri_handler(httpsServer, &uCnfPost);
#if DF_HAS_COEX
  esp_coex_preference_set(ESP_COEX_PREFER_WIFI);
#endif
  logLine("HTTPS ready on port 443 (/cast) heap=" +
          String(heap_caps_get_free_size(MALLOC_CAP_INTERNAL) / 1024) + "KB");
}

bool httpsRunning() {
  return httpsServer != nullptr;
}

void httpsStop() {
  if (!httpsServer) return;
  httpd_ssl_stop(httpsServer);
  httpsServer = nullptr;
#if DF_HAS_COEX
  esp_coex_preference_set(ESP_COEX_PREFER_BALANCE);
#endif
  logLine("HTTPS stopped");
}
