// AC3 remastered, local recipe applier for SHA-256-identified Steam archives.
// The only public operation creates a NEW file. It never writes to the game
// archives. Boston supplies original templates on the player's PC.
// Pages are LZO1X streams. Format documentation accompanies this source.
using System;
using System.IO;
using System.Text;
using System.Collections.Generic;
using System.Security.Cryptography;

public static class ForgePatch
{
    const int Page = 32768;
    const int MaxSegment = 130000000;
    static readonly byte[] Header = {0x33,0xaa,0xfb,0x57,0x99,0xfa,4,0x10,1,0,0,0,0x80,0,0x80};
    static void Check(bool ok, string error) { if (!ok) throw new InvalidDataException(error); }
    static byte[] Read(BinaryReader reader, int n) {
        Check(n >= 0 && n <= MaxSegment, "Invalid recipe length");
        byte[] b = reader.ReadBytes(n);
        Check(b.Length == n, "Unexpected end of file"); return b;
    }
    static bool Equal(byte[] a, byte[] b) {
        if (a.Length != b.Length) return false;
        for (int i=0; i<a.Length; ++i) if (a[i]!=b[i]) return false;
        return true;
    }
    static byte[] Hash(byte[] bytes) { using (var h = SHA256.Create()) return h.ComputeHash(bytes); }
    static byte[] Hash(Stream s) { s.Position=0; using (var h = SHA256.Create()) return h.ComputeHash(s); }
    static uint Adler(byte[] data) {
        uint a=0, b=0;
        for (int i=0; i<data.Length;) {
            int end=Math.Min(i+4096, data.Length);
            for (;i<end;++i) { a+=data[i]; b+=a; }
            a%=65521; b%=65521;
        }
        return a | (b<<16);
    }

    // Decode the original stream, or replay a token-only packing plan.
    // In replay mode ALL literal bytes come from the locally rebuilt page.
    sealed class PageReader {
        readonly byte[] input, raw;
        readonly MemoryStream replay;
        int pos, count;
        public PageReader(byte[] s, int size, byte[] local) {
            input=s; raw=local ?? new byte[size];
            replay=local==null ? null : new MemoryStream();
        }
        int Next() {
            Check(pos<input.Length,"LZO token out of range");
            byte b=input[pos++]; if (replay!=null) replay.WriteByte(b); return b;
        }
        int Length(int field,int max) {
            if (field!=0) return field;
            int x=max; int t;
            while ((t=Next())==0) { x+=255; Check(x<Page, "Invalid LZO length"); }
            return x+t;
        }
        void Literals(int n) {
            Check(n>=0 && count+n<=raw.Length, "LZO literal overflow");
            if (replay!=null) replay.Write(raw,count,n);
            else { Buffer.BlockCopy(input,pos,raw,count,n); pos+=n; }
            count+=n;
        }
        void Match(int distance,int n) {
            Check(distance>0 && distance<=count && count+n<=raw.Length,"Invalid LZO reference");
            int end=count+n;
            while (count<end) {
                if (replay!=null) Check(raw[count]==raw[count-distance],"LZO plan mismatch");
                else raw[count]=raw[count-distance];
                ++count;
            }
        }
        public byte[] Decode() {
            int prev=0;
            if (input[0]>17) { prev=Next()-17; Literals(prev); }
            while (pos<input.Length) {
                int token=Next(), dist, n;
                if (token<16 && prev==0) {
                    prev=Length(token,15)+3; Literals(prev); continue;
                }
                if (token<16) {
                    dist=1+(token>>2)+4*Next(); n=2;
                    if (prev>=4) { dist+=2048; n=3; }
                    prev=token&3;
                } else if (token>=64) {
                    dist=1+((token>>2)&7)+8*Next(); n=(token>>5)+1; prev=token&3;
                } else {
                    bool far=token<32;
                    int mask=far?7:31;
                    n=Length(token&mask,mask)+2;
                    int word=Next()+(Next()<<8); prev=word&3; dist=word>>2;
                    if (far) {
                        dist+=(token&8)<<11;
                        if (dist==0) {
                            Check(n==3 && pos==input.Length && count==raw.Length,"LZO terminator mismatch");
                            return replay==null ? raw : replay.ToArray();
                        }
                        dist+=16384;
                    } else ++dist;
                }
                Match(dist,n); Literals(prev);
            }
            throw new InvalidDataException("Missing LZO terminator");
        }
    }

    // Small deterministic LZO1X writer. A bounded chain avoids expensive
    // searches in repeated data. A partial final match fills a specific budget.
    sealed class PageWriter {
        readonly int[] head=new int[65536], chain=new int[Page];
        readonly byte[] stream=new byte[Page*2+128];
        int pos;
        void Extend(int n) {
            while (n>255) { stream[pos++]=0; n-=255; } stream[pos++]=(byte)n;
        }
        void Literals(byte[] src,int start,int n) {
            if (n==0) return;
            if (pos==0 && n<=238) stream[pos++]=(byte)(n+17);
            else if (n<=3) stream[pos-2]|=(byte)n;
            else if (n<=18) stream[pos++]=(byte)(n-3);
            else { stream[pos++]=0; Extend(n-18); }
            Buffer.BlockCopy(src,start,stream,pos,n); pos+=n;
        }
        void Match(int distance,int n) {
            int d=distance-1;
            if (distance<=2048 && n<=8) {
                stream[pos++]=(byte)(((n-1)<<5)|((d&7)<<2)); stream[pos++]=(byte)(d>>3);
                return;
            }
            int tag=32, limit=33;
            if (distance>16384) { d=distance-16384; tag=16|((d>>11)&8); limit=9; }
            if (n<=limit) stream[pos++]=(byte)(tag+n-2);
            else { stream[pos++]=(byte)tag; Extend(n-limit); }
            stream[pos++]=(byte)(d<<2); stream[pos++]=(byte)(d>>6);
        }
        static int MatchLen(int dist, int n) {
            if (dist<=2048 && n<=8) return 2;
            return 3+((n+(dist>16384?245:221))/255);
        }
        static int LastLen(int n) { return 3+n+(n<=3?0:1+(n+236)/255); }
        int Insert(byte[] src,int i) {
            int key=(((src[i]*257+src[i+1])*257+src[i+2])*0x1e35a7bd >> 16)&65535;
            int prev=head[key]-1; chain[i]=prev; head[key]=i+1; return prev;
        }
        public byte[] Pack(byte[] src, int goal) {
            int size=src.Length;
            if (goal==size || size<4) return src;
            Array.Clear(head,0,head.Length); pos=0;
            int start=0, i=0;
            while (i+3<=size) {
                int j=Insert(src,i), best=2, distance=0, score=0;
                for (int k=0;k<32 && j>=0 && i+best<size;++k,j=chain[j]) {
                    if (src[j+best]!=src[i+best] || src[j]!=src[i] || src[j+1]!=src[i+1]) continue;
                    int n=2;
                    while (i+n<size && src[j+n]==src[i+n]) ++n;
                    int gain=n-MatchLen(i-j,n);
                    if (gain>score) { score=gain; best=n; distance=i-j; }
                }
                if (distance==0) { ++i; continue; }
                Literals(src,start,i-start);
                if (goal>0 && pos+MatchLen(distance,best)+LastLen(size-i-best)<=goal) {
                    for (int n=best;n>=3;--n) {
                        int need=pos+MatchLen(distance,n)+LastLen(size-i-n);
                        if (need==goal) { best=n; break; }
                    }
                    if (pos+MatchLen(distance,best)+LastLen(size-i-best)!=goal) return null;
                }
                Match(distance,best);
                int next=i+best;
                for (++i;i<next && i+3<=size;++i) Insert(src,i);
                start=i=next;
                if (goal>0 && pos+LastLen(size-start)==goal) break;
            }
            Literals(src,start,size-start);
            stream[pos++]=17; stream[pos++]=0; stream[pos++]=0;
            if (goal>0 && pos!=goal) return null;
            if (pos>=size) return src;
            var z=new byte[pos]; Buffer.BlockCopy(stream,0,z,0,pos); return z;
        }
    }

    static byte[] Expand(BinaryReader r) {
        Check(Equal(Read(r,Header.Length),Header),"Unknown LZO page header");
        int pages=r.ReadUInt16(); Check(pages>0 && pages<=3900, "Invalid page count");
        var lengths=new int[pages]; var sizes=new int[pages]; int size=0;
        for (int i=0;i<pages;++i) {
            lengths[i]=r.ReadUInt16(); sizes[i]=r.ReadUInt16();
            Check((lengths[i]==Page || i==pages-1) && sizes[i]>0 && sizes[i]<=lengths[i],"Invalid LZO page size");
            size+=lengths[i];
        }
        byte[] raw=new byte[size]; int offset=0;
        for (int i=0;i<pages;++i) {
            uint adler=r.ReadUInt32(); byte[] z=Read(r,sizes[i]);
            Check(Adler(z)==adler,"Damaged LZO page");
            byte[] chunk=sizes[i]==lengths[i]?z:new PageReader(z,lengths[i],null).Decode();
            Buffer.BlockCopy(chunk,0,raw,offset,chunk.Length); offset+=chunk.Length;
        }
        return raw;
    }
    static byte[] Slice(byte[] b, int i) {
        byte[] part=new byte[Math.Min(Page,b.Length-i)];
        Buffer.BlockCopy(b,i,part,0,part.Length); return part;
    }
    static void Encode(BinaryWriter w, BinaryReader recipe, byte[] table, byte[] data, int exact) {
        var codec=new PageWriter();
        var blocks=new List<byte[]>(); var lengths=new List<int>();
        int budget=exact-2*(Header.Length+2);
        foreach (byte[] part in new byte[][] {table,data}) {
            for (int i=0;i<part.Length;i+=Page) {
                byte[] raw=Slice(part,i), z;
                if (exact!=0) z=codec.Pack(raw,0);
                else {
                    int length=recipe.ReadUInt16();
                    z=length==0 ? raw : new PageReader(Read(recipe,length),raw.Length,raw).Decode();
                }
                Check(z.Length<=raw.Length,"Compressed page too long");
                lengths.Add(raw.Length); blocks.Add(z); budget-=8+z.Length;
            }
        }
        int split=(table.Length+Page-1)/Page;
        if (exact!=0) {
            Check(budget>=0, "Recompressed data exceeds available space by "+(-budget));
            // Prefer raw pages when possible. Try an exactly sized final page.
            for (int j=0;j<blocks.Count && budget>0;++j) {
                int gap=lengths[j]-blocks[j].Length;
                if (gap<=0) continue;
                byte[] raw=j<split?Slice(table,j*Page):Slice(data,(j-split)*Page);
                if (gap<=budget) { blocks[j]=raw; budget-=gap; }
                else {
                    var z=codec.Pack(raw,blocks[j].Length+budget);
                    if (z!=null) { blocks[j]=z; budget=0; }
                }
            }
            Check(budget==0,"Unable to match original page budget");
        }
        for (int k=0;k<2;++k) {
            int begin=k==0?0:split, end=k==0?split:blocks.Count;
            w.Write(Header); w.Write((ushort)(end-begin));
            for (int j=begin;j<end;++j) { w.Write((ushort)lengths[j]); w.Write((ushort)blocks[j].Length); }
            for (int j=begin;j<end;++j) { w.Write(Adler(blocks[j])); w.Write(blocks[j]); }
        }
    }

    static byte[] Change(BinaryReader recipe, byte[] buf) {
        int count=recipe.ReadInt32(), len=recipe.ReadInt32();
        Check(len>=0 && len<=MaxSegment && count>=0 && count<=2048,"Invalid edit list");
        if (count==0) { Check(buf.Length==len,"Unexpected size"); return buf; }
        var result=new byte[len];
        int i=0,j=0;
        for (int k=0;k<count;++k) {
            int at=recipe.ReadInt32(), remove=recipe.ReadInt32(), add=recipe.ReadInt32();
            Check(at>=i && at<=buf.Length && remove>=0 && remove<=buf.Length-at && add>=0 && add<=2048,"Edit outside resource");
            Buffer.BlockCopy(buf,i,result,j,at-i); j+=at-i; i=at+remove;
            byte[] value=Read(recipe,add); Buffer.BlockCopy(value,0,result,j,add); j+=add;
        }
        Check(buf.Length-i==result.Length-j, "Unexpected edit length");
        Buffer.BlockCopy(buf,i,result,j,buf.Length-i); return result;
    }

    static void Apply(BinaryReader r, BinaryReader source, string game, BinaryWriter dst) {
        int count=r.ReadInt32();
        Check(count>0 && count<=256, "Invalid edit count");
        long prev=0;
        for (int part=0;part<count;++part) {
            int mode=r.ReadByte(), useBoston=r.ReadByte();
            long offset=r.ReadInt64(), refOffset=r.ReadInt64();
            int size=r.ReadInt32(), refSize=r.ReadInt32();
            Check(mode>=0 && mode<=3 && useBoston<=1 && offset>=prev && size>0 && size<=MaxSegment && offset<=dst.BaseStream.Length-size, "Invalid region");
            dst.BaseStream.Position=offset; prev=offset+size;
            byte[] buf;
            if (useBoston==1) {
                string p=Path.Combine(game, "DataPC_DX11_AC3_Boston.forge");
                using(var city=new BinaryReader(File.OpenRead(p))) { city.BaseStream.Position=refOffset; buf=Read(city,refSize); }
            } else { source.BaseStream.Position=refOffset; buf=Read(source,refSize); }
            Check(Equal(Read(r,32),Hash(buf)), "Unexpected original region"+(useBoston==1?" in Boston":""));
            if (mode==3) { Check(refSize==0, "Invalid zero range"); dst.Write(new byte[size]); }
            else if (mode==0) {
                var chunk=Change(r,buf);
                Check(chunk.Length==size,"Invalid region length");
                dst.Write(chunk);
            } else {
                int h=r.ReadInt32();
                using (var contents=new BinaryReader(new MemoryStream(buf))) {
                    var head=Change(r,Read(contents,h));
                    var table=Change(r,Expand(contents));
                    var data=Change(r,Expand(contents));
                    Check(contents.BaseStream.Position==buf.Length,"Incomplete decode");
                    dst.Write(head);
                    Encode(dst,r,table,data,mode==2?size-head.Length:0);
                    Check(dst.BaseStream.Position==prev,"Packed region length mismatch");
                }
            }
        }
        Check(r.BaseStream.Position==r.BaseStream.Length,"Unused recipe bytes");
    }

    public static void Build(string gameDir, string fileName, string newFile, string recipeDir) {
        Check(fileName==Path.GetFileName(fileName) && fileName.StartsWith("DataPC_DX11",StringComparison.Ordinal) &&
            fileName.EndsWith(".forge",StringComparison.Ordinal) && fileName.IndexOfAny(Path.GetInvalidFileNameChars())<0,"Bad archive name");
        using (var r=new BinaryReader(File.OpenRead(Path.Combine(recipeDir,fileName+".frp"))))
        using (var src=new BinaryReader(File.OpenRead(Path.Combine(gameDir,fileName)))) {
            Check(r.ReadUInt32()==0x33505246,"Wrong recipe format");
            byte[] original=Read(r,32), target=Read(r,32);
            Check(Equal(original,Hash(src.BaseStream)),"Unsupported original "+fileName);
            bool created=false;
            try {
                using (var dst=new BinaryWriter(new FileStream(newFile,FileMode.CreateNew,FileAccess.ReadWrite,FileShare.None))) {
                    created=true;
                    src.BaseStream.Position=0; src.BaseStream.CopyTo(dst.BaseStream,4194304);
                    Apply(r,src,gameDir,dst);
                    dst.Flush();
                    Check(Equal(target,Hash(dst.BaseStream)),"Unexpected result "+fileName);
                }
            } catch {
                if (created) File.Delete(newFile);
                throw;
            }
        }
    }
}
