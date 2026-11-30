#include "../src/game.h"
int plat_running(void){return 1;} void plat_quit(void){} void plat_poll(Input*i){(void)i;} void plat_present(void){}
int plat_save(const void*d,int n){(void)d;(void)n;return -1;} int plat_load(void*d,int n){(void)d;(void)n;return -1;}
int net_begin(void){return -1;} int net_status(void){return 0;} const char*net_error(void){return "";} void net_end(void){}
int net_send(const void*d,int n){(void)d;(void)n;return -1;} int net_recv(void*b,int m,u8 s[6]){(void)b;(void)m;(void)s;return 0;} void net_mac(u8 m[6]){memset(m,0,6);}
static u32 prev=0;
static Input mk(float dx,float dy,int atk){Input in;memset(&in,0,sizeof in);u32 h=0;if(dx<-0.3f)h|=BTN_LEFT;if(dx>0.3f)h|=BTN_RIGHT;if(dy<-0.3f)h|=BTN_UP;if(dy>0.3f)h|=BTN_DOWN;if(atk)h|=BTN_X;in.held=h;in.pressed=h&~prev;prev=h;return in;}
static void run(const char*name,int mode,int stage,int skin,int maxf,int policy){
  game_start(mode,stage,skin);
  int t=0; Actor*p=&G.a[G.pl]; int hp_start=p->hp;
  for(t=0;t<maxf&&!G.result;t++){
    Actor*tg=NULL; float bd=1e9;
    for(int i=0;i<G.na;i++){Actor*a=&G.a[i]; if(a==p||!a->alive)continue;
       if(policy==1&&a->kind!=A_CAMPER)continue; if(policy==2&&a->kind!=A_JASON)continue;
       float d=hypotf(a->x-p->x,a->y-p->y); if(d<bd){bd=d;tg=a;}}
    Input in;
    if(policy==0)in=mk(0,0,0);
    else if(tg){float dx=tg->x-p->x,dy=tg->y-p->y;float l=hypotf(dx,dy)+.01f;in=mk(dx/l,dy/l,bd<30&&(t%2));}
    else in=mk(0,0,0);
    game_update(&in);
  }
  printf("%-28s t=%5d result=%d hp=%d/%d kills=%d/%d time_left=%d jasonhp=%d\n",name,t,G.result,p->hp,hp_start,G.kills,G.total_campers,G.time_left,G.a[G.jason_idx].hp);
}
int main(){
  gfx_init();
  run("story0 idle",M_STORY,0,SK_TOMMY,30000,0);
  run("story1 idle",M_STORY,1,SK_VANESSA,30000,0);
  run("boss chris melee",M_STORY,STG_GRAVE,SK_TOMMY,12000,2);
  run("boss ginny melee",M_STORY,STG_GRAVE,SK_VANESSA,12000,2);
  run("boss tommy melee",M_STORY,STG_GRAVE,SK_TOMMY,12000,2);
  run("hunt jason bot",M_HUNT,0,SK_JASON,15000,1);
  // escape: cheat
  game_start(M_STORY,0,SK_TOMMY); G.obj_have=3; G.a[0].x=G.exit_x; G.a[0].y=G.exit_y+8; Input in=mk(0,0,0); for(int i=0;i<5;i++)game_update(&in); printf("cheat escape result=%d\n",G.result);
  game_start(M_STORY,1,SK_TOMMY); G.obj_have=3; G.a[0].x=G.exit_x; G.a[0].y=G.exit_y+8; for(int i=0;i<5;i++)game_update(&in); printf("cheat escape1 result=%d\n",G.result);
}
