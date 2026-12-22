// Included inside Screen to share existing SDK input/drawing and pause context.
enum {Home=5,Slots,Multi,Near,OnlineMenu,Info,JoinCode,Pause,TestRooms};
bool hostingSlot=false,loadedWorld=false;
int returnTo=OnlineMenu,codeIndex=0;
char code[13]="000000000000";const char* detail="";
static const char* label(int page,int i){
 static const char* home[]={"Singleplayer","Multiplayer"};
 static const char* multi[]={"Online","Nearby (ESP-NOW)"};
 static const char* near[]={"Host a local map","Join a nearby game"};
 static const char* online[]={"My online worlds","Create online world","Join an invitation","Temporary practice"};
 static const char* tests[]={"Create private room","Join by room code","Resume last room"};
 static const char* pause[]={"Return to game","Save and leave"};
 switch(page){case Home:return home[i];case Multi:return multi[i];case Near:return near[i];case OnlineMenu:return online[i];case TestRooms:return tests[i];case Pause:return pause[i];default:return "";}
}
int count()const{switch(mode){case Slots:case TestRooms:return 3;case OnlineMenu:return 4;default:return 2;}}
void page(int n){mode=n;selection=0;}
void info(const char*msg,int back){detail=msg;returnTo=back;page(Info);}
void startConnection(int choice){if(network.begin(game,choice)){mode=4;}else{mode=4;}}
void menuDraw(){
 arc::game_ui::Painter ui(arc::sys());int W=arc::width(),H=arc::height();const char*title=mode==Home?"MINICRAFT+":mode==Slots?"LOCAL WORLDS":mode==Multi?"MULTIPLAYER":mode==Near?"NEARBY":mode==OnlineMenu?"ONLINE":mode==JoinCode?"INVITE ROOM CODE":mode==TestRooms?"TEMPORARY PRACTICE":mode==Pause?"PAUSED":"ONLINE WORLDS";
 ui.label({1,1,W-2,7},title);
 if(mode==Info){ui.label({1,17,W-1,8},detail);ui.softkeys({0,H-8,W,8},"","B:back");return;}
 if(mode==JoinCode){ui.label({2,16,W-4,9},code);char caret[16];for(int i=0;i<codeIndex;i++)caret[i]=' ';caret[codeIndex]='^';caret[codeIndex+1]=0;ui.label({2,26,W-4,9},caret);ui.label({2,38,W-4,8},"<> digit  ^v value");ui.softkeys({0,H-8,W,8},"A:join","B:back");return;}
 int first=selection<3?0:selection-2;for(int i=first;i<count()&&i<first+3;i++){
  char txt[30];if(mode==Slots)snprintf(txt,sizeof txt,"Local %d: %s",i+1,maps.exists(i)?"Continue":"Create");else snprintf(txt,sizeof txt,"%s",label(mode,i));ui.button({1,12+(i-first)*(mono?10:17),W-2,mono?10:17},txt,i==selection);
 }
 if(mode==TestRooms)ui.label({1,H-15,W-1,7},"No online save");if(mode==Pause&&network.playing&&network.wasOnline)ui.label({1,H-15,W-1,7},network.room);
 ui.softkeys({0,H-8,W,8},"A:select",mode==Home?"":"B:back");
}
void menuInput(bool u,bool d,bool l,bool r){
 bool a=arc::pressed(ARC_BTN_A),b=arc::pressed(ARC_BTN_B);
 if(mode==Info){if(b||a)page(returnTo);return;}
 if(mode==JoinCode){if(b){page(OnlineMenu);return;}if(l||r)codeIndex=(codeIndex+(r?1:11))%12;
  if(u||d){static const char sym[]="0123456789abcdef";int j=0;while(j<16&&sym[j]!=code[codeIndex])++j;code[codeIndex]=sym[(j+(u?1:15))%16];}
  if(a){network.inviteCode(code);startConnection(3);}return;}
 if(b){if(mode==Pause){page(0);return;}if(mode==Slots)page(hostingSlot?Near:Home);else if(mode==Near||mode==OnlineMenu)page(Multi);else if(mode==TestRooms)page(OnlineMenu);else page(Home);return;}
 if(u||d)selection=(selection+(d?1:-1)+count())%count();if(!a)return;
 switch(mode){
  case Home:if(selection)page(Multi);else{hostingSlot=false;page(Slots);}break;
  case Multi:page(selection?Near:OnlineMenu);break;
  case Near:if(selection)startConnection(1);else{hostingSlot=true;page(Slots);}break;
  case Slots:if(!maps.select(selection,game)){info("Save unreadable",Slots);break;}loadedWorld=true;
   if(game.dirty&&!maps.save(game)){info("Save failed",Slots);break;}game.dirty=false;if(hostingSlot)startConnection(0);else page(0);break;
  case OnlineMenu:if(selection<2){persistent::Page result{};auto catalog=persistent::productionCatalog();persistent::ListedWorld spec{};const auto state=selection?catalog.make("New world",0x100,0,spec):catalog.list(result);if(state==persistent::Status::Unavailable)info("Cloud not connected",OnlineMenu);else info("Catalog not ready",OnlineMenu);}
   else if(selection==2){codeIndex=0;page(JoinCode);}else page(TestRooms);break;
  case TestRooms:if(selection==1){codeIndex=0;page(JoinCode);}else startConnection(selection==0?2:4);break;
  case Pause:if(!selection){page(0);break;}if(network.step!=coop::Client::Solo){network.stop(game);page(network.step==coop::Client::Solo?Home:4);}
   else{if(game.dirty&&!maps.save(game)){info("Save failed",Pause);break;}game.dirty=false;loadedWorld=false;page(Home);}break;
 }
}
