#include "antenna.h"
#include <stdlib.h>
#include "web_server.h"
#include "admin_config.h"

#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#include "esp_https_server.h"
#include "esp_http_server.h"
#include "esp_wifi.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "esp_log.h"
#include "mbedtls/base64.h"

static const char *TAG = "NEXUS_WEB";
static httpd_handle_t server = NULL;

extern const unsigned char cert_start[]
    asm("_binary_server_crt_start");

extern const unsigned char cert_end[]
    asm("_binary_server_crt_end");

extern const unsigned char key_start[]
    asm("_binary_server_key_start");

extern const unsigned char key_end[]
    asm("_binary_server_key_end");

static bool socket_ipv4(
    const struct sockaddr_storage *addr,
    uint32_t *ip)
{
    if (addr->ss_family == AF_INET) {
        const struct sockaddr_in *a =
            (const struct sockaddr_in *)addr;
        *ip = ntohl(a->sin_addr.s_addr);
        return true;
    }

    if (addr->ss_family == AF_INET6) {
        const struct sockaddr_in6 *a =
            (const struct sockaddr_in6 *)addr;

        if (IN6_IS_ADDR_V4MAPPED(&a->sin6_addr)) {
            uint32_t mapped;
            memcpy(&mapped, &a->sin6_addr.s6_addr[12], 4);
            *ip = ntohl(mapped);
            return true;
        }
    }

    return false;
}

static bool authorize(httpd_req_t *req)
{
    struct sockaddr_storage local = {0};
    struct sockaddr_storage peer = {0};

    socklen_t local_len = sizeof(local);
    socklen_t peer_len = sizeof(peer);

    uint32_t local_ip = 0;
    uint32_t peer_ip = 0;

    int fd = httpd_req_to_sockfd(req);

    if (getsockname(fd, (struct sockaddr *)&local,
                    &local_len) != 0 ||
        getpeername(fd, (struct sockaddr *)&peer,
                    &peer_len) != 0 ||
        !socket_ipv4(&local, &local_ip) ||
        !socket_ipv4(&peer, &peer_ip) ||
        local_ip != 0xc0a80401U ||
        (peer_ip & 0xffffff00U) != 0xc0a80400U) {

        ESP_LOGW(TAG,
            "AP access denied: local family=%d peer family=%d",
            local.ss_family, peer.ss_family);

        httpd_resp_set_status(req, "403 Forbidden");
        httpd_resp_sendstr(req, "Local AP access only");
        return false;
    }

    char auth[192] = {0};
    char credentials[] = ADMIN_USER ":" ADMIN_PASS;
    unsigned char encoded[160] = {0};
    char expected[192] = {0};
    size_t encoded_len = 0;

    if (mbedtls_base64_encode(
            encoded, sizeof(encoded), &encoded_len,
            (const unsigned char *)credentials,
            strlen(credentials)) != 0) {
        httpd_resp_send_err(req,
            HTTPD_500_INTERNAL_SERVER_ERROR,
            "Authentication unavailable");
        return false;
    }

    snprintf(expected, sizeof(expected),
             "Basic %s", (char *)encoded);

    if (httpd_req_get_hdr_value_str(
            req, "Authorization", auth, sizeof(auth)) == ESP_OK &&
        strlen(auth) == strlen(expected)) {

        unsigned char diff = 0;

        for (size_t i = 0; i < strlen(expected); i++)
            diff |= auth[i] ^ expected[i];

        if (diff == 0)
            return true;
    }

    httpd_resp_set_status(req, "401 Unauthorized");
    httpd_resp_set_hdr(req, "WWW-Authenticate",
                       "Basic realm=\"Snake Nexus\"");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    httpd_resp_sendstr(req, "Administrator login required");
    return false;
}


static int commanded_angle = 90;
static int64_t last_move = 0;

static esp_err_t antenna_handler(httpd_req_t *req)
{
    if (!authorize(req))
        return ESP_OK;

    char control[16] = {0};
    char origin[64] = {0};

    if (httpd_req_get_hdr_value_str(
            req, "X-Nexus-Control",
            control, sizeof(control)) != ESP_OK ||
        strcmp(control, "1") != 0 ||
        httpd_req_get_hdr_value_str(
            req, "Origin",
            origin, sizeof(origin)) != ESP_OK ||
        strcmp(origin, "https://192.168.4.1") != 0) {
        httpd_resp_set_status(req, "403 Forbidden");
        return httpd_resp_sendstr(req, "Invalid control request");
    }

    char body[8] = {0};

    if (req->content_len < 2 ||
        req->content_len > 3) {
        return httpd_resp_send_err(
            req, HTTPD_400_BAD_REQUEST, "Invalid angle");
    }

    int received = 0;

    while (received < req->content_len) {
        int n = httpd_req_recv(
            req, body + received,
            req->content_len - received);

        if (n <= 0)
            return ESP_FAIL;

        received += n;
    }

    for (int i = 0; i < received; i++) {
        if (body[i] < '0' || body[i] > '9')
            return httpd_resp_send_err(
                req, HTTPD_400_BAD_REQUEST, "Invalid angle");
    }

    int target = atoi(body);

    if (target < 30 || target > 150)
        return httpd_resp_send_err(
            req, HTTPD_400_BAD_REQUEST, "Angle outside limits");

    int64_t now = esp_timer_get_time();

    if (last_move && now - last_move < 3000000) {
        httpd_resp_set_status(req, "429 Too Many Requests");
        return httpd_resp_sendstr(req, "Servo settling");
    }

    antenna_move(target);

    commanded_angle = target;
    last_move = now;

    char response[80];

    snprintf(response, sizeof(response),
        "{\"commanded_angle\":%d}", commanded_angle);

    httpd_resp_set_type(req, "application/json");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");

    return httpd_resp_sendstr(req, response);
}

static esp_err_t status_handler(httpd_req_t *req)
{
    if (!authorize(req))
        return ESP_OK;

    wifi_ap_record_t ap = {0};
    wifi_sta_list_t clients = {0};

    bool online =
        esp_wifi_sta_get_ap_info(&ap) == ESP_OK;

    esp_wifi_ap_get_sta_list(&clients);

    char json[384];

    snprintf(json, sizeof(json),
        "{\"online\":%s,"
        "\"rssi\":%d,"
        "\"clients\":%d,"
        "\"heap\":%lu,"
        "\"uptime\":%llu}",
        online ? "true" : "false",
        online ? ap.rssi : 0,
        clients.num,
        (unsigned long)esp_get_free_heap_size(),
        (unsigned long long)(esp_timer_get_time() / 1000000));

    httpd_resp_set_type(req, "application/json");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");

    return httpd_resp_sendstr(req, json);
}


extern const unsigned char index_start[]
    asm("_binary_index_html_start");

extern const unsigned char index_end[]
    asm("_binary_index_html_end");

static esp_err_t root_handler(httpd_req_t *req)
{
    if (!authorize(req))
        return ESP_OK;

    httpd_resp_set_type(req, "text/html; charset=utf-8");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    httpd_resp_set_hdr(req, "X-Content-Type-Options", "nosniff");
    httpd_resp_set_hdr(req, "X-Frame-Options", "DENY");
    httpd_resp_set_hdr(req, "Referrer-Policy", "no-referrer");

    return httpd_resp_send(
        req,
        (const char *)index_start,
        index_end - index_start - 1
    );
}

esp_err_t web_server_start(void)
{
    if (server)
        return ESP_OK;

    httpd_ssl_config_t config = HTTPD_SSL_CONFIG_DEFAULT();

    config.servercert = cert_start;
    config.servercert_len = cert_end - cert_start;
    config.prvtkey_pem = key_start;
    config.prvtkey_len = key_end - key_start;

    config.httpd.max_open_sockets = 2;
    config.httpd.lru_purge_enable = true;
    config.httpd.stack_size = 10240;
    config.httpd.recv_wait_timeout = 5;
    config.httpd.send_wait_timeout = 5;

    esp_err_t err = httpd_ssl_start(&server, &config);

    if (err != ESP_OK) {
        ESP_LOGE(TAG, "HTTPS failed: %s", esp_err_to_name(err));
        return err;
    }

    const httpd_uri_t root = {
        .uri = "/",
        .method = HTTP_GET,
        .handler = root_handler
    };

    const httpd_uri_t status = {
        .uri = "/api/status",
        .method = HTTP_GET,
        .handler = status_handler
    };


    const httpd_uri_t antenna_control = {
        .uri = "/api/antenna",
        .method = HTTP_POST,
        .handler = antenna_handler
    };

    err = httpd_register_uri_handler(server, &root);

    if (err == ESP_OK)
        err = httpd_register_uri_handler(server, &status);
    if (err == ESP_OK)
        err = httpd_register_uri_handler(server, &antenna_control);


    if (err != ESP_OK) {
        httpd_ssl_stop(server);
        server = NULL;
        return err;
    }

    ESP_LOGI(TAG, "HTTPS server ready");
    ESP_LOGI(TAG, "https://192.168.4.1");

    return ESP_OK;
}
