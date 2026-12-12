// Disassemble a byte range (RANGES file: one "start-end" per line) and annotate
// data references (u32 ascii/hex).
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.listing.*;
import java.io.*;
import java.nio.file.*;

public class DumpRange extends GhidraScript {
 public void run() throws Exception {
  String root="/root/bfh-work/rea/";
  String tag=System.getenv("RANGE_TAG"); if(tag==null||tag.isEmpty())tag="range";
  File out=new File(root+"net/"+tag); out.mkdirs();
  Listing lst=currentProgram.getListing();
  try(PrintWriter w=new PrintWriter(new File(out,"disasm.txt"))){
   for(String line:Files.readAllLines(Paths.get(root+"net/"+tag+".txt"))){
    line=line.trim(); if(line.isEmpty()||line.startsWith("#"))continue;
    String[] p=line.split("-"); Address a=toAddr(p[0].trim()), b=toAddr(p[1].trim());
    w.println("### "+p[0]+" - "+p[1]);
    Address cur=a;
    while(cur.compareTo(b)<0){
     Instruction ins=lst.getInstructionAt(cur);
     if(ins==null){ try{disassemble(cur);}catch(Exception e){} ins=lst.getInstructionAt(cur);
       if(ins==null){ w.println(cur+" DB "+String.format("%02x",getByte(cur)&0xff)); cur=cur.add(1); continue; } }
     w.println(cur+" "+ins);
     for(var ref:ins.getReferencesFrom()){
      Address t=ref.getToAddress();
      if(ref.getReferenceType().isFlow())continue;
      StringBuilder sb=new StringBuilder("      -> "+t+" "+ref.getReferenceType());
      try{
       int v=getInt(t); sb.append(" u32=0x").append(Integer.toHexString(v));
       StringBuilder s=new StringBuilder();
       for(int i=0;i<40;i++){ int c=getByte(t.add(i))&0xff; if(c==0)break; if(c>=32&&c<127)s.append((char)c); else {s.append('.');} }
       sb.append(" ascii=\"").append(s).append("\"");
      }catch(Exception e){}
      w.println(sb);
     }
     cur=ins.getMaxAddress().add(1);
    }
   }
  }
  println("RANGE DUMP DONE "+tag);
 }
}
