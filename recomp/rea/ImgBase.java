import ghidra.app.script.GhidraScript;
public class ImgBase extends GhidraScript {
 public void run() throws Exception {
  println("IMAGEBASE="+currentProgram.getImageBase()+" NAME="+currentProgram.getName()+" MD5="+currentProgram.getExecutableMD5());
  for(var m: currentProgram.getMemory().getBlocks()) println("BLOCK "+m.getName()+" "+m.getStart()+" - "+m.getEnd()+" init="+m.isInitialized());
 }
}
