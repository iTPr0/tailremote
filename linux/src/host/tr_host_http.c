#include "tr_host_internal.h"
#include "tr_settings.h"

#include <arpa/inet.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TR_AUTH_MAX_FAILS            5
#define TR_AUTH_WINDOW_MS            60000ULL

static bool is_loopback_ip(const char *ip) {
    return ip && (strcmp(ip, "127.0.0.1") == 0 || strcmp(ip, "::1") == 0);
}

static bool extract_xff_last_ip(const tailhttp_req_t *req, char *out, size_t cap) {
    if (!req || !out || cap == 0) return false;
    const char *xff = tailhttp_header(req, "X-Forwarded-For");
    if (!xff || !xff[0]) return false;
    const char *last = strrchr(xff, ',');
    const char *p = last ? last + 1 : xff;
    while (*p == ' ' || *p == '\t') p++;
    snprintf(out, cap, "%s", p);
    size_t l = strlen(out);
    while (l > 0 && (out[l - 1] == ' ' || out[l - 1] == '\t')) out[--l] = '\0';
    return out[0] != '\0';
}

void tr_host_get_caller_ip(const tr_host_t *host, const tailhttp_req_t *req, bool is_direct_req,
                           char *out, size_t cap) {
    if (!is_direct_req && !host->cfg.direct_mode) {
        if (extract_xff_last_ip(req, out, cap)) {
            return;
        }
    }
    snprintf(out, cap, "%s", req->peer_ip);
}

bool tr_host_is_local_request(const tr_host_t *host, const tailhttp_req_t *req, bool is_direct_req) {
    if (!host || !req || is_direct_req || host->cfg.direct_mode) return false;
    if (!is_loopback_ip(req->peer_ip)) return false;
    if (tailhttp_header(req, "X-Forwarded-For") != NULL) return false;
    const char *host_hdr = tailhttp_header(req, "Host");
    if (!host_hdr || !host_hdr[0]) return false;
    uint16_t bound_port = host->http ? tailhttp_port(host->http) : host->cfg.port;
    char expected_host[64];
    snprintf(expected_host, sizeof(expected_host), "127.0.0.1:%u", (unsigned)bound_port);
    return strcmp(host_hdr, expected_host) == 0;
}

static bool is_tailnet_ip(const char *ip) {
    if (!ip || !ip[0]) return false;
    struct in_addr v4;
    if (inet_pton(AF_INET, ip, &v4) == 1) {
        uint32_t addr = ntohl(v4.s_addr);
        return (addr & 0xFFC00000u) == 0x64400000u;
    }
    struct in6_addr v6;
    if (inet_pton(AF_INET6, ip, &v6) == 1) {
        return v6.s6_addr[0] == 0xfd && v6.s6_addr[1] == 0x7a &&
               v6.s6_addr[2] == 0x11 && v6.s6_addr[3] == 0x5c &&
               v6.s6_addr[4] == 0xa1 && v6.s6_addr[5] == 0xe0;
    }
    return false;
}

static void prune_global_auth_fails_locked(tr_host_t *host, uint64_t now) {
    int keep = 0;
    for (int i = 0; i < host->global_auth_fail_count; ++i) {
        if (now - host->global_auth_fails[i] < TR_AUTH_WINDOW_MS) {
            host->global_auth_fails[keep++] = host->global_auth_fails[i];
        }
    }
    host->global_auth_fail_count = keep;
}

static int auth_rate_limit_retry_after(tr_host_t *host, const char *ip) {
    uint64_t now = tr_host_now_ms();
    int retry_after = 0;
    pthread_mutex_lock(&host->mu);
    prune_global_auth_fails_locked(host, now);
    if (host->global_auth_fail_count >= TR_AUTH_MAX_FAILS) {
        uint64_t elapsed = now - host->global_auth_fails[0];
        uint64_t rem = (elapsed < TR_AUTH_WINDOW_MS) ? (TR_AUTH_WINDOW_MS - elapsed) : 1000ULL;
        retry_after = (int)((rem + 999ULL) / 1000ULL);
    }
    for (int i = 0; i < TR_MAX_AUTH_TRACK; ++i) {
        if (host->auth_fails[i].ip[0] && strcmp(host->auth_fails[i].ip, ip) == 0) {
            if (now - host->auth_fails[i].window_start_ms >= TR_AUTH_WINDOW_MS) {
                host->auth_fails[i].fails = 0;
            } else if (host->auth_fails[i].fails >= TR_AUTH_MAX_FAILS) {
                uint64_t elapsed = now - host->auth_fails[i].window_start_ms;
                uint64_t rem = (elapsed < TR_AUTH_WINDOW_MS) ? (TR_AUTH_WINDOW_MS - elapsed) : 1000ULL;
                int peer_retry = (int)((rem + 999ULL) / 1000ULL);
                if (peer_retry > retry_after) retry_after = peer_retry;
            }
            break;
        }
    }
    pthread_mutex_unlock(&host->mu);
    if (retry_after > 60) retry_after = 60;
    return retry_after;
}

#define TR_CLEAR_AUTH_COOKIE_HDR "Set-Cookie: tr_auth=; HttpOnly; SameSite=Lax; Path=/; Max-Age=0\r\n"

static void auth_send_rate_limited(tailhttp_conn_t *conn, int retry_after, bool clear_cookie) {
    if (retry_after < 1) retry_after = 1;
    char extra[160];
    snprintf(extra, sizeof(extra), "Retry-After: %d\r\n%s",
             retry_after, clear_cookie ? TR_CLEAR_AUTH_COOKIE_HDR : "");
    static const char body[] =
        "{\"error\":\"Too many failed attempts. Try again in a minute.\",\"authRequired\":true}";
    tailhttp_send_json(conn, 429, body, sizeof(body) - 1, extra);
}

static void auth_record_failure(tr_host_t *host, const char *ip) {
    uint64_t now = tr_host_now_ms();
    pthread_mutex_lock(&host->mu);
    prune_global_auth_fails_locked(host, now);
    if (host->global_auth_fail_count < (int)(sizeof(host->global_auth_fails) / sizeof(host->global_auth_fails[0]))) {
        host->global_auth_fails[host->global_auth_fail_count++] = now;
    }
    int slot = -1;
    for (int i = 0; i < TR_MAX_AUTH_TRACK; ++i) {
        if (host->auth_fails[i].ip[0] && strcmp(host->auth_fails[i].ip, ip) == 0) {
            slot = i;
            break;
        }
        if (!host->auth_fails[i].ip[0] && slot < 0) slot = i;
    }
    if (slot < 0) slot = 0;
    auth_fail_entry_t *e = &host->auth_fails[slot];
    if (strcmp(e->ip, ip) != 0 || now - e->window_start_ms >= TR_AUTH_WINDOW_MS) {
        snprintf(e->ip, sizeof(e->ip), "%s", ip);
        e->fails = 1;
        e->window_start_ms = now;
    } else {
        e->fails++;
    }
    pthread_mutex_unlock(&host->mu);
}

static void auth_clear_failures(tr_host_t *host, const char *ip) {
    pthread_mutex_lock(&host->mu);
    host->global_auth_fail_count = 0;
    for (int i = 0; i < TR_MAX_AUTH_TRACK; ++i) {
        if (host->auth_fails[i].ip[0] && strcmp(host->auth_fails[i].ip, ip) == 0) {
            host->auth_fails[i].ip[0] = '\0';
            host->auth_fails[i].fails = 0;
            break;
        }
    }
    pthread_mutex_unlock(&host->mu);
}

static void auth_clear_all_failures_locked(tr_host_t *host) {
    memset(host->auth_fails, 0, sizeof(host->auth_fails));
    host->global_auth_fail_count = 0;
}

static void access_auth_snapshot(tr_host_t *host, char *pwd, size_t pwd_cap,
                                 char *tok, size_t tok_cap) {
    pthread_mutex_lock(&host->mu);
    snprintf(pwd, pwd_cap, "%s", host->access_password);
    snprintf(tok, tok_cap, "%s", host->access_token);
    pthread_mutex_unlock(&host->mu);
}

static bool is_access_cookie_valid(tr_host_t *host, const tailhttp_req_t *req) {
    char cookie[128] = {0};
    if (!tailhttp_cookie(req, "tr_access", cookie, sizeof(cookie))) return false;
    char pwd[TR_ACCESS_PASSWORD_MAX + 1];
    char tok[65];
    access_auth_snapshot(host, pwd, sizeof(pwd), tok, sizeof(tok));
    return pwd[0] && tok[0] && tailhttp_const_time_eq(cookie, tok);
}

/* ---- Access approval: gate remote viewers until the host approves ---- */

enum {
    ACC_GATE_OK = 0,
    ACC_GATE_PENDING = 1,
    ACC_GATE_PENDING_NEW = 2,
    ACC_GATE_DENIED = 3,
    ACC_GATE_FULL = 4
};

static bool access_peer_approved_locked(const tr_host_t *host, const char *ip) {
    for (int i = 0; i < host->access_peer_count; ++i) {
        if (strcmp(host->access_peers[i], ip) == 0) return true;
    }
    return false;
}

static void access_prune_locked(tr_host_t *host, uint64_t now) {
    for (int i = 0; i < TR_MAX_ACCESS_PENDING; ++i) {
        if (host->access_pending_id[i][0] &&
            now - host->access_pending_since[i] > 120000ULL) {
            host->access_pending_id[i][0] = '\0';
            host->access_pending_ip[i][0] = '\0';
            host->access_pending_since[i] = 0;
        }
    }
    for (int i = 0; i < TR_MAX_ACCESS_DENIED; ++i) {
        if (host->access_denied_ip[i][0] && now >= host->access_denied_until[i]) {
            host->access_denied_ip[i][0] = '\0';
            host->access_denied_until[i] = 0;
        }
        if (host->access_pass_ip[i][0] && now >= host->access_pass_until[i]) {
            host->access_pass_ip[i][0] = '\0';
            host->access_pass_until[i] = 0;
        }
        if (host->access_authpass_ip[i][0] && now >= host->access_authpass_until[i]) {
            host->access_authpass_ip[i][0] = '\0';
            host->access_authpass_until[i] = 0;
        }
    }
}

static bool access_authpass_valid_locked(tr_host_t *host, const char *ip, uint64_t now) {
    for (int i = 0; i < TR_MAX_ACCESS_DENIED; ++i) {
        if (host->access_authpass_ip[i][0] && strcmp(host->access_authpass_ip[i], ip) == 0) {
            return now < host->access_authpass_until[i];
        }
    }
    return false;
}

static void access_authpass_set(tr_host_t *host, const char *ip) {
    if (!ip || !ip[0]) return;
    const uint64_t now = tr_host_now_ms();
    pthread_mutex_lock(&host->mu);
    access_prune_locked(host, now);
    int slot = -1;
    for (int i = 0; i < TR_MAX_ACCESS_DENIED; ++i) {
        if (host->access_authpass_ip[i][0] &&
            strcmp(host->access_authpass_ip[i], ip) == 0) {
            slot = i;
            break;
        }
        if (slot < 0 && (!host->access_authpass_ip[i][0] ||
                         now >= host->access_authpass_until[i])) {
            slot = i;
        }
    }
    if (slot < 0) slot = 0;
    snprintf(host->access_authpass_ip[slot], TR_ACCESS_IP_MAX, "%s", ip);
    host->access_authpass_until[slot] = now + 1000ULL;
    pthread_mutex_unlock(&host->mu);
}

/* Returns the gate outcome and copies the pending request id into id_out. */
static int access_approval_check(tr_host_t *host, const char *ip,
                                 char *id_out, size_t id_cap) {
    if (!ip || !ip[0]) return ACC_GATE_OK;
    if (id_out && id_cap) id_out[0] = '\0';
    pthread_mutex_lock(&host->mu);
    if (!host->access_approval) {
        pthread_mutex_unlock(&host->mu);
        return ACC_GATE_OK;
    }
    const uint64_t now = tr_host_now_ms();
    access_prune_locked(host, now);
    for (int i = 0; i < TR_MAX_ACCESS_DENIED; ++i) {
        if (host->access_pass_ip[i][0] && strcmp(host->access_pass_ip[i], ip) == 0 &&
            now < host->access_pass_until[i]) {
            pthread_mutex_unlock(&host->mu);
            return ACC_GATE_OK;
        }
    }
    for (int i = 0; i < TR_MAX_ACCESS_PENDING; ++i) {
        if (host->access_pending_id[i][0] && strcmp(host->access_pending_ip[i], ip) == 0) {
            if (id_out && id_cap) {
                snprintf(id_out, id_cap, "%s", host->access_pending_id[i]);
            }
            pthread_mutex_unlock(&host->mu);
            return ACC_GATE_PENDING;
        }
    }
    for (int i = 0; i < TR_MAX_ACCESS_DENIED; ++i) {
        if (host->access_denied_ip[i][0] && strcmp(host->access_denied_ip[i], ip) == 0 &&
            now < host->access_denied_until[i]) {
            pthread_mutex_unlock(&host->mu);
            return ACC_GATE_DENIED;
        }
    }
    int slot = -1;
    for (int i = 0; i < TR_MAX_ACCESS_PENDING; ++i) {
        if (!host->access_pending_id[i][0]) { slot = i; break; }
    }
    if (slot < 0) {
        pthread_mutex_unlock(&host->mu);
        return ACC_GATE_FULL;
    }
    char id[TR_ACCESS_ID_MAX];
    tr_host_generate_random_hex(id, 16);
    snprintf(host->access_pending_id[slot], sizeof(host->access_pending_id[slot]), "%s", id);
    snprintf(host->access_pending_ip[slot], sizeof(host->access_pending_ip[slot]), "%s", ip);
    host->access_pending_since[slot] = now;
    if (id_out && id_cap) snprintf(id_out, id_cap, "%s", id);
    pthread_mutex_unlock(&host->mu);
    return ACC_GATE_PENDING_NEW;
}

static void access_send_pending(tr_host_t *host, tailhttp_conn_t *conn,
                                const char *ip, const char *id, bool notify) {
    (void)host;
    tr_jb_t jb;
    tr_jb_init(&jb, 128);
    tr_jb_obj_begin(&jb);
    tr_jb_kv_bool(&jb, "approvalPending", true);
    tr_jb_kv_str(&jb, "requestId", id);
    tr_jb_obj_end(&jb);
    size_t jlen = 0;
    char *json = tr_jb_take(&jb, &jlen);
    tailhttp_send_json(conn, 202, json ? json : "{}", json ? jlen : 2, NULL);
    free(json);
    if (notify && ip && ip[0]) {
        char title[64];
        char note[192];
        snprintf(title, sizeof(title), "Access Request");
        snprintf(note, sizeof(note),
                 "%s is requesting access to this PC. Approve this device?", ip);
        tr_omarchy_notify(title, note);
    }
}

static void handle_access_decision(tr_host_t *host, tailhttp_conn_t *conn,
                                   const tailhttp_req_t *req, bool approve) {
    tr_jv_t *body = tr_json_parse(req->body ? req->body : "", req->body_len);
    const char *id = tr_jv_str(tr_jv_get(body, "id"), "");
    char found_ip[TR_ACCESS_IP_MAX] = {0};
    bool found = false;
    if (id[0]) {
        pthread_mutex_lock(&host->mu);
        for (int i = 0; i < TR_MAX_ACCESS_PENDING; ++i) {
            if (host->access_pending_id[i][0] && strcmp(host->access_pending_id[i], id) == 0) {
                snprintf(found_ip, sizeof(found_ip), "%s", host->access_pending_ip[i]);
                host->access_pending_id[i][0] = '\0';
                host->access_pending_ip[i][0] = '\0';
                host->access_pending_since[i] = 0;
                found = true;
                break;
            }
        }
        if (found) {
            const uint64_t now = tr_host_now_ms();
            if (approve) {
                if (!access_peer_approved_locked(host, found_ip) &&
                    host->access_peer_count < TR_ACCESS_MAX_PEERS) {
                    snprintf(host->access_peers[host->access_peer_count],
                             TR_ACCESS_PEER_MAX, "%s", found_ip);
                    host->access_peer_count++;
                }
                int pslot = -1;
                for (int i = 0; i < TR_MAX_ACCESS_DENIED; ++i) {
                    if (!host->access_pass_ip[i][0] || now >= host->access_pass_until[i]) {
                        pslot = i;
                        break;
                    }
                }
                if (pslot < 0) pslot = 0;
                snprintf(host->access_pass_ip[pslot], TR_ACCESS_IP_MAX, "%s", found_ip);
                host->access_pass_until[pslot] = now + 20000ULL;
                int aslot = -1;
                for (int i = 0; i < TR_MAX_ACCESS_DENIED; ++i) {
                    if (host->access_authpass_ip[i][0] &&
                        strcmp(host->access_authpass_ip[i], found_ip) == 0) {
                        aslot = i;
                        break;
                    }
                    if (aslot < 0 && (!host->access_authpass_ip[i][0] ||
                                      now >= host->access_authpass_until[i])) {
                        aslot = i;
                    }
                }
                if (aslot < 0) aslot = 0;
                snprintf(host->access_authpass_ip[aslot], TR_ACCESS_IP_MAX, "%s", found_ip);
                host->access_authpass_until[aslot] = now + 20000ULL;
                for (int i = 0; i < TR_MAX_ACCESS_DENIED; ++i) {
                    if (host->access_denied_ip[i][0] &&
                        strcmp(host->access_denied_ip[i], found_ip) == 0) {
                        host->access_denied_ip[i][0] = '\0';
                        host->access_denied_until[i] = 0;
                    }
                    if (host->access_pass_ip[i][0] &&
                        strcmp(host->access_pass_ip[i], found_ip) == 0 && i != pslot) {
                        host->access_pass_ip[i][0] = '\0';
                        host->access_pass_until[i] = 0;
                    }
                }
            } else {
                int slot = -1;
                for (int i = 0; i < TR_MAX_ACCESS_DENIED; ++i) {
                    if (!host->access_denied_ip[i][0] || now >= host->access_denied_until[i]) {
                        slot = i;
                        break;
                    }
                }
                if (slot >= 0) {
                    snprintf(host->access_denied_ip[slot], TR_ACCESS_IP_MAX, "%s", found_ip);
                    host->access_denied_until[slot] = now + 120000ULL;
                }
                for (int i = 0; i < TR_MAX_ACCESS_DENIED; ++i) {
                    if (host->access_pass_ip[i][0] &&
                        strcmp(host->access_pass_ip[i], found_ip) == 0) {
                        host->access_pass_ip[i][0] = '\0';
                        host->access_pass_until[i] = 0;
                    }
                }
            }
        }
        pthread_mutex_unlock(&host->mu);
    }
    tr_json_free(body);
    if (!found) {
        tailhttp_send_error(conn, 404, "Access request not found or already handled.", NULL, false);
        return;
    }
    if (approve) {
        (void)tr_settings_add_approved_peer(found_ip);
    }
    tailhttp_send_json(conn, 200, "{\"ok\":true}", 11, NULL);
}

static void handle_access_approval_toggle(tr_host_t *host, tailhttp_conn_t *conn,
                                          const tailhttp_req_t *req) {
    tr_jv_t *body = tr_json_parse(req->body ? req->body : "", req->body_len);
    const tr_jv_t *en = tr_jv_get(body, "enabled");
    if (!tr_jv_is_bool(en)) {
        tr_json_free(body);
        tailhttp_send_error(conn, 400, "Invalid JSON body.", NULL, false);
        return;
    }
    bool enabled = tr_jv_bool(en, false);
    tr_json_free(body);

    tr_access_settings_t acc;
    tr_settings_load_access(&acc);
    acc.approval = enabled;
    if (!tr_settings_save_access(&acc)) {
        tailhttp_send_error(conn, 500, "Could not save access approval setting.", NULL, false);
        return;
    }
    pthread_mutex_lock(&host->mu);
    host->access_approval = enabled;
    pthread_mutex_unlock(&host->mu);

    tr_jb_t jb;
    tr_jb_init(&jb, 64);
    tr_jb_obj_begin(&jb);
    tr_jb_kv_bool(&jb, "ok", true);
    tr_jb_kv_bool(&jb, "accessApproval", enabled);
    tr_jb_obj_end(&jb);
    size_t jlen = 0;
    char *json = tr_jb_take(&jb, &jlen);
    tailhttp_send_json(conn, 200, json ? json : "{}", json ? jlen : 2, NULL);
    free(json);
}

static bool host_is_streaming(const tailhttp_req_t *req, void *userdata) {
    (void)userdata;
    return strcmp(req->method, "POST") == 0 && strcmp(req->path, "/api/files/upload") == 0;
}

static void host_on_direct_request(tailhttp_conn_t *conn, const tailhttp_req_t *req, void *userdata);

tailhttp_server_t *tr_host_start_direct_listener(tr_host_t *host, uint16_t port) {
    tailhttp_config_t dcfg;
    memset(&dcfg, 0, sizeof(dcfg));
    dcfg.bind_addr = "0.0.0.0";
    dcfg.port = port;
    dcfg.on_request = host_on_direct_request;
    dcfg.is_streaming = host_is_streaming;
    dcfg.userdata = host;
    tailhttp_server_t *srv = tailhttp_create(&dcfg);
    if (srv && tailhttp_start(srv) == 0) {
        return srv;
    }
    if (srv) tailhttp_destroy(srv);
    return NULL;
}

static void handle_direct_control(tr_host_t *host, tailhttp_conn_t *conn, const tailhttp_req_t *req) {
    tr_jv_t *body = tr_json_parse(req->body ? req->body : "", req->body_len);
    const tr_jv_t *en_val = tr_jv_get(body, "enabled");
    const tr_jv_t *port_val = tr_jv_get(body, "port");
    bool want_rotate = tr_jv_bool(tr_jv_get(body, "rotate"), false) ||
                       tr_jv_bool(tr_jv_get(body, "rotateToken"), false);
    bool has_enabled = (en_val != NULL);
    bool want_enabled = has_enabled ? tr_jv_bool(en_val, false) : false;
    bool has_port = (port_val != NULL);
    uint16_t main_port = host->http ? tailhttp_port(host->http) : host->cfg.port;
    uint16_t parsed_port = 0;
    bool port_ok = !has_port || tr_settings_parse_direct_port_jv(port_val, main_port, &parsed_port);
    tr_json_free(body);

    if (!port_ok) {
        tailhttp_send_error(conn, 400,
                            "Port must be between 1024 and 65535 (excluding 7443 and 17581).",
                            NULL, false);
        return;
    }

    pthread_mutex_lock(&host->direct_ctrl_mu);

    pthread_mutex_lock(&host->mu);
    bool direct_mode = host->cfg.direct_mode;
    bool was_enabled = (host->direct_http != NULL);
    uint16_t prev_port = host->direct_port ? host->direct_port : TR_DIRECT_DEFAULT_PORT;
    char cand_tok[65];
    snprintf(cand_tok, sizeof(cand_tok), "%s", host->direct_token);
    pthread_mutex_unlock(&host->mu);

    if (want_rotate) {
        if (tr_host_generate_direct_token(cand_tok, sizeof(cand_tok)) != 0) {
            pthread_mutex_unlock(&host->direct_ctrl_mu);
            tailhttp_send_error(conn, 500, "Failed to generate Direct Network token.", NULL, false);
            return;
        }
    }

    uint16_t target_port = has_port ? parsed_port : prev_port;
    bool port_changed = has_port && (target_port != prev_port);
    bool next_enabled = direct_mode ? true : (has_enabled ? want_enabled : was_enabled);
    bool need_start = !direct_mode && next_enabled && (!was_enabled || port_changed);

    tailhttp_server_t *new_srv = NULL;
    if (need_start) {
        new_srv = tr_host_start_direct_listener(host, target_port);
        if (!new_srv) {
            pthread_mutex_lock(&host->mu);
            snprintf(host->direct_error, sizeof(host->direct_error),
                     "Failed to bind Direct Network port %u.", (unsigned)target_port);
            pthread_mutex_unlock(&host->mu);
            pthread_mutex_unlock(&host->direct_ctrl_mu);
            char emsg[128];
            snprintf(emsg, sizeof(emsg), "Failed to bind Direct Network port %u.", (unsigned)target_port);
            tailhttp_send_error(conn, 500, emsg, NULL, false);
            return;
        }
        target_port = tailhttp_port(new_srv);
    }

    if (!direct_mode) {
        tr_direct_settings_t ds;
        memset(&ds, 0, sizeof(ds));
        ds.enabled = next_enabled;
        ds.port = target_port;
        snprintf(ds.token, sizeof(ds.token), "%s", cand_tok);
        if (!tr_settings_save_direct(&ds)) {
            if (new_srv) {
                tailhttp_stop(new_srv);
                tailhttp_destroy(new_srv);
            }
            pthread_mutex_unlock(&host->direct_ctrl_mu);
            tailhttp_send_error(conn, 500, "Failed to persist Direct Network settings.", NULL, false);
            return;
        }
    }

    tailhttp_server_t *to_stop = NULL;
    tr_session_t *to_close[TR_MAX_SESSIONS];
    int close_count = 0;
    bool need_wake = false;

    pthread_mutex_lock(&host->mu);
    snprintf(host->direct_token, sizeof(host->direct_token), "%s", cand_tok);
    if (!direct_mode) {
        if (new_srv) {
            to_stop = host->direct_http;
            host->direct_http = new_srv;
        } else if (!next_enabled && host->direct_http) {
            to_stop = host->direct_http;
            host->direct_http = NULL;
        }
        host->direct_port = target_port;
        host->direct_want_enabled = next_enabled;
        host->direct_error[0] = '\0';
    }
    if (want_rotate || port_changed || (has_enabled && !want_enabled)) {
        auth_clear_all_failures_locked(host);
        host->direct_auth_gen++;
        for (int i = 0; i < TR_MAX_SESSIONS; ++i) {
            tr_session_t *s = host->sessions[i];
            if (s && s->direct) {
                tr_host_detach_session_locked(host, s);
                to_close[close_count++] = s;
            }
        }
        if (close_count > 0) {
            tr_host_refresh_idle_inhibit_locked(host);
            need_wake = tr_host_update_idle_state_locked(host);
        }
    }
    bool enabled = direct_mode || (host->direct_http != NULL);
    uint16_t port = direct_mode
                        ? (host->http ? tailhttp_port(host->http) : host->cfg.port)
                        : (host->direct_port ? host->direct_port : TR_DIRECT_DEFAULT_PORT);
    pthread_mutex_unlock(&host->mu);

    pthread_mutex_unlock(&host->direct_ctrl_mu);

    for (int i = 0; i < close_count; ++i) {
        tr_host_teardown_session_resources(to_close[i]);
    }
    if (need_wake) tr_host_wake_reaper(host);
    if (to_stop) {
        tailhttp_stop(to_stop);
        tailhttp_destroy(to_stop);
    }

    tr_jb_t jb;
    tr_jb_init(&jb, 192);
    tr_jb_obj_begin(&jb);
    tr_jb_kv_bool(&jb, "enabled", enabled);
    tr_jb_kv_uint(&jb, "port", port);
    tr_jb_kv_str(&jb, "token", cand_tok);
    tr_jb_obj_end(&jb);
    size_t jlen = 0;
    char *json = tr_jb_take(&jb, &jlen);
    tailhttp_send_json(conn, 200, json, jlen, NULL);
    free(json);
}

static void handle_access_control(tr_host_t *host, tailhttp_conn_t *conn, const tailhttp_req_t *req) {
    tr_jv_t *body = tr_json_parse(req->body ? req->body : "", req->body_len);
    const char *raw = tr_jv_str(tr_jv_get(body, "password"), "");

    const char *s = raw;
    while (*s == ' ' || *s == '\t' || *s == '\r' || *s == '\n') s++;
    size_t len = strlen(s);
    while (len > 0 && (s[len - 1] == ' ' || s[len - 1] == '\t' ||
                       s[len - 1] == '\r' || s[len - 1] == '\n')) {
        len--;
    }

    if (len > TR_ACCESS_PASSWORD_MAX) {
        tr_json_free(body);
        tailhttp_send_error(conn, 400, "Password is too long.", NULL, false);
        return;
    }
    if (len > 0 && len < 4) {
        tr_json_free(body);
        tailhttp_send_error(conn, 400, "Password must be at least 4 characters.", NULL, false);
        return;
    }

    tr_access_settings_t next;
    tr_settings_load_access(&next);
    next.password[0] = '\0';
    next.token[0] = '\0';
    if (len > 0) {
        snprintf(next.password, sizeof(next.password), "%.*s", (int)len, s);
        tr_host_generate_random_hex(next.token, 16);
    }
    tr_json_free(body);

    if (!tr_settings_save_access(&next)) {
        tailhttp_send_error(conn, 500, "Failed to persist access password.", NULL, false);
        return;
    }

    tr_session_t *to_close[TR_MAX_SESSIONS];
    int close_count = 0;
    bool need_wake = false;

    pthread_mutex_lock(&host->mu);
    snprintf(host->access_password, sizeof(host->access_password), "%s", next.password);
    snprintf(host->access_token, sizeof(host->access_token), "%s", next.token);
    if (next.password[0]) {
        for (int i = 0; i < TR_MAX_SESSIONS; ++i) {
            tr_session_t *sess = host->sessions[i];
            if (sess && !sess->direct) {
                tr_host_detach_session_locked(host, sess);
                to_close[close_count++] = sess;
            }
        }
        if (close_count > 0) {
            tr_host_refresh_idle_inhibit_locked(host);
            need_wake = tr_host_update_idle_state_locked(host);
        }
    }
    pthread_mutex_unlock(&host->mu);

    for (int i = 0; i < close_count; ++i) {
        tr_host_teardown_session_resources(to_close[i]);
    }
    if (need_wake) tr_host_wake_reaper(host);

    tr_jb_t jb;
    tr_jb_init(&jb, 96);
    tr_jb_obj_begin(&jb);
    tr_jb_kv_bool(&jb, "ok", true);
    tr_jb_kv_bool(&jb, "accessPasswordSet", next.password[0] != '\0');
    tr_jb_obj_end(&jb);
    size_t jlen = 0;
    char *json = tr_jb_take(&jb, &jlen);
    tailhttp_send_json(conn, 200, json, jlen, NULL);
    free(json);
}

static void host_handle_request(tr_host_t *host, tailhttp_conn_t *conn,
                                const tailhttp_req_t *req, bool is_direct_req) {
    /* Reject public Tailscale Funnel requests */
    if (tailhttp_header(req, "Tailscale-Funnel-Request") != NULL) {
        tailhttp_send_error(conn, 403, "Private connection required.", NULL, false);
        return;
    }

    const char *host_hdr = tailhttp_header(req, "Host");
    if (!host_hdr || !host_hdr[0]) {
        tailhttp_send_error(conn, 403, "Host header required.", NULL, false);
        return;
    }

    bool local = tr_host_is_local_request(host, req, is_direct_req);
    char expected_origin[320];
    expected_origin[0] = '\0';

    if (is_direct_req) {
        snprintf(expected_origin, sizeof(expected_origin), "http://%s", host_hdr);
    } else if (local) {
        uint16_t bound_port = host->http ? tailhttp_port(host->http) : host->cfg.port;
        snprintf(expected_origin, sizeof(expected_origin), "http://127.0.0.1:%u",
                 (unsigned)bound_port);
    } else {
        char caller_ip[64] = {0};
        if (!is_loopback_ip(req->peer_ip) || !extract_xff_last_ip(req, caller_ip, sizeof(caller_ip))) {
            tailhttp_send_error(conn, 403, "Private connection required.", NULL, false);
            return;
        }
        bool allowed = false;
        pthread_mutex_lock(&host->mu);
        if (strncmp(host->ts.url, "https://", 8) == 0 && host->ts.url[8] != '\0') {
            const char *ts_authority = host->ts.url + 8;
            if (strcmp(host_hdr, ts_authority) == 0 && is_tailnet_ip(caller_ip)) {
                snprintf(expected_origin, sizeof(expected_origin), "%s", host->ts.url);
                allowed = true;
            }
        }
        pthread_mutex_unlock(&host->mu);
        if (!allowed) {
            tailhttp_send_error(conn, 403, "Unknown host.", NULL, false);
            return;
        }
    }

    /* Enforce Origin match on state-changing API requests */
    if (strcmp(req->method, "POST") == 0 || strcmp(req->method, "DELETE") == 0 ||
        strcmp(req->method, "PUT") == 0 || strcmp(req->method, "PATCH") == 0) {
        const char *origin = tailhttp_header(req, "Origin");
        if (!tailhttp_origin_matches(origin, expected_origin)) {
            tailhttp_send_error(conn, 403, "Open this action from TailRemote.", NULL, false);
            return;
        }
    }

    /* Optional access password for remote (Tailscale Serve) viewers */
    bool access_authed = true;
    if (!is_direct_req && !local) {
        char acc_pwd[TR_ACCESS_PASSWORD_MAX + 1];
        char acc_tok[65];
        access_auth_snapshot(host, acc_pwd, sizeof(acc_pwd), acc_tok, sizeof(acc_tok));
        if (acc_pwd[0]) {
            if (strcmp(req->method, "POST") == 0 && strcmp(req->path, "/api/auth") == 0) {
                int retry_after = auth_rate_limit_retry_after(host, req->peer_ip);
                if (retry_after > 0) {
                    auth_send_rate_limited(conn, retry_after, false);
                    return;
                }
                tr_jv_t *body = tr_json_parse(req->body ? req->body : "", req->body_len);
                const char *tok = tr_jv_str(tr_jv_get(body, "token"), "");
                bool valid = tailhttp_const_time_eq(tok, acc_pwd);
                tr_json_free(body);
                if (!valid) {
                    auth_record_failure(host, req->peer_ip);
                    tailhttp_send_error(conn, 401, "Invalid access password.", NULL, true);
                    return;
                }
                auth_clear_failures(host, req->peer_ip);
                char caller_ip[TR_ACCESS_IP_MAX] = {0};
                (void)extract_xff_last_ip(req, caller_ip, sizeof(caller_ip));
                if (!caller_ip[0]) snprintf(caller_ip, sizeof(caller_ip), "%s", req->peer_ip);
                access_authpass_set(host, caller_ip);
                char cookie_hdr[256];
                snprintf(cookie_hdr, sizeof(cookie_hdr),
                         "Set-Cookie: tr_access=%s; HttpOnly; SameSite=Strict; Path=/; Secure; Max-Age=2592000\r\n",
                         acc_tok);
                tailhttp_send_json(conn, 200, "{}", 2, cookie_hdr);
                return;
            }
            access_authed = is_access_cookie_valid(host, req);
            if (strncmp(req->path, "/api/", 5) == 0 && !access_authed) {
                tailhttp_send_error(conn, 401, "Authentication required.", NULL, true);
                return;
            }
        }
    }

    /* Direct Network authentication */
    uint64_t direct_auth_gen = 0;
    bool direct_cookie_auth = false;
    bool clear_stale_cookie = false;
    if (is_direct_req) {
        if (strcmp(req->method, "GET") == 0 &&
            (strncmp(req->path, "/T/", 3) == 0 || strncmp(req->path, "/t/", 3) == 0)) {
            const char *ptok = req->path + 3;
            if (ptok[0] && strchr(ptok, '/') == NULL) {
                int retry_after = auth_rate_limit_retry_after(host, req->peer_ip);
                if (retry_after > 0) {
                    auth_send_rate_limited(conn, retry_after, false);
                    return;
                }
                char cur_tok[65] = {0};
                pthread_mutex_lock(&host->mu);
                snprintf(cur_tok, sizeof(cur_tok), "%s", host->direct_token);
                pthread_mutex_unlock(&host->mu);
                if (tr_host_direct_token_matches(ptok, cur_tok)) {
                    auth_clear_failures(host, req->peer_ip);
                    char hdr[320];
                    snprintf(hdr, sizeof(hdr),
                             "Location: /\r\n"
                             "Cache-Control: no-store\r\n"
                             "Referrer-Policy: no-referrer\r\n"
                             "X-Frame-Options: DENY\r\n"
                             "Set-Cookie: tr_auth=%s; HttpOnly; SameSite=Lax; Path=/\r\n",
                             cur_tok);
                    tailhttp_send_bytes(conn, 302, "text/plain", "", 0, hdr);
                    return;
                }
                auth_record_failure(host, req->peer_ip);
                tailhttp_send_bytes(conn, 302, "text/plain", "", 0,
                                    "Location: /\r\nCache-Control: no-store\r\nX-Frame-Options: DENY\r\n");
                return;
            }
        }

        char qtok[128] = {0};
        if (strcmp(req->method, "GET") == 0 && strncmp(req->path, "/api/", 5) != 0 &&
            tailhttp_query_param(req, "token", qtok, sizeof(qtok)) && qtok[0]) {
            int retry_after = auth_rate_limit_retry_after(host, req->peer_ip);
            if (retry_after > 0) {
                auth_send_rate_limited(conn, retry_after, false);
                return;
            }
            char cur_tok[65] = {0};
            pthread_mutex_lock(&host->mu);
            snprintf(cur_tok, sizeof(cur_tok), "%s", host->direct_token);
            pthread_mutex_unlock(&host->mu);
            if (tr_host_direct_token_matches(qtok, cur_tok)) {
                auth_clear_failures(host, req->peer_ip);
                char cookie_hdr[256];
                snprintf(cookie_hdr, sizeof(cookie_hdr),
                         "Cache-Control: no-store\r\n"
                         "Referrer-Policy: no-referrer\r\n"
                         "Set-Cookie: tr_auth=%s; HttpOnly; SameSite=Strict; Path=/\r\n",
                         cur_tok);
                tr_host_handle_index_html(host, conn, req, is_direct_req, true, cookie_hdr);
                return;
            }
            auth_record_failure(host, req->peer_ip);
        }

        if (strcmp(req->method, "POST") == 0 && strcmp(req->path, "/api/auth") == 0) {
            int retry_after = auth_rate_limit_retry_after(host, req->peer_ip);
            if (retry_after > 0) {
                auth_send_rate_limited(conn, retry_after, false);
                return;
            }
            tr_jv_t *body = tr_json_parse(req->body ? req->body : "", req->body_len);
            const char *tok = tr_jv_str(tr_jv_get(body, "token"), "");
            char cur_tok[65] = {0};
            pthread_mutex_lock(&host->mu);
            snprintf(cur_tok, sizeof(cur_tok), "%s", host->direct_token);
            pthread_mutex_unlock(&host->mu);
            bool valid = tr_host_direct_token_matches(tok, cur_tok);
            tr_json_free(body);
            if (!valid) {
                auth_record_failure(host, req->peer_ip);
                tailhttp_send_error(conn, 401, "Invalid access token.", NULL, true);
                return;
            }
            auth_clear_failures(host, req->peer_ip);
            char cookie_hdr[256];
            snprintf(cookie_hdr, sizeof(cookie_hdr),
                     "Set-Cookie: tr_auth=%s; HttpOnly; SameSite=Strict; Path=/\r\n",
                     cur_tok);
            tailhttp_send_json(conn, 200, "{}", 2, cookie_hdr);
            return;
        }

        char cookie_val[128] = {0};
        if (tailhttp_cookie(req, "tr_auth", cookie_val, sizeof(cookie_val))) {
            int retry_after = auth_rate_limit_retry_after(host, req->peer_ip);
            if (retry_after > 0) {
                auth_send_rate_limited(conn, retry_after, false);
                return;
            }
            char cur_tok[65] = {0};
            uint64_t gen = 0;
            pthread_mutex_lock(&host->mu);
            snprintf(cur_tok, sizeof(cur_tok), "%s", host->direct_token);
            gen = host->direct_auth_gen;
            pthread_mutex_unlock(&host->mu);
            if (cur_tok[0] && tailhttp_const_time_eq(cookie_val, cur_tok)) {
                direct_cookie_auth = true;
                direct_auth_gen = gen;
            } else {
                auth_record_failure(host, req->peer_ip);
                retry_after = auth_rate_limit_retry_after(host, req->peer_ip);
                if (retry_after > 0) {
                    auth_send_rate_limited(conn, retry_after, true);
                    return;
                }
                clear_stale_cookie = true;
            }
        }

        if (strncmp(req->path, "/api/", 5) == 0 && !direct_cookie_auth) {
            if (clear_stale_cookie) {
                static const char unauth[] = "{\"error\":\"Authentication required.\",\"authRequired\":true}";
                tailhttp_send_json(conn, 401, unauth, sizeof(unauth) - 1, TR_CLEAR_AUTH_COOKIE_HDR);
            } else {
                tailhttp_send_error(conn, 401, "Authentication required.", NULL, true);
            }
            return;
        }
    }

    /* API Routes */
    if (strcmp(req->method, "GET") == 0 && strcmp(req->path, "/api/device") == 0) {
        tr_host_handle_device(host, conn, req, is_direct_req);
        return;
    }

    if (strcmp(req->method, "GET") == 0 && strcmp(req->path, "/api/status") == 0) {
        tr_host_handle_status(host, conn, req, is_direct_req);
        return;
    }

    if (strcmp(req->method, "POST") == 0 && strcmp(req->path, "/api/wake") == 0) {
        tr_host_handle_wake(host, conn, req, is_direct_req, local);
        return;
    }

    if (strcmp(req->method, "POST") == 0 && strcmp(req->path, "/api/direct") == 0) {
        if (!local || is_direct_req) {
            tailhttp_send_error(conn, 403, "Local access required.", NULL, false);
            return;
        }
        handle_direct_control(host, conn, req);
        return;
    }

    if (strcmp(req->method, "POST") == 0 && strcmp(req->path, "/api/access") == 0) {
        if (!local || is_direct_req) {
            tailhttp_send_error(conn, 403, "Local access required.", NULL, false);
            return;
        }
        handle_access_control(host, conn, req);
        return;
    }

    if (strcmp(req->method, "POST") == 0 && strcmp(req->path, "/api/access/approve") == 0) {
        if (!local || is_direct_req) {
            tailhttp_send_error(conn, 403, "Local access required.", NULL, false);
            return;
        }
        handle_access_decision(host, conn, req, true);
        return;
    }

    if (strcmp(req->method, "POST") == 0 && strcmp(req->path, "/api/access/deny") == 0) {
        if (!local || is_direct_req) {
            tailhttp_send_error(conn, 403, "Local access required.", NULL, false);
            return;
        }
        handle_access_decision(host, conn, req, false);
        return;
    }

    if (strcmp(req->method, "POST") == 0 && strcmp(req->path, "/api/access/approval") == 0) {
        if (!local || is_direct_req) {
            tailhttp_send_error(conn, 403, "Local access required.", NULL, false);
            return;
        }
        handle_access_approval_toggle(host, conn, req);
        return;
    }

    if ((strcmp(req->method, "GET") == 0 || strcmp(req->method, "POST") == 0) &&
        strcmp(req->path, "/api/control-state") == 0) {
        tr_host_handle_control_state(host, conn, req, is_direct_req);
        return;
    }

    if (strcmp(req->method, "POST") == 0 && strcmp(req->path, "/api/offer") == 0) {
        if (!is_direct_req && !local) {
            char caller_ip[TR_ACCESS_IP_MAX] = {0};
            (void)extract_xff_last_ip(req, caller_ip, sizeof(caller_ip));
            char acc_pwd_chk[TR_ACCESS_PASSWORD_MAX + 1];
            char acc_tok_chk[65];
            access_auth_snapshot(host, acc_pwd_chk, sizeof(acc_pwd_chk), acc_tok_chk, sizeof(acc_tok_chk));
            const bool has_password = acc_pwd_chk[0] != '\0';
            bool password_ok = false;
            if (has_password && caller_ip[0]) {
                const uint64_t now = tr_host_now_ms();
                pthread_mutex_lock(&host->mu);
                access_prune_locked(host, now);
                password_ok = access_authpass_valid_locked(host, caller_ip, now);
                pthread_mutex_unlock(&host->mu);
            }
            if (!password_ok) {
                char req_id[TR_ACCESS_ID_MAX] = {0};
                int gate = access_approval_check(host, caller_ip, req_id, sizeof(req_id));
                if (gate == ACC_GATE_PENDING || gate == ACC_GATE_PENDING_NEW) {
                    access_send_pending(host, conn, caller_ip, req_id, gate == ACC_GATE_PENDING_NEW);
                    return;
                }
                if (gate == ACC_GATE_DENIED) {
                    tailhttp_send_json(conn, 403, "{\"approvalDenied\":true}", 23, NULL);
                    return;
                }
                if (gate == ACC_GATE_FULL) {
                    tailhttp_send_error(conn, 503, "Too many pending access requests.", NULL, false);
                    return;
                }
                if (has_password) {
                    tailhttp_send_error(conn, 401, "Authentication required.", NULL, true);
                    return;
                }
            }
        }
        tr_host_handle_offer(host, conn, req, is_direct_req, direct_auth_gen);
        return;
    }

    if (strncmp(req->path, "/api/sessions/", 14) == 0) {
        tr_host_handle_session_routes(host, conn, req, is_direct_req);
        return;
    }

    if (strcmp(req->path, "/api/displays") == 0 || strncmp(req->path, "/api/displays/", 14) == 0) {
        tr_host_handle_displays(host, conn, req);
        return;
    }

    if (strcmp(req->path, "/api/drop-target") == 0) {
        tr_host_handle_drop_target(host, conn, req);
        return;
    }

    if (strcmp(req->path, "/api/clipboard") == 0) {
        tr_host_handle_clipboard(host, conn, req);
        return;
    }

    if (strcmp(req->method, "POST") == 0 && strcmp(req->path, "/api/files/upload") == 0) {
        tr_host_handle_upload(host, conn, req);
        return;
    }

    if (strcmp(req->method, "GET") == 0 && strcmp(req->path, "/api/files/download") == 0) {
        tailhttp_send_error(conn, 404, "File is no longer available.", NULL, false);
        return;
    }

    if (strncmp(req->path, "/api/", 5) == 0) {
        tailhttp_send_error(conn, 404, "Endpoint not implemented", NULL, false);
        return;
    }

    /* SPA entry points & static web/ assets */
    if (strcmp(req->path, "/") == 0 || strcmp(req->path, "/index.html") == 0 ||
        strncmp(req->path, "/display/", 9) == 0) {
        bool allow_inline = is_direct_req ? direct_cookie_auth : access_authed;
        const char *extra = (is_direct_req && clear_stale_cookie)
            ? "Cache-Control: no-store\r\n" TR_CLEAR_AUTH_COOKIE_HDR
            : NULL;
        tr_host_handle_index_html(host, conn, req, is_direct_req, allow_inline, extra);
        return;
    }

    tailhttp_serve_static(conn, host->web_dir, req->path);
}

static void host_on_request(tailhttp_conn_t *conn, const tailhttp_req_t *req, void *userdata) {
    tr_host_t *host = (tr_host_t *)userdata;
    host_handle_request(host, conn, req, host->cfg.direct_mode);
}

static void host_on_direct_request(tailhttp_conn_t *conn, const tailhttp_req_t *req, void *userdata) {
    tr_host_t *host = (tr_host_t *)userdata;
    host_handle_request(host, conn, req, true);
}

int tr_host_start_http(tr_host_t *host) {
    tailhttp_config_t hcfg;
    memset(&hcfg, 0, sizeof(hcfg));
    hcfg.bind_addr = host->cfg.direct_mode ? "0.0.0.0" : "127.0.0.1";
    hcfg.port = host->cfg.port;
    hcfg.on_request = host_on_request;
    hcfg.is_streaming = host_is_streaming;
    hcfg.userdata = host;

    host->http = tailhttp_create(&hcfg);
    if (!host->http || tailhttp_start(host->http) != 0) {
        return -1;
    }
    return 0;
}
