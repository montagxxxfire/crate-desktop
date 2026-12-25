import UIKit
import UniformTypeIdentifiers
import WebKit

@main
final class AppDelegate: UIResponder, UIApplicationDelegate {}

final class SceneDelegate: UIResponder, UIWindowSceneDelegate {
    var window: UIWindow?
    func scene(_ scene: UIScene, willConnectTo session: UISceneSession, options: UIScene.ConnectionOptions) {
        guard let scene = scene as? UIWindowScene else { return }
        let w = UIWindow(windowScene: scene)
        w.rootViewController = CrateController()
        w.makeKeyAndVisible()
        window = w
    }
}

/// One screen: Crate's page in a web view, with Host answering its calls.
final class CrateController: UIViewController, WKNavigationDelegate, WKUIDelegate, UIDocumentPickerDelegate {
    private(set) var web: WKWebView!
    private var host: Host!
    private var picked: ((URL?) -> Void)?

    override var preferredStatusBarStyle: UIStatusBarStyle { .lightContent }

    override func viewDidLoad() {
        super.viewDidLoad()
        view.backgroundColor = UIColor(named: "Launch")
        host = Host(screen: self)
        let c = WKWebViewConfiguration()
        c.setURLSchemeHandler(host, forURLScheme: Host.scheme)
        c.userContentController.add(host, name: "crate")
        c.mediaTypesRequiringUserActionForPlayback = []
        c.allowsInlineMediaPlayback = true
        web = WKWebView(frame: view.bounds, configuration: c)
        web.navigationDelegate = self
        web.uiDelegate = self
        web.isOpaque = false
        web.backgroundColor = .clear
        web.scrollView.backgroundColor = .clear
        web.scrollView.bounces = false
        web.scrollView.contentInsetAdjustmentBehavior = .never
        web.allowsLinkPreview = false
        #if DEBUG
        web.isInspectable = true
        #endif
        web.translatesAutoresizingMaskIntoConstraints = false
        view.addSubview(web)
        let safe = view.safeAreaLayoutGuide
        NSLayoutConstraint.activate([
            web.topAnchor.constraint(equalTo: safe.topAnchor), web.leadingAnchor.constraint(equalTo: safe.leadingAnchor),
            web.trailingAnchor.constraint(equalTo: safe.trailingAnchor), web.bottomAnchor.constraint(equalTo: safe.bottomAnchor)
        ])
        // The page needs nothing from the internet, so it gets nothing.
        let rules = #"[{"trigger":{"url-filter":"^(https?|wss?)://"},"action":{"type":"block"}}]"#
        WKContentRuleListStore.default().compileContentRuleList(forIdentifier: "offline", encodedContentRuleList: rules) { [weak self] list, _ in
            guard let self else { return }
            if let list { self.web.configuration.userContentController.add(list) }
            self.web.load(URLRequest(url: Host.start))
        }
    }

    // ---------- the page ----------
    func webView(_ webView: WKWebView, decidePolicyFor action: WKNavigationAction, decisionHandler: @escaping (WKNavigationActionPolicy) -> Void) {
        guard let url = action.request.url else { decisionHandler(.cancel); return }
        if url.scheme == Host.scheme || url.scheme == "about" || url.scheme == "blob" { decisionHandler(.allow); return }
        if url.scheme == "https" { UIApplication.shared.open(url) }
        decisionHandler(.cancel)
    }

    /// iOS took the page's memory back: open it again.
    func webViewWebContentProcessDidTerminate(_ webView: WKWebView) { host.forgetTasks(); webView.load(URLRequest(url: Host.start)) }

    #if DEBUG
    func webView(_ webView: WKWebView, didFinish navigation: WKNavigation!) { Smoke.run(webView) }
    #endif

    func webView(_ webView: WKWebView, runJavaScriptAlertPanelWithMessage message: String, initiatedByFrame frame: WKFrameInfo, completionHandler: @escaping () -> Void) {
        let a = UIAlertController(title: nil, message: message, preferredStyle: .alert)
        a.addAction(UIAlertAction(title: "OK", style: .default) { _ in completionHandler() })
        present(a, animated: true)
    }

    func webView(_ webView: WKWebView, runJavaScriptConfirmPanelWithMessage message: String, initiatedByFrame frame: WKFrameInfo, completionHandler: @escaping (Bool) -> Void) {
        let a = UIAlertController(title: nil, message: message, preferredStyle: .alert)
        a.addAction(UIAlertAction(title: "Cancel", style: .cancel) { _ in completionHandler(false) })
        a.addAction(UIAlertAction(title: "OK", style: .default) { _ in completionHandler(true) })
        present(a, animated: true)
    }

    func webView(_ webView: WKWebView, runJavaScriptTextInputPanelWithPrompt prompt: String, defaultText: String?, initiatedByFrame frame: WKFrameInfo, completionHandler: @escaping (String?) -> Void) {
        let a = UIAlertController(title: nil, message: prompt, preferredStyle: .alert)
        a.addTextField { $0.text = defaultText }
        a.addAction(UIAlertAction(title: "Cancel", style: .cancel) { _ in completionHandler(nil) })
        a.addAction(UIAlertAction(title: "OK", style: .default) { [weak a] _ in completionHandler(a?.textFields?.first?.text ?? "") })
        present(a, animated: true)
    }

    // ---------- Files and sharing ----------
    func pickFolder(_ done: @escaping (URL?) -> Void) {
        picked?(nil)
        picked = done
        let p = UIDocumentPickerViewController(forOpeningContentTypes: [.folder])
        p.delegate = self
        present(p, animated: true)
    }

    func documentPicker(_ controller: UIDocumentPickerViewController, didPickDocumentsAt urls: [URL]) { picked?(urls.first); picked = nil }
    func documentPickerWasCancelled(_ controller: UIDocumentPickerViewController) { picked?(nil); picked = nil }

    func show(_ url: URL, folder: Bool) {
        if folder {
            if var c = URLComponents(url: url, resolvingAgainstBaseURL: false) { c.scheme = "shareddocuments"; if let u = c.url { UIApplication.shared.open(u) } }
            return
        }
        let s = UIActivityViewController(activityItems: [url], applicationActivities: nil)
        if let p = s.popoverPresentationController {   // iPad
            p.sourceView = view
            p.sourceRect = CGRect(x: view.bounds.midX, y: view.bounds.maxY - 120, width: 1, height: 1)
        }
        if presentedViewController == nil { present(s, animated: true) }
    }
}
