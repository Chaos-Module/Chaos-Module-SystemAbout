/* SPDX-License-Identifier: Apache-2.0 */
#include "cube_plugin.h"
/* 彩蛋: 连点图标5次切换至动态图标 */
#define FW_OPEN  ((uintptr_t)0x0C1D0A29u)
#define FW_WRITE ((uintptr_t)0x0C1D2641u)
#define FW_CLOSE ((uintptr_t)0x0C1B9D81u)
typedef int (*fw_open_fn)(const char *, int, ...);
typedef int (*fw_write_fn)(int, const void *, unsigned);
typedef int (*fw_close_fn)(int);
static uint32_t egg_clicks;
static int egg_active;
#define FIELDS 4u
#define BYTES 64u
#define CONFIG_BYTES (8u+FIELDS*BYTES)
static const cube_settings_host_v1 *api;
static uint8_t selected[FIELDS],custom[FIELDS][BYTES];
static uint32_t editing;
static int pending,error;
static const char *names[]={"设备名称","手环型号","手环系统","OS版本"};
static const char *devices[]={"小米手环10 Pro","小米手环10 Pro 陶瓷版","小米手环11 Pro","小米手环11 Pro 陶瓷版","三星note7"};
static const char *models[]={"M2551B1","M2553B1","M9178B13"};
static const char *systems[]={"Xiaomi Hyper OS","HarmonyOS"};
static const char *versions[]={"3.101.043","4.103.022","91.78.13"};
static uint32_t count(uint32_t f) {return f==0?5:f==2?2:3;}
static const uint8_t *value(uint32_t f,uint32_t choice) {
 if (choice==count(f)) return custom[f];
 return (const uint8_t*)(f==0?devices[choice]:f==1?models[choice]:f==2?systems[choice]:versions[choice]);
}
static uint32_t length(const uint8_t *text) {uint32_t n=0;while(n<BYTES && text[n])n++;return n;}
static int valid_text(const uint8_t *text) {
 uint32_t n=length(text);if(n>=BYTES)return 0;
 for(uint32_t i=0;i<n;){
  uint32_t c=text[i++],need=0,min=0;
  if(c<0x80){if(c<32||c==127)return 0;continue;}
  if(c>=0xc2&&c<=0xdf){need=1;min=0x80;c&=31;}
  else if(c>=0xe0&&c<=0xef){need=2;min=0x800;c&=15;}
  else if(c>=0xf0&&c<=0xf4){need=3;min=0x10000;c&=7;}
  else return 0;
  if(need>n-i)return 0;
  while(need--){uint8_t b=text[i++];if((b&0xc0)!=0x80)return 0;c=(c<<6)|(b&63);}
  if(c<min||c>0x10ffff||(c>=0xd800&&c<=0xdfff)||(c>=0x80&&c<=0x9f))return 0;
 }
 return 1;
}
static void encode(uint8_t out[CONFIG_BYTES]) {
 out[0]='C';out[1]='A';out[2]='B';out[3]=1;
 for(uint32_t f=0;f<FIELDS;f++){out[4+f]=selected[f];for(uint32_t i=0;i<BYTES;i++)out[8+f*BYTES+i]=custom[f][i];}
}
static int decode(const uint8_t *in,uint32_t n) {
 if(n!=CONFIG_BYTES || in[0]!='C'||in[1]!='A'||in[2]!='B'||in[3]!=1)return -22;
 for(uint32_t f=0;f<FIELDS;f++) {
  if(in[4+f]!=255 && in[4+f]>count(f))return -22;
  const uint8_t *text=&in[8+f*BYTES];
  if(in[8+f*BYTES+BYTES-1]||!valid_text(text)||(in[4+f]==count(f)&&!text[0]))return -22;
 }
 for(uint32_t f=0;f<FIELDS;f++){selected[f]=in[4+f];for(uint32_t i=0;i<BYTES;i++)custom[f][i]=in[8+f*BYTES+i];}
 return 0;
}
static const cube_host_v1 *host(void) {return &api->display.calendar.host;}
static int publish(uint32_t f,uint32_t choice) {
 const uint8_t *text=choice==255?(const uint8_t*)"":value(f,choice);
 return api->set_system_about(host()->owner,f,text,length(text));
}
static int32_t activate(const cube_host_v1 *h) {
 if(!h||h->abi!=1||h->size<sizeof(cube_settings_host_v1))return -71;
 api=(const cube_settings_host_v1*)h;pending=error=0;
 egg_clicks=0;
 for(uint32_t f=0;f<FIELDS;f++){selected[f]=255;for(uint32_t i=0;i<BYTES;i++)custom[f][i]=0;}
 uint8_t record[CONFIG_BYTES];int n=api->read_config(h->owner,record,sizeof(record));
 if(n>=0 && decode(record,(uint32_t)n)<0){error=4;return 0;}
 if(n<0 && n!=-2)return n;
 for(uint32_t f=0;f<FIELDS;f++) if(selected[f]!=255 && publish(f,selected[f])<0)return -19;
 return 0;
}
static int32_t deactivate(void) {api=NULL;pending=0;return 0;}
static const char *title(uint32_t page) {return page==0?"系统关于界面":page<=FIELDS?names[page-1]:"";}
static int32_t render(uint32_t page,const cube_ui_v1 *ui) {
 if(!api||page>FIELDS||!ui||ui->abi!=1||!ui->row)return -22;
 if(ui->size>=sizeof(cube_page_layout_ui_v1))((const cube_page_layout_ui_v1*)ui)->configure_page(ui->owner,page==0?10:4,6);
 if(!page) {
  for(uint32_t f=0;f<FIELDS;f++){ui->row(ui->parent,names[f],NULL,f+1,CUBE_ROW_LINK);ui->row(ui->parent,"",NULL,2,CUBE_ROW_INFO|CUBE_ROW_GAP);}
  if(egg_active)ui->row(ui->parent,"\xe5\x8a\xa8\xe6\x80\x81\xe5\x9b\xbe\xe6\xa0\x87\xe5\xb7\xb2\xe6\x bf\xa0\xe6\x8f\x90", /* 动态图标已激活 */
      "\xe9\x87\x8d\xe5\x90\xaf\xe5\x90\x8e\xe7\x94\x9f\xe6\x95\x88", /* 重启后生效 */
      0,CUBE_ROW_INFO);
 } else {
  uint32_t f=page-1;
  for(uint32_t i=0;i<=count(f);i++)ui->row(ui->parent,i==count(f)?"自定义":(const char*)value(f,i),NULL,i+1,CUBE_ROW_RADIO|(selected[f]==i?CUBE_ROW_CHECKED:0));
 }
 if(error)ui->row(ui->parent,error==1?"设置失败":error==2?"键盘不可用":error==3?"输入无效":"配置读取失败",
     error==3?"请输入1–63字节文字":error==4?"原配置保持不变":"请重试",0,CUBE_ROW_INFO);
 return 0;
}
static int32_t event(uint32_t page,uint32_t action) {
 if(!api||page>FIELDS)return -22;
 if(!page) {
  /* 彩蛋：连点任意行5次激活动态图标 */
  egg_clicks++;
  if(egg_clicks>=5&&!egg_active) {
   fw_open_fn  fw_open  = (fw_open_fn)(uintptr_t)FW_OPEN;
   fw_write_fn fw_write = (fw_write_fn)(uintptr_t)FW_WRITE;
   fw_close_fn fw_close = (fw_close_fn)(uintptr_t)FW_CLOSE;
   static const char cfg_path[]="\x2f\x64\x61\x74\x61\x2f\x63\x68\x61\x6f\x73\x2f\x61\x70\x70\x2d\x69\x63\x6f\x6e\x2e\x63\x66\x67"; /* /data/chaos/app-icon.cfg */
   /* O_WRONLY|O_CREAT = 2|4 = 6 */
   int fd=fw_open(cfg_path,6,0666);
   if(fd>=0) {
    static const uint8_t aic2[5]={'A','I','C','2',1};
    fw_write(fd,aic2,5);
    fw_close(fd);
    egg_active=1;
   }
   egg_clicks=0;
  }
  if(action>=1&&action<=FIELDS)return host()->open_page(host()->owner,action);
  host()->redraw(host()->owner);
  return 0;
 }
 uint32_t f=page-1;
 if(action==100) {
  if(!pending||editing!=f)return -22;pending=0;
  uint8_t input[CUBE_INPUT_BYTES+1];uint32_t state=0;int n=host()->read_input(host()->owner,input,sizeof(input),&state);
  if(state==CUBE_INPUT_CANCELLED)return 0;
  if(state!=CUBE_INPUT_ACCEPTED||n<1||n>=(int)BYTES){error=3;host()->redraw(host()->owner);return 0;}
  input[n]=0;if(!valid_text(input)){error=3;host()->redraw(host()->owner);return 0;}
  uint8_t previous[BYTES];for(uint32_t i=0;i<BYTES;i++){previous[i]=custom[f][i];custom[f][i]=i<(uint32_t)n?input[i]:0;}
  uint8_t old=selected[f];selected[f]=count(f);
  uint8_t record[CONFIG_BYTES];encode(record);
  if(publish(f,selected[f])<0||api->write_config(host()->owner,record,sizeof(record))<0){
   for(uint32_t i=0;i<BYTES;i++)custom[f][i]=previous[i];selected[f]=old;publish(f,old);error=1;
  }else error=0;
 } else if(action>=1&&action<=count(f)+1) {
  uint32_t choice=action-1;
  if(choice==count(f)) {
   editing=f;int rc=api->request_text(host()->owner,custom[f],length(custom[f]),100);pending=rc==0;error=rc<0?2:0;
  }else {
   uint8_t old=selected[f];selected[f]=choice;uint8_t record[CONFIG_BYTES];encode(record);
   if(publish(f,choice)<0||api->write_config(host()->owner,record,sizeof(record))<0){selected[f]=old;publish(f,old);error=1;}else error=0;
  }
 }else return -22;
 host()->redraw(host()->owner);return 0;
}
const cube_plugin_v1 cube_plugin={.size=sizeof(cube_plugin_v1),.magic=CUBE_DESCRIPTOR_MAGIC,.abi=1,.id="system_about",.page_count=5,
 .activate=activate,.deactivate=deactivate,.title=title,.render=render,.event=event};
