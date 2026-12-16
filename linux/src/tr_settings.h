#pragma once

#include "tr_json.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define TR_DIRECT_DEFAULT_PORT 7444
#define TR_ACCESS_PASSWORD_MAX 256
#define TR_ACCESS_PEER_MAX     64
#define TR_ACCESS_MAX_PEERS    64
#define TR_ACCESS_IP_MAX       64
#define TR_ACCESS_ID_MAX       40

typedef struct {
    bool enabled;
    uint16_t port;
    char token[65];
} tr_direct_settings_t;

typedef struct {
    char password[TR_ACCESS_PASSWORD_MAX + 1];
    char token[65];
    bool approval;
    int peer_count;
    char peers[TR_ACCESS_MAX_PEERS][TR_ACCESS_PEER_MAX];
} tr_access_settings_t;

bool tr_settings_config_dir(char *out, size_t cap);
bool tr_settings_path(char *out, size_t cap);
int tr_settings_lock_acquire(const char *path);
void tr_settings_lock_release(int lock_fd);
bool tr_settings_write_atomic_0600(const char *path, const char *data, size_t len);

bool tr_settings_is_valid_direct_port(int port, uint16_t host_port);
bool tr_settings_parse_direct_port_jv(const tr_jv_t *v, uint16_t host_port, uint16_t *port_out);

void tr_settings_load_direct(tr_direct_settings_t *out);
bool tr_settings_save_direct(const tr_direct_settings_t *cfg);

void tr_settings_load_access(tr_access_settings_t *out);
bool tr_settings_save_access(const tr_access_settings_t *cfg);
bool tr_settings_add_approved_peer(const char *ip);

bool tr_settings_load_share_tab_is_direct(void);
bool tr_settings_save_share_tab_is_direct(bool is_direct);

#ifdef __cplusplus
}
#endif
