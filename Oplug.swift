import Foundation
import CryptoKit

// Only the public catalogue and its listed binary endpoints. No browser session.
final class OplugRedirects: NSObject, URLSessionTaskDelegate {
    func urlSession(_ session: URLSession, task: URLSessionTask,
                    willPerformHTTPRedirection response: HTTPURLResponse, newRequest request: URLRequest,
                    completionHandler: @escaping (URLRequest?) -> Void) {
        guard let url = request.url, url.scheme == "https", url.port == nil,
              url.user == nil, url.password == nil,
              ["oplug1.dev","github.com","objects.githubusercontent.com","raw.githubusercontent.com",
               "release-assets.githubusercontent.com"].contains(url.host ?? "") else {
            return completionHandler(nil)
        }
        completionHandler(request)
    }
}

actor OplugStore {
    static let shared = OplugStore()
    private let session: URLSession
    private var catalog: String?
    private var tag: String?
    private var files = [String:(size:Int, hash:String)]()

    init() {
        let config = URLSessionConfiguration.ephemeral
        config.httpShouldSetCookies = false
        config.httpCookieStorage = nil
        config.urlCredentialStorage = nil
        config.urlCache = nil
        config.timeoutIntervalForResource = 45
        session = URLSession(configuration:config, delegate:OplugRedirects(), delegateQueue:nil)
    }

    func fetch(_ key:String) async throws -> String {
        let listing = key == "catalog"
        let file = files[key]
        guard listing || file != nil, let url = URL(string:listing ? "https://oplug1.dev/api/v1/catalog" : key)
        else {throw Problem("refresh oplug and try again.")}
        var req = URLRequest(url:url)
        if listing, let tag {req.setValue(tag,forHTTPHeaderField:"If-None-Match")}
        let (stream,response) = try await session.bytes(for:req)
        let status = (response as? HTTPURLResponse)?.statusCode
        if listing, status == 304, let catalog {return catalog}
        guard status == 200 else {throw Problem(status == 429 ? "oplug is busy. retry in a minute." : "oplug request failed · \(status ?? 0)")}
        let limit = file?.size ?? 8*1024*1024
        var data = Data()
        for try await byte in stream {
            guard data.count < limit else {throw Problem("unexpected oplug file size.")}
            data.append(byte)
        }
        if let file {
            guard file.size == data.count, SHA256.hash(data:data).map({String(format:"%02x",$0)}).joined() == file.hash
            else {throw Problem("oplug checksum mismatch. nothing queued.")}
            return data.base64EncodedString()
        }
        guard let obj = try JSONSerialization.jsonObject(with:data) as? Obj, obj["ok"] as? Bool == true,
              let plugins = obj["plugins"] as? [Obj],let text = String(data:data,encoding:.utf8)
        else {throw Problem("invalid oplug catalogue.")}
        var allowed = [String:(size:Int,hash:String)]()
        for p in plugins {
            guard let latest = p["latest_version"] as? String, let releases = p["releases"] as? [Obj],
                  let release = releases.first(where:{$0["version"] as? String == latest && $0["withdrawn"] as? Bool == false}),
                  let items = release["files"] as? [Obj] else {continue}
            for item in items {
                guard let path = item["download_url"] as? String,
                      path.range(of:"^https://oplug1[.]dev/d/[0-9]+/[^/?#]+$",options:.regularExpression) != nil,
                      let name = item["filename"] as? String,URL(string:path)?.lastPathComponent == name,
                      let format = item["format"] as? String,["knl","opmod"].contains(format),
                      name.lowercased().hasSuffix("."+format),
                      let size = item["size"] as? Int,size > 0,size <= (format == "knl" ? 1048576 : 8388608),
                      let hash = item["sha256"] as? String,hash.count == 64 else {continue}
                allowed[path] = (size,hash.lowercased())
            }
        }
        tag = (response as? HTTPURLResponse)?.value(forHTTPHeaderField:"ETag")
        files = allowed
        catalog = text
        return text
    }
}
