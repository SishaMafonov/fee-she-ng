// Original vector artwork for the Slate backpack. Run with Node and sharp.
const sharp = require("sharp");
const fs = require("fs"), path = require("path");
const out = path.resolve(__dirname, "../Saved/PackArt");
fs.mkdirSync(out, {recursive:true});
const rect = (x,y,w,h,r,c,s="none",b=1) =>
  `<rect x="${x}" y="${y}" width="${w}" height="${h}" rx="${r}" fill="${c}" stroke="${s}" stroke-width="${b}"/>`;
const poly = (d,c,s="none",b=1)=>`<path d="${d}" fill="${c}" stroke="${s}" stroke-width="${b}" stroke-linejoin="round" stroke-linecap="round"/>`;
const line = (d,c,b=1)=>poly(d,"none",c,b);
const loop=(n,f)=>Array.from({length:n},(_,i)=>f(i)).join("");
const group=(tf,body)=>`<g transform="${tf}">${body}</g>`;
const grad=(id,a,b)=>`<linearGradient id="${id}" x2="0" y2="100%"><stop stop-color="${a}"/><stop offset="1" stop-color="${b}"/></linearGradient>`;
const ink="#0a1822", slate="#243d4b", ice="#a0c4cc", cream="#f9f2d9", orange="#ffad51";
const defs=grad("case","#ff923e","#d64622")+grad("rim","#fffbe8","#c2d5cf")+
  grad("panel","#172d3a","#101f2a")+grad("water","#224755","#183444")+
  grad("gold","#ffd682","#bd6424")+grad("sky","#24546a","#84acb0");
let jobs=[];
function art(name,w,h,body,scale=2) {
  const svg = `<svg width="${w*scale}" height="${h*scale}" viewBox="0 0 ${w} ${h}" xmlns="http://www.w3.org/2000/svg"><defs>${defs}</defs>${body}</svg>`;
  jobs.push(sharp(Buffer.from(svg)).png().toFile(path.join(out,name+".png")));
}
const fish=poly("M-26 -10 L-16 -4 Q1 -18 21 -3 L25 0 Q7 16 -16 4 L-26 10 L-23 0Z",cream)
  +line("M11 -6 Q6 0 11 6",slate,2)+rect(15,-3,3,3,1.5,slate);
const latch=rect(-8,0,16,30,3,ink)+rect(-6,1,12,17,2,slate)+rect(-5,5,10,5,1,ice)
  +rect(-5,19,10,6,2,"#445762")+rect(-2,20,4,3,1,ink);
const cooler=poly("M21 57 L188 65 L236 39 L232 130 Q232 138 226 142 L182 164 L34 150 Q25 149 25 142Z","#963322",ink,4)
  +poly("M22 55 L189 63 L184 157 Q184 164 176 163 L33 150 Q26 149 26 143Z","url(#case)",ink,2)
  +poly("M36 85 L172 93 L170 149 L39 138Z","#ea5d26","#ff9f4d",2)
  +line("M34 79 L176 89 M28 88 L31 138 M181 99 L179 149","#ffbc64",3)
  +loop(4,i=>line(`M${197+i*8} ${95-i*4} l-2 46`,"#6e2920",3))
  +poly("M14 30 L61 10 Q66 8 77 9 L234 18 L241 25 L190 49 L14 40Z",cream,ink,4)
  +poly("M31 29 L72 14 L218 22 L182 38Z","#c0cfc8")
  +poly("M10 37 Q10 31 16 31 L190 42 L189 75 L17 64 Q10 63 10 57Z","url(#rim)",ink,4)
  +poly("M190 42 L237 21 Q242 20 242 26 L242 47 Q242 51 238 53 L189 75Z","#90aab0",ink,4)
  +line("M17 37 L185 48",cream,4)+line("M18 58 L181 69","#7c9aa0",2)
  +poly("M201 62 L234 47 L233 77 L201 93Z",slate,ink,3)
  +line("M207 74 L227 65",ice,4)
  +group("translate(48 55) rotate(4)",latch)+group("translate(153 62) rotate(4)",latch)
  +group("translate(104 116) rotate(5)",rect(-32,-16,64,32,8,slate,ink,2)+fish)
  +line("M49 105 l1 22 M56 106 l1 22 M156 114 l-1 22 M149 113 l-1 22","#ac4022",3)
  +poly("M33 147 L57 149 L57 156 L34 154Z M153 157 L181 159 L181 166 L152 164Z",slate,ink,1.5);
art("Cooler",252,176,cooler,3);

// Keep the jar legible at grid size. Slate paints the live stack count.
const worm=(d,body,shine)=>line(d,"#341e2a",15)+line(d,body,11)+line(shine,"#ffcca2",2.4);
const glass=poly("M25 25 H95 V36 Q109 41 109 54 V115 Q109 131 93 132 H27 Q11 131 11 115 V54 Q11 41 25 36Z",
    "#8ed1dc",ink,5)
  +rect(18,44,84,81,12,"url(#sky)");
const worms=poly("M18 86 Q35 71 58 82 T102 78 V114 Q102 125 90 125 H29 Q18 125 18 114Z","#553330")
  +worm("M29 87 Q26 57 43 58 C62 59 42 100 72 94 Q90 91 89 66","#ef685b","M31 70 Q34 60 43 61 M66 91 Q78 95 83 84")
  +worm("M29 111 C48 116 38 79 60 77 C85 74 66 109 91 106","#ff8d70","M47 89 Q51 79 60 80 M78 96 Q81 105 91 103")
  +line("M38 52 l3 11 M46 53 l-2 10 M56 71 l2 11 M64 72 l-2 10 M82 76 l11 2 M74 101 l8 -5","#a64242",2)
  +poly("M18 113 L30 109 L40 117 L57 109 L70 113 L78 110 L87 115 L102 107 V114 Q102 125 90 125 H30 Q18 125 18 113Z","#342531")
  +line("M43 120 h3 M58 115 h3 M89 119 h2","#af704a",3);
const lid=line("M19 97 V56 Q19 47 28 44 M38 42 h9 M101 89 v19","#d9fff6",4)
  +line("M26 32 H94","#355a62",5)
  +rect(16,8,88,22,6,"url(#case)",ink,5)
  +rect(20,10,80,5,2,"#ffda80")
  +loop(10,i=>line("M"+(24+8*i)+" 18 v7","#a44425",3));
art("Bait",120,140,glass+worms+lid,3);
art("BaitEmpty",120,140,glass+line("M33 95 l31 -31 M46 100 l27 -27","#87b8c2",5)+lid,3);

// Each lid and silhouette should still be distinguishable in a 36 px slot.
const jar=(name,body,cap,light,ribs)=>art(name+"Bait",120,140,glass+body+
  lid.replace("url(#case)",cap).replace("#ffda80",light).replaceAll("#a44425",ribs),3);
const kernel=poly("M-12 -6 Q-9 -12 7 -10 Q14 -9 11 2 L7 10 Q0 14 -8 9Z","#ffbd22","#713c12",3)
  +line("M-7 -4 Q-4 -7 5 -6","#fff39a",4)+line("M-5 7 L3 8","#e8810a",3);
jar("Corn",loop(3,j=>loop(3,i=>group(`translate(${35+i*24} ${64+j*22}) rotate(${(i+2*j)%3*25-25})`,kernel))),
  "#ffbd22","#ffef93","#c97a0c");
const minnow=poly("M-20 1 L-32 -9 L-30 1 L-32 10 L-20 4 Q10 19 31 1 Q17 -15 -10 -6Z",
  "#83e3d3",ink,3)+poly("M-18 2 Q12 6 29 1 Q11 15 -18 2",cream)
  +line("M-15 0 Q1 -6 11 -4","#268890",3)+rect(16,-4,6,6,3,ink);
jar("Minnow",loop(3,j=>group(`translate(60 ${64+j*22}) scale(${j===1?-1:1} 1) rotate(-8)`,minnow)),
  "#29bfa9","#96fff0","#116c79");
const shrimp=poly("M34 66 Q70 35 91 70 Q108 111 53 114 L38 119 L44 106 L37 95 L55 101 Q80 100 76 81 Q71 70 52 83Z",
  "#ff8977","#642339",4)+line("M60 54 L63 78 M80 59 L72 76 M92 75 L77 81 M92 94 L76 90 M76 108 L69 97","#ffe4ba",4)
  +rect(45,63,8,8,4,ink)+line("M35 65 Q19 71 30 88 M52 83 L48 90 M61 80 L58 89 M70 82 L66 91","#ffb298",3);
jar("Shrimp",shrimp,"#fa7190","#ffd0bf","#9b304b");
const anchovy=poly("M-25 0 L-33 -9 L-32 0 L-33 10 L-23 4 Q6 13 34 0 Q15 -14 -25 0Z",
  "#5591dd",ink,3)+poly("M-22 2 L31 0 Q9 10 -22 2",cream)
  +line("M-17 0 Q1 -4 13 -4","#a8e7ff",3)+rect(19,-4,5,5,2.5,ink);
jar("Anchovy",loop(3,i=>group(`translate(${38+i*22} 85) rotate(-78)`,anchovy)),
  "#9387fa","#e0ceff","#403b98");

const reel=rect(16,401,13,35,3,slate,ink,2)+line("M21 410 L32 423 L32 442",ice,5)
  +rect(18,421,31,34,14,ink)+rect(20,423,27,29,13,"url(#gold)",ink,2)
  +rect(25,428,17,18,8,slate,cream,1.5)+rect(30,433,7,8,3,orange)
  +line("M34 438 L44 449 L44 458",ink,4)+rect(39,454,10,7,3,cream,ink,2);
const rod=line("M12 518 L13 413 L14 306 L17 16",ink,5)
  +line("M13 388 L18 17",ice,1.4)
  +line("M33 426 L26 346 L24 236 L22 140 L21 65 L21 16","#c2e9ec",1.3)
  +[16,65,140,236,346].map((y,i)=>group(`translate(${17-i} ${y})`,
    rect(0,-3,7+i,6,2,"none",ice,1.8)+rect(-3,-6,6,11,1,"#e77836",ink,1)+rect(-3,-3,6,2,0,cream))).join("")
  +rect(6,382,14,131,5,slate,ink,2)+rect(5,386,16,24,4,"url(#gold)",ink,2)
  +rect(4,444,17,64,4,"#d69351",ink,2)+loop(10,i=>line(`M6 ${448+i*6} l13 2`,"#9a552b",1.5))
  +rect(3,507,19,13,4,slate,ink,2)+rect(5,509,15,3,1,ice)
  +rect(5,435,16,6,1,cream,ink,1)+reel;
art("Rod",54,532,rod,3);
art("RodDetail",300,170,group("translate(112 82) rotate(63) scale(1.6) translate(-19 -425)",rod),3);
const pro=rod.replaceAll("#d69351","#21b6a6").replaceAll("#9a552b","#145659")
  .replaceAll("#e77836","#25c4bf").replaceAll(slate,"#0b666b")
  +rect(4,453,17,3,1,orange)+rect(4,459,17,3,1,orange);
art("Rod2",54,532,pro,3);
art("RodDetail2",300,170,group("translate(112 82) rotate(63) scale(1.6) translate(-19 -425)",pro),3);
const drill = line("M161 16 H202 V55 H242 V36 H285",ink,12)
  +line("M161 16 H202 V55 H242 V36 H285",ice,6)
  +rect(258,25,33,20,6,slate,ink,3)+rect(261,28,26,4,2,"#527984")
  +rect(168,7,30,17,4,slate,ink,3)
  +rect(17,29,151,13,3,"#d84d21",ink,3)
  +loop(5,i=>group(`translate(${24+i*24} 0)`,
    poly("M-7 12 Q22 19 24 56 L14 60 Q10 29 -15 20Z","url(#case)",ink,2.4)
    +line("M-6 15 Q15 23 19 50","#ffcb63",3)))
  +poly("M7 25 L21 32 L12 55 L4 51Z",ice,ink,2)
  +poly("M143 23 L157 23 L157 11 L168 11 L168 44 L143 44Z",slate,ink,3)
  +rect(139,25,11,20,2,orange,ink,2)+rect(156,31,6,6,3,ice);
art("Drill",300,170,group("translate(150 85) rotate(-21) translate(-150 -36)",drill),.3);
art("DrillDetail",300,170,group("translate(150 85) rotate(-21) translate(-150 -36)",drill),3);

function trees(n,base,height,color) {
  return loop(n,i=>{
    const h=height*(.45+.53*Math.cos(i*13.2)**2)*(1-.68*Math.sin(i/n*Math.PI));
    return group(`translate(${i*336/(n-1)} ${base}) scale(${h/40})`,
      poly("M-12 0 L-6 -12 L-10 -12 L-4 -21 L-7 -21 L0 -40 L7 -21 L4 -21 L10 -12 L6 -12 L12 0Z",color))
  });
}
const vista=rect(0,0,336,198,0,"url(#sky)")
  +rect(219,21,80,80,40,"#ffca80")
  +line("M180 44 h48 M258 70 h64 M24 51 h50 M36 46 h12","#c0cfc2",1.3)
  +poly("M0 94 L55 40 L95 73 L115 64 L172 110 L199 82 L214 89 L287 51 L336 86 V190 H0Z","#577e8e")
  +poly("M6 88 L55 40 L95 73 L63 60 L69 74 L50 54 L41 72 L40 62Z M238 76 L287 51 L334 84 L291 67 L295 78 L275 64Z","#bad2d0")
  +poly("M0 76 L42 96 L70 92 L151 140 L264 116 L336 87 V183 H0Z","#345e71")
  +trees(50,149,62,"#264858")+rect(0,146,336,52,0,"url(#water)")
  +trees(28,156,76,"#183646")
  +line("M5 164 h70 M237 165 h79 M224 173 h44 M45 179 h54 M268 186 h52","#41606a",1.3)
  +rect(65,154,206,17,9,"#112631");
const bag=line("M12 14 V9 Q12 4 17 4 H23 Q28 4 28 9 V14",orange,3)
  +rect(4,11,32,31,9,"none",orange,3)+rect(9,26,22,12,3,orange)
  +line("M16 19 h8",orange,3)+line("M13 30 h14",ink,2);
const mouse=rect(0,0,14,20,7,"none",ice,1.6)+line("M7 4 v4",ice,2);
const lock=rect(0,7,14,12,3,ice)+line("M3 9 V5 A4 4 0 0 1 11 5 V9",ice,2)
  +rect(6,11,2,5,1,slate);
const panel=loop(12,i=>rect(5+i,7+i,990-2*i,752-2*i,25-i,"#0000000c"))
  +rect(16,12,968,736,19,"url(#panel)","#536973",1.5)
  +group("translate(46 31)",bag)
  +line("M48 91 H952 M48 694 H952","#355160")
  +rect(914,35,38,38,10,"#243c4a","#426170")
  +line("M927 48 l12 12 M927 60 l12 -12","#d3e2e4",2.4)
  +loop(100,i=>rect(48+i%10*54,140+Math.floor(i/10)*54,51,51,5,"#0f202c","#314857"))
  +rect(616,140,336,402,10,"#1d3544","#3d5967")
  +'<clipPath id="window"><rect width="336" height="198" rx="10"/></clipPath>'
  +'<g transform="translate(616 140)" clip-path="url(#window)">'+vista+'</g>'
  +line("M640 449 H928","#385462")
  +rect(616,594,336,83,9,"#1c3443","#3b5765")
  +rect(626,604,86,63,7,"#102633")
  +group("translate(883 568) scale(.8) translate(0 -9)",lock)
  +group("translate(49 710)",mouse)
  +rect(846,706,30,26,5,"#273c49","#546671");
art("Panel",1000,762,panel);
art("Tile",56,56,rect(1,1,54,54,6,"white"));
art("Outline",56,56,rect(1.5,1.5,53,53,6,"none","white",2));
const rocket = rect(65,75,10,70,4,"#e39952",ink,3)
  +line("M55 86 Q35 93 47 108 T36 127",ink,5)
  +poly("M51 64 L35 90 L35 105 L70 88 L105 105 L105 90 L89 64 Z","#ef393e",ink,3)
  +rect(48,22,44,72,6,"#117289",ink,3)
  +rect(51,26,6,63,3,"#54c5cc")
  +rect(46,80,48,13,3,"url(#gold)",ink,3)
  +poly("M70 39 L75 52 L89 52 L78 61 L82 74 L70 66 L58 74 L62 61 L51 52 L65 52 Z","#ffdc68",ink,2)
  +poly("M70 -6 Q89 9 101 32 L39 32 Q51 9 70 -6 Z","#f43a40",ink,3)
  +poly("M69 0 L58 28 L47 28 Z","#ff9c6a")
  +rect(39,26,62,9,3,"url(#gold)",ink,3);
art("Firework",140,140,group("rotate(38 70 70)",rocket),3);
// Additive canvas draws use RGB intensity, so the halo falls to black.
art("Spark",64,64,'<radialGradient id="halo"><stop stop-color="white"/><stop offset=".26" stop-color="#969696"/><stop offset=".58" stop-color="#343434"/><stop offset="1" stop-color="black"/></radialGradient>'+rect(0,0,64,64,0,"url(#halo)"));
Promise.all(jobs).catch(e=>{console.error(e);process.exitCode=1;});
