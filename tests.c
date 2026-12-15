#include <assert.h>
#include <string.h>
#include "src/main.c"
static uint8_t stored[CONFIG_BYTES];static int exists,writes,write_fail,sets,request_count;
static uint32_t next_page,state=CUBE_INPUT_ACCEPTED;static char result[513];
static int32_t read_config(uint32_t o,uint8_t *out,uint32_t n){assert(o==9 && n==CONFIG_BYTES);if(!exists)return -2;memcpy(out,stored,n);return n;}
static int32_t write_config(uint32_t o,const uint8_t *in,uint32_t n){assert(o==9 && n==CONFIG_BYTES);if(write_fail)return -5;memcpy(stored,in,n);writes++;exists=1;return 0;}
static int32_t set(uint32_t o,uint32_t f,const uint8_t *s,uint32_t n){assert(o==9 && f<4 && s && n<64);sets++;return 0;}
static int32_t request(uint32_t o,const uint8_t*s,uint32_t n,uint32_t a){assert(o==9 && s && n<64 && a==100);request_count++;return 0;}
static int32_t read_input(uint32_t o,uint8_t*out,uint32_t n,uint32_t*s){assert(o==9 && n==513);*s=state;strcpy((char*)out,result);return strlen(result);}
static int32_t open(uint32_t o,uint32_t p){assert(o==9);next_page=p;return 0;}
static void redraw(uint32_t o){assert(o==9);}
static unsigned rows;static uint32_t row(uint32_t p,const char*t,const char*v,uint32_t a,uint32_t f){(void)p;(void)t;(void)v;(void)a;if(!(f&CUBE_ROW_GAP))rows++;return 1;}
static int icon_requests,icon_result;
static int32_t animate(uint32_t owner,uint32_t op,uint32_t kind,uint32_t choice,cube_theme_list* list){
 assert(owner==9&&op==THEME_ANIMATE_ON_RESTART&&kind==THEME_ICONS&&choice==1&&!list);
 icon_requests++;
 return icon_result;
}
static void taps(int count){
 for(int i=0;i<count;i++)assert(cube_plugin.event(0,1)==0&&next_page==1);
}
static void check_animation(cube_settings_host_v1 h, cube_ui_v1 *ui){
 assert(cube_plugin.activate(&h.display.calendar.host)==0);
 taps(5);
 assert(!egg_active&&icon_requests==0&&cube_plugin.deactivate()==0);
 cube_theme_host full={0};
 h.display.calendar.host.size=sizeof(full);
 memcpy(&full,&h,sizeof(h));
 assert(cube_plugin.activate((const cube_host_v1*)&full)==0);
 taps(5);
 assert(!egg_active&&icon_requests==0);
 full.theme=animate;
 icon_result=-5;
 taps(4);
 assert(cube_plugin.event(0,0)==0&&cube_plugin.event(0,99)==0&&icon_requests==0);
 taps(1);
 assert(!egg_active&&icon_requests==1);
 icon_result=0;
 taps(5);taps(6);
 assert(egg_active&&icon_requests==2);
 rows=0;assert(cube_plugin.render(0,ui)==0&&rows==5);
 assert(cube_plugin.deactivate()==0&&cube_plugin.activate((const cube_host_v1*)&full)==0);
 rows=0;assert(cube_plugin.render(0,ui)==0&&rows==4&&!egg_active);
 assert(cube_plugin.deactivate()==0);
}
int main(void){
 cube_settings_host_v1 h={.display={.calendar={.host={.size=sizeof(h),.abi=1,.owner=9,.open_page=open,.redraw=redraw,.read_input=read_input}}},.read_config=read_config,.write_config=write_config,.set_system_about=set,.request_text=request};
 assert(cube_plugin.activate(&h.display.calendar.host)==0 && sets==0);
 cube_ui_v1 ui={.size=sizeof(ui),.abi=1,.owner=9,.row=row};assert(cube_plugin.render(0,&ui)==0 && rows==4);
 assert(cube_plugin.event(0,4)==0 && next_page==4);
 for(uint32_t p=1;p<=4;p++)assert(cube_plugin.event(p,1)==0 && selected[p-1]==0);
 assert(writes==4);write_fail=1;assert(cube_plugin.event(1,2)==0 && selected[0]==0 && error==1);write_fail=0;
 assert(cube_plugin.event(1,6)==0 && request_count==1);
 state=CUBE_INPUT_CANCELLED;assert(cube_plugin.event(1,100)==0 && selected[0]==0);
 assert(cube_plugin.event(1,6)==0);state=CUBE_INPUT_ACCEPTED;strcpy(result,"自定义名称");assert(cube_plugin.event(1,100)==0 && selected[0]==5 && strcmp((char*)custom[0],result)==0);
 assert(cube_plugin.deactivate()==0);assert(cube_plugin.activate(&h.display.calendar.host)==0 && selected[0]==5);
 assert(cube_plugin.event(1,6)==0);memset(result,'x',64);result[64]=0;assert(cube_plugin.event(1,100)==0 && error==3);
 assert(cube_plugin.deactivate()==0);
 check_animation(h,&ui);
 stored[4]=5;stored[8]=0xff;stored[9]=0;
 int prior=sets;assert(cube_plugin.activate(&h.display.calendar.host)==0&&error==4&&sets==prior&&selected[0]==255);
 assert(cube_plugin.deactivate()==0);
 assert(!valid_text((const uint8_t*)"\xc0\x80")&&!valid_text((const uint8_t*)"\xed\xa0\x80"));
 assert(!valid_text((const uint8_t*)"\xc2\x85")&&valid_text((const uint8_t*)"中文名称"));
 return 0;
}
