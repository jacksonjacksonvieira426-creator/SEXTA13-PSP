#include "../src/game.h"
int plat_running(void){return 1;} void plat_quit(void){} void plat_poll(Input*i){(void)i;} void plat_present(void){}
int plat_save(const void*d,int n){(void)d;(void)n;return -1;} int plat_load(void*d,int n){(void)d;(void)n;return -1;}
int net_begin(void){return -1;} int net_status(void){return 0;} const char*net_error(void){return "";} void net_end(void){}
int net_send(const void*d,int n){(void)d;(void)n;return -1;} int net_recv(void*b,int m,u8 s[6]){(void)b;(void)m;(void)s;return 0;} void net_mac(u8 m[6]){memset(m,0,6);}
int main(int argc,char**argv){
  gfx_init(); int stage=atoi(argv[1]); int mode=argc>3?atoi(argv[3]):M_STORY;
  game_start(mode,stage,SK_TOMMY);
  int W=map_w*16,H=map_h*16; u8*img=calloc(W*H*3,1);
  for(int ty=0;ty<map_h;ty++)for(int tx=0;tx<map_w;tx++){
    tile_draw(map[ty][tx],0,0);
    for(int y=0;y<16;y++)for(int x=0;x<16;x++){u16 c=fb[y*SW+x];u8*p=img+((ty*16+y)*W+tx*16+x)*3;
      p[0]=((c>>11)&31)*255/31;p[1]=((c>>5)&63)*255/63;p[2]=(c&31)*255/31;}
  }
  for(int i=0;i<G.ni;i++){ if(!G.it[i].active)continue; for(int k=0;k<5;k++)for(int j=0;j<5;j++){int x=(int)G.it[i].x-2+k,y=(int)G.it[i].y-2+j;if(x>=0&&y>=0&&x<W&&y<H){u8*p=img+(y*W+x)*3;p[0]=255;p[1]=255;p[2]=0;}}}
  for(int i=0;i<G.na;i++){ Actor*a=&G.a[i]; u8 c[3]={0,255,255}; if(a->kind==A_JASON){c[0]=255;c[1]=0;c[2]=0;} if(a->kind==A_CAMPER){c[0]=255;c[1]=0;c[2]=255;}
    for(int k=0;k<7;k++)for(int j=0;j<7;j++){int x=(int)a->x-3+k,y=(int)a->y-3+j;if(x>=0&&y>=0&&x<W&&y<H){u8*p=img+(y*W+x)*3;p[0]=c[0];p[1]=c[1];p[2]=c[2];}}}
  { int x0=G.exit_x,y0=G.exit_y; for(int k=0;k<9;k++)for(int j=0;j<9;j++){int x=x0-4+k,y=y0-4+j;if(x>=0&&y>=0&&x<W&&y<H){u8*p=img+(y*W+x)*3;p[0]=255;p[1]=128;p[2]=0;}}}
  FILE*f=fopen(argv[2],"wb");fprintf(f,"P6\n%d %d\n255\n",W,H);fwrite(img,1,W*H*3,f);fclose(f);
  printf("stage %d: %dx%d na=%d ni=%d spawn=%d,%d exit=%d,%d need=%d camp=%d\n",stage,map_w,map_h,G.na,G.ni,G.spawn_x,G.spawn_y,G.exit_x,G.exit_y,G.obj_need,G.total_campers);
}
