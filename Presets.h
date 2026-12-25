// name, LF MF HF (dB), freq index LF MF HF, 560 bands 31..16k (m=0 dB, 1 letter=1 dB), comp1, warmth1, mode1, comp2, warmth2, mode2
// mode: 0 Buss, 1 G.P., 2 Tracking, 3 Spank
struct Preset { const char* name; int l,m,h; const char* f; const char* g; int c1,w1,s1,c2,w2,s2; };
static const Preset presets[50] = {
{"Modern Punch",2,-1,2,"234","monllmnnnm",4,2,3,2,1,0},{"Warm Air",1,0,3,"216","mnnmmmmnop",2,3,0,1,2,0},
{"Bright Clarity",0,1,3,"236","mmmllmnooo",2,1,1,1,0,0},{"Deep Bass",4,-1,0,"022","ppomlmmmmm",3,2,0,2,2,1},
{"Clean Vocal",-3,1,2,"233","iklmmnoonn",4,1,2,2,0,1},{"Smooth Master",1,0,1,"215","mnmmmmmmnn",2,2,0,1,1,0},
{"Punchy Rock",2,2,2,"232","mononnoonm",4,3,3,3,2,1},{"Soft Presence",0,1,1,"233","mmmmmnnnmm",2,1,0,1,1,0},
{"Vintage EQ",2,-1,1,"212","lnnmllmmlk",2,4,1,1,3,0},{"Dance Floor",3,-2,2,"224","opnlkmmnoo",4,2,0,3,1,3},
{"EDM Clarity",2,-2,3,"235","nomlkmnoop",4,1,1,2,1,0},{"Club Power",4,-1,1,"123","ppomlmnnnm",5,3,3,3,2,0},
{"Radio Ready",1,2,2,"234","lnnmmnoonm",5,2,1,4,1,0},{"Studio Mix",1,0,1,"224","mnmmmmmnnn",2,2,0,2,1,1},
{"Acoustic Nice",-1,1,2,"424","klmmmmnnoo",3,2,2,1,1,0},{"Vocal Warmth",1,1,0,"412","klnonmnmmm",4,4,2,2,3,1},
{"Deep House",3,-1,1,"123","opomlllmnn",3,3,0,3,2,1},{"Progressive Energy",2,0,2,"234","nonlmmnnoo",4,2,1,3,1,0},
{"Tropical House",2,1,3,"235","monmmnnooo",3,2,0,2,1,0},{"Festival Lead",-1,3,3,"243","jklmnopoon",4,3,3,2,2,1},
{"Electro Punch",3,1,2,"233","nponlmnoon",5,3,3,3,2,3},{"Bass Control",2,-2,0,"212","noolkmmmmm",6,2,2,4,1,0},
{"Sub Enhancer",5,0,0,"012","rqomlmmmmm",3,3,0,2,2,0},{"Wide Stereo",1,-1,3,"225","mnmlklmnop",2,1,0,1,0,0},
{"Analog Warmth",2,0,-1,"212","mnonnmmllk",3,5,0,2,4,1},{"Vintage Tape",2,1,-2,"122","lnonmmmlki",3,6,1,2,5,0},
{"Drum Attack",2,-2,3,"243","mnolkmopon",5,2,3,3,2,3},{"Kick Punch",4,-3,1,"202","nqpkjlonmm",5,2,3,3,1,1},
{"Snare Presence",0,3,2,"533","jlonmnpomm",5,2,3,2,1,2},{"Guitar Shine",-2,2,2,"443","ijmmmnooon",3,2,1,2,1,0},
{"Piano Warmth",1,0,1,"412","lmnonmmnnm",2,3,0,1,2,0},{"Synth Bright",-1,1,4,"234","kmmmmnoppo",3,2,1,2,1,0},
{"Vocal Air",-2,0,4,"436","jlmmmmnopr",3,1,2,1,0,0},{"Female Vocal",-3,1,3,"535","hjlmmnoopp",4,2,2,2,1,1},
{"Male Vocal",-1,2,2,"322","jlnmlmooon",4,3,2,2,2,1},{"Master Glue",1,0,1,"214","mnmmmmmmnn",3,2,0,2,1,0},
{"Gentle Compression",0,0,0,"223","mmmmmmmmmm",2,1,0,0,0,0},{"Heavy Compression",1,0,1,"223","mmmmmmmmmm",8,3,3,4,2,2},
{"Parallel Punch",3,0,2,"233","monmmmnonm",7,4,3,3,2,0},{"Smooth Dynamics",0,0,0,"223","mmmmmmmmmm",3,2,1,3,1,0},
{"Hip Hop Power",4,-1,1,"113","qqomlmnnmm",5,4,3,3,2,1},{"Reggaeton Mix",4,-1,2,"123","pqomlmnonn",5,2,1,3,2,3},
{"Latin Pop",2,1,2,"234","monmmnoonn",4,2,1,2,1,0},{"Melodic House",2,0,2,"225","nonmlmnnoo",3,3,0,2,2,0},
{"Progressive House",3,-1,2,"124","opnllmnnoo",4,2,0,3,1,1},{"Festival EDM",4,-2,3,"135","pponkmnopp",6,2,3,3,2,0},
{"Cinematic Warmth",3,-1,0,"112","ooonmmmmll",3,4,0,2,3,0},{"Clean Mastering",0,0,1,"226","lmmmmmmmnn",2,0,0,1,0,0},
{"Loud Master",2,0,2,"224","mnmmmmnnnn",6,3,1,5,2,3},{"ATX JP Signature",3,1,3,"234","nonmlmnoop",4,3,3,2,2,0}};
