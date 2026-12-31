import Accelerate
import Cocoa
import AVFoundation
import SQLite3
import UniformTypeIdentifiers

// Paths accepted by the bridge are opaque handles into the last disk scan.
struct DiskAudio {
    let url:URL, group:String, size:Int, date:Date, frames:Int, rate:Double
    var loop:Bool { group=="loops" }
    init(_ u:URL,_ kind:String)throws {
        url=u;group=kind
        let a=try u.resourceValues(forKeys:[.fileSizeKey,.contentModificationDateKey,.isRegularFileKey,.isSymbolicLinkKey])
        guard a.isRegularFile==true,a.isSymbolicLink==false,let n=a.fileSize,n>0,n<160_000_000,let d=a.contentModificationDate else{throw Problem("invalid audio file")}
        size=n;date=d
        if kind=="loops" {
            let h=try FileHandle(forReadingFrom:u);defer{try? h.close()}
            let b=try h.read(upToCount:12) ?? Data()
            try ensure(b.count==12 && b.prefix(4)==Data("LOP1".utf8),"unknown loop format")
            frames=b[4..<8].reversed().reduce(0){$0*256+Int($1)}
            rate=44100
            try ensure(frames>0 && frames<=0xf23fa0 && n==44+512*8+frames*8+4,"invalid loop size")
        } else {
            let f=try AVAudioFile(forReading:u)
            frames=Int(f.length);rate=f.processingFormat.sampleRate
            try ensure(frames>0 && rate>=8000 && rate<=192000 && frames<=Int(rate)*600 && (1...2).contains(f.processingFormat.channelCount),"unsupported audio")
            if kind=="tape" {try ensure(rate==44100 && f.processingFormat.channelCount==1,"unexpected tape format")}
        }
    }
    func check()throws {
        let a=try URL(fileURLWithPath:url.path).resourceValues(forKeys:[.isSymbolicLinkKey,.fileSizeKey,.contentModificationDateKey])
        try ensure(a.isSymbolicLink==false && a.fileSize==size && a.contentModificationDate==date,"file changed. refresh the disk.")
    }
    func pcm(_ start:Int,_ count:Int)throws -> Data {
        try ensure(start>=0 && start<frames && count>0 && count<=2_000_000,"invalid playback range")
        let n=min(count,frames-start)
        var out=[Int16](repeating:0,count:n)
        if loop {
            let f=try FileHandle(forReadingFrom:url);defer{try? f.close()}
            var base=start/4096*4096
            try f.seek(toOffset:UInt64(4140+8*base))
            while base<start+n {
                let stride=min(4096,frames-base)
                let b=try f.read(upToCount:stride*8) ?? Data()
                try ensure(b.count==stride*8,"incomplete loop")
                b.withUnsafeBytes{ raw in
                    let s=raw.bindMemory(to:Int16.self)
                    for i in max(base,start)..<min(base+stride,start+n) {
                        let j=i-base
                        let sum=Int(s[j])+Int(s[j+stride])+Int(s[j+2*stride])+Int(s[j+3*stride])
                        out[i-start]=Int16(clamping:sum/2)
                    }
                }
                base+=stride
            }
        } else {
            let f=try AVAudioFile(forReading:url)
            guard let buf=AVAudioPCMBuffer(pcmFormat:f.processingFormat,frameCapacity:AVAudioFrameCount(n)),let p=buf.floatChannelData else{throw Problem("unsupported audio format")}
            f.framePosition=AVAudioFramePosition(start)
            try f.read(into:buf,frameCount:AVAudioFrameCount(n))
            try ensure(buf.frameLength==n,"incomplete audio")
            let stereo=f.processingFormat.channelCount==2
            for i in 0..<n {
                let x=stereo ? (p[0][i]+p[1][i])*0.5 : p[0][i]
                if x.isFinite {out[i]=Int16(max(-32768,min(32767,x*32768)))}
            }
        }
        return out.withUnsafeBytes{Data($0)}
    }
}

// Only the serial disk queue touches these files. One replaceable cache per
// lane, with no PCM or file paths. The OP-1 may reuse FAT modification dates.
private struct TapeEnvelope: Codable {
    let version:Int, frames:Int, bytes:Int, modified:Date, layout:[[Int]]
    let mount:String
    var peaks:Data
}

private final class TapePeaks {
    static let strideFrames=256, block=1024
    private let url:URL?
    private let audio:DiskAudio
    private var record:TapeEnvelope
    private var ranges=[Range<Int>]()
    private var next=0
    private var preview:Data?
    private(set) var framesRead=0
    private static let boot:String = {
        var size=0
        guard sysctlbyname("kern.bootsessionuuid",nil,&size,nil,0)==0,size>1 else{return UUID().uuidString}
        var bytes=[CChar](repeating:0,count:size)
        guard sysctlbyname("kern.bootsessionuuid",&bytes,&size,nil,0)==0 else{return UUID().uuidString}
        return String(cString:bytes)
    }()
    static func folder()->URL? {
        guard let root=fm.urls(for:.cachesDirectory,in:.userDomainMask).first else{return nil}
        let dir=root.appendingPathComponent("design.nfp.Qennel/TapePeaks-v1",isDirectory:true)
        guard !dir.resolvingSymlinksInPath().path.hasPrefix("/Volumes/") else{return nil}
        do{try fm.createDirectory(at:dir,withIntermediateDirectories:true);return dir}catch{return nil}
    }
    init(_ f:DiskAudio,lane:Int,clips:[[Int]]?,mount:UInt64,folder:URL?,force:Bool){
        audio=f
        let url=folder?.appendingPathComponent("track-\(lane+1).plist")
        self.url=url
        let layout=clips?.filter{$0[1]==lane}.sorted{$0[2]<$1[2]} ?? [[-1,lane,0,f.frames]]
        let stride=Self.strideFrames
        let bins=(f.frames+stride-1)/stride
        record=TapeEnvelope(version:1,frames:f.frames,bytes:f.size,modified:f.date,layout:layout,
                            mount:"\(Self.boot)-\(mount)",peaks:Data(count:bins*2))
        // Coalesce adjacent bins, then split long audio into ~6 s reads.
        var spans=[Range<Int>]()
        for c in layout {
            let lo=c[2]/stride,hi=(c[3]+stride-1)/stride
            if let last=spans.last,lo<=last.upperBound {
                spans[spans.count-1]=last.lowerBound..<max(hi,last.upperBound)
            }else{spans.append(lo..<hi)}
        }
        for span in spans {
            var lo=span.lowerBound
            while lo<span.upperBound {
                let hi=min(lo+Self.block,span.upperBound)
                ranges.append(lo..<hi);lo=hi
            }
        }
        guard !force,let url=url,let info=try? url.resourceValues(forKeys:[.fileSizeKey,.isSymbolicLinkKey]),
              info.isSymbolicLink==false,(info.fileSize ?? Int.max)<2_000_000,
              let bytes=try? Data(contentsOf:url),let saved=try? PropertyListDecoder().decode(TapeEnvelope.self,from:bytes),
              saved.version==record.version,saved.layout==layout,saved.frames==f.frames,
              saved.bytes==f.size,saved.modified==f.date,saved.peaks.count==bins*2 else{return}
        // A new USB mount must revalidate the audio even if the index is identical.
        preview=saved.peaks
        if saved.mount==record.mount {record=saved;next=ranges.count}
    }
    func step()throws -> Obj {
        let lo:Int,part:Data
        if let old=preview {
            lo=0;part=old;preview=nil
        }else if next<ranges.count{
            let range=ranges[next],stride=Self.strideFrames
            lo=range.lowerBound
            let start=lo*stride,count=min(audio.frames,range.upperBound*stride)-start
            let file=try AVAudioFile(forReading:audio.url)
            guard let buffer=AVAudioPCMBuffer(pcmFormat:file.processingFormat,frameCapacity:AVAudioFrameCount(count)),
                  let samples=buffer.floatChannelData?[0] else{throw Problem("invalid tape format")}
            file.framePosition=AVAudioFramePosition(start)
            try file.read(into:buffer,frameCount:AVAudioFrameCount(count))
            try ensure(Int(buffer.frameLength)==count,"incomplete tape read")
            framesRead+=count
            var chunk=Data(capacity:range.count*2)
            for i in 0..<range.count {
                var peak:Float=0
                vDSP_maxv(samples+i*stride,1,&peak,vDSP_Length(min(stride,count-i*stride)))
                let v=peak.isFinite ? Int(max(0,min(1,peak))*32767):0
                chunk.append(UInt8(v&255));chunk.append(UInt8(v>>8))
            }
            part=chunk
            record.peaks.replaceSubrange((lo*2)..<(range.upperBound*2),with:part)
            next+=1
            if next==ranges.count,let url=url {
                try audio.check()
                let encoder=PropertyListEncoder();encoder.outputFormat = .binary
                if let bytes=try? encoder.encode(record){try? bytes.write(to:url,options:.atomic)}
            }
        }else{lo=0;part=Data()}
        return ["bin":lo,"peaks":part.base64EncodedString(),"done":next==ranges.count,
                "progress":Double(next)/Double(max(1,ranges.count))]
    }
}

struct TapeIndex {
    var clips=[[Int]](), markers=[Int]()
    init(_ file:URL,_ lengths:[Int])throws {
        let attr=try file.resourceValues(forKeys:[.fileSizeKey,.isRegularFileKey,.isSymbolicLinkKey])
        try ensure(attr.isRegularFile==true && attr.isSymbolicLink==false && (attr.fileSize ?? Int.max)<=8_388_608,"invalid tape.db")
        let copy=fm.temporaryDirectory.appendingPathComponent(UUID().uuidString)
        try Data(contentsOf:file).write(to:copy,options:.withoutOverwriting)
        defer{try? fm.removeItem(at:copy)}
        var db:OpaquePointer?
        defer{sqlite3_close(db)}
        try ensure(sqlite3_open_v2(copy.path,&db,SQLITE_OPEN_READONLY,nil)==SQLITE_OK,"cannot read tape.db")
        sqlite3_exec(db,"PRAGMA trusted_schema=OFF",nil,nil,nil)
        func query(_ sql:String)throws -> [[Int]] {
            var st:OpaquePointer?
            defer{sqlite3_finalize(st)}
            try ensure(sqlite3_prepare_v2(db,sql,-1,&st,nil)==SQLITE_OK,"unknown tape.db schema")
            var rows=[[Int]]()
            while true {
                let code=sqlite3_step(st)
                if code==SQLITE_DONE{return rows}
                try ensure(code==SQLITE_ROW && rows.count<4096,"invalid tape index")
                rows.append((0..<sqlite3_column_count(st)).map{Int(sqlite3_column_int64(st,$0))})
            }
        }
        clips=try query("select id,ch,start,stop from clips order by ch,start limit 4097")
        for c in clips {try ensure(lengths.indices.contains(c[1]) && c[2]>=0 && c[3]>c[2] && c[3]<=lengths[c[1]],"invalid clip range")}
        markers=(try? query("select loop,loop_in,loop_out,pos,track from tape limit 1").first) ?? []
    }
}

final class DiskMedia {
    static let shared=DiskMedia()
    private let work=DispatchQueue(label:"qennel.disk")
    private var key:UInt64?, items=[String:DiskAudio](), tracks=[String](), index:TapeIndex?
    private var waves=[String:TapePeaks]()
    private var folders=Set<String>()
    private let types=["clips","loops","recordings","files"]
    private func clear(){waves.removeAll();key=nil;folders.removeAll();items.removeAll();tracks=[];index=nil}
    private func drive()->Volume? {
        let all=Volume.all().filter{$0.id.opusCandidate}
        return all.count==1 ? all.first : nil
    }
    private func safe(_ u:URL,_ root:URL)throws {
        let path=u.standardizedFileURL.path
        try ensure(path.hasPrefix(root.standardizedFileURL.path+"/") && u.resolvingSymlinksInPath().path==path,"unsafe disk path")
    }
    func scan(_ root:URL)throws -> Obj {
        clear()
        var rows=[Obj](),skipped=0
        func add(_ url:URL,_ group:String)throws -> String {
            try safe(url,root)
            let f=try DiskAudio(url,group),id=UUID().uuidString
            items[id]=f
            rows.append(["id":id,"name":url.lastPathComponent,"group":group,"path":String(url.path.dropFirst(root.path.count+1)),"frames":f.frames,"rate":f.rate,"bytes":f.size])
            return id
        }
        for n in 1...4 {tracks.append(try add(root.appendingPathComponent("tape/track_\(n).aif"),"tape"))}
        let db=root.appendingPathComponent("tape.db")
        try safe(db,root)
        index=try? TapeIndex(db,tracks.map{items[$0]!.frames})
        for group in types {
            let dir=root.appendingPathComponent("library/"+group)
            try safe(dir,root)
            guard let list=fm.enumerator(at:dir,includingPropertiesForKeys:[.isSymbolicLinkKey],options:group=="files" ? [.skipsHiddenFiles]:[.skipsHiddenFiles,.skipsSubdirectoryDescendants]) else{continue}
            guard (try? dir.resourceValues(forKeys:[.isDirectoryKey]).isDirectory)==true else{continue}
            folders.insert(group)
            for case let u as URL in list {
                if rows.count>=4096 {break}
                if (try? u.resourceValues(forKeys:[.isSymbolicLinkKey]).isSymbolicLink) != false {list.skipDescendants();continue}
                if group=="files",u.hasDirectoryPath {
                    try safe(u,root)
                    folders.insert(String(u.standardizedFileURL.path.dropFirst(root.path.count+9)))
                    continue
                }
                if !(group=="loops" ? ["loop"]:["wav","aif","aiff","aifc"]).contains(u.pathExtension.lowercased()){continue}
                do {_ = try add(u.standardizedFileURL,group)}catch{skipped+=1}
            }
        }
        return ["rows":rows,"folders":folders.sorted(),"skipped":skipped,"indexed":index != nil,"clips":index?.clips ?? [],"markers":index?.markers ?? []]
    }
    private func archive(_ root:URL,_ files:[URL],_ title:String)throws -> URL {
        let dir=fm.homeDirectoryForCurrentUser.appendingPathComponent("Music/Qennel/"+title+" "+ISO8601DateFormatter().string(from:Date()).replacingOccurrences(of:":",with:"-")+" "+UUID().uuidString.prefix(5))
        try ensure(!dir.resolvingSymlinksInPath().path.hasPrefix("/Volumes/"),"choose local music storage")
        try fm.createDirectory(at:dir,withIntermediateDirectories:true)
        for file in files {
            try safe(file,root)
            let u=dir.appendingPathComponent(file.lastPathComponent)
            let data=try Data(contentsOf:file)
            try data.write(to:u,options:.withoutOverwriting)
            let saved=try Data(contentsOf:u)
            try ensure(saved==data,"backup verification failed")
        }
        return dir
    }
    private func perform(_ req:Obj)throws -> Any {
        let action=req["diskMedia"] as? String ?? ""
        guard let v=drive() else{clear();if action=="scan" || action=="poll"{return [:] as Obj};throw Problem("op-1 disconnected")}
        let root=v.url
        if action=="poll" {return ["mounted":String(v.key)]}
        if action=="scan" {
            var data=try scan(root)
            key=v.key;data["mounted"]=String(v.key);return data
        }
        try ensure(key==v.key && tracks.count==4,"disk changed. refresh first.")
        func current()throws {try ensure(drive()?.key==v.key,"disk disconnected")}
        func reveal(_ url:URL){DispatchQueue.main.async{NSWorkspace.shared.activateFileViewerSelecting([url])}}
        if action=="eject" {try NSWorkspace.shared.unmountAndEjectDevice(at:root);clear();return true}
        if action=="backup" {
            var files=tracks.compactMap{items[$0]?.url}
            let db=root.appendingPathComponent("tape.db")
            if fm.fileExists(atPath:db.path){files.append(db)}
            let dir=try archive(root,files,"tape")
            reveal(dir);return true
        }
        if action=="drop" || action=="folder" {
            guard let folder=req["folder"] as? String,folders.contains(folder),folder != "loops" else{throw Problem("choose a library folder")}
            let dir=root.appendingPathComponent("library/"+folder,isDirectory:true)
            try safe(dir,root)
            let name=req["name"] as? String ?? ""
            if action=="folder" {
                try ensure((folder=="files" || folder.hasPrefix("files/")) && Self.valid(name) && folder.split(separator:"/").count<=23 && folder.utf8.count+name.utf8.count<99,"invalid folder name or depth")
                try current()
                try fm.createDirectory(at:dir.appendingPathComponent(name),withIntermediateDirectories:false)
                return true
            }
            guard let b64=req["bytes"] as? String,b64.count<=90_000_000,let bytes=Data(base64Encoded:b64) else{throw Problem("audio file too large")}
            try receive(bytes,name,dir,root,current)
            return true
        }
        guard let id=req["id"] as? String,let f=items[id] else{throw Problem("select a file again")}
        try safe(f.url,root);try f.check()
        if action=="peaks" {
            guard let lane=tracks.firstIndex(of:id),f.group=="tape" else{throw Problem("select a tape track")}
            if waves[id]==nil {
                waves[id]=TapePeaks(f,lane:lane,clips:index?.clips,mount:v.key,folder:TapePeaks.folder(),force:req["force"] as? Bool==true)
            }
            return try waves[id]!.step()
        }
        if action=="pcm" {return try f.pcm(req["start"] as? Int ?? -1,req["count"] as? Int ?? 0).base64EncodedString()}
        if action=="export" {reveal(try archive(root,[f.url],"export"));return true}
        if action=="clip",let i=req["clip"] as? Int,let clips=index?.clips,clips.indices.contains(i),tracks[clips[i][1]]==id {
            let c=clips[i],dir=try archive(root,[],"clip")
            let url=dir.appendingPathComponent("track_\(c[1]+1)_clip_\(c[0]).wav")
            try exportClip(f,c[2],c[3],url)
            reveal(url);return true
        }
        try ensure(types.contains(f.group) && ["rename","delete"].contains(action),"tape is read only")
        let dir=try archive(root,[f.url],"before "+action)
        try current();try safe(f.url,root);try f.check()
        try ensure(fm.contentsEqual(atPath:f.url.path,andPath:dir.appendingPathComponent(f.url.lastPathComponent).path),"file changed since backup")
        if action=="delete" {try fm.removeItem(at:f.url)}
        else {
            let name=req["name"] as? String ?? ""
            try ensure(Self.valid(name,limit:["clips","loops"].contains(f.group) ? 14:42),"use a short file name")
            let to=f.url.deletingLastPathComponent().appendingPathComponent(name).appendingPathExtension(f.url.pathExtension)
            try safe(to,root)
            try ensure(!fm.fileExists(atPath:to.path),"name already taken")
            try fm.moveItem(at:f.url,to:to)
        }
        items[id]=nil;return true
    }
    private func receive(_ bytes:Data,_ name:String,_ dir:URL,_ root:URL,_ current:()throws->Void)throws {
        try safe(dir,root)
        let ext=(name as NSString).pathExtension.lowercased(),stem=(name as NSString).deletingPathExtension
        try ensure(Self.valid(stem,limit:dir.lastPathComponent=="clips" ? 14:42) && ["wav","aif","aiff"].contains(ext) && !name.contains("/") && dir.path.utf8.count-root.path.utf8.count+name.utf8.count<108,"choose wav or aiff with a shorter name")
        let temp=fm.temporaryDirectory.appendingPathComponent(UUID().uuidString).appendingPathExtension(ext)
        defer{try? fm.removeItem(at:temp)}
        try bytes.write(to:temp,options:.withoutOverwriting)
        let f=try DiskAudio(temp,"files")
        let source=try AVAudioFile(forReading:temp)
        let fmt=source.fileFormat.streamDescription.pointee
        defer{withExtendedLifetime(source){}}
        try ensure(f.frames<=Int(f.rate)*90 && f.rate<=96000 && fmt.mFormatID==kAudioFormatLinearPCM && fmt.mFormatFlags & kAudioFormatFlagIsFloat==0 && [16,24,32].contains(fmt.mBitsPerChannel),"use integer pcm wav or aiff, 16–32 bit, 8–96 khz, up to 90 seconds")
        let to=dir.appendingPathComponent(name)
        try current();try safe(to,root)
        let names=try fm.contentsOfDirectory(atPath:dir.path)
        try ensure(!names.contains{($0 as NSString).deletingPathExtension.lowercased()==stem.lowercased()},"name already taken")
        try bytes.write(to:to,options:.withoutOverwriting)
        let verify=try Data(contentsOf:to)
        try ensure(verify==bytes,"import verification failed")
    }
    static func valid(_ s:String,limit:Int=14)->Bool {
        s.utf8.count<=limit && s.range(of:"^[a-zA-Z0-9_-][a-zA-Z0-9_. -]*$",options:.regularExpression) != nil && !s.hasSuffix(" ") && !s.hasSuffix(".")
    }
    func exportClip(_ f:DiskAudio,_ start:Int,_ stop:Int,_ url:URL)throws {
        let input=try AVAudioFile(forReading:f.url)
        let output=try AVAudioFile(forWriting:url,settings:[AVFormatIDKey:kAudioFormatLinearPCM,AVSampleRateKey:44100,AVNumberOfChannelsKey:1,AVLinearPCMBitDepthKey:16,AVLinearPCMIsFloatKey:false,AVLinearPCMIsBigEndianKey:false])
        guard let buf=AVAudioPCMBuffer(pcmFormat:input.processingFormat,frameCapacity:65536) else{throw Problem("audio buffer unavailable")}
        input.framePosition=Int64(start)
        var remaining=stop-start
        while remaining>0 {
            try input.read(into:buf,frameCount:AVAudioFrameCount(min(remaining,65536)))
            try ensure(buf.frameLength>0,"incomplete clip")
            try output.write(from:buf);remaining-=Int(buf.frameLength)
        }
    }
    func handle(_ req:Obj,_ reply:@escaping (Any?,String?)->Void){
        work.async {
            do{let result=try self.perform(req);DispatchQueue.main.async{reply(result,nil)}}
            catch{DispatchQueue.main.async{reply(nil,error.localizedDescription)}}
        }
    }
}

extension DiskMedia {
    static func fixtureTest()throws {
        let root=fm.temporaryDirectory.resolvingSymlinksInPath().appendingPathComponent(UUID().uuidString)
        defer{try? fm.removeItem(at:root)}
        for path in ["tape","library/loops","library/files/sub"]{
            try fm.createDirectory(at:root.appendingPathComponent(path),withIntermediateDirectories:true)
        }
        func be(_ n:UInt32)->Data {withUnsafeBytes(of:n.bigEndian){Data($0)}}
        let n:UInt32=8192
        var a=Data("FORM".utf8)+be(78+n*2)+Data("AIFCFVER".utf8)+be(4)+be(0xa2805140)
        a+=Data("COMM".utf8)+be(24)+Data([0,1])+be(n)+Data([0,16,64,14,172,68,0,0,0,0,0,0])
        a+=Data("sowt".utf8)+Data([0,0])+Data("SSND".utf8)+be(n*2+8)+Data(count:8)
        a+=Data([0,32])+Data(count:Int(n*2)-2)
        a.replaceSubrange(4..<8,with:be(UInt32(a.count-8)))
        for i in 1...4 {try a.write(to:root.appendingPathComponent("tape/track_\(i).aif"))}
        var loop=Data("LOP1".utf8)+Data([1,16,0,0])+Data(count:4140-8+4097*8+4)
        loop[4140+4096*8+1]=32
        try loop.write(to:root.appendingPathComponent("library/loops/test.loop"))
        var db:OpaquePointer?
        let file=root.appendingPathComponent("tape.db")
        try ensure(sqlite3_open(file.path,&db)==SQLITE_OK,"fixture database")
        sqlite3_exec(db,"create table clips(id,ch,start,stop);insert into clips values(3,0,0,2048);create table tape(loop,loop_in,loop_out,pos,track);insert into tape values(1,0,2048,0,0)",nil,nil,nil)
        sqlite3_close(db)
        let disk=DiskMedia(),snap=try disk.scan(root)
        try ensure(snap["indexed"] as? Bool==true && disk.index?.clips==[[3,0,0,2048]] && disk.index?.markers.first==1,"tape.db")
        let f=disk.items[disk.tracks[0]]!
        try f.check()
        let signal=try f.pcm(0,2)
        try ensure(signal==Data([0,32,0,0]),"sowt playback")
        func peaks(_ mount:UInt64,_ ranges:[[Int]]?,_ force:Bool=false)->TapePeaks{
            TapePeaks(f,lane:0,clips:ranges,mount:mount,folder:root,force:force)
        }
        let first=peaks(1,disk.index?.clips),packet=try first.step()
        let peakBytes=Data(base64Encoded:packet["peaks"] as! String)!
        try ensure(first.framesRead==2048 && peakBytes.count==16 && peakBytes[1]==31,"indexed peak read")
        let hot=peaks(1,disk.index?.clips),cached=try hot.step()
        try ensure(hot.framesRead==0 && cached["done"] as? Bool==true,"warm cache")
        let fresh=peaks(2,disk.index?.clips),hint=try fresh.step()
        try ensure(hint["done"] as? Bool==false && fresh.framesRead==0,"remount preview")
        _=try fresh.step()
        try ensure(fresh.framesRead==2048,"remount validated")
        let forced=peaks(2,disk.index?.clips,true);_=try forced.step()
        try ensure(forced.framesRead==2048,"forced refresh")
        let edited=peaks(2,[[2,0,256,512],[3,0,768,1024]])
        _=try edited.step();_=try edited.step()
        try ensure(edited.framesRead==512,"updated layout skips gaps")
        let raw=peaks(2,nil);_=try raw.step()
        try ensure(raw.framesRead==f.frames,"raw tape fallback")
        print("Tape peaks, sparse reads, disk cache and remount verification OK")
        let mixed=try disk.items.values.first{$0.loop}?.pcm(4095,2)
        try ensure(mixed==Data([0,0,0,16]),"loop boundary")
        let wav=root.appendingPathComponent("library/files/sub/clip.wav")
        try disk.exportClip(f,0,2048,wav)
        let audio=try DiskAudio(wav,"files")
        try ensure(audio.frames==2048,"clip export")
        try fm.removeItem(at:file)
        _=try disk.scan(root)
        try ensure(disk.folders.contains("files/sub"),"nested folder scan")
        let target=wav.deletingLastPathComponent(),bytes=try Data(contentsOf:wav)
        try disk.receive(bytes,"copy.wav",target,root,{})
        for invalid in ["copy.wav","../escape.wav","x/y.wav"] {
            do {try disk.receive(bytes,invalid,target,root,{});throw Problem("unsafe write allowed")}
            catch let error as Problem where error.text != "unsafe write allowed" {}
        }
        try ensure(disk.items.count==6 && disk.index==nil && !valid("../tape") && !valid("hello/world"),"safe fallback")
        print("Disk mode, tape index, clip export, library and loops OK")
    }
}

// Native file promises let Finder choose the destination before any USB read.
final class AudioDrag:NSObject,NSDraggingSource,NSFilePromiseProviderDelegate {
    static let shared=AudioDrag()
    private var mouse:NSEvent?
    private var monitor:Any?
    private let queue:OperationQueue={let q=OperationQueue();q.maxConcurrentOperationCount=1;return q}()
    func watch(_ view:NSView){
        monitor=NSEvent.addLocalMonitorForEvents(matching:[.leftMouseDown,.leftMouseDragged,.leftMouseUp]){[weak view] event in
            self.mouse=event.window===view?.window && event.type == .leftMouseDragged ? event:nil
            return event
        }
    }
    func begin(_ req:Obj,_ view:NSView)throws{
        guard let event=mouse,event.window===view.window,NSEvent.pressedMouseButtons&1==1,
              let name=req["name"] as? String,!name.hasPrefix("."),!name.contains("/"),!name.contains(":"),
              ["wav","aif","aiff","aifc","loop"].contains((name as NSString).pathExtension.lowercased()) else{throw Problem("drag the file again")}
        mouse=nil
        let type=UTType(filenameExtension:(name as NSString).pathExtension) ?? .data
        let provider=NSFilePromiseProvider(fileType:type.identifier,delegate:self)
        provider.userInfo=req
        let item=NSDraggingItem(pasteboardWriter:provider)
        let point=view.convert(event.locationInWindow,from:nil)
        item.setDraggingFrame(NSRect(x:point.x-16,y:point.y-16,width:32,height:32),contents:NSWorkspace.shared.icon(for:type))
        view.beginDraggingSession(with:[item],event:event,source:self)
    }
    func draggingSession(_ session:NSDraggingSession,sourceOperationMaskFor context:NSDraggingContext)->NSDragOperation {context == .outsideApplication ? .copy:[]}
    func filePromiseProvider(_ provider:NSFilePromiseProvider,fileNameForType fileType:String)->String{(provider.userInfo as? Obj)?["name"] as? String ?? "audio.wav"}
    func operationQueue(for provider:NSFilePromiseProvider)->OperationQueue{queue}
    func filePromiseProvider(_ provider:NSFilePromiseProvider,writePromiseTo url:URL,completionHandler finish:@escaping(Error?)->Void){
        guard let req=provider.userInfo as? Obj else{return finish(Problem("missing audio"))}
        DiskMedia.shared.fulfil(req,url,finish)
    }
}

extension DiskMedia {
    func fulfil(_ req:Obj,_ to:URL,_ finish:@escaping(Error?)->Void){
        work.async{
            do{
                let dir=to.deletingLastPathComponent().resolvingSymlinksInPath()
                try ensure(!fm.fileExists(atPath:to.path) && !Volume.all().contains{dir.path==$0.url.path || dir.path.hasPrefix($0.url.path+"/")},"choose a new destination outside the op-1")
                if let demo=req["demoWav"] as? String {
                    guard demo.count<=26000000,let bytes=Data(base64Encoded:demo),bytes.prefix(4)==Data("RIFF".utf8),bytes.count>=44,bytes[8..<12]==Data("WAVE".utf8),to.pathExtension.lowercased()=="wav" else{throw Problem("invalid demo audio")}
                    try bytes.write(to:to,options:.withoutOverwriting)
                }else{
                    guard let v=self.drive(),v.key==self.key,let id=req["id"] as? String,let f=self.items[id] else{throw Problem("disk changed")}
                    try self.safe(f.url,v.url);try f.check()
                    if f.group=="tape" {
                        guard let i=req["clip"] as? Int,let clips=self.index?.clips,clips.indices.contains(i),self.tracks[clips[i][1]]==id else{throw Problem("select a clip")}
                        let c=clips[i],tmp=fm.temporaryDirectory.appendingPathComponent(UUID().uuidString+".wav")
                        defer{try? fm.removeItem(at:tmp)}
                        try self.exportClip(f,c[2],c[3],tmp)
                        try fm.copyItem(at:tmp,to:to)
                    }else{try fm.copyItem(at:f.url,to:to)}
                }
                finish(nil)
            }catch{finish(error)}
        }
    }
}
