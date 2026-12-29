import json, math, os
# 18.837333s music, 30fps = 565 frames. No captions/text.
FPS=30
DUR=18.837333
TOTAL=round(DUR*FPS) # 565

# shot boundaries (seconds) chosen from audio energy peaks
bounds=[0.0,0.8,1.9,2.6,3.4,4.4,5.4,6.0,7.0,7.8,8.8,9.8,10.5,11.2,12.2,13.3,14.2,15.2,15.8,16.9,DUR]
frames=[round(b*FPS) for b in bounds]
# ensure last is TOTAL and monotonic
frames[-1]=TOTAL
for i in range(1,len(frames)):
    if frames[i] <= frames[i-1]: frames[i]=frames[i-1]+1
frames[-1]=TOTAL

def L(i): return frames[i+1]-frames[i] # length of shot i (0-based)

# helpers
def shot(id,set,look,actors,camera,vfx=None,shadow=None,setParams=None,lookOverrides=None,motionBlur="auto"):
    s={"id":id,"frames":L(idx[id]),"set":set,"look":look,"actors":actors,"camera":camera}
    if setParams: s["setParams"]=setParams
    if lookOverrides: s["lookOverrides"]=lookOverrides
    if shadow: s["shadow"]=shadow
    if vfx: s["vfx"]=vfx
    s["motionBlur"]=motionBlur
    return s

# positions on tabletPlaza. Wall at z=-29. Open area around z=-2 to 6.
# boy enters from right (+x) walking left. girl stands near left side.
BOY_START=[8, -1]
BOY_MID=[2.5,-1]
BOY_NEAR=[0.8,-1]
GIRL_POS=[-1.2,-1.2]
GIRL_POS2=[-1.0,-1.0]
CENTER=[-0.2,-1.1]

# face helpers
F=lambda f,v: {"f":f,"v":v}

# clips helpers
C=lambda clip,at:{"clip":clip,"at":at}

# camera helpers
def cam(keys,fov=47,shake=None):
    c={"fov":fov,"keys":keys}
    if shake: c["shake"]=shake
    return c
K=lambda f,pos,target,ease="linear": ({"f":f,"pos":pos,"target":target} if ease=="linear" else {"f":f,"pos":pos,"target":target,"ease":ease})

# common vfx: girl's white bow (two small white boxes) above her head
def bow(follow, y=5.55):
    # follow actor index; placed above head. actor height ~5.2, head top ~5.2
    return {"type":"props","follow":follow,"lag":0,"items":[
        {"shape":"box","pos":[-0.28,y,0.05],"size":[0.28,0.18,0.10],"color":"#f5f5f5","rotZ":0.35},
        {"shape":"box","pos":[0.28,y,0.05],"size":[0.28,0.18,0.10],"color":"#f5f5f5","rotZ":-0.35},
        {"shape":"box","pos":[0.0,y,0.05],"size":[0.12,0.12,0.12],"color":"#ffffff"},
    ]}

def rose(follow, side=1, y=3.2, zoff=0.9):
    # red bud + green stem held in front
    x = 0.65*side
    return {"type":"props","follow":follow,"lag":0,"items":[
        {"shape":"cyl","pos":[x,2.6,zoff],"size":[0.06,1.4],"color":"#3f8a3a"},
        {"shape":"box","pos":[x,3.35,zoff],"size":[0.22,0.22,0.22],"color":"#d62828"},
        {"shape":"box","pos":[x,3.52,zoff],"size":[0.12,0.12,0.12],"color":"#ff4b5c"},
    ]}

def linked_heart(follow, y=3.1, zoff=0.75):
    # two red blocks + connector, between the two characters
    return {"type":"props","follow":follow,"lag":0,"items":[
        {"shape":"box","pos":[-0.18,y,zoff],"size":[0.22,0.22,0.18],"color":"#e63946"},
        {"shape":"box","pos":[0.18,y,zoff],"size":[0.22,0.22,0.18],"color":"#e63946"},
        {"shape":"box","pos":[0.0,y-0.12,zoff],"size":[0.20,0.20,0.18],"color":"#e63946","rotZ":0.785},
        {"shape":"box","pos":[0.0,y+0.05,zoff],"size":[0.10,0.10,0.18],"color":"#ff7b8a"},
    ]}

# We'll build shots in order and record ids for length lookup
shots=[]
idx={}
def add(s):
    idx[s['id']]=len(shots)
    # temporarily set frames 0, fix after
    shots.append(s)

# S01 0.00-0.80 establish
add({"id":"s01_establish","frames":0,"set":"tabletPlaza","look":"DAY_SUN",
 "shadow":{"focus":[0,0,-8],"extent":50},
 "actors":[
   {"character":"boy","pos":[10, -1],"yaw":-90,"faces":[F(0,"neutralTalk")],"clips":[C("walk",-100)],"path":[{"f":0,"pos":[10,-1]},{"f":24,"pos":[9.2,-1]}]},
   {"character":"girl","pos":GIRL_POS,"yaw":35,"faces":[F(0,"happyArcs")]}
 ],
 "vfx":[bow(1)],
 "camera":cam([K(0,[0,5.2,18],[0,3.2,-6]),K(24,[-0.5,5.0,15],[0,3.3,-6],"easeOutQuad")],45)
})

# S02 0.80-1.90 boy enters walking
add({"id":"s02_boy_enters","frames":0,"set":"tabletPlaza","look":"DAY_SUN",
 "shadow":{"focus":[2,0,-6],"extent":50},
 "actors":[
   {"character":"boy","pos":[8.5,-1],"yaw":-90,"faces":[F(0,"neutralTalk"),F(18,"bigHappy")],"clips":[C("walk",-100)],
    "path":[{"f":0,"pos":[8.5,-1]},{"f":33,"pos":[4.8,-1]}],"look":[0.02,-0.01]},
   {"character":"girl","pos":GIRL_POS,"yaw":35,"faces":[F(0,"happyArcs")]}
 ],
 "vfx":[bow(1)],
 "camera":cam([K(0,[6.5,4.3,8.5],[5.5,3.7,-1]),K(33,[5.2,4.2,7.5],[4.5,3.8,-1],"easeOutQuad")],47)
})

# S03 1.90-2.60 boy stroll
add({"id":"s03_boy_stroll","frames":0,"set":"tabletPlaza","look":"DAY_SUN",
 "shadow":{"focus":[2,0,-6],"extent":45},
 "actors":[
   {"character":"boy","pos":[4.8,-1],"yaw":-90,"faces":[F(0,"bigHappy"),F(10,"smug")],"clips":[C("walk",-100),C("shrugOut",8)],
    "path":[{"f":0,"pos":[4.8,-1]},{"f":21,"pos":[3.2,-1]}]},
   {"character":"girl","pos":GIRL_POS,"yaw":35,"faces":[F(0,"happyArcs")]}
 ],
 "vfx":[bow(1)],
 "camera":cam([K(0,[4.8,4.1,6.5],[3.8,3.8,-1]),K(21,[4.2,4.1,5.8],[3.3,3.8,-1],"linear")],47)
})

# S04 2.60-3.40 boy notices
add({"id":"s04_boy_notices","frames":0,"set":"tabletPlaza","look":"DAY_SUN",
 "shadow":{"focus":[2,0,-4],"extent":35},
 "actors":[
   {"character":"boy","pos":[3.0,-1],"yaw":-95,"faces":[F(0,"neutralTalk"),F(8,"worried"),F(16,"bigHappy")],"clips":[C("handUpQuick",14)],
    "look":[-0.04,0.0]},
   {"character":"girl","pos":GIRL_POS,"yaw":35,"faces":[F(0,"happyArcs")]}
 ],
 "vfx":[bow(1)],
 "camera":cam([K(0,[4.8,4.7,3.5],[3.0,4.3,-1]),K(24,[4.5,4.7,3.0],[3.0,4.35,-1],"easeOutQuad")],43)
})

# S05 3.40-4.40 girl reveal
add({"id":"s05_girl_reveal","frames":0,"set":"tabletPlaza","look":"DAY_SUN",
 "shadow":{"focus":[-1,0,-6],"extent":40},
 "actors":[
   {"character":"boy","pos":[2.8,-1],"yaw":-100,"faces":[F(0,"bigHappy")]},
   {"character":"girl","pos":GIRL_POS,"yaw":25,"faces":[F(0,"happyArcs"),F(15,"bigHappy")],"clips":[C("shrugOut",10)]}
 ],
 "vfx":[bow(1)],
 "camera":cam([K(-1,[1.5,4.4,8.5],[-0.8,3.8,-1.2]),K(4,[ -0.2,4.3,5.5],[-1.0,3.9,-1.2],"easeOutCubic"),K(30,[-0.5,4.2,4.8],[-1.0,3.95,-1.2],"linear")],46)
})

# S06 4.40-5.40 girl turns
add({"id":"s06_girl_turns","frames":0,"set":"tabletPlaza","look":"DAY_SUN",
 "shadow":{"focus":[-1,0,-5],"extent":35},
 "actors":[
   {"character":"boy","pos":[2.6,-1],"yaw":-105,"faces":[F(0,"bigHappy")]},
   {"character":"girl","pos":GIRL_POS,"yaw":60,"faces":[F(0,"bigHappy"),F(18,"dotSmile")],"clips":[C("handUpQuick",6)],"look":[0.04,0.0]}
 ],
 "vfx":[bow(1)],
 "camera":cam([K(0,[-0.2,4.5,4.2],[-1.1,4.1,-1.2]),K(30,[-0.5,4.5,3.6],[-1.1,4.15,-1.2],"linear")],44)
})

# S07 5.40-6.00 eye contact boy (OTS style)
add({"id":"s07_eye_boy","frames":0,"set":"tabletPlaza","look":"DAY_SUN",
 "shadow":{"focus":[1,0,-4],"extent":35},
 "actors":[
   {"character":"boy","pos":[2.4,-0.9],"yaw":-110,"faces":[F(0,"bigHappy"),F(10,"smug")],"look":[-0.04,-0.01]},
   {"character":"girl","pos":GIRL_POS,"yaw":70,"faces":[F(0,"dotSmile")]}
 ],
 "vfx":[bow(1)],
 "camera":cam([K(0,[-0.2,4.4,2.8],[2.2,4.0,-0.9]),K(18,[-0.4,4.4,2.4],[2.2,4.05,-0.9],"linear")],46)
})

# S08 6.00-7.00 eye contact girl
add({"id":"s08_eye_girl","frames":0,"set":"tabletPlaza","look":"DAY_SUN",
 "shadow":{"focus":[0,0,-4],"extent":30},
 "actors":[
   {"character":"boy","pos":[2.2,-0.9],"yaw":-115,"faces":[F(0,"bigHappy")]},
   {"character":"girl","pos":GIRL_POS,"yaw":75,"faces":[F(0,"dotSmile"),F(12,"bigHappy"),F(24,"happyArcs")],"look":[0.04,0.0]}
 ],
 "vfx":[bow(1)],
 "camera":cam([K(0,[1.2,4.6,2.6],[-1.0,4.2,-1.1]),K(30,[0.9,4.6,2.2],[-1.0,4.25,-1.1],"easeOutQuad")],44)
})

# S09 7.00-7.80 boy approaches
add({"id":"s09_approach","frames":0,"set":"tabletPlaza","look":"DAY_SUN",
 "shadow":{"focus":[0,0,-5],"extent":40},
 "actors":[
   {"character":"boy","pos":[2.2,-0.9],"yaw":-110,"faces":[F(0,"bigHappy")],"clips":[C("walk",-100)],
    "path":[{"f":0,"pos":[2.2,-0.9]},{"f":24,"pos":[0.8,-1.0]}]},
   {"character":"girl","pos":GIRL_POS,"yaw":80,"faces":[F(0,"happyArcs"),F(12,"bigHappy")]}
 ],
 "vfx":[bow(1)],
 "camera":cam([K(0,[2.0,4.2,6.0],[0.8,3.7,-1.0]),K(24,[1.4,4.2,5.2],[0.2,3.8,-1.0],"linear")],47)
})

# S10 7.80-8.80 rose reveal
add({"id":"s10_rose_reveal","frames":0,"set":"tabletPlaza","look":"DAY_SUN",
 "shadow":{"focus":[0,0,-4],"extent":30},
 "actors":[
   {"character":"boy","pos":[0.8,-1.0],"yaw":-115,"faces":[F(0,"smug"),F(10,"bigHappy")],"clips":[C("presentPlate",4),C("reachForward",18)]},
   {"character":"girl","pos":GIRL_POS,"yaw":85,"faces":[F(0,"bigHappy")]}
 ],
 "vfx":[bow(1), rose(0, side=-1, y=3.2, zoff=0.85)],
 "camera":cam([K(-1,[2.8,4.5,4.5],[0.9,3.9,-1.0]),K(4,[2.2,4.5,3.2],[0.9,4.0,-1.0],"easeOutCubic"),K(30,[1.9,4.5,2.8],[0.9,4.05,-1.0],"linear")],44)
})

# S11 8.80-9.80 rose offer two-shot
add({"id":"s11_rose_offer","frames":0,"set":"tabletPlaza","look":"DAY_SUN",
 "shadow":{"focus":[0,0,-4],"extent":35},
 "actors":[
   {"character":"boy","pos":[0.6,-1.0],"yaw":-110,"faces":[F(0,"bigHappy"),F(15,"dotSmile")],"clips":[C("reachForward",-20)]},
   {"character":"girl","pos":GIRL_POS2,"yaw":95,"faces":[F(0,"bigHappy"),F(10,"laugh"),F(22,"bigHappy")],"clips":[C("handUpQuick",8)]}
 ],
 "vfx":[bow(1), {"type":"props","items":[
        {"shape":"cyl","pos":[-0.2,2.7,-0.3],"size":[0.06,1.2],"color":"#3f8a3a","rotZ":0.8},
        {"shape":"box","pos":[-0.55,3.25,-0.3],"size":[0.22,0.22,0.22],"color":"#d62828"},
        {"shape":"box","pos":[-0.55,3.42,-0.3],"size":[0.12,0.12,0.12],"color":"#ff4b5c"},
    ]}],
 "camera":cam([K(0,[0.2,4.3,5.0],[-0.2,3.9,-1.0]),K(30,[-0.1,4.3,4.3],[-0.2,3.95,-1.0],"linear")],47)
})

# S12 9.80-10.50 girl accepts
add({"id":"s12_accept","frames":0,"set":"tabletPlaza","look":"DAY_SUN",
 "shadow":{"focus":[-1,0,-4],"extent":30},
 "actors":[
   {"character":"boy","pos":[0.6,-1.0],"yaw":-105,"faces":[F(0,"dotSmile"),F(10,"bigHappy")]},
   {"character":"girl","pos":GIRL_POS2,"yaw":100,"faces":[F(0,"bigHappy"),F(8,"happyArcs"),F(16,"bigHappy")],"clips":[C("reachForward",4)],"look":[0.03,-0.01]}
 ],
 "vfx":[bow(1), {"type":"props","follow":1,"lag":0,"items":[
        {"shape":"cyl","pos":[0.55,2.7,0.8],"size":[0.06,1.2],"color":"#3f8a3a","rotZ":-0.4},
        {"shape":"box","pos":[0.75,3.25,0.8],"size":[0.22,0.22,0.22],"color":"#d62828"},
        {"shape":"box","pos":[0.75,3.42,0.8],"size":[0.12,0.12,0.12],"color":"#ff4b5c"},
    ]}],
 "camera":cam([K(0,[0.8,4.7,2.8],[-0.9,4.25,-1.0]),K(21,[0.6,4.7,2.4],[-0.9,4.3,-1.0],"easeOutQuad")],43)
})

# S13 10.50-11.20 shy together
add({"id":"s13_shy_together","frames":0,"set":"tabletPlaza","look":"DAY_SUN",
 "shadow":{"focus":[0,0,-4],"extent":35},
 "actors":[
   {"character":"boy","pos":[0.3,-1.0],"yaw":-100,"faces":[F(0,"bigHappy"),F(12,"dotSmile")],"look":[-0.03,0.0]},
   {"character":"girl","pos":[-0.6,-1.0],"yaw":95,"faces":[F(0,"dotSmile"),F(10,"bigHappy")],"look":[0.03,0.0]}
 ],
 "vfx":[bow(1), {"type":"props","follow":1,"lag":0,"items":[
        {"shape":"cyl","pos":[0.55,2.7,0.8],"size":[0.06,1.2],"color":"#3f8a3a","rotZ":-0.4},
        {"shape":"box","pos":[0.75,3.25,0.8],"size":[0.22,0.22,0.22],"color":"#d62828"},
        {"shape":"box","pos":[0.75,3.42,0.8],"size":[0.12,0.12,0.12],"color":"#ff4b5c"},
    ]}],
 "camera":cam([K(0,[-0.2,4.2,5.2],[-0.1,3.9,-1.0]),K(21,[-0.2,4.2,4.5],[-0.1,3.95,-1.0],"linear")],47)
})

# S14 11.20-12.20 linked heart hold
add({"id":"s14_linked_heart","frames":0,"set":"tabletPlaza","look":"DAY_SUN",
 "shadow":{"focus":[0,0,-4],"extent":30},
 "actors":[
   {"character":"boy","pos":[0.25,-1.0],"yaw":-95,"faces":[F(0,"dotSmile"),F(15,"bigHappy")],"clips":[C("reachForward",-20)],"look":[-0.02,0.01]},
   {"character":"girl","pos":[-0.55,-1.0],"yaw":90,"faces":[F(0,"bigHappy"),F(15,"happyArcs")],"clips":[C("reachForward",-20)],"look":[0.02,0.01]}
 ],
 "vfx":[bow(1), linked_heart(-1, y=3.0, zoff=0.6)],
 "camera":cam([K(0,[-0.1,3.8,3.2],[-0.15,3.5,-0.8]),K(30,[-0.1,3.7,2.8],[-0.15,3.45,-0.8],"easeOutQuad")],48)
})

# S15 12.20-13.30 walk together starts
add({"id":"s15_walk_together","frames":0,"set":"tabletPlaza","look":"DAY_SUN",
 "shadow":{"focus":[-1,0,-5],"extent":45},
 "actors":[
   {"character":"boy","pos":[0.25,-1.0],"yaw":-90,"faces":[F(0,"bigHappy")],"clips":[C("walk",-100),C("reachForward",-20)],
    "path":[{"f":0,"pos":[0.25,-1.0]},{"f":33,"pos":[-2.8,-1.0]}]},
   {"character":"girl","pos":[-0.65,-1.0],"yaw":-90,"faces":[F(0,"happyArcs"),F(16,"bigHappy")],"clips":[C("walk",-100),C("reachForward",-20)],
    "path":[{"f":0,"pos":[-0.65,-1.0]},{"f":33,"pos":[-3.7,-1.0]}]}
 ],
 "vfx":[bow(1), linked_heart(1, y=3.0, zoff=0.7)],
 "camera":cam([K(0,[1.5,4.2,5.5],[-1.0,3.7,-1.0]),K(33,[0.2,4.2,4.8],[-2.5,3.7,-1.0],"linear")],47)
})

# S16 13.30-14.20 walk together wide
add({"id":"s16_walk_wide","frames":0,"set":"tabletPlaza","look":"DAY_SUN",
 "shadow":{"focus":[-3,0,-8],"extent":60},
 "actors":[
   {"character":"boy","pos":[-2.8,-1.0],"yaw":-90,"faces":[F(0,"bigHappy")],"clips":[C("walk",-100),C("reachForward",-20)],
    "path":[{"f":0,"pos":[-2.8,-1.0]},{"f":27,"pos":[-5.2,-1.0]}]},
   {"character":"girl","pos":[-3.7,-1.0],"yaw":-90,"faces":[F(0,"bigHappy")],"clips":[C("walk",-100),C("reachForward",-20)],
    "path":[{"f":0,"pos":[-3.7,-1.0]},{"f":27,"pos":[-6.1,-1.0]}]}
 ],
 "vfx":[bow(1), linked_heart(1, y=3.0, zoff=0.7)],
 "camera":cam([K(0,[0.5,5.0,12.0],[-3.5,3.2,-2.0]),K(27,[-1.5,4.8,10.5],[-4.8,3.2,-2.0],"linear")],46)
})

# S17 14.20-15.20 look at each other
add({"id":"s17_look_each_other","frames":0,"set":"tabletPlaza","look":"DAY_SUN",
 "shadow":{"focus":[-4,0,-6],"extent":50},
 "actors":[
   {"character":"boy","pos":[-5.2,-1.0],"yaw":-85,"faces":[F(0,"bigHappy"),F(15,"dotSmile")],"clips":[C("walk",-100),C("reachForward",-20)],
    "path":[{"f":0,"pos":[-5.2,-1.0]},{"f":30,"pos":[-7.6,-1.0]}],"look":[-0.03,0.0]},
   {"character":"girl","pos":[-6.1,-1.0],"yaw":-95,"faces":[F(0,"bigHappy"),F(15,"happyArcs")],"clips":[C("walk",-100),C("reachForward",-20)],
    "path":[{"f":0,"pos":[-6.1,-1.0]},{"f":30,"pos":[-8.5,-1.0]}],"look":[0.03,0.0]}
 ],
 "vfx":[bow(1), linked_heart(1, y=3.0, zoff=0.7)],
 "camera":cam([K(0,[-3.0,4.3,6.0],[-6.2,3.8,-1.0]),K(30,[-4.2,4.3,5.2],[-7.2,3.8,-1.0],"linear")],47)
})

# S18 15.20-15.80 dusk shift
add({"id":"s18_dusk_shift","frames":0,"set":"tabletPlaza","look":"DUSK_MAGENTA",
 "shadow":{"focus":[-6,0,-8],"extent":55},
 "setParams":{"houses":{"lit":0.7}},
 "actors":[
   {"character":"boy","pos":[-7.6,-1.0],"yaw":-90,"faces":[F(0,"bigHappy")],"clips":[C("walk",-100),C("reachForward",-20)],
    "path":[{"f":0,"pos":[-7.6,-1.0]},{"f":18,"pos":[-9.0,-1.0]}]},
   {"character":"girl","pos":[-8.5,-1.0],"yaw":-90,"faces":[F(0,"happyArcs")],"clips":[C("walk",-100),C("reachForward",-20)],
    "path":[{"f":0,"pos":[-8.5,-1.0]},{"f":18,"pos":[-9.9,-1.0]}]}
 ],
 "vfx":[bow(1), linked_heart(1, y=3.0, zoff=0.7)],
 "camera":cam([K(0,[-5.0,4.5,7.5],[-8.2,3.7,-1.5]),K(18,[-5.8,4.4,6.8],[-8.8,3.7,-1.5],"linear")],46)
})

# S19 15.80-16.90 final close two-shot
add({"id":"s19_final_close","frames":0,"set":"tabletPlaza","look":"DUSK_MAGENTA",
 "shadow":{"focus":[-7,0,-6],"extent":45},
 "actors":[
   {"character":"boy","pos":[-8.8,-1.0],"yaw":-100,"faces":[F(0,"bigHappy"),F(18,"dotSmile")],"clips":[C("reachForward",-20)],"look":[-0.03,0.0]},
   {"character":"girl","pos":[-9.7,-1.0],"yaw":80,"faces":[F(0,"bigHappy"),F(18,"happyArcs")],"clips":[C("reachForward",-20)],"look":[0.03,0.0]}
 ],
 "vfx":[bow(1), linked_heart(1, y=3.0, zoff=0.7), {"type":"props","follow":1,"lag":0,"items":[
        {"shape":"cyl","pos":[0.55,2.7,0.8],"size":[0.06,1.2],"color":"#3f8a3a","rotZ":-0.4},
        {"shape":"box","pos":[0.75,3.25,0.8],"size":[0.22,0.22,0.22],"color":"#d62828"},
        {"shape":"box","pos":[0.75,3.42,0.8],"size":[0.12,0.12,0.12],"color":"#ff4b5c"},
    ]}],
 "camera":cam([K(0,[-8.0,4.4,3.5],[-9.2,4.0,-1.0]),K(33,[-8.3,4.4,3.0],[-9.2,4.05,-1.0],"easeOutQuad")],45)
})

# S20 16.90-18.84 pull-back hold
add({"id":"s20_pullback_hold","frames":0,"set":"tabletPlaza","look":"DUSK_MAGENTA",
 "shadow":{"focus":[-8,0,-10],"extent":70},
 "actors":[
   {"character":"boy","pos":[-8.8,-1.0],"yaw":-95,"faces":[F(0,"dotSmile"),F(30,"bigHappy")],"clips":[C("reachForward",-20)]},
   {"character":"girl","pos":[-9.7,-1.0],"yaw":85,"faces":[F(0,"happyArcs"),F(30,"bigHappy")],"clips":[C("reachForward",-20)]}
 ],
 "vfx":[bow(1), linked_heart(1, y=3.0, zoff=0.7), {"type":"props","follow":1,"lag":0,"items":[
        {"shape":"cyl","pos":[0.55,2.7,0.8],"size":[0.06,1.2],"color":"#3f8a3a","rotZ":-0.4},
        {"shape":"box","pos":[0.75,3.25,0.8],"size":[0.22,0.22,0.22],"color":"#d62828"},
        {"shape":"box","pos":[0.75,3.42,0.8],"size":[0.12,0.12,0.12],"color":"#ff4b5c"},
    ]}],
 "camera":cam([K(0,[-7.0,4.6,6.0],[-9.2,3.8,-1.5]),K(40,[-4.5,6.0,16.0],[-8.5,3.2,-3.0],"easeOutQuad"),K(58,[-4.2,6.2,16.8],[-8.5,3.2,-3.0],"linear")],45)
})

# assign frames
for i,s in enumerate(shots):
    s['frames']=L(i)

# fix camera key f ranges that exceed frame count? keys can be relative, but we used absolute f within shot; ensure last key <= frames-1 or u-like? we used f so ok if <= frames.
# Also some keys used -1 for whip in which is allowed.

story={"fps":FPS,"width":720,"height":960,"shots":shots,"cast":json.load(open('projects/rose-plaza/cast.json'))}
# but schema for shotsFile takes shots and optional cast separately in build? final expects shots as shotsFile.
# We'll write final.json directly as {shots: <shotsFile>, captions:[], audio:"audio/rose-plaza.wav"}
open('projects/rose-plaza/story_raw.json','w').write(json.dumps(story,indent=1))
print('shots',len(shots),'total',sum(s['frames'] for s in shots))
