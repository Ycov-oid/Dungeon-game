/* ui_server.inc -- web front-end for Dungeon.c
   The browser only DISPLAYS the game. Every rule (combat, loot, XP, crafting,
   puzzles, timers, saves) runs here in C, using the tables and functions of
   Dungeon.c.  Build with:  gcc Dungeon.c -o Dungeon.exe -lm -lws2_32          */
#include <stdarg.h>

#define MATS(X) X(holy_tears,"Holy Tears") X(goblin_eyes,"Goblin Eyes") X(goblin_cloth,"Goblin Cloth") X(orc_blood,"Orc Blood") X(orc_meat,"Orc Meat") X(cobra_venom,"Cobra Venom") X(cobra_scales,"Cobra Scales") X(magic_dust,"Magic Dust") X(wraith_skull,"Wraith Skull") X(wyvern_blood,"Wyvern Blood") X(dragon_blood,"Dragon Blood")
#define POTS(X) X(lesser_healing_potion,"Lesser Healing Potion") X(moderate_healing_potion,"Moderate Healing Potion") X(full_healing_potion,"Full Healing Potion") X(lesser_strength_potion,"Lesser Strength Potion") X(moderate_strength_potion,"Moderate Strength Potion") X(full_strength_potion,"Full Strength Potion") X(lesser_stun_splash,"Lesser Stun Splash") X(moderate_stun_splash,"Moderate Stun Splash") X(full_stun_splash,"Full Stun Splash") X(return_potion,"Return Potion") X(monster_aroma,"Monster Aroma") X(intelligence_potion,"Intelligence Potion")
#define COST(X) MATS(X) X(lesser_healing_potion,"Lesser Healing Potion") X(moderate_healing_potion,"Moderate Healing Potion")

enum { S_NONE, S_MENU, S_PUZ, S_WON, S_LOST, S_GATE };
typedef struct { int st,f,mobs,boss,aro,stun,dmg,lim,pen,hp,nl; DWORD t0; Monster_t m; char q[200],a[24],lg[8][110]; } Run_t;

static Run_t R;
static int G_ready=0, G_aro=0, G_quit=0, jl=0;
static char J[24000], UIP[MAX_PATH*2];
static CRITICAL_SECTION CS;
static const DungeonLevel_t *FLR[5]={&DUNGEON_FLOOR1,&DUNGEON_FLOOR2,&DUNGEON_FLOOR3,&DUNGEON_FLOOR4,&DUNGEON_FLOOR5};
static const char *CIN[9]={"Lesser Healing Potion (+50 HP)","Moderate Healing Potion (+150 HP)","Full Healing Potion (+300 HP)","Lesser Strength Potion (x2 damage)","Moderate Strength Potion (x3 damage)","Full Strength Potion (x4 damage)","Lesser Stun Splash (1 turn)","Moderate Stun Splash (2 turns)","Full Stun Splash (3 turns)"};

static void P(const char *f,...){ va_list a; va_start(a,f); if(jl<(int)sizeof J-1) jl+=vsnprintf(J+jl,sizeof J-jl,f,a); va_end(a); }
static void cut(void){ if(jl>0&&J[jl-1]==',') J[--jl]=0; }
static void L(const char *f,...){ va_list a; if(R.nl==8){ memmove(R.lg[0],R.lg[1],7*110); R.nl=7; } va_start(a,f); vsnprintf(R.lg[R.nl++],110,f,a); va_end(a); }
static int *cip(int i){ Inv_t *v=&g_Player.inventory; int *t[9]={&v->lesser_healing_potion,&v->moderate_healing_potion,&v->full_healing_potion,&v->lesser_strength_potion,&v->moderate_strength_potion,&v->full_strength_potion,&v->lesser_stun_splash,&v->moderate_stun_splash,&v->full_stun_splash}; return t[i]; }

/* ---- encounters (same rules as FloorLoop / DungeonFight) ---- */
static void spawn(const Monster_t *b,int boss){
    R.m=*b;
    if(R.aro){ R.m.max_hp=(int)(R.m.max_hp*1.5); R.m.damage=(int)(R.m.damage*1.5); R.m.experience_value=(int)(R.m.experience_value*1.5); }
    R.hp=R.m.max_hp; R.boss=boss; R.nl=0;
    L(boss?"%s bars the way. Its riddle awaits.":"A %s lurches out of the dark.",R.m.name);
    R.st=S_MENU;
}
static void enc(void){
    if(R.mobs<3) spawn(FLR[R.f]->monster_group[rand()%3],0);
    else if(g_Player.inventory.return_potion>0) R.st=S_GATE;
    else spawn(FLR[R.f]->boss_monster,1);
}
static void lose(void){
    g_Player.stats.current_hp=1; g_Player.stats.attack_multiplier=1;
    L("You are defeated by %s. The dark keeps all but your last breath.",R.m.name); R.st=S_LOST;
}
static void win(void){
    Inv_t b=g_Player.inventory; float g=g_Player.stats.gold; int lv=g_Player.stats.level;
    award_loot(&R.m,FLR[R.f]->loot_table);
    L("%s falls! +%.2f gold.",R.m.name,g_Player.stats.gold-g);
    if(g_Player.stats.level>lv) L("LEVEL UP! You are now level %d. HP restored.",g_Player.stats.level);
#define D(fld,nm) if(g_Player.inventory.fld>b.fld) L("Looted: " nm ".");
    MATS(D)
#undef D
    R.st=S_WON;
}
/* monster phase, exactly as DungeonFight: ch = '1' attack, '2' run, '3' item */
static void after(int ch){
    if(R.hp<=0){ win(); return; }
    if(R.stun>0){ L("%s is STUNNED and cannot attack! (%d turn(s) left)",R.m.name,R.stun); R.stun--; }
    else if(!R.boss||ch!='1'){
        if(ch!='2'||rand()%100>=50){ g_Player.stats.current_hp-=R.m.damage; L("%s strikes you for %d damage!",R.m.name,R.m.damage); }
    }
    if(g_Player.stats.current_hp<=0) lose(); else R.st=S_MENU;
}

/* ---- boss puzzles (same formulas as the console fights) ---- */
static void puz(void){
    R.lim=10;
    switch(R.f){
    case 0:{ int a=rand()%8+2,b=rand()%8+2; R.pen=15; sprintf(R.q,"Etched on the gate: a rectangle with sides %d and %d. What is its area?",a,b); sprintf(R.a,"%d",a*b); break; }
    case 1:{ float d=(float)(rand()%41+10),s=(float)(rand()%5+5); R.pen=20; sprintf(R.q,"An arrow flies at you from %.0f m away at %.0f m/s. How many whole seconds do you have to dodge? (round down)",d,s); sprintf(R.a,"%d",(int)floor(d/s)); break; }
    case 2:{ int a=rand()%10+25,b=rand()%10+25; R.pen=25; sprintf(R.q,"A plank is missing: legs a = %d and b = %d. What is the hypotenuse c, rounded to the nearest whole number?",a,b); sprintf(R.a,"%d",(int)round(sqrt((double)(a*a+b*b)))); break; }
    case 3:{ float F=(float)(rand()%101+50),m=(float)(rand()%11+5); R.pen=35; sprintf(R.q,"A %.0f kg boulder blocks the path and you push with %.0f N. What is the acceleration (a = F/m) in m/s2, rounded to the nearest whole number?",m,F); sprintf(R.a,"%d",(int)round((double)F/m)); break; }
    default: R.pen=40; R.lim=8; generate_random_signature(R.a,10); sprintf(R.q,"M.A.D.Z unleashes a Kernel DDoS! Type the signature exactly: %s",R.a);
    }
    R.t0=GetTickCount(); R.st=S_PUZ;
}
static void answer(const char *v){
    int ok=*v && !strcmp(v,R.a) && GetTickCount()-R.t0<=(DWORD)R.lim*1000+1500; /* +1.5s network grace */
    if(ok){
        R.hp-=R.dmg; L("CORRECT! You strike %s for %d damage!",R.m.name,R.dmg);
        if(g_Player.inventory.intelligence_potion>0){ g_Player.inventory.intelligence_potion--; L("Intelligence Potion consumed."); }
    } else { g_Player.stats.current_hp-=R.pen; L("%s You take %d damage!",*v?"INCORRECT!":"TIME OUT!",R.pen); }
    after('1');
}
static void attack(void){
    int d=(20+g_Player.stats.level*10)*g_Player.stats.attack_multiplier;
    g_Player.stats.attack_multiplier=1;
    if(R.boss){ R.dmg=d; puz(); return; }
    R.hp-=d; L("You hit %s for %d damage!",R.m.name,d); after('1');
}
static void use(int i){
    PlayerStats_t *s=&g_Player.stats;
    if(i<0||i>8||*cip(i)<=0) return;
    (*cip(i))--;
    if(i<3){ int h=i==0?50:i==1?150:300; s->current_hp=(int)fmin(s->current_hp+h,s->maximum_hp); L("Used %s. Healed %d HP.",CIN[i],h); }
    else if(i<6){ s->attack_multiplier=i-1; L("Used %s. Your next strike is x%d.",CIN[i],i-1); }
    else { R.stun=i-5; L("Threw %s. %s is stunned for %d turn(s)!",CIN[i],R.m.name,i-5); }
    after('3');
}

/* ---- JSON state sent to the browser ---- */
static void state(const char *m){
    PlayerStats_t *s=&g_Player.stats; Inv_t *v=&g_Player.inventory;
    FILE *sf=fopen(SAVE_FILE,"rb"); int sv=sf!=NULL; if(sf) fclose(sf);
    jl=0; P("{\"msg\":\"%s\",\"save\":%d,\"aro\":%d,",m,sv,G_aro);
    if(!G_ready){ P("\"p\":null}"); return; }
    P("\"p\":{\"name\":\"%s\",\"lv\":%d,\"xp\":%d,\"nx\":%d,\"mhp\":%d,\"hp\":%d,\"gold\":%.2f,\"pd\":%d,\"inv\":{",g_Player.player_name,s->level,s->experience,s->level*100,s->maximum_hp,s->current_hp,s->gold,(20+s->level*10)*s->attack_multiplier);
#define J1(fld,nm) P("\"" nm "\":%d,",v->fld);
    POTS(J1) cut(); P("},\"mat\":{"); MATS(J1) cut(); P("}},\"rc\":[");
#undef J1
#define J2(fld,nm) if(r->fld>0) P("[\"" nm "\",%d,%d],",r->fld,v->fld);
    for(int i=0;i<G_NUM_RECIPES;i++){
        const Recipe_t *r=g_Recipes[i];
        P("{\"n\":\"%s\",\"can\":%d,\"c\":[",r->crafted_item_name,check_recipe_requirements(r)); COST(J2) cut(); P("]},");
    }
#undef J2
    cut(); P("],\"run\":");
    if(R.st==S_NONE){ P("null}"); return; }
    P("{\"st\":%d,\"f\":%d,\"boss\":%d,\"stun\":%d,\"mon\":{\"n\":\"%s\",\"hp\":%d,\"max\":%d},\"log\":[",R.st,R.f,R.boss,R.stun,R.m.name,R.hp,R.m.max_hp);
    for(int i=0;i<R.nl;i++) P("\"%s\",",R.lg[i]);
    cut(); P("],\"items\":[");
    for(int i=0;i<9;i++) if(*cip(i)>0) P("{\"i\":%d,\"n\":\"%s\",\"q\":%d},",i,CIN[i],*cip(i));
    cut(); P("],\"pz\":{\"q\":\"%s\",\"lim\":%d,\"hint\":\"%s\"}}}",R.st==S_PUZ?R.q:"",R.lim,(R.st==S_PUZ&&v->intelligence_potion>0)?R.a:"");
}

/* ---- actions from the browser ---- */
static void api(const char *a,const char *v){
    static char MB[120]; const char *m=""; int n=atoi(v); PlayerStats_t *s=&g_Player.stats;
    if(!strcmp(a,"quit")) G_quit=1;
    else if(!strcmp(a,"new")){
        memset(&g_Player,0,sizeof g_Player); snprintf(g_Player.player_name,21,"%s",*v?v:"Wanderer");
        s->level=1; s->maximum_hp=s->current_hp=100; s->gold=50.0f; s->attack_multiplier=1;
        g_Player.inventory.lesser_healing_potion=1; g_Player.inventory.return_potion=10;
        G_ready=1; R.st=S_NONE; m="Welcome, adventurer. Your descent begins.";
    }
    else if(!strcmp(a,"load")){
        FILE *f=fopen(SAVE_FILE,"rb");
        if(f&&fread(&g_Player,sizeof g_Player,1,f)==1){ G_ready=1; R.st=S_NONE; m="Game loaded successfully!"; }
        if(f) fclose(f);
    }
    else if(!G_ready){}
    else if(!strcmp(a,"save")){
        FILE *f=fopen(SAVE_FILE,"wb");
        if(f){ fwrite(&g_Player,sizeof g_Player,1,f); fclose(f); m="Game saved successfully!"; } else m="Error saving game.";
    }
    else if(!strcmp(a,"buy")&&R.st==S_NONE&&n>=1&&n<=10){
        float c=POTION_LESSER_HEAL.cost*n;
        if(s->gold>=c){ s->gold-=c; g_Player.inventory.lesser_healing_potion+=n; m="Potions purchased."; } else m="Not enough gold!";
    }
    else if(!strcmp(a,"heal")&&R.st==S_NONE){
        float c=(s->maximum_hp-s->current_hp)*0.5f;
        if(s->current_hp<s->maximum_hp&&s->gold>=c){ s->gold-=c; s->current_hp=s->maximum_hp; m="You have been healed by divine light!"; }
        else m="You cannot pay for a full healing.";
    }
    else if(!strcmp(a,"craft")&&R.st==S_NONE&&n>=0&&n<G_NUM_RECIPES){
        if(check_recipe_requirements(g_Recipes[n])){ craft_item(g_Recipes[n]); snprintf(MB,120,"Crafted: %s.",g_Recipes[n]->crafted_item_name); m=MB; }
        else m="You are missing materials.";
    }
    else if(!strcmp(a,"aroma")&&R.st==S_NONE){
        if(g_Player.inventory.monster_aroma>0&&!G_aro){ g_Player.inventory.monster_aroma--; G_aro=1; m="A powerful scent fills the air..."; }
    }
    else if(!strcmp(a,"go")&&R.st==S_NONE&&n>=0&&n<5){
        memset(&R,0,sizeof R); R.f=n; R.aro=G_aro; G_aro=0; s->attack_multiplier=1; enc();
    }
    else if(R.st==S_NONE){}
    else if(!strcmp(a,"face")&&R.st==S_GATE) spawn(FLR[R.f]->boss_monster,1);
    else if(!strcmp(a,"retreat")&&R.st==S_GATE){ g_Player.inventory.return_potion--; R.st=S_NONE; m="You shatter the potion and teleport back to town!"; }
    else if(!strcmp(a,"atk")&&R.st==S_MENU) attack();
    else if(!strcmp(a,"use")&&R.st==S_MENU) use(n);
    else if(!strcmp(a,"flee")&&R.st==S_MENU){
        if(rand()%100<50){ R.st=S_NONE; m="Successfully escaped!"; } else { L("Failed to escape!"); after('2'); }
    }
    else if(!strcmp(a,"ans")&&R.st==S_PUZ) answer(v);
    else if(!strcmp(a,"next")){
        if(R.st==S_LOST) R.st=S_NONE;
        else if(R.st==S_WON){
            if(R.boss){ R.st=S_NONE; snprintf(MB,120,R.f==4?"M.A.D.Z collapses. The Aether Core is yours!":"Floor %d cleared!",R.f+1); m=MB; }
            else { R.mobs++; enc(); }
        }
    }
    state(m);
}

/* ---- tiny local HTTP server (127.0.0.1 only) ---- */
static void reply(SOCKET c,const char *type,const char *b,int n){
    char h[200]; int k=sprintf(h,"HTTP/1.1 200 OK\r\nContent-Type: %s\r\nContent-Length: %d\r\nCache-Control: no-store\r\nConnection: close\r\n\r\n",type,n);
    send(c,h,k,0); send(c,b,n,0);
}
static void handle(SOCKET c,char *rq){
    if(!strncmp(rq,"GET /api/",9)){
        char a[16]={0},v[40]={0},*p=rq+9; int i=0;
        while(*p&&*p!='?'&&*p!=' '&&i<15) a[i++]=*p++;
        if(!strncmp(p,"?v=",3)){ p+=3; i=0; while(*p&&*p!=' '&&*p!='&'&&i<39) v[i++]=*p++; }
        api(a,v); reply(c,"application/json",J,jl);
    } else if(!strncmp(rq,"GET / ",6)){
        FILE *f=fopen(UIP,"rb"); if(!f) return;
        fseek(f,0,SEEK_END); long n=ftell(f); rewind(f);
        char *b=malloc(n); fread(b,1,n,f); fclose(f);
        reply(c,"text/html; charset=utf-8",b,(int)n); free(b);
    } else { const char *e="HTTP/1.1 404 Not Found\r\nContent-Length: 0\r\nConnection: close\r\n\r\n"; send(c,e,(int)strlen(e),0); }
}
static DWORD WINAPI conn(LPVOID p){
    SOCKET c=(SOCKET)(UINT_PTR)p; char rq[1024]; int n=recv(c,rq,sizeof rq-1,0);
    if(n>0){ rq[n]=0; EnterCriticalSection(&CS); handle(c,rq); LeaveCriticalSection(&CS); }
    closesocket(c); if(G_quit) ExitProcess(0);
    return 0;
}
static int run_ui_server(void){
    WSADATA w; char e[MAX_PATH]; int i;
    const char *rel[]={"\\ui\\index.html","\\..\\ui\\index.html","\\..\\..\\ui\\index.html","\\..\\..\\..\\ui\\index.html"};
    WSAStartup(MAKEWORD(2,2),&w); GetModuleFileNameA(NULL,e,MAX_PATH); *strrchr(e,'\\')=0; UIP[0]=0;
    for(i=0;i<4;i++){ snprintf(UIP,sizeof UIP,"%s%s",e,rel[i]); FILE *f=fopen(UIP,"rb"); if(f){ fclose(f); break; } UIP[0]=0; }
    if(!UIP[0]){ fprintf(stderr,"Could not find ui\\index.html near the game.\n"); return 1; }
    SOCKET s=socket(AF_INET,SOCK_STREAM,IPPROTO_TCP); struct sockaddr_in ad; memset(&ad,0,sizeof ad);
    ad.sin_family=AF_INET; ad.sin_addr.s_addr=inet_addr("127.0.0.1"); ad.sin_port=htons(8147);
    if(bind(s,(struct sockaddr*)&ad,sizeof ad)||listen(s,8)){ fprintf(stderr,"Port 8147 is busy. Close the other game window and try again.\n"); return 1; }
    fprintf(stderr,"Aether Descent is running at http://127.0.0.1:8147/\nKeep this window open. Press Ctrl+C to stop.\n");
    InitializeCriticalSection(&CS);
    freopen("NUL","w",stdout);   /* silence the console printf calls inside the shared rules */
    system("start \"\" http://127.0.0.1:8147/");
    for(;;){ SOCKET c=accept(s,NULL,NULL); if(c!=INVALID_SOCKET) CloseHandle(CreateThread(NULL,0,conn,(LPVOID)(UINT_PTR)c,0,NULL)); }
}

int main(int argc,char **argv){
    srand((unsigned)time(NULL));
    if(argc>1&&!strcmp(argv[1],"--console")){ loadingScreen(); main_menu(); return 0; }  /* old text mode */
    return run_ui_server();
}
