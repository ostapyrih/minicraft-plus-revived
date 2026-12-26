import java.util.*;import java.io.*;
import minicraft.level.*;import minicraft.level.noise.*;import minicraft.level.biome.*;import minicraft.util.Simplex;
import minicraft.item.*;import minicraft.entity.mob.Player;
public class Oracle{
 static final Biome[] biomes={new SurfaceBiome(),new DesertBiome(),new ForestBiome(),new OceanBiome(),new RiverBiome(),new RiverBankBiome(),new RockBiome(),new IronCaveBiome(),new GoldCaveBiome(),new GemCaveBiome(),new LavaStoneCaveBiome(),new SkyBiome(),new DungeonBiome()};
 static final String[] tiles="grass dirt water rock tree sand stairsdown ironore goldore gemore lava asheddirt lapis lavastone hardrock flower cactus cloud cloudcactus infinitefall obsidian obsidianwall rawobsidian".split(" ");
 public static void main(String[]args)throws Exception{var items=List.of(args[0].split(","));var recipes=new ArrayList<Recipe>();for(int i=1;i<args.length;i++){var r=args[i].split(";");recipes.add(new Recipe(r[0],Arrays.copyOfRange(r,1,r.length)));}
 try(var sc=new Scanner(new BufferedInputStream(java.lang.System.in))){while(sc.hasNext()){
 String op=sc.next();if(op.equals("G")){int seed=sc.nextInt(),x=sc.nextInt(),y=sc.nextInt(),b=sc.nextInt(),clock=sc.nextInt();
 var f=new LevelNoise(seed,x,y,0,1,1);minicraft.level.biome.FixedClock.set(clock);
 ChunkManager map=new ChunkManager(f);biomes[b].generate(map,x,y);
 // Widen float results before decimal serialization to match the native 17-digit stream.
 java.lang.System.out.println((double)new Simplex(seed).noise3(x/7.,y/9.,3.25)+" "+f.getTemperature(x,y)+" "+f.getHeight(x,y)+" "+f.getHumidity(x,y)+" "+(double)biomes[b].getGenerationWeight(f,x,y)+" "+Arrays.asList(tiles).indexOf(map.tile.toLowerCase(Locale.ROOT).replace(" ",""))+" "+map.data+" "+map.decor);}
 else if(op.equals("C")){Recipe r=recipes.get(sc.nextInt());Player p=new Player();for(String i:items)p.inv.values.put(i,sc.nextInt());boolean before=r.checkCanCraft(p),after=r.craft(p);StringBuilder out=new StringBuilder((before?"1":"0")+" "+(after?"1":"0"));for(String i:items)out.append(" ").append(p.inv.values.get(i));java.lang.System.out.println(out);}
 else throw new IllegalArgumentException(op);
 }}}
}
