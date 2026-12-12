// Static analysis only: xrefs + decompilation for a list of addresses, and a
// listing of every indirect CALL/JMP through a small displacement inside a
// given address range (to find vtable dispatch of the net transport).
import ghidra.app.script.GhidraScript;
import ghidra.app.decompiler.*;
import ghidra.program.model.address.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.*;
import ghidra.program.model.mem.*;
import java.io.*;
import java.nio.file.*;
import java.util.*;

public class NetProbe extends GhidraScript {
 public void run() throws Exception {
  String root="/root/bfh-work/rea/";
  String tag = System.getenv("NETPROBE_TAG");
  if(tag==null||tag.isEmpty()) tag="net";
  FunctionManager fm=currentProgram.getFunctionManager();
  ReferenceManager rm=currentProgram.getReferenceManager();
  Listing lst=currentProgram.getListing();
  File out=new File(root+"net/"+tag);out.mkdirs();
  DecompInterface di=new DecompInterface(); di.openProgram(currentProgram);

  // 1) addresses of interest: xrefs + decompile + asm
  TreeMap<Address,Function> chosen=new TreeMap<>();
  try(PrintWriter w=new PrintWriter(new File(out,"xrefs.tsv"))){
   for(String line:Files.readAllLines(Paths.get(root+"net/"+tag+".txt"))){
    line=line.trim(); if(line.isEmpty()||line.startsWith("#"))continue;
    String[] p=line.split("\\s+",2);
    Address a=toAddr(p[0]);
    w.println("# "+p[0]+" "+(p.length>1?p[1]:""));
    ReferenceIterator it=rm.getReferencesTo(a);
    while(it.hasNext()){Reference ref=it.next();Address from=ref.getFromAddress();
     Function cf=fm.getFunctionContaining(from);
     w.println(p[0]+"\t"+from+"\t"+(cf==null?"NOFUNC":cf.getEntryPoint())+"\t"+ref.getReferenceType());
     if(cf!=null)chosen.put(cf.getEntryPoint(),cf);
    }
    Function f=fm.getFunctionContaining(a);
    if(f==null){ try{disassemble(a); f=createFunction(a,null);}catch(Exception e){println("create failed "+a+" "+e);} }
    if(f!=null)chosen.put(f.getEntryPoint(),f);
   }
  }
  for(Function f:chosen.values()){
   String stem=root+"net/"+tag+"/"+f.getEntryPoint();
   DecompileResults d=di.decompileFunction(f,60,monitor);
   try(PrintWriter w=new PrintWriter(stem+".c")){
    w.println("// "+f.getEntryPoint()+" "+f.getName()+" "+f.getBody());
    w.println(d.decompileCompleted()?d.getDecompiledFunction().getC():("FAILED "+d.getErrorMessage()));
   }
   try(PrintWriter w=new PrintWriter(stem+".asm")){
    InstructionIterator ii=lst.getInstructions(f.getBody(),true);
    while(ii.hasNext()){Instruction ins=ii.next();w.println(ins.getAddress()+" "+ins);
     for(Reference ref:ins.getReferencesFrom()){Address t=ref.getToAddress();
      if(ref.getReferenceType().isCall()){Function tf=fm.getFunctionContaining(t);w.println("  CALL "+t+" "+(tf==null?"":tf.getName()));}
      else if(!ref.getReferenceType().isFlow()){
       try{int v=getInt(t);w.println("  DATA "+t+" u32="+Integer.toUnsignedString(v)+" hex="+Integer.toHexString(v));}catch(Exception e){}
      }
     }
    }
   }
  }
  // 2) indirect calls through [reg+disp] with small disp: candidate vtable dispatch
  try(PrintWriter w=new PrintWriter(new File(out,"vdispatch.tsv"))){
   InstructionIterator ii=lst.getInstructions(true);
   while(ii.hasNext()){Instruction ins=ii.next();
    String m=ins.getMnemonicString();
    if(!m.equalsIgnoreCase("CALL")&&!m.equalsIgnoreCase("JMP"))continue;
    String s=ins.toString();
    java.util.regex.Matcher mm=java.util.regex.Pattern.compile("(CALL|JMP) (dword ptr )?\\[(E[A-Z]{2}|E[A-Z]X|E[A-Z]I)\\s*\\+\\s*0x([0-9a-fA-F]+)\\]").matcher(s);
    if(mm.find()){
     int disp=(int)Long.parseLong(mm.group(4),16);
     if(disp>0x40)continue;
     Address a=ins.getAddress(); Function cf=fm.getFunctionContaining(a);
     w.println(a+"\t"+(cf==null?"NOFUNC":cf.getEntryPoint())+"\tdisp=0x"+Integer.toHexString(disp)+"\t"+s);
    }
   }
  }
  di.dispose(); println("NETPROBE COMPLETE "+tag+" funcs="+chosen.size());
 }
}
