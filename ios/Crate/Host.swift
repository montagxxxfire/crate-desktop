import UIKit
import WebKit

struct Failure: Error {
    let code: String, msg: String
    init(_ code: String, _ msg: String) { self.code = code; self.msg = msg }
}

/// Answers the page: its own files, the user's sounds, and the calls made in shim.js.
///
/// The page sees steady made-up paths, because iOS moves an app's real folder with
/// every update: /Crate is Crate's folder in the Files app, and /Folders/<name> is
/// each folder the user picked, kept as a bookmark.
final class Host: NSObject, WKURLSchemeHandler, WKScriptMessageHandler {
    static let scheme = "crate"
    static let start = URL(string: "crate://app/crate.html")!
    private static let home = "/Crate", linked = "/Folders"
    private static let maxRead = 512 << 20

    private weak var screen: CrateController?
    private let documents = FileManager.default.urls(for: .documentDirectory, in: .userDomainMask)[0]
    private let work = DispatchQueue(label: "crate.files", qos: .userInitiated, attributes: .concurrent)
    private var tasks = Set<ObjectIdentifier>()      // main thread only
    private let lock = NSLock()
    private var links: [String: URL] = [:]           // under lock

    init(screen: CrateController) {
        self.screen = screen
        super.init()
        try? FileManager.default.createDirectory(at: documents.appendingPathComponent("Music"), withIntermediateDirectories: true)
        for (name, data) in UserDefaults.standard.dictionary(forKey: "folders") as? [String: Data] ?? [:] {
            var stale = false
            guard let url = try? URL(resolvingBookmarkData: data, bookmarkDataIsStale: &stale) else { continue }
            open(url, as: name)
            if stale { remember(url, as: name) }
        }
    }

    // ---------- pages, fonts and sounds ----------
    func webView(_ webView: WKWebView, start task: WKURLSchemeTask) {
        let id = ObjectIdentifier(task)
        tasks.insert(id)
        guard let url = task.request.url else { return }
        work.async {
            var status = 200, body = Data(), type = "application/octet-stream"
            do {
                if url.path == "/__fs/read" {
                    let p = URLComponents(url: url, resolvingAgainstBaseURL: false)?.queryItems?.first { $0.name == "p" }?.value
                    body = try self.read(p ?? "")
                } else { (body, type) = try Host.asset(url.path) }
            } catch {
                let f = Host.failure(error)
                status = 404; type = "application/json"
                body = (try? JSONSerialization.data(withJSONObject: ["code": f.code, "msg": f.msg])) ?? Data()
            }
            let head = HTTPURLResponse(url: url, statusCode: status, httpVersion: "HTTP/1.1", headerFields: ["Content-Type": type, "Content-Length": String(body.count), "Cache-Control": "no-store"])!
            let sent = body
            DispatchQueue.main.async {
                guard self.tasks.remove(id) != nil else { return }   // the page stopped waiting
                task.didReceive(head)
                task.didReceive(sent)
                task.didFinish()
            }
        }
    }

    func webView(_ webView: WKWebView, stop task: WKURLSchemeTask) { tasks.remove(ObjectIdentifier(task)) }
    func forgetTasks() { tasks.removeAll() }

    private static func asset(_ path: String) throws -> (Data, String) {
        let root = Bundle.main.resourceURL!
        // The page and fonts are in app/, the phone layer in android/ (shared with the Android app).
        let file = (path.hasPrefix("/android/") ? root : root.appendingPathComponent("app")).appendingPathComponent(path).standardizedFileURL
        guard file.path.hasPrefix(root.standardizedFileURL.path + "/"), let data = try? Data(contentsOf: file) else { throw Failure("ENOENT", path) }
        if path == "/crate.html" { return (Data(page(String(decoding: data, as: UTF8.self)).utf8), "text/html; charset=utf-8") }
        let types = ["css": "text/css; charset=utf-8", "js": "text/javascript; charset=utf-8", "html": "text/html; charset=utf-8", "woff2": "font/woff2"]
        return (data, types[file.pathExtension] ?? "application/octet-stream")
    }

    /// The page as it is, with the bridge first and the phone layout last, as Host.java does.
    private static func page(_ html: String) -> String {
        var html = html
        // Without this, iPhones zoom in whenever a small text box is tapped.
        html = html.replacingOccurrences(of: "initial-scale=1\"", with: "initial-scale=1,maximum-scale=1\"")
        let first = """
        <script>window.CratePlatform='ios';window.CrateNative={postMessage(s){webkit.messageHandlers.crate.postMessage(s)}}</script><script src="/android/shim.js"></script>
        """
        let last = "<link rel=\"stylesheet\" href=\"/android/phone.css\"><script src=\"/android/phone.js\"></script>"
        if let head = html.range(of: "<head[^>]*>", options: [.regularExpression, .caseInsensitive]) { html.insert(contentsOf: first, at: head.upperBound) } else { html = first + html }
        if let end = html.range(of: "</body>", options: .backwards) { html.insert(contentsOf: last, at: end.lowerBound) } else { html += last }
        return html
    }

    // ---------- calls ----------
    func userContentController(_ c: WKUserContentController, didReceive message: WKScriptMessage) {
        guard message.frameInfo.isMainFrame, let text = message.body as? String,
              let m = (try? JSONSerialization.jsonObject(with: Data(text.utf8))) as? [String: Any],
              let id = m["id"] as? Int, let op = m["op"] as? String else { return }
        let ok: (Any?) -> Void = { self.reply(["id": id, "ok": true, "v": $0 ?? NSNull()]) }
        switch op {
        case "folder.pick":
            screen?.pickFolder { url in ok(url.map { self.link($0) }) }
        case "window.color":
            if let c = UIColor(hex: m["c"] as? String ?? "") { screen?.view.backgroundColor = c }
            ok(nil)
        #if DEBUG
        case "test.presented":
            let p = screen?.presentedViewController
            ok(p.map { String(describing: type(of: $0)) })
            if m["close"] as? Bool == true { p?.dismiss(animated: false) }
        case "test.log": print(m["text"] as? String ?? ""); fflush(stdout); ok(nil)
        case "test.link": ok((try? real(m["p"] as? String ?? "")).map { link($0) })
        case "test.exit": exit(0)
        #endif
        default:
            work.async {
                do { ok(try self.run(op, m)) } catch {
                    let f = Host.failure(error)
                    self.reply(["id": id, "ok": false, "code": f.code, "msg": f.msg])
                }
            }
        }
    }

    private func reply(_ o: [String: Any]) {
        guard let json = try? JSONSerialization.data(withJSONObject: o),
              let quoted = try? JSONSerialization.data(withJSONObject: String(decoding: json, as: UTF8.self), options: .fragmentsAllowed) else { return }
        let js = "CrateNative.onmessage({data:\(String(decoding: quoted, as: UTF8.self))})"
        DispatchQueue.main.async { self.screen?.web.evaluateJavaScript(js, completionHandler: nil) }
    }

    private func run(_ op: String, _ m: [String: Any]) throws -> Any? {
        let fm = FileManager.default
        switch op {
        case "os.home": return Host.home
        case "perm.state": return true
        case "os.volumes":
            let names = lock.withLock { links.keys.sorted() }
            return [["name": "Choose from Files…", "path": "", "pick": true]] + names.map { ["name": $0, "path": Host.linked + "/" + $0] as [String: Any] }
        default: break
        }
        let path = m["p"] as? String ?? ""
        if op == "fs.readdir", Host.clean(path) == "/" || Host.clean(path) == Host.linked {
            return Host.clean(path) == "/" ? [["Crate", "d"], ["Folders", "d"]] : lock.withLock { links.keys.sorted().map { [$0, "d"] } }
        }
        if op == "fs.exists" { return (try? real(path)).map { fm.fileExists(atPath: $0.path) } ?? false }
        let url = try real(path)
        switch op {
        case "shell.show":
            var dir: ObjCBool = false
            guard fm.fileExists(atPath: url.path, isDirectory: &dir) else { throw Failure("ENOENT", "no such file: \(path)") }
            DispatchQueue.main.async { self.screen?.show(url, folder: dir.boolValue) }
            return nil
        case "fs.readdir":
            return try fm.contentsOfDirectory(at: url, includingPropertiesForKeys: [.isDirectoryKey]).map { f -> [String] in
                let n = f.lastPathComponent
                // A file still in iCloud is listed as .name.icloud on older systems; reading it fetches it.
                if n.hasPrefix("."), n.hasSuffix(".icloud") { return [String(n.dropFirst().dropLast(7)), "f"] }
                return [n, (try? f.resourceValues(forKeys: [.isDirectoryKey]).isDirectory) == true ? "d" : "f"]
            }
        case "fs.stat":
            let a = try fm.attributesOfItem(atPath: url.path), dir = a[.type] as? FileAttributeType == .typeDirectory
            return ["size": a[.size] as? Int ?? 0, "mtimeMs": ((a[.modificationDate] as? Date)?.timeIntervalSince1970 ?? 0) * 1000, "isFile": !dir, "isDirectory": dir, "isSymbolicLink": false]
        case "fs.mkdir":
            try fm.createDirectory(at: url, withIntermediateDirectories: m["recursive"] as? Bool == true)
            return nil
        case "fs.tmp":
            let name = ".crate-\(UUID().uuidString).tmp"
            guard fm.createFile(atPath: url.deletingLastPathComponent().appendingPathComponent(name).path, contents: nil) else { throw Failure("ENOENT", "can't write in the folder of \(path)") }
            return (path as NSString).deletingLastPathComponent + "/" + name
        case "fs.append":
            guard let d = Data(base64Encoded: m["d"] as? String ?? "") else { throw Failure("EINVAL", "bad data") }
            if !fm.fileExists(atPath: url.path) { fm.createFile(atPath: url.path, contents: nil) }
            let h = try FileHandle(forWritingTo: url)
            defer { try? h.close() }
            try h.seekToEnd()
            try h.write(contentsOf: d)
            return nil
        case "fs.rename":
            let to = try real(m["to"] as? String ?? "")
            guard Darwin.rename(url.path, to.path) == 0 else { throw POSIXError(POSIXErrorCode(rawValue: errno) ?? .EIO) }
            return nil
        case "fs.rm":
            guard Host.clean(path).split(separator: "/").count > (Host.clean(path).hasPrefix(Host.linked) ? 2 : 1) else { throw Failure("EPERM", "won't delete \(path)") }
            var dir: ObjCBool = false
            guard fm.fileExists(atPath: url.path, isDirectory: &dir) else {
                if m["force"] as? Bool == true { return nil }
                throw Failure("ENOENT", "no such file: \(path)")
            }
            if dir.boolValue, m["recursive"] as? Bool != true { throw Failure("EISDIR", "is a folder: \(path)") }
            try fm.removeItem(at: url)
            return nil
        default: throw Failure("ENOSYS", "\(op) isn't available on iPhone")
        }
    }

    private func read(_ path: String) throws -> Data {
        let url = try real(path)
        var out: Result<Data, Error> = .failure(Failure("EIO", "can't read \(path)")), refused: NSError?
        // Coordinated, so a sound that is still in iCloud Drive is downloaded first.
        NSFileCoordinator().coordinate(readingItemAt: url, options: .withoutChanges, error: &refused) { u in
            out = Result {
                let size = try FileManager.default.attributesOfItem(atPath: u.path)[.size] as? Int ?? 0
                if size > Host.maxRead { throw Failure("EFBIG", "too big to open: \(u.lastPathComponent)") }
                return try Data(contentsOf: u)
            }
        }
        if let refused { throw refused }
        return try out.get()
    }

    // ---------- paths ----------
    private static func clean(_ p: String) -> String {
        let p = p == "~" || p.hasPrefix("~/") ? home + p.dropFirst() : p.hasPrefix("/") ? p : home + "/" + p
        var out: [Substring] = []
        for s in p.split(separator: "/") { if s == ".." { _ = out.popLast() } else if s != "." { out.append(s) } }
        return "/" + out.joined(separator: "/")
    }

    private func real(_ p: String) throws -> URL {
        guard !p.isEmpty, !p.contains("\0") else { throw Failure("EINVAL", "bad path") }
        let parts = Host.clean(p).split(separator: "/").map(String.init)
        if parts.first == "Crate" { return parts.dropFirst().reduce(documents) { $0.appendingPathComponent($1) } }
        if parts.first == "Folders", parts.count > 1, let base = lock.withLock({ links[parts[1]] }) { return parts.dropFirst(2).reduce(base) { $0.appendingPathComponent($1) } }
        throw Failure("ENOENT", "no such file: \(p)")
    }

    // ---------- folders picked in Files ----------
    private func open(_ url: URL, as name: String) {
        _ = url.startAccessingSecurityScopedResource()   // kept open while Crate runs
        lock.withLock { links[name] = url }
    }

    private func remember(_ url: URL, as name: String) {
        guard let data = try? url.bookmarkData() else { return }
        var all = UserDefaults.standard.dictionary(forKey: "folders") ?? [:]
        all[name] = data
        UserDefaults.standard.set(all, forKey: "folders")
    }

    private func link(_ url: URL) -> String {
        if let had = lock.withLock({ links.first { $0.value.standardizedFileURL == url.standardizedFileURL }?.key }) { return Host.linked + "/" + had }
        let base = url.lastPathComponent
        var name = base, n = 2
        while lock.withLock({ links[name] != nil }) { name = "\(base) \(n)"; n += 1 }
        open(url, as: name)
        remember(url, as: name)
        return Host.linked + "/" + name
    }

    // ---------- errors, named as the page expects ----------
    private static func failure(_ e: Error) -> Failure {
        if let f = e as? Failure { return f }
        let n = e as NSError
        if n.domain == NSPOSIXErrorDomain { return Failure(["ENOENT", "EACCES", "EEXIST", "ENOTDIR", "EISDIR", "ENOSPC", "EPERM"].first { posix[$0] == n.code } ?? "EIO", n.localizedDescription) }
        if let under = n.userInfo[NSUnderlyingErrorKey] as? NSError, under.domain == NSPOSIXErrorDomain { return failure(under) }
        switch n.code {
        case NSFileNoSuchFileError, NSFileReadNoSuchFileError: return Failure("ENOENT", n.localizedDescription)
        case NSFileReadNoPermissionError, NSFileWriteNoPermissionError: return Failure("EACCES", n.localizedDescription)
        case NSFileWriteOutOfSpaceError: return Failure("ENOSPC", n.localizedDescription)
        case NSFileWriteFileExistsError: return Failure("EEXIST", n.localizedDescription)
        default: return Failure("EIO", n.localizedDescription)
        }
    }
    private static let posix: [String: Int] = ["ENOENT": Int(ENOENT), "EACCES": Int(EACCES), "EEXIST": Int(EEXIST), "ENOTDIR": Int(ENOTDIR), "EISDIR": Int(EISDIR), "ENOSPC": Int(ENOSPC), "EPERM": Int(EPERM)]
}

extension UIColor {
    convenience init?(hex: String) {
        guard hex.count == 7, hex.hasPrefix("#"), let v = Int(hex.dropFirst(), radix: 16) else { return nil }
        self.init(red: CGFloat(v >> 16 & 255) / 255, green: CGFloat(v >> 8 & 255) / 255, blue: CGFloat(v & 255) / 255, alpha: 1)
    }
}

#if DEBUG
/// Runs ios/smoke.js inside the page when simulator-test.js asks for it. Not in the released app.
enum Smoke {
    private static var ran = false
    static func run(_ web: WKWebView) {
        let env = ProcessInfo.processInfo.environment
        guard !ran, let path = env["CRATE_SMOKE"], let js = try? String(contentsOfFile: path, encoding: .utf8) else { return }
        ran = true
        web.callAsyncJavaScript(js, arguments: ["phase": env["CRATE_PHASE"] ?? "1"], in: nil, in: .page) { r in
            if case .failure(let e) = r { print("IOS APP FAILED \((e as NSError).userInfo)"); fflush(stdout); exit(1) }
        }
    }
}
#endif
