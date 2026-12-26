import Cocoa
import zlib

struct OpusMod {
    let filename:String, id:String, minimum:String, data:Data
    init(_ filename:String,_ data:Data)throws {
        try ensure(filename.range(of:"^[a-zA-Z0-9][a-zA-Z0-9_. -]{0,94}\\.opmod$",options:[.regularExpression,.caseInsensitive]) != nil && !filename.contains(".."),"invalid .opmod filename")
        try ensure(data.count>=96 && data.count<=8388608 && data.prefix(8)==Data([79,80,77,68,1,0,96,0]),"invalid or unsupported opus mod")
        func word(_ i:Int)->Int { data[i..<i+4].reversed().reduce(0){ $0*256+Int($1) } }
        let start=word(16), size=word(20)
        try ensure(word(8)==data.count && start>=96 && size>0 && start+size<=data.count,"invalid opus mod length")
        var bytes=data
        bytes.replaceSubrange(12..<16,with:[0,0,0,0])
        let crc=bytes.withUnsafeBytes{crc32(0,$0.bindMemory(to:UInt8.self).baseAddress,UInt32(bytes.count))}
        try ensure(crc==word(12),"opus checksum mismatch")
        let lines=String(decoding:data[start..<start+size],as:UTF8.self).split(whereSeparator:{$0.isNewline})
        func field(_ key:String)throws->String{
            let results=lines.compactMap{ line -> String? in
                let parts=line.split(whereSeparator:{$0.isWhitespace})
                return parts.count>=2 && parts[0]==key ? String(parts[1]) : nil
            }
            guard results.count==1,let value=results.first,value.range(of:"^[a-zA-Z0-9_.-]{1,96}$",options:.regularExpression) != nil else{throw Problem("invalid opus manifest: "+key)}
            return value
        }
        let format=try field("opmod")
        try ensure(format=="1","unsupported mod format")
        id=try field("id").lowercased()
        minimum=try field("core")
        try ensure(minimum.range(of:"^2[.][0-9]+$",options:.regularExpression) != nil,"unsupported opus core")
        self.filename=filename
        self.data=data
    }
}

struct OpusPlan {
    struct Entry {
        let mod:OpusMod, target:URL, previous:Data?
        var description:String {
            let action=previous==nil ? "add" : "replace"
            return "\(action)   mods/\(target.lastPathComponent)   ·   \(mod.id)"
        }
    }
    let entries:[Entry], core:String
    static func directory(_ url:URL)throws {
        let info=try url.resourceValues(forKeys:[.isDirectoryKey,.isSymbolicLinkKey])
        try ensure(info.isDirectory==true && info.isSymbolicLink != true,"invalid opus disk layout")
    }
    init(_ mods:[OpusMod],root:URL)throws{
        try ensure((1...16).contains(mods.count) && mods.reduce(0){$0+$1.data.count}<=8388608,"opus batch too large")
        for folder in ["mods","logs","synth","drum","tape"]{try Self.directory(root.appendingPathComponent(folder))}
        let report=try regular(root.appendingPathComponent("logs/load_report.txt"),2097152)
        let header=String(decoding:report.prefix(1024),as:UTF8.self).components(separatedBy:.newlines)[0]
        guard header.hasPrefix("Opus 2 "),let match=header.range(of:"core 2[.][0-9]+\\b",options:.regularExpression) else{throw Problem("opus 2 load report required")}
        core=String(header[match].dropFirst(5))
        let folder=root.appendingPathComponent("mods")
        var existing=[String:(URL,Data)]()
        for url in try fm.contentsOfDirectory(at:folder,includingPropertiesForKeys:nil) where url.pathExtension.lowercased()=="opmod" && !url.lastPathComponent.hasPrefix("."){
            let data=try regular(url,8388608)
            let old=try OpusMod(url.lastPathComponent,data)
            try ensure(existing[old.id]==nil,"duplicate id on disk: "+old.id)
            existing[old.id]=(url,data)
        }
        var ids=Set<String>(), names=Set<String>(), plan=[Entry]()
        for mod in mods {
            try ensure(mod.minimum.compare(core,options:.numeric) != .orderedDescending,"\(mod.id) requires core \(mod.minimum) or later")
            let old=existing[mod.id]
            let target=old?.0 ?? folder.appendingPathComponent(mod.filename)
            try ensure(ids.insert(mod.id).inserted && names.insert(target.lastPathComponent.lowercased()).inserted,"duplicate mod id or destination")
            if old==nil { try ensure(!fm.fileExists(atPath:target.path),"another mod already uses this filename") }
            if old?.1 != mod.data { plan.append(Entry(mod:mod,target:target,previous:old?.1)) }
        }
        entries=plan
    }
    func write(backup:URL,check:()throws->Void)throws {
        try check()
        for entry in entries {
            if let original=entry.previous {
                try fm.createDirectory(at:backup,withIntermediateDirectories:true)
                let dest=backup.appendingPathComponent(entry.target.lastPathComponent)
                try original.write(to:dest,options:.withoutOverwriting)
                let saved=try regular(dest,8388608)
                try ensure(saved==original,"backup verification failed")
            }
        }
        for entry in entries {
            try check()
            let target=entry.target
            try Self.directory(target.deletingLastPathComponent())
            let stage=target.deletingLastPathComponent().appendingPathComponent(".qennel-"+UUID().uuidString)
            try entry.mod.data.write(to:stage,options:.withoutOverwriting)
            defer {try? fm.removeItem(at:stage)}
            let handle=try FileHandle(forWritingTo:stage)
            try handle.synchronize()
            try handle.close()
            let staged=try regular(stage,8388608)
            try ensure(staged==entry.mod.data,"staged mod verification failed")
            try check()
            if let old=entry.previous {
                let now=try regular(target,8388608)
                try ensure(now==old,"mod changed during review")
                try ensure(rename(stage.path,target.path)==0,"could not replace mod")
            } else {
                try fm.moveItem(at:stage,to:target)
            }
            let copy=try regular(target,8388608)
            try ensure(copy==entry.mod.data,"mod verification failed")
        }
    }
}
extension BootID {
    var opusCandidate:Bool {
        let names=(product+" "+model+" "+label).uppercased()
        return vid==0x2367 && removable && external && writable && kind=="msdos" &&
        !names.contains("FIELD") && !names.contains("BOOT") &&
        names.range(of:"(^|[^A-Z0-9])OP[- ]?1([^0-9A-Z]|$)",options:.regularExpression) != nil
    }
}
extension App {
    func reviewOpus(_ raw:[[String:String]],reply:@escaping(Any?,String?)->Void){
        guard !copying,armed==nil,!raw.isEmpty,raw.count<=16 else{return reply(nil,"finish any firmware operation first")}
        copying=true
        let finish:(String?,String?)->Void={status,error in
            self.copying=false
            reply(status,error)
        }
        DispatchQueue.global(qos:.userInitiated).async {
            do {
                let mods=try raw.map{ row -> OpusMod in
                    guard let name=row["name"],let encoded=row["data"],let data=Data(base64Encoded:encoded) else{throw Problem("invalid mod file")}
                    return try OpusMod(name,data)
                }
                let drives=Volume.all().filter{$0.id.opusCandidate}
                guard drives.count==1,let volume=drives.first else{throw Problem("connect one original op-1 running opus 2 in usb disk mode, then choose the .opmod files again.")}
                let root=volume.url, key=volume.key
                let plan=try OpusPlan(mods,root:root)
                DispatchQueue.main.async {
                    if plan.entries.isEmpty{return finish("already on disk · no changes",nil)}
                    let alert=NSAlert()
                    alert.messageText="send to op-1 · opus 2?"
                    alert.informativeText="\(root.lastPathComponent) · last reported core \(plan.core)\nconfirm that opus 2 is currently installed.\n\n"+plan.entries.map{$0.description}.joined(separator:"\n")+"\n\nreplaced mods will be backed up on this mac."
                    alert.addButton(withTitle:"cancel")
                    alert.addButton(withTitle:"send to op-1")
                    alert.beginSheetModal(for:self.win){ response in
                        guard response == .alertSecondButtonReturn else{return finish("cancelled · no changes",nil)}
                        DispatchQueue.global(qos:.userInitiated).async {
                            let backup=fm.urls(for:.applicationSupportDirectory,in:.userDomainMask)[0].appendingPathComponent("Qennel/Opus Backups/"+UUID().uuidString)
                            do {
                                func check()throws{
                                    let connected=Volume.all().filter{$0.id.opusCandidate}
                                    try ensure(connected.count==1 && connected.first?.key==key && connected.first?.url==root,"opus disk disconnected or changed")
                                }
                                try check()
                                let current=try OpusPlan(mods,root:root)
                                try ensure(current.core==plan.core && current.entries.count==plan.entries.count && zip(current.entries,plan.entries).allSatisfy{$0.target==$1.target && $0.previous==$1.previous && $0.mod.id==$1.mod.id},"inventory changed. review again.")
                                try plan.write(backup:backup,check:check)
                                DispatchQueue.main.async{finish("\(plan.entries.count) mods verified · eject in finder, then restart your op-1.",nil)}
                            }catch{
                                let info=error.localizedDescription+" · check mods before retrying."+(fm.fileExists(atPath:backup.path) ? " backups: "+backup.path : "")
                                DispatchQueue.main.async{finish(nil,info)}
                            }
                        }
                    }
                }
            }catch{DispatchQueue.main.async{finish(nil,error.localizedDescription)}}
        }
    }
}
