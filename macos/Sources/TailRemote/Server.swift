import CoreGraphics
import Darwin
import Foundation
import ImageIO

struct HostRequest: Sendable {
    let method: String
    let path: String
    let body: Data
    let local: Bool
    let direct: Bool
    let directToken: String?
    let clientIP: String?
    let hostHeader: String?
    let query: [String: String]

    init(
        method: String,
        path: String,
        body: Data,
        local: Bool,
        direct: Bool,
        directToken: String?,
        clientIP: String?,
        hostHeader: String?,
        query: [String: String] = [:]
    ) {
        self.method = method
        self.path = path
        self.body = body
        self.local = local
        self.direct = direct
        self.directToken = directToken
        self.clientIP = clientIP
        self.hostHeader = hostHeader
        self.query = query
    }
}

struct HostResponse: Sendable {
    let status: Int
    let headers: [String: String]
    var body = Data()
    var file: HTTPFileBody?

    init(status: Int, headers: [String: String], body: Data = Data(), file: HTTPFileBody? = nil) {
        self.status = status
        self.headers = headers
        self.body = body
        self.file = file
    }

    @inline(never)
    init(status: Int, type: String, body: Data, extraHeaders: [String: String] = [:]) {
        var headers: [String: String] = [
            "content-type": type,
            "cache-control": "no-store",
            "x-frame-options": "DENY",
            "x-content-type-options": "nosniff"
        ]
        for (key, value) in extraHeaders {
            headers[key.lowercased()] = value
        }
        self.status = status
        self.headers = headers
        self.body = body
    }

    @inline(never)
    static func json(_ value: Any, status: Int = 200, extraHeaders: [String: String] = [:]) throws -> Self {
        Self(status: status, type: "application/json", body: try JSONSerialization.data(withJSONObject: value), extraHeaders: extraHeaders)
    }

    @inline(never)
    static func error(_ message: String, status: Int, code: String? = nil, authRequired: Bool = false, extraHeaders: [String: String] = [:]) -> Self {
        var fields: [String: Any] = ["error": message]
        if let code { fields["code"] = code }
        if authRequired { fields["authRequired"] = true }
        return Self(status: status, type: "application/json", body: (try? JSONSerialization.data(withJSONObject: fields)) ?? Data(), extraHeaders: extraHeaders)
    }
}

actor HostHTTPServer {
    typealias Handler = @Sendable (HostRequest) async throws -> HostResponse
    typealias UploadCreator = @Sendable (String, String, String?, String?, Bool, String?) async throws -> (url: URL, handle: FileHandle?, relativePath: String, releaseLease: (@Sendable () -> Void)?)
    typealias DownloadLookup = @Sendable (String) async -> (url: URL, name: String)?

    private static let directCookieName = "tr_direct"
    private static let authWindowSeconds: TimeInterval = 60
    private static let authMaxFailures = 5

    private let listener: TailHTTPServer
    private let pacer: HTTPTransferPacer
    private var directListener: TailHTTPServer?
    private var directTask: Task<Void, Never>?
    private var directConfig = DirectNetworkConfig()
    private var directGeneration: UInt64 = 0
    private var authFailures: [String: [Date]] = [:]
    private var globalAuthFailures: [Date] = []
    private var accessPassword = ""
    private var accessToken = ""
    private var accessFailures: [String: [Date]] = [:]
    private var accessApprovalEnabled = false
    private var approvedAccessPeers: Set<String> = []
    private var pendingAccessApprovals: [String: (ip: String, created: Date)] = [:]
    private var deniedAccessUntil: [String: Date] = [:]
    private var accessPassUntil: [String: Date] = [:]
    private var accessConnectPass: [String: Date] = [:]
    /// Called on the actor when a new remote device requests access approval.
    /// Arguments: (requestID, peerIP).
    private var accessApprovalHandler: (@Sendable (String, String) -> Void)?

    func setAccessApprovalHandler(_ handler: (@Sendable (String, String) -> Void)?) {
        accessApprovalHandler = handler
    }

    private let webRoot: URL
    private let handler: Handler
    private let createUpload: UploadCreator
    private let downloadLookup: DownloadLookup
    private let appleTouchIconProvider: (@Sendable () -> Data?)?
    private var remoteOrigin: String?

    /// Thread-safe lazily-cached 180×180 PNG rendered once from `TailRemote.icns` in the app bundle.
    static let cachedAppleTouchIconPNG: Data? = {
        guard let url = Bundle.main.url(forResource: "TailRemote", withExtension: "icns") else {
            return nil
        }
        return renderAppleTouchIconPNG(from: url)
    }()

    static func renderAppleTouchIconPNG(from icnsURL: URL, size: Int = 180) -> Data? {
        guard let source = CGImageSourceCreateWithURL(icnsURL as CFURL, nil),
              let cgImage = CGImageSourceCreateImageAtIndex(source, 0, nil) else {
            return nil
        }
        let colorSpace = CGColorSpace(name: CGColorSpace.sRGB) ?? CGColorSpaceCreateDeviceRGB()
        guard let ctx = CGContext(
            data: nil,
            width: size,
            height: size,
            bitsPerComponent: 8,
            bytesPerRow: 0,
            space: colorSpace,
            bitmapInfo: CGImageAlphaInfo.premultipliedLast.rawValue
        ) else {
            return nil
        }
        ctx.interpolationQuality = .high
        ctx.draw(cgImage, in: CGRect(x: 0, y: 0, width: size, height: size))
        guard let scaled = ctx.makeImage(),
              let data = CFDataCreateMutable(nil, 0),
              let dest = CGImageDestinationCreateWithData(data, "public.png" as CFString, 1, nil) else {
            return nil
        }
        CGImageDestinationAddImage(dest, scaled, nil)
        guard CGImageDestinationFinalize(dest) else { return nil }
        return data as Data
    }

    init(
        webRoot: URL,
        port: UInt16 = TSAccess.localPort,
        handler: @escaping Handler,
        createUpload: @escaping UploadCreator,
        downloadLookup: @escaping DownloadLookup,
        appleTouchIconProvider: (@Sendable () -> Data?)? = nil,
        pacer: HTTPTransferPacer = .shared
    ) {
        self.pacer = pacer
        self.listener = TailHTTPServer(host: "127.0.0.1", port: port, pacer: pacer)
        self.webRoot = webRoot
        self.handler = handler
        self.createUpload = createUpload
        self.downloadLookup = downloadLookup
        self.appleTouchIconProvider = appleTouchIconProvider
    }

    func setRemoteURL(_ url: URL?) { remoteOrigin = url?.absoluteString }

    /// Updates the optional remote-viewer access password. Pass an empty
    /// password to disable protection.
    func setAccessAuth(password: String, token: String) {
        accessPassword = password
        accessToken = password.isEmpty ? "" : token
        if password.isEmpty { accessFailures.removeAll() }
    }
    func waitUntilListening() async throws { try await listener.waitUntilListening() }

    var listeningPort: UInt16? {
        get async {
            await listener.listeningPort
        }
    }

    func stop() async {
        directGeneration &+= 1
        directConfig.enabled = false
        await stopDirect()
        await listener.stop()
    }

    func run() async throws {
        try await listener.run { request in await self.httpResponse(to: request) }
    }

    func configureDirect(_ config: DirectNetworkConfig) async throws {
        directGeneration &+= 1
        let gen = directGeneration

        if !config.enabled {
            directConfig = config
            clearAllAuthFailures()
            await stopDirect()
            return
        }

        let listenerAlive: Bool
        if let directListener {
            listenerAlive = await directListener.listeningPort != nil
        } else {
            listenerAlive = false
        }
        guard gen == directGeneration else { return }

        let needsRestart = !listenerAlive || directConfig.port != config.port
        guard needsRestart else {
            directConfig = config
            clearAllAuthFailures()
            return
        }

        // Start the new listener before stopping the existing one.
        let newServer = TailHTTPServer(host: "0.0.0.0", port: config.port, reuse: true, pacer: pacer)
        let newTask = Task {
            do { try await newServer.run { request in await self.httpResponseDirect(to: request) } }
            catch is CancellationError { }
            catch {
                NSLog("TailRemote Direct HTTP: %@", error.localizedDescription)
            }
        }
        do {
            try await newServer.waitUntilListening()
        } catch {
            await newServer.stop()
            newTask.cancel()
            throw error
        }

        guard gen == directGeneration else {
            await newServer.stop()
            newTask.cancel()
            return
        }

        let oldServer = directListener
        let oldTask = directTask
        directListener = newServer
        directTask = newTask
        directConfig = config
        clearAllAuthFailures()

        if let oldServer {
            await oldServer.stop()
        }
        oldTask?.cancel()
    }

    private func stopDirect() async {
        let server = directListener
        let task = directTask
        directListener = nil
        directTask = nil
        if let server {
            await server.stop()
        }
        task?.cancel()
    }

    // MARK: - Loopback & Tailscale Serve Handler

    private func httpResponse(to request: HTTPRequest) async -> HostResponse {
        let headers = request.headers
        // Serve passes the original authority. Never accept a public Funnel request.
        guard headers["tailscale-funnel-request"] == nil,
              let host = headers["host"] else {
            return .error("Private connection required.", status: 403)
        }
        let localAuthority = await listeningPort.map { "127.0.0.1:\($0)" }
        let local = host == localAuthority && headers["x-forwarded-for"] == nil
        let origin = (local ? "http://" : "https://") + host
        guard local || (origin == remoteOrigin && headers["x-forwarded-for"] != nil) else {
            return .error("Unknown host.", status: 403)
        }

        let clientIP = headers["x-forwarded-for"]?.split(separator: ",").last?
            .trimmingCharacters(in: .whitespaces)

        // Optional access password for remote (Tailscale Serve) viewers.
        // Local panel requests and static assets stay open; /api/* requires
        // the tr_access cookie issued by POST /api/auth.
        if !local, !accessPassword.isEmpty {
            if request.method == "POST", request.path == "/api/auth" {
                guard originMatches(headers["origin"], expected: origin) else {
                    return .error("Open this action from TailRemote.", status: 403)
                }
                return await handleAccessAuth(request, peerIP: clientIP ?? request.clientIP)
            }
            let authed = isAccessAuthenticated(request)
            if request.path.hasPrefix("/api/"), !authed {
                return .error("Authentication required.", status: 401, authRequired: true)
            }
            return await response(to: request, local: local, direct: false, origin: origin, clientIP: clientIP, hostHeader: host, inlineStatus: authed)
        }

        return await response(to: request, local: local, direct: false, origin: origin, clientIP: clientIP, hostHeader: host)
    }

    // MARK: - Direct Network (LAN / VPN) Handler

    private func httpResponseDirect(to request: HTTPRequest) async -> HostResponse {
        guard directConfig.enabled, !directConfig.token.isEmpty else {
            return .error("Direct Network is disabled.", status: 403)
        }
        let headers = request.headers
        guard headers["tailscale-funnel-request"] == nil,
              let host = headers["host"], !host.isEmpty else {
            return .error("Direct connection required.", status: 403)
        }

        // Direct Network listener is plain HTTP exposed directly on LAN/VPN; never trust
        // client-supplied X-Forwarded-Proto or X-Forwarded-For headers.
        let origin = "http://" + host
        let peerIP = request.clientIP

        // Short QR/link bootstrap: GET /T/<token> or /t/<token> sets HttpOnly cookie and redirects to /.
        if request.method == "GET",
           (request.path.hasPrefix("/T/") || request.path.hasPrefix("/t/")) {
            let pathToken = String(request.path.dropFirst(3))
            if !pathToken.isEmpty && !pathToken.contains("/") {
                if let retryAfter = rateLimitRetryAfter(peerIP) {
                    return rateLimitedResponse(retryAfter: retryAfter)
                }
                let matchedToken = directConfig.token
                if DirectNetworkConfig.tokenMatches(pathToken, expected: matchedToken) {
                    clearAuthFailures(peerIP)
                    return HostResponse(
                        status: 302,
                        headers: [
                            "location": "/",
                            "cache-control": "no-store",
                            "referrer-policy": "no-referrer",
                            "set-cookie": makeDirectCookie(token: matchedToken),
                            "x-frame-options": "DENY",
                            "x-content-type-options": "nosniff"
                        ]
                    )
                }
                recordAuthFailure(peerIP)
                return HostResponse(
                    status: 302,
                    headers: [
                        "location": "/",
                        "cache-control": "no-store",
                        "x-frame-options": "DENY",
                        "x-content-type-options": "nosniff"
                    ]
                )
            }
        }

        // One-click QR / link bootstrap: GET /?token=<secret> sets HttpOnly cookie and strips token from URL.
        if request.method == "GET" && !request.path.hasPrefix("/api/"),
           let queryToken = request.query["token"], !queryToken.isEmpty {
            if let retryAfter = rateLimitRetryAfter(peerIP) {
                return rateLimitedResponse(retryAfter: retryAfter)
            }
            let matchedToken = directConfig.token
            if DirectNetworkConfig.tokenMatches(queryToken, expected: matchedToken) {
                clearAuthFailures(peerIP)
                let base = await response(to: request, local: false, direct: true, origin: origin, clientIP: peerIP, hostHeader: host, inlineStatus: true)
                return makeBootstrapResponse(base: base, path: request.path, token: matchedToken)
            }
            recordAuthFailure(peerIP)
        }

        // Handle POST /api/auth before checking cookie.
        if request.path == "/api/auth" && request.method == "POST" {
            guard originMatches(headers["origin"], expected: origin) else {
                return .error("Open this action from TailRemote.", status: 403)
            }
            return await handleDirectAuth(request, peerIP: peerIP)
        }

        var authenticated = false
        var clearStaleCookie = false
        if let cookieValue = extractDirectCookie(request) {
            if let retryAfter = rateLimitRetryAfter(peerIP) {
                return rateLimitedResponse(retryAfter: retryAfter)
            }
            if !directConfig.token.isEmpty && DirectNetworkConfig.constantTimeEqual(cookieValue, directConfig.token) {
                authenticated = true
            } else {
                recordAuthFailure(peerIP)
                if let retryAfter = rateLimitRetryAfter(peerIP) {
                    return rateLimitedResponse(retryAfter: retryAfter, clearCookie: true)
                }
                clearStaleCookie = true
            }
        }
        if request.path.hasPrefix("/api/"), !authenticated {
            var extra: [String: String] = [:]
            if clearStaleCookie { extra["Set-Cookie"] = makeClearDirectCookie() }
            return .error("Authentication required.", status: 401, authRequired: true, extraHeaders: extra)
        }

        let resp = await response(to: request, local: false, direct: true, origin: origin, clientIP: peerIP, hostHeader: host, inlineStatus: authenticated)
        if clearStaleCookie {
            var respHeaders = resp.headers
            respHeaders["set-cookie"] = makeClearDirectCookie()
            return HostResponse(status: resp.status, headers: respHeaders, body: resp.body, file: resp.file)
        }
        return resp
    }

    private func makeBootstrapResponse(base: HostResponse, path: String, token: String) -> HostResponse {
        let cookie = makeDirectCookie(token: token)
        if base.status == 200, base.headers["content-type"]?.lowercased().hasPrefix("text/html") == true {
            var respHeaders = base.headers
            respHeaders["cache-control"] = "no-store"
            respHeaders["set-cookie"] = cookie
            respHeaders["referrer-policy"] = "no-referrer"
            return HostResponse(status: base.status, headers: respHeaders, body: base.body)
        }
        let rawPath = path.isEmpty ? "/" : path
        let safePath = (rawPath.hasPrefix("/") && !rawPath.hasPrefix("//") && !rawPath.contains("\r") && !rawPath.contains("\n")) ? rawPath : "/"
        let target = safePath.addingPercentEncoding(withAllowedCharacters: .urlPathAllowed) ?? "/"
        return HostResponse(
            status: 302,
            headers: [
                "location": target,
                "cache-control": "no-store",
                "set-cookie": cookie,
                "x-frame-options": "DENY",
                "x-content-type-options": "nosniff"
            ]
        )
    }

    private func rateLimitRetryAfter(_ peerIP: String) -> Int? {
        let now = Date()
        let recentPeer = (authFailures[peerIP] ?? []).filter { now.timeIntervalSince($0) < Self.authWindowSeconds }
        authFailures[peerIP] = recentPeer.isEmpty ? nil : recentPeer
        globalAuthFailures = globalAuthFailures.filter { now.timeIntervalSince($0) < Self.authWindowSeconds }

        var oldest: Date?
        if recentPeer.count >= Self.authMaxFailures, let first = recentPeer.first {
            oldest = first
        }
        if globalAuthFailures.count >= Self.authMaxFailures, let first = globalAuthFailures.first {
            oldest = oldest.map { min($0, first) } ?? first
        }
        guard let oldest else { return nil }
        let remaining = Int(ceil(Self.authWindowSeconds - now.timeIntervalSince(oldest)))
        return max(1, min(Int(Self.authWindowSeconds), remaining))
    }

    private func rateLimitedResponse(retryAfter: Int, clearCookie: Bool = false) -> HostResponse {
        var extra = ["Retry-After": String(retryAfter)]
        if clearCookie { extra["Set-Cookie"] = makeClearDirectCookie() }
        return .error(
            "Too many failed attempts. Try again in a minute.",
            status: 429,
            authRequired: true,
            extraHeaders: extra
        )
    }

    private func recordAuthFailure(_ peerIP: String) {
        let now = Date()
        var recent = (authFailures[peerIP] ?? []).filter { now.timeIntervalSince($0) < Self.authWindowSeconds }
        recent.append(now)
        authFailures[peerIP] = recent
        globalAuthFailures = globalAuthFailures.filter { now.timeIntervalSince($0) < Self.authWindowSeconds }
        globalAuthFailures.append(now)
    }

    private func clearAuthFailures(_ peerIP: String) {
        authFailures[peerIP] = nil
        globalAuthFailures.removeAll()
    }

    private func clearAllAuthFailures() {
        authFailures.removeAll()
        globalAuthFailures.removeAll()
    }

    private func handleDirectAuth(_ request: HTTPRequest, peerIP: String) async -> HostResponse {
        if let retryAfter = rateLimitRetryAfter(peerIP) {
            return rateLimitedResponse(retryAfter: retryAfter)
        }
        let body: Data
        do {
            body = try await request.readBodyData(maxBytes: 4096)
        } catch HTTPBodyError.payloadTooLarge {
            return .error("Request body too large.", status: 413, authRequired: true)
        } catch {
            return .error("Enter the passcode to connect.", status: 400, authRequired: true)
        }
        return completeDirectAuth(body: body, peerIP: peerIP)
    }

    private func completeDirectAuth(body: Data, peerIP: String) -> HostResponse {
        guard directConfig.enabled else {
            return .error("Direct access has expired.", status: 401, authRequired: true)
        }
        guard let dict = try? JSONObject.decode(body), let token = dict["token"] as? String else {
            return .error("Enter the passcode to connect.", status: 400, authRequired: true)
        }
        if let retryAfter = rateLimitRetryAfter(peerIP) {
            return rateLimitedResponse(retryAfter: retryAfter)
        }
        let candidate = token.trimmingCharacters(in: .whitespacesAndNewlines)
        guard DirectNetworkConfig.tokenMatches(candidate, expected: directConfig.token) else {
            recordAuthFailure(peerIP)
            return .error("Incorrect passcode.", status: 401, authRequired: true)
        }
        clearAuthFailures(peerIP)
        do {
            return try .json(["ok": true], status: 200, extraHeaders: [
                "Set-Cookie": makeDirectCookie(token: directConfig.token)
            ])
        } catch {
            return .error(error.localizedDescription, status: 500)
        }
    }

    private func isAccessRateLimited(_ peerIP: String) -> Bool {
        let now = Date()
        let recent = (accessFailures[peerIP] ?? []).filter { now.timeIntervalSince($0) < Self.authWindowSeconds }
        if recent.count >= Self.authMaxFailures {
            accessFailures[peerIP] = recent
            return true
        }
        accessFailures[peerIP] = recent.isEmpty ? nil : recent
        return false
    }

    private func recordAccessFailure(_ peerIP: String) {
        let now = Date()
        var recent = (accessFailures[peerIP] ?? []).filter { now.timeIntervalSince($0) < Self.authWindowSeconds }
        recent.append(now)
        accessFailures[peerIP] = recent
    }

    private func handleAccessAuth(_ request: HTTPRequest, peerIP: String) async -> HostResponse {
        if isAccessRateLimited(peerIP) {
            return .error("Too many failed attempts. Try again in a minute.", status: 429, authRequired: true)
        }
        let body: Data
        do {
            body = try await request.readBodyData(maxBytes: 4096)
        } catch HTTPBodyError.payloadTooLarge {
            return .error("Request body too large.", status: 413, authRequired: true)
        } catch {
            return .error("Enter the access password to connect.", status: 400, authRequired: true)
        }
        guard let dict = try? JSONObject.decode(body), let token = dict["token"] as? String else {
            return .error("Enter the access password to connect.", status: 400, authRequired: true)
        }
        if isAccessRateLimited(peerIP) {
            return .error("Too many failed attempts. Try again in a minute.", status: 429, authRequired: true)
        }
        let candidate = token.trimmingCharacters(in: .whitespacesAndNewlines)
        guard DirectNetworkConfig.constantTimeEqual(candidate, accessPassword) else {
            recordAccessFailure(peerIP)
            return .error("Incorrect access password.", status: 401, authRequired: true)
        }
        accessFailures[peerIP] = nil
        accessConnectPass[peerIP] = Date().addingTimeInterval(1)
        do {
            return try .json(["ok": true], status: 200, extraHeaders: [
                "Set-Cookie": "\(AccessAuthConfig.cookieName)=\(accessToken); HttpOnly; SameSite=Lax; Path=/; Secure; Max-Age=2592000"
            ])
        } catch {
            return .error(error.localizedDescription, status: 500)
        }
    }

    private func isAccessAuthenticated(_ request: HTTPRequest) -> Bool {
        guard !accessToken.isEmpty,
              let cookieHeader = request.headers["cookie"] else { return false }
        for part in cookieHeader.split(separator: ";") {
            let trimmed = part.trimmingCharacters(in: .whitespaces)
            guard let eq = trimmed.firstIndex(of: "=") else { continue }
            if trimmed[..<eq] == AccessAuthConfig.cookieName {
                return DirectNetworkConfig.constantTimeEqual(String(trimmed[trimmed.index(after: eq)...]), accessToken)
            }
        }
        return false
    }

    private func extractDirectCookie(_ request: HTTPRequest) -> String? {
        guard let cookieHeader = request.headers["cookie"] else { return nil }
        for part in cookieHeader.split(separator: ";") {
            let trimmed = part.trimmingCharacters(in: .whitespaces)
            guard let eq = trimmed.firstIndex(of: "=") else { continue }
            if trimmed[..<eq] == Self.directCookieName {
                return String(trimmed[trimmed.index(after: eq)...])
            }
        }
        return nil
    }

    private func makeDirectCookie(token: String) -> String {
        "\(Self.directCookieName)=\(token); HttpOnly; SameSite=Lax; Path=/"
    }

    private func makeClearDirectCookie() -> String {
        "\(Self.directCookieName)=; HttpOnly; SameSite=Lax; Path=/; Max-Age=0"
    }

    private func originMatches(_ actual: String?, expected: String) -> Bool {
        guard let actual else { return false }
        return actual.lowercased() == expected.lowercased()
    }

    // MARK: - Access Approval

    private static let approvalPendingWindow: TimeInterval = 120
    private static let approvalPassWindow: TimeInterval = 20

    func setAccessApproval(enabled: Bool, peers: [String] = []) {
        accessApprovalEnabled = enabled
        approvedAccessPeers = Set(peers)
    }

    func accessApprovalStatusPayload() -> [String: Any] {
        pruneAccessApprovals(now: Date())
        var payload: [String: Any] = ["accessApproval": accessApprovalEnabled]
        if !pendingAccessApprovals.isEmpty {
            payload["accessRequests"] = pendingAccessApprovals
                .map { ["id": $0.key, "ip": $0.value.ip] }
                .sorted { $0["ip"] ?? "" < $1["ip"] ?? "" }
        }
        return payload
    }

    @discardableResult
    func approveAccessRequest(id: String) throws -> Bool {
        guard let request = pendingAccessApprovals.removeValue(forKey: id) else { return false }
        deniedAccessUntil[request.ip] = nil
        accessPassUntil[request.ip] = Date().addingTimeInterval(Self.approvalPassWindow)
        accessConnectPass[request.ip] = Date().addingTimeInterval(Self.approvalPassWindow)
        approvedAccessPeers.insert(request.ip)
        try SettingsStore.addApprovedPeer(request.ip)
        return true
    }

    @discardableResult
    func denyAccessRequest(id: String) -> Bool {
        guard let request = pendingAccessApprovals.removeValue(forKey: id) else { return false }
        deniedAccessUntil[request.ip] = Date().addingTimeInterval(Self.approvalPendingWindow)
        accessPassUntil[request.ip] = nil
        return true
    }

    private func pruneAccessApprovals(now: Date) {
        pendingAccessApprovals = pendingAccessApprovals.filter {
            now.timeIntervalSince($0.value.created) < Self.approvalPendingWindow
        }
        deniedAccessUntil = deniedAccessUntil.filter { now < $0.value }
        accessPassUntil = accessPassUntil.filter { now < $0.value }
    }

    /// Returns a response when the offer must be blocked, nil when it may proceed.
    private func accessConnectPassValid(ip: String, now: Date) -> Bool {
        accessConnectPass = accessConnectPass.filter { now < $0.value }
        guard let until = accessConnectPass[ip] else { return false }
        return now < until
    }

    private func accessApprovalGate(ip: String) -> HostResponse? {
        guard accessApprovalEnabled, !ip.isEmpty else { return nil }
        let now = Date()
        pruneAccessApprovals(now: now)
        if let until = accessPassUntil[ip], now < until { return nil }
        if let existing = pendingAccessApprovals.first(where: { $0.value.ip == ip }) {
            return approvalJSON(["approvalPending": true, "requestId": existing.key], status: 202)
        }
        if let until = deniedAccessUntil[ip], now < until {
            return approvalJSON(["approvalDenied": true, "error": "Access denied by the host."], status: 403)
        }
        let id = UUID().uuidString
        pendingAccessApprovals[id] = (ip: ip, created: now)
        accessApprovalHandler?(id, ip)
        return approvalJSON(["approvalPending": true, "requestId": id], status: 202)
    }

    private func approvalJSON(_ fields: [String: Any], status: Int) -> HostResponse {
        (try? .json(fields, status: status)) ?? .error("Internal error.", status: 500)
    }

    private func handleAccessApprovalDecision(_ request: HTTPRequest, approve: Bool, local: Bool) async -> HostResponse {
        guard local else { return .error("Local access required.", status: 403) }
        let body: Data
        do {
            body = try await request.readBodyData(maxBytes: 4096)
        } catch {
            return .error("Invalid JSON body.", status: 400)
        }
        guard let dict = try? JSONObject.decode(body), let id = dict["id"] as? String else {
            return .error("Invalid JSON body.", status: 400)
        }
        if approve {
            do {
                if try approveAccessRequest(id: id) {
                    return (try? .json(["ok": true])) ?? .error("Internal error.", status: 500)
                }
            } catch {
                return .error(error.localizedDescription, status: 500)
            }
        } else if !denyAccessRequest(id: id) {
            return .error("Access request not found or already handled.", status: 404)
        } else {
            return (try? .json(["ok": true])) ?? .error("Internal error.", status: 500)
        }
        return .error("Access request not found or already handled.", status: 404)
    }

    private func handleAccessApprovalToggle(_ request: HTTPRequest, local: Bool) async -> HostResponse {
        guard local else { return .error("Local access required.", status: 403) }
        guard request.method == "POST" else { return .error("Method not supported.", status: 405) }
        let body: Data
        do {
            body = try await request.readBodyData(maxBytes: 4096)
        } catch {
            return .error("Invalid JSON body.", status: 400)
        }
        guard let dict = try? JSONObject.decode(body),
              let enabled = JSONObject.bool(dict, "enabled") else {
            return .error("Invalid JSON body.", status: 400)
        }
        SettingsStore.saveAccessApproval(enabled)
        setAccessApproval(enabled: enabled, peers: SettingsStore.loadApprovedPeers())
        return (try? .json(["ok": true, "accessApproval": enabled])) ?? .error("Internal error.", status: 500)
    }

    // MARK: - Shared File & API Handlers

    private nonisolated func handleFileUpload(_ request: HTTPRequest) async -> HostResponse {
        let filename = request.headers["x-filename"] ?? "file"
        let relativePath = request.headers["x-relative-path"]
        let transferId = request.headers["x-transfer-id"]
        let isDirectory = (request.headers["x-entry-type"] ?? "").lowercased() == "directory"
        let destination = (request.headers["x-destination"] ?? "downloads").lowercased()
        let destinationPath = request.headers["x-destination-path"]
        do {
            let (targetURL, handle, storedPath, releaseLease) = try await createUpload(filename, destination, relativePath, transferId, isDirectory, destinationPath)
            defer { releaseLease?() }
            var bytesWritten: Int64 = 0
            if isDirectory || handle == nil {
                while (try await request.nextBodyChunk()) != nil {}
                return try .json([
                    "name": targetURL.lastPathComponent,
                    "path": storedPath,
                    "destination": destination,
                    "size": 0
                ])
            }
            let fileHandle = handle!
            let writeThreshold = 65536
            var pending = Data()
            do {
                while let chunk = try await request.nextBodyChunk() {
                    try await pacer.pace(bytes: chunk.count)
                    let batch: Data
                    if pending.isEmpty && chunk.count >= writeThreshold {
                        batch = chunk
                    } else {
                        pending.append(chunk)
                        guard pending.count >= writeThreshold else { continue }
                        batch = pending
                        pending = Data()
                    }
                    try await HTTPFileIO.run { try fileHandle.write(contentsOf: batch) }
                    bytesWritten += Int64(batch.count)
                }
                let tail = pending
                try await HTTPFileIO.run {
                    if !tail.isEmpty { try fileHandle.write(contentsOf: tail) }
                    try fileHandle.close()
                }
                bytesWritten += Int64(tail.count)
            } catch {
                try? await HTTPFileIO.run {
                    try? fileHandle.close()
                    try FileManager.default.removeItem(at: targetURL)
                }
                throw error
            }
            return try .json([
                "name": targetURL.lastPathComponent,
                "path": storedPath,
                "destination": destination,
                "size": bytesWritten
            ])
        } catch let error as TailHTTPConnection.FramingError {
            return .error("Invalid HTTP request body.", status: error.status)
        } catch let error as PlatformError {
            return .error(error.localizedDescription, status: error.status)
        } catch {
            return .error(error.localizedDescription, status: 500)
        }
    }

    private nonisolated func handleFileDownload(_ request: HTTPRequest) async -> HostResponse {
        guard let token = request.query["token"], !token.isEmpty,
              let entry = await downloadLookup(token),
              let body = try? await HTTPFileIO.run({ try HTTPFileBody(url: entry.url) }) else {
            return .error("File is no longer available.", status: 404)
        }
        let encoded = entry.name.addingPercentEncoding(withAllowedCharacters: .urlPathAllowed) ?? "download"
        var asciiFallback = ""
        asciiFallback.reserveCapacity(entry.name.count)
        for ch in entry.name {
            asciiFallback.append(ch.isASCII && ch != "\"" ? ch : "_")
        }
        return HostResponse(
            status: 200,
            headers: [
                "content-type": "application/octet-stream",
                "cache-control": "no-store",
                "x-frame-options": "DENY",
                "content-disposition": "attachment; filename=\"\(asciiFallback)\"; filename*=UTF-8''\(encoded)"
            ],
            file: body
        )
    }

    private static func staticResource(for path: String) -> (file: String, mime: String)? {
        if path == "/" || path.hasPrefix("/display/") {
            return ("index.html", "text/html; charset=utf-8")
        }
        // The bundle ships flat, read-only web assets, plus i18n/<locale>.json packs.
        let file = String(path.dropFirst())
        if file.hasPrefix("i18n/") {
            let name = String(file.dropFirst(5))
            guard !name.contains("/"), name.hasSuffix(".json"), !name.contains("..") else { return nil }
            return (file, "application/json")
        }
        guard !file.contains("/") else { return nil }
        switch (file as NSString).pathExtension {
        case "js": return (file, "text/javascript")
        case "css": return (file, "text/css")
        case "svg": return (file, "image/svg+xml")
        case "webmanifest": return (file, "application/manifest+json")
        case "png": return (file, "image/png")
        case "webp": return (file, "image/webp")
        default: return nil
        }
    }

    private static func injectHostLangHTML(_ body: Data, lang: String) -> Data? {
        guard let html = String(data: body, encoding: .utf8),
              let range = html.range(of: "<script") else { return nil }
        var out = html
        out.insert(contentsOf: "<script>window.__TAILREMOTE_HOST_LANG=\"\(lang)\";</script>", at: range.lowerBound)
        return out.data(using: .utf8)
    }

    private static func inlineStatusHTML(_ body: Data, statusJSON: Data) -> Data? {
        guard let html = String(data: body, encoding: .utf8),
              let range = html.range(of: "<script"),
              let json = String(data: statusJSON, encoding: .utf8) else { return nil }
        var script = "<script>window.__trInitialStatus="
        script.reserveCapacity(json.count + 48)
        for scalar in json.unicodeScalars {
            switch scalar.value {
            case 0x3C: script += "\\u003c"
            case 0x3E: script += "\\u003e"
            case 0x26: script += "\\u0026"
            case 0x2028: script += "\\u2028"
            case 0x2029: script += "\\u2029"
            default: script.unicodeScalars.append(scalar)
            }
        }
        script += ";</script>"
        var inlined = html
        inlined.insert(contentsOf: script, at: range.lowerBound)
        return inlined.data(using: .utf8)!
    }

    private func response(to request: HTTPRequest, local: Bool, direct: Bool, origin: String, clientIP: String?, hostHeader: String?, inlineStatus: Bool = true) async -> HostResponse {
        if request.path == "/api/files/upload" && request.method == "POST" {
            guard originMatches(request.headers["origin"], expected: origin) else {
                return .error("Open this action from TailRemote.", status: 403)
            }
            return await handleFileUpload(request)
        }
        if request.path == "/api/files/download" && request.method == "GET" {
            return await handleFileDownload(request)
        }
        if request.path.hasPrefix("/api/") {
            if request.method != "GET" && !originMatches(request.headers["origin"], expected: origin) {
                return .error("Open this action from TailRemote.", status: 403)
            }
            if request.path == "/api/access/approve" {
                return await handleAccessApprovalDecision(request, approve: true, local: local)
            }
            if request.path == "/api/access/deny" {
                return await handleAccessApprovalDecision(request, approve: false, local: local)
            }
            if request.path == "/api/access/approval" {
                return await handleAccessApprovalToggle(request, local: local)
            }
            if request.path == "/api/offer", request.method == "POST", !local, !direct {
                let ip = clientIP ?? ""
                let hasPassword = !accessPassword.isEmpty
                let passwordOk = hasPassword && accessConnectPassValid(ip: ip, now: Date())
                if !passwordOk {
                    if let gated = accessApprovalGate(ip: ip) { return gated }
                    if hasPassword {
                        return .error("Authentication required.", status: 401, authRequired: true)
                    }
                }
            }
            // JSON can encode each clipboard byte as a six-byte Unicode escape.
            let maxBytes = request.path == "/api/clipboard" ? (12 * 1024 * 1024 + 4096) : (512 * 1024)
            let token = direct ? directConfig.token : nil
            do {
                let input = HostRequest(
                    method: request.method,
                    path: request.path,
                    body: try await request.readBodyData(maxBytes: maxBytes),
                    local: local,
                    direct: direct,
                    directToken: token,
                    clientIP: clientIP,
                    hostHeader: hostHeader,
                    query: request.query
                )
                return try await handler(input)
            } catch HTTPBodyError.payloadTooLarge {
                return .error("Request body too large.", status: 413)
            } catch {
                return .error(error.localizedDescription, status: 400)
            }
        }

        guard request.method == "GET" || request.method == "HEAD" else {
            return .error("Method not supported.", status: 405)
        }
        guard let resource = Self.staticResource(for: request.path) else {
            return .error("Not found.", status: 404)
        }
        let url = webRoot.appendingPathComponent(resource.file)
        if let body = try? await HTTPFileIO.run({ try Data(contentsOf: url) }) {
            var outBody = body
            var injected = false
            if resource.file == "index.html", request.method == "GET" {
                let lang = await MainActor.run { AppLanguage.shared.resolvedCode }
                if let withLang = Self.injectHostLangHTML(body, lang: lang) {
                    outBody = withLang
                    injected = true
                }
            }
            if resource.file == "index.html", request.method == "GET", inlineStatus,
               let statusResp = try? await handler(HostRequest(
                   method: "GET",
                   path: "/api/status",
                   body: Data(),
                   local: local,
                   direct: direct,
                   directToken: direct ? directConfig.token : nil,
                   clientIP: clientIP,
                   hostHeader: hostHeader
               )),
               statusResp.status == 200,
               let inlined = Self.inlineStatusHTML(outBody, statusJSON: statusResp.body) {
                return HostResponse(status: 200, type: resource.mime, body: inlined, extraHeaders: ["Cache-Control": "no-store"])
            }
            return HostResponse(status: 200, type: resource.mime, body: outBody,
                                extraHeaders: injected ? ["Cache-Control": "no-store"] : [:])
        }
        if resource.file == "icon-180.png", let png = appleTouchIconProvider?() ?? Self.cachedAppleTouchIconPNG {
            return HostResponse(status: 200, type: "image/png", body: png, extraHeaders: [
                "Cache-Control": "public, max-age=86400"
            ])
        }
        return .error("Web resource not found.", status: 404)
    }
}
