import Foundation

enum TimingCompiler {
    static func compile(_ ms:[Int]) throws -> [String] {
        func fail(_ reason:String) -> NSError {
            NSError(domain:"Qennel.Timing",code:1,userInfo:[NSLocalizedDescriptionKey:reason])
        }
        guard ms.count==3,(400...4900).contains(ms[0]),(1500...5000).contains(ms[1]),
              (1800...8000).contains(ms[2]),ms[0]+100<=ms[1],ms[1]+300<=ms[2],
              let kit=Bundle.main.resourceURL?.appendingPathComponent("TimingKit")
        else { throw fail("invalid timing settings") }
        let fm=FileManager.default, tmp=fm.temporaryDirectory.appendingPathComponent(UUID().uuidString)
        try fm.createDirectory(at:tmp,withIntermediateDirectories:false,attributes:[.posixPermissions:0o700])
        defer {try? fm.removeItem(at:tmp)}
        let p=Process(), pipe=Pipe()
        p.executableURL=URL(fileURLWithPath:"/opt/homebrew/bin/python3.14")
        p.arguments=["-IB",kit.appendingPathComponent("build.py").path]+ms.map(String.init)+[tmp.path]
        p.standardOutput=pipe;p.standardError=pipe
        p.environment=["PATH":"/usr/bin:/bin","HOME":fm.homeDirectoryForCurrentUser.path,"TMPDIR":tmp.path]
        try p.run()
        let log=pipe.fileHandleForReading.readDataToEndOfFile()
        p.waitUntilExit()
        guard p.terminationStatus==0 else {throw fail(String(decoding:log.suffix(480),as:UTF8.self))}
        return try ["browser","fxpresets","library"].map { id in
            let b=try Data(contentsOf:tmp.appendingPathComponent(id+".knl"))
            guard (144...1048576).contains(b.count) else {throw fail("invalid knl size")}
            return b.base64EncodedString()
        }
    }
}
