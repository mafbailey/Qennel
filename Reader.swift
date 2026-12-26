import Cocoa
import WebKit

// The remote document has its own WebKit configuration and no native message handlers.
final class FieldGuide {
    private let guides = [GuidePage(knls:false), GuidePage(knls:true)]
    private var current = 0
    func show(in shell:WKWebView, command:String) {
        let next = (command == "knls" || command.hasPrefix("knl-")) ? 1 : (command == "field" || command.hasPrefix("ref-") ? 0 : current)
        if next != current {
            guides[current].show(in:shell,command:"hide")
            current=next
        }
        guides[current].show(in:shell,command:command)
    }
}

private final class GuidePage: NSObject, WKNavigationDelegate {
    private let knls:Bool
    private let home:URL
    init(knls:Bool){
        self.knls=knls
        home=knls ? URL(string:"https://nicolasfpauly.github.io/Qennel/knl/")! : Self.fieldURL
        super.init()
    }
    static let fieldURL = URL(string:"https://hk-original-guide-nfp-34.nicolasfpauly.chatgpt.site/")!
    private weak var shell: WKWebView?
    private var page: WKWebView?
    private var request: URLSessionDataTask?
    private var pending = ""
    private var active = false
    private var ready = false
    private var cache: URL {
        FileManager.default.urls(for:.cachesDirectory,in:.userDomainMask)[0]
          .appendingPathComponent("design.nfp.Qennel/field-guide.html")
    }

    func show(in shell: WKWebView, command: String) {
        self.shell = shell
        active = command != "hide"
        guard active else {
            if page?.isHidden == false { shell.window?.makeFirstResponder(shell) }
            page?.isHidden = true
            return
        }
        if knls, command.range(of:"^knl-[a-z0-9-]+$",options:.regularExpression) != nil {pending=String(command.dropFirst(4))}
        if command.hasPrefix("ref-"), command.range(of:"^ref-[a-z0-9-]+$", options:.regularExpression) != nil { pending=command }
        if command == "find" { find(); return }
        if command == "index" { pending=knls ? "plugins" : "index" }
        if page == nil { create(in:shell) }
        if ready && command != "retry" {
            page?.isHidden=false
            shell.evaluateJavaScript("guideStatus(false,true)")
            navigate()
        } else if request == nil && page?.isLoading != true { fetch() }
    }

    private func create(in shell:WKWebView) {
        let cfg=WKWebViewConfiguration()
        cfg.websiteDataStore = .nonPersistent()
        let root=Bundle.main.resourceURL!
        let faces=(try? String(contentsOf:root.appendingPathComponent("field-guide.css"),encoding:.utf8)) ?? ""
        let css=(try? String(contentsOf:root.appendingPathComponent("Reader.css"),encoding:.utf8)) ?? ""
        let styles=faces.replacingOccurrences(of:"font-family: te;",with:"font-family: qennel;")+css
        let json=String(decoding:try! JSONEncoder().encode(styles),as:UTF8.self)
        let js="""
        const style=document.createElement('style');
        style.textContent=\(json);
        document.head.appendChild(style);
        document.addEventListener('keydown',e=>{
          if(e.metaKey&&e.key==='f'){
            e.preventDefault();
            if(!document.querySelector('dialog[open]'))document.getElementById('find')?.click();
          }
        });
        """
        cfg.userContentController.addUserScript(WKUserScript(source:js,injectionTime:.atDocumentEnd,forMainFrameOnly:true,in:.defaultClient))
        let web=WKWebView(frame:NSRect(x:0,y:0,width:shell.bounds.width,height:max(0,shell.bounds.height-103)),configuration:cfg)
        web.navigationDelegate=self
        web.autoresizingMask=[.width,.height]
        web.isHidden=true
        web.allowsBackForwardNavigationGestures=true
        shell.superview?.addSubview(web)
        page=web
    }

    private func fetch() {
        shell?.evaluateJavaScript("guideStatus(false)")
        if knls {
            guard let file=Bundle.main.url(forResource:"knls",withExtension:"html"),
                  let content=try? String(contentsOf:file,encoding:.utf8) else {failed();return}
            page?.loadSimulatedRequest(URLRequest(url:home),responseHTML:content)
            return
        }
        let req=URLRequest(url:Self.fieldURL,cachePolicy:.reloadIgnoringLocalCacheData,timeoutInterval:18)
        request=URLSession.shared.dataTask(with:req){[weak self] data,response,_ in
            guard let self=self else{return}
            var document:String?
            if let http=response as? HTTPURLResponse,http.statusCode==200,http.url==Self.fieldURL,
               let bytes=data,let html=String(data:bytes,encoding:.utf8),
               html.contains("id=\"index\""),html.contains("id=\"find\""),html.contains("</html>"){
                document=html
                try? FileManager.default.createDirectory(at:self.cache.deletingLastPathComponent(),withIntermediateDirectories:true)
                try? bytes.write(to:self.cache,options:.atomic)
            } else { document=try? String(contentsOf:self.cache,encoding:.utf8) }
            let content=document
            DispatchQueue.main.async {
                self.request=nil
                guard let content=content else {self.failed();return}
                self.page?.loadSimulatedRequest(URLRequest(url:Self.fieldURL),responseHTML:content)
            }
        }
        request?.resume()
    }
    private func navigate(){
        guard !pending.isEmpty,let page=page else{return}
        let anchor=pending
        pending=""
        page.callAsyncJavaScript("document.querySelector('dialog[open]')?.close();if(location.hash==='#'+id)document.getElementById(id)?.scrollIntoView();else location.hash=id",arguments:["id":anchor],in:nil,in:.page,completionHandler:nil)
    }
    func find(){
        page?.evaluateJavaScript("if(!document.querySelector('dialog[open]'))document.getElementById('find')?.click()")
    }
    private func failed(){
        ready=false
        page?.isHidden=true
        if active { shell?.evaluateJavaScript("guideStatus(true)") }
    }
    func webView(_ webView:WKWebView,didFinish navigation:WKNavigation!){
        ready=true
        webView.isHidden = !active
        if active { shell?.evaluateJavaScript("guideStatus(false,true)") }
        navigate()
    }
    func webView(_ webView:WKWebView,didFail navigation:WKNavigation!,withError error:Error){failed()}
    func webView(_ webView:WKWebView,didFailProvisionalNavigation navigation:WKNavigation!,withError error:Error){failed()}
    func webViewWebContentProcessDidTerminate(_ webView:WKWebView){failed()}
    func webView(_ webView:WKWebView,decidePolicyFor action:WKNavigationAction,decisionHandler:@escaping(WKNavigationActionPolicy)->Void){
        guard let url=action.request.url else{return decisionHandler(.cancel)}
        if action.targetFrame?.isMainFrame==true && url.absoluteString.split(separator:"#").first.map(String.init)==home.absoluteString {
            return decisionHandler(.allow)
        }
        if action.navigationType == .linkActivated && url.scheme=="https" { NSWorkspace.shared.open(url) }
        decisionHandler(.cancel)
    }
}
