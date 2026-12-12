import ghidra.app.script.GhidraScript;
import ghidra.app.decompiler.*;
import ghidra.program.model.address.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.*;
import java.io.*;
import java.nio.file.*;
import java.util.*;
public class ProbeBFH extends GhidraScript {
 public void run() throws Exception {
  String root="/root/bfh-work/rea/"; FunctionManager fm=currentProgram.getFunctionManager();
  File out=new File(root+"selected");out.mkdirs();DecompInterface di=new DecompInterface();di.openProgram(currentProgram);
  TreeMap<Address,Function> fs=new TreeMap<>();
  try(PrintWriter w=new PrintWriter(root+"selection-xrefs.tsv")){
   for(String line:Files.readAllLines(Paths.get(root+"selection.txt"))){if(line.trim().isEmpty())continue;
    Address a=toAddr(line.trim());Function f=fm.getFunctionContaining(a);if(f==null){try{disassemble(a); f=createFunction(a,null);}catch(Exception e){println("CREATE FAILED "+a);}} if(f!=null)fs.put(f.getEntryPoint(),f);
    ReferenceIterator it=currentProgram.getReferenceManager().getReferencesTo(a);
    while(it.hasNext()){Reference ref=it.next();Function caller=fm.getFunctionContaining(ref.getFromAddress());w.println(a+"\t"+ref.getFromAddress()+"\t"+(caller==null?"DATA":caller.getEntryPoint())+"\t"+ref.getReferenceType());}
   }
  }
  for(Function f:fs.values()){
   String stem=root+"selected/"+f.getEntryPoint();DecompileResults d=di.decompileFunction(f,40,monitor);
   try(PrintWriter w=new PrintWriter(stem+".c")){w.println("// "+f.getEntryPoint()+" "+f.getName()+" "+f.getBody());w.println(d.decompileCompleted()?d.getDecompiledFunction().getC():d.getErrorMessage());}
   try(PrintWriter w=new PrintWriter(stem+".asm")){
    InstructionIterator ii=currentProgram.getListing().getInstructions(f.getBody(),true);HashSet<Address> seen=new HashSet<>();
    while(ii.hasNext()){Instruction ins=ii.next();w.println(ins.getAddress()+" "+ins);
     for(Reference ref:ins.getReferencesFrom()){
      Address a=ref.getToAddress();if(!a.isMemoryAddress()||!seen.add(a))continue;
      if(ref.getReferenceType().isCall())w.println("  CALL "+a);
      else if(!ref.getReferenceType().isFlow()){
       try{int v=getInt(a);w.println("  DATA "+a+" u32="+Integer.toUnsignedString(v)+" f32="+Float.intBitsToFloat(v)+" f64="+Double.longBitsToDouble(getLong(a)));}catch(Exception e){}
      }
     }
    }
   }
  }
  di.dispose();println("PROBE COMPLETE "+fs.size());
 }
}
