// JDK's parser enumerates declared gameplay methods/constructors without needing the desktop dependencies.
import com.sun.source.tree.*;import com.sun.source.util.*;import javax.tools.*;
import java.util.*;import java.nio.file.*;import java.nio.charset.StandardCharsets;
class Inventory {
 public static void main(String[] args)throws Exception{
 Path root=Path.of(args[0]);List<Path> files;try(var stream=Files.walk(root)){files=stream.filter(p->p.toString().endsWith(".java")).sorted().toList();}
 var compiler=ToolProvider.getSystemJavaCompiler();
 try(var fm=compiler.getStandardFileManager(null,null,StandardCharsets.UTF_8)){
 var task=(JavacTask)compiler.getTask(null,fm,null,List.of("-proc:none"),null,fm.getJavaFileObjectsFromPaths(files));
 List<String> result=new ArrayList<>();
 for(var unit:task.parse())new TreeScanner<Void,String>(){
  public Void visitClass(ClassTree node,String p){String n=node.getSimpleName().toString();return super.visitClass(node,p+"."+(n.isEmpty()?"<anonymous>":n));}
  public Void visitMethod(MethodTree m,String p){
   String params=String.join(",",m.getParameters().stream().map(t->t.getType().toString().replaceAll("\\s+","")).toList());
   result.add(p+"#"+m.getName()+"("+params+")");return null;}
 }.scan(unit,unit.getPackageName().toString());
 for(String s:new TreeSet<>(result))System.out.println(s);
 }}
}
