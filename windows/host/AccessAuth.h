#pragma once
#include <string>
#include <string_view>
#include <vector>

namespace tv {

// Optional password required from remote (Tailscale Serve) viewers.
// Stored in settings.json as "accessPassword" + a random "accessToken"
// bearer value handed out via an HttpOnly cookie after login.
// "approval" requires host-side approval for each new viewer device.
struct AccessAuthConfig {
    std::string password;
    std::string token;
    bool approval = false;
};

AccessAuthConfig loadAccessAuth();

// Trims and validates a candidate password. Empty input clears protection.
bool normalizeAccessPassword(std::string_view in, std::string* out, std::string* err);

// Persists the access password. Empty password removes protection; a non-empty
// password generates a fresh access token, invalidating existing viewer cookies.
bool saveAccessAuth(const std::string& password, std::string* err = nullptr);

// Devices (viewer IPs) the host has already approved for remote access.
std::vector<std::string> loadApprovedPeers();
bool isPeerApproved(std::string_view ip);
bool addApprovedPeer(const std::string& ip, std::string* err = nullptr);

} // namespace tv
