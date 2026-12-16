#include "AccessAuth.h"
#include "DirectNetwork.h"
#include "SettingsStore.h"
#include "Json.h"
#include <algorithm>

namespace tv {
namespace {

std::string trimCopy(std::string s) {
    auto start = s.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) return {};
    return s.substr(start, s.find_last_not_of(" \t\r\n") - start + 1);
}

} // namespace

AccessAuthConfig loadAccessAuth() {
    AccessAuthConfig cfg;
    auto doc = settings::read();
    cfg.password = doc["accessPassword"].str();
    cfg.token = doc["accessToken"].str();
    cfg.approval = doc["accessApproval"].boolean(false);
    if (cfg.password.empty()) cfg.token.clear();
    return cfg;
}

bool normalizeAccessPassword(std::string_view in, std::string* out, std::string* err) {
    std::string v = trimCopy(std::string(in));
    if (v.empty()) {
        if (out) out->clear();
        return true;
    }
    if (v.size() < 4) {
        if (err) *err = "Access password must be at least 4 characters (empty disables protection).";
        return false;
    }
    if (v.size() > 256) {
        if (err) *err = "Access password is too long (max 256 characters).";
        return false;
    }
    if (out) *out = std::move(v);
    return true;
}

bool saveAccessAuth(const std::string& password, std::string* err) {
    if (password.empty()) {
        return settings::update([&](MutJsonVal root) {
            root.erase("accessPassword");
            root.erase("accessToken");
        }, err);
    }
    std::string tokErr;
    std::string token = generateDirectToken(&tokErr);
    if (token.empty()) {
        if (err) *err = tokErr.empty() ? "Failed to generate access token" : tokErr;
        return false;
    }
    return settings::update([&](MutJsonVal root) {
        root.set("accessPassword", password).set("accessToken", token);
    }, err);
}

std::vector<std::string> loadApprovedPeers() {
    std::vector<std::string> out;
    auto doc = settings::read();
    doc["accessApprovedPeers"].forEachArray([&](JsonVal v) {
        if (v.isString()) out.push_back(v.str());
    });
    return out;
}

bool isPeerApproved(std::string_view ip) {
    if (ip.empty()) return false;
    for (const auto& p : loadApprovedPeers()) {
        if (p == ip) return true;
    }
    return false;
}

bool addApprovedPeer(const std::string& ip, std::string* err) {
    if (ip.empty()) return false;
    auto peers = loadApprovedPeers();
    if (std::find(peers.begin(), peers.end(), ip) != peers.end()) return true;
    if (peers.size() >= 64) peers.erase(peers.begin());
    peers.push_back(ip);
    return settings::update([&](MutJsonVal root) {
        auto arr = root.addArr("accessApprovedPeers");
        for (const auto& p : peers) arr.push(p);
    }, err);
}

} // namespace tv
