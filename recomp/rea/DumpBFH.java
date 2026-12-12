// Static analysis only. Export indexed anchors and selected decompilation.
import ghidra.app.script.GhidraScript;
import ghidra.app.decompiler.*;
import ghidra.program.model.address.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.*;
import java.io.*;
import java.nio.file.*;
import java.util.*;
public class DumpBFH extends GhidraScript {
 public void run() throws Exception {
  String root="/root/bfh-work/rea/";
  FunctionManager fm=currentProgram.getFunctionManager();
  try(PrintWriter w=new PrintWriter(root+"functions.tsv")){
   FunctionIterator it=fm.getFunctions(true); while(it.hasNext()){Function f=it.next();w.println(f.getEntryPoint()+"\t"+f.getName()+"\t"+f.getBody().getNumAddresses());}
  }
  TreeMap<Address,Function> chosen=new TreeMap<>();
  try(PrintWriter w=new PrintWriter(root+"anchors.tsv")){
   for(String line:Files.readAllLines(Paths.get(root+"probes.tsv"))){
    String[] p=line.split("\t",2); Address a=toAddr(p[0]);
    ReferenceIterator ri=currentProgram.getReferenceManager().getReferencesTo(a);
    while(ri.hasNext()){
     Reference r=ri.next(); Function f=fm.getFunctionContaining(r.getFromAddress());
     w.println(a+"\t"+p[1]+"\t"+r.getFromAddress()+"\t"+(f==null?"DATA":f.getEntryPoint())+"\t"+r.getReferenceType());
     if(f!=null)chosen.put(f.getEntryPoint(),f);
    }
   }
  }
  for(String line:Files.readAllLines(Paths.get(root+"targets.txt"))){
   if(line.trim().isEmpty())continue; Address a=toAddr(line.trim());Function f=fm.getFunctionContaining(a);
   if(f==null){try{disassemble(a);f=createFunction(a,null);}catch(Exception e){println("create failed "+a+e);}}
   if(f!=null)chosen.put(f.getEntryPoint(),f);
  }
  DecompInterface di=new DecompInterface(); di.openProgram(currentProgram);
  File out=new File(root+"decompiled");out.mkdirs();
  try(PrintWriter w=new PrintWriter(root+"decomp-index.tsv")){
   for(Function f:chosen.values()){
    if(monitor.isCancelled())break;
    String file=root+"decompiled/"+f.getEntryPoint()+".c";
    DecompileResults d=di.decompileFunction(f,25,monitor);
    if(d.decompileCompleted()){
     try(PrintWriter dw=new PrintWriter(file)){dw.println("// "+f.getEntryPoint()+" "+f.getName()+" "+f.getBody());dw.println(d.getDecompiledFunction().getC());}
     w.println(f.getEntryPoint()+"\t"+f.getName()+"\t"+f.getBody().getNumAddresses()+"\t"+file);
    }else w.println(f.getEntryPoint()+"\tFAILED\t"+d.getErrorMessage());
   }
  }
  di.dispose(); println("BFH STATIC EXPORT COMPLETE: "+chosen.size());
 }
}
