#include <SDL.h>
#include "cardinal/vertical_slice.hpp"
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <optional>
#include <string>
#include <vector>
using namespace cardinal;
namespace {
struct Vec3 {float x,y,z;};
Vec3 operator-(Vec3 a,Vec3 b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
Vec3 cross(Vec3 a,Vec3 b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
float dot(Vec3 a,Vec3 b){return a.x*b.x+a.y*b.y+a.z*b.z;}
Vec3 norm(Vec3 v){float l=std::sqrt(dot(v,v));return {v.x/l,v.y/l,v.z/l};}
using Color=SDL_Color;
struct Triangle{Vec3 a,b,c;Color color;};
struct Projected{std::array<SDL_Vertex,3> v;float depth;};
struct Camera {
    Vec3 eye,forward,right,up;float w,h;
    Camera(Vec2 p,float yaw,int width,int height):eye{p.x-std::sin(yaw)*8.f,5.0f,p.z-std::cos(yaw)*8.f},w(float(width)),h(float(height)){
        forward=norm(Vec3{p.x,1.2f,p.z}-eye);right=norm(cross(Vec3{0,1,0},forward));up=cross(forward,right);
    }
    Vec3 local(Vec3 v)const{auto d=v-eye;return{dot(d,right),dot(d,up),dot(d,forward)};}
    SDL_Vertex project(Vec3 v,Color c)const{
        float scale=h*.86f/v.z;
        return {{w*.5f+v.x*scale,h*.52f-v.y*scale},c,{0,0}};
    }
};
Color shade(Color c,float f){return{Uint8(c.r*f),Uint8(c.g*f),Uint8(c.b*f),255};}
void quad(std::vector<Triangle>& t,Vec3 a,Vec3 b,Vec3 c,Vec3 d,Color color){
    t.push_back({a,b,c,color});t.push_back({a,c,d,color});
}
void box(std::vector<Triangle>& t,float x,float y,float z,float w,float h,float d,Color c){
    float l=x-w/2,r=x+w/2,k=z-d/2,j=z+d/2,b=y,top=y+h;
    Vec3 a{l,b,k},e{r,b,k},f{r,b,j},g{l,b,j},aa{l,top,k},ee{r,top,k},ff{r,top,j},gg{l,top,j};
    quad(t,a,e,ee,aa,shade(c,.72f));quad(t,e,f,ff,ee,shade(c,.88f));
    quad(t,f,g,gg,ff,shade(c,.94f));quad(t,g,a,aa,gg,shade(c,.80f));quad(t,aa,ee,ff,gg,c);
}
// Clip each triangle against the camera near plane; draw sorted opaque faces.
// Initial debug rasterization uses SDL geometry, not a commercial engine.
void renderWorld(SDL_Renderer* r,const VerticalSlice& game,int w,int h){
    const Color grass{55,106,82,255},grass2{63,118,89,255},road{148,134,98,255},stone{137,151,170,255};
    std::vector<Triangle> world;world.reserve(1600);
    for(int x=-24;x<24;x+=4)for(int z=-24;z<24;z+=4){
        Color c=(std::abs(x)<4)?road:((x+z)%8?grass:grass2);
        quad(world,{float(x),0,float(z)},{float(x+4),0,float(z)},{float(x+4),0,float(z+4)},{float(x),0,float(z+4)},c);
    }
    for(float x:{-6.f,6.f}){
        box(world,x,0,23,2.4f,6.8f,2.4f,stone);
        box(world,x,6.8f,23,3.f,.5f,3.f,shade(stone,.75f));
    }
    box(world,0,5.1f,23,11.f,1.5f,1.3f,stone);
    for(int i=0;i<11;i++){
        float x=(i%2?-1.f:1.f)*(13.f+float(i%3)*2.f),z=float(i*4%36)-18.f;
        box(world,x,0,z,.5f,2.4f,.5f,{114,85,54,255});
        box(world,x,1.8f,z,2.3f,1.7f,2.3f,{43,129,70,255});
    }
    for(const auto& e:game.enemies())if(e.hp){
        const Color c=e.maxHp>40?Color{196,90,77,255}:Color{150,85,49,255};
        box(world,e.position.x,0,e.position.z,1.0f,e.maxHp>40?1.5f:.85f,1.5f,c);
        box(world,e.position.x,0.7f,e.position.z+.55f,.65f,.5f,.6f,shade(c,1.f));
    }
    const auto p=game.position();const auto c=game.player().life==Life::Alive?Color{64,162,226,255}:Color{121,133,145,255};
    box(world,p.x,.5f,p.z,.65f,1.1f,.42f,c);
    box(world,p.x,1.6f,p.z,.49f,.48f,.49f,{237,191,145,255});
    for(float delta:{-.19f,.19f})box(world,p.x+delta,0,p.z,.26f,.7f,.29f,{35,55,85,255});
    box(world,p.x+.46f,.55f,p.z,.14f,1.25f,.15f,{204,223,237,255});
    Camera cam(p,game.yaw(),w,h);
    std::vector<Projected> tris;tris.reserve(world.size()*2);
    for(const auto& t:world){
        std::array<Vec3,3> a{cam.local(t.a),cam.local(t.b),cam.local(t.c)};
        std::array<Vec3,4> clipped{};int count=0;constexpr float nearPlane=.42f;
        for(int i=0;i<3;i++){
            Vec3 v=a[i],prev=a[(i+2)%3]; bool inside=v.z>=nearPlane,prevInside=prev.z>=nearPlane;
            if(inside!=prevInside){
                float f=(nearPlane-prev.z)/(v.z-prev.z);
                clipped[count++]={prev.x+(v.x-prev.x)*f,prev.y+(v.y-prev.y)*f,nearPlane};
            }
            if(inside)clipped[count++]=v;
        }
        for(int i=1;i+1<count;i++){
            auto v=clipped[0],b=clipped[i],c=clipped[i+1];
            tris.push_back({{cam.project(v,t.color),cam.project(b,t.color),cam.project(c,t.color)},(v.z+b.z+c.z)/3});
        }
    }
    std::sort(tris.begin(),tris.end(),[](auto const& a,auto const& b){return a.depth>b.depth;});
    SDL_SetRenderDrawColor(r,98,145,176,255);SDL_RenderClear(r);
    for(int y=0;y<h/2;y+=8){
        float f=float(y)/float(std::max(1,h/2));
        SDL_SetRenderDrawColor(r,Uint8(70+70*f),Uint8(118+61*f),Uint8(161+46*f),255);
        SDL_Rect b{0,y,w,8};SDL_RenderFillRect(r,&b);
    }
    std::vector<SDL_Vertex> vertices;vertices.reserve(tris.size()*3);
    for(const auto& t:tris)vertices.insert(vertices.end(),t.v.begin(),t.v.end());
    SDL_RenderGeometry(r,nullptr,vertices.data(),int(vertices.size()),nullptr,0);
}
// Original five-by-seven block letterforms; no third-party font asset.
const char* glyph(char c){
    switch(c){
    case 'A':return "01110100011000111111100011000110001";
    case 'B':return "11110100011000111110100011000111110";
    case 'C':return "01111100001000010000100001000001111";
    case 'D':return "11110100011000110001100011000111110";
    case 'E':return "11111100001000011110100001000011111";
    case 'F':return "11111100001000011110100001000010000";
    case 'G':return "01111100001000010111100011000101111";
    case 'H':return "10001100011000111111100011000110001";
    case 'I':return "11111001000010000100001000010011111";
    case 'J':return "00111000100001000010100101001001100";
    case 'K':return "10001100101010011000101001001010001";
    case 'L':return "10000100001000010000100001000011111";
    case 'M':return "10001110111010110101100011000110001";
    case 'N':return "10001110011010110011100011000110001";
    case 'O':return "01110100011000110001100011000101110";
    case 'P':return "11110100011000111110100001000010000";
    case 'Q':return "01110100011000110001101011001001101";
    case 'R':return "11110100011000111110101001001010001";
    case 'S':return "01111100001000001110000010000111110";
    case 'T':return "11111001000010000100001000010000100";
    case 'U':return "10001100011000110001100011000101110";
    case 'V':return "10001100011000110001100010101000100";
    case 'W':return "10001100011000110101101011010101010";
    case 'X':return "10001100010101000100010101000110001";
    case 'Y':return "10001100010101000100001000010000100";
    case 'Z':return "11111000010001000100010001000011111";
    case '0':return "01110100011001110101110011000101110";
    case '1':return "00100011000010000100001000010001110";
    case '2':return "01110100010000100110010001000011111";
    case '3':return "11110000010000101110000010000111110";
    case '4':return "00010001100101010010111110001000010";
    case '5':return "11111100001000011110000010000111110";
    case '6':return "01110100001000011110100011000101110";
    case '7':return "11111000010001000100010000100001000";
    case '8':return "01110100011000101110100011000101110";
    case '9':return "01110100011000101111000010000101110";
    case ':':return "00000001000010000000001000010000000";
    case '/':return "00001000100001000100010000100010000";
    case '-':return "00000000000000011111000000000000000";
    case '.':return "00000000000000000000000000010000100";
    default:return "00000000000000000000000000000000000";
    }
}
void text(SDL_Renderer* r,int x,int y,int scale,std::string const& s,Color col){
    SDL_SetRenderDrawColor(r,col.r,col.g,col.b,col.a);
    for(char ch:s){
        const char* g=glyph(ch);
        for(int i=0;i<35;i++){
            if(g[i]=='1'){
                SDL_Rect p{x+(i%5)*scale,y+(i/5)*scale,scale,scale};
                SDL_RenderFillRect(r,&p);
            }
        }
        x+=6*scale;
    }
}
void panel(SDL_Renderer* r,SDL_Rect rect,Color c){SDL_SetRenderDrawColor(r,c.r,c.g,c.b,c.a);SDL_RenderFillRect(r,&rect);}
struct App{
    std::optional<VerticalSlice> game; bool running=true,perm=false,privatePerm=false;int selection=0;
    std::array<bool,SDL_NUM_SCANCODES> keys{};
    void event(SDL_Event e){
        if(e.type==SDL_QUIT){running=false;return;}
        if(e.type==SDL_KEYUP){if(e.key.keysym.scancode<SDL_NUM_SCANCODES)keys[e.key.keysym.scancode]=false;return;}
        if(e.type!=SDL_KEYDOWN)return;
        auto k=e.key.keysym.scancode;if(k<SDL_NUM_SCANCODES)keys[k]=true;if(e.key.repeat)return;
        if(k==SDL_SCANCODE_ESCAPE){if(game){game.reset();keys.fill(false);}else running=false;return;}
        if(!game){
            if(k==SDL_SCANCODE_UP)selection=(selection+2)%3;
            if(k==SDL_SCANCODE_DOWN)selection=(selection+1)%3;
            if(k==SDL_SCANCODE_P&&selection==0)perm=!perm;
            if(k==SDL_SCANCODE_P&&selection==2)privatePerm=!privatePerm;
            if(k==SDL_SCANCODE_RETURN&&selection==0){game.emplace(perm);keys.fill(false);}
        }
    }
    void step(float dt){
        if(game)game->tick({float(keys[SDL_SCANCODE_W])-float(keys[SDL_SCANCODE_S]),
        float(keys[SDL_SCANCODE_D])-float(keys[SDL_SCANCODE_A]),
        float(keys[SDL_SCANCODE_RIGHT])-float(keys[SDL_SCANCODE_LEFT]),
        keys[SDL_SCANCODE_SPACE],keys[SDL_SCANCODE_LSHIFT],keys[SDL_SCANCODE_R]},dt);
    }
    void draw(SDL_Renderer* r,int w,int h){
        const Color white{232,240,247,255},accent{100,211,226,255},dim{141,161,180,255};
        if(!game){
            SDL_SetRenderDrawColor(r,12,25,40,255);SDL_RenderClear(r);
            int x=std::max(22,w/2-264),y=std::max(18,h/2-170);
            text(r,x,y,4,"PROJECT: AINCRAD",accent);
            text(r,x,y+45,2,"NATIVE DEVELOPMENT TEST",dim);
            const std::array<std::string,3> labels{"SINGLE PLAYER","PUBLIC MMO - NOT CONNECTED","PRIVATE MMO - NOT CONNECTED"};
            for(int i=0;i<3;i++){
                panel(r,{x,y+80+i*47,std::min(520,w-x-15),39},i==selection?Color{39,86,108,255}:Color{23,44,63,255});
                text(r,x+12,y+91+i*47,2,labels[i],i==selection?white:dim);
            }
            text(r,x,y+232,2,selection==1?"PUBLIC PERMADEATH: ALWAYS ON":selection==2?std::string("PRIVATE PERMADEATH: ")+(privatePerm?"ON":"OFF"):std::string("SOLO PERMADEATH: ")+(perm?"ON":"OFF"),white);
            text(r,x,y+260,2,"UP/DOWN SELECT  P TOGGLE  ENTER PLAY",dim);
            text(r,x,y+283,1,"ONLINE TRANSPORT IS NOT IMPLEMENTED",dim);
        }else{
            renderWorld(r,*game,w,h);
            SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_BLEND);
            panel(r,{14,14,330,109},{9,20,34,225});
            text(r,26,24,2,"FLOOR 001 - FIELD TEST",accent);
            panel(r,{26,48,200,17},{60,70,80,255});
            int hp=int(game->player().health);
            panel(r,{26,48,2*hp,17},{57,195,132,255});
            text(r,26,72,2,"HP "+std::to_string(hp)+" / 100",white);
            text(r,26,94,2,"LV "+std::to_string(game->player().level)+"  DEFEATED "+std::to_string(game->defeats())+"/3",white);
            panel(r,{14,h-66,w-28,52},{9,20,34,225});
            text(r,25,h-55,2,"WASD MOVE  ARROWS ORBIT  SPACE ATTACK",white);
            text(r,25,h-32,1,"SHIFT SPRINT  R RESPAWN  ESC TITLE",dim);
            if(game->player().life!=Life::Alive||game->finished()){
                panel(r,{w/2-180,h/2-38,360,76},{9,20,34,235});
                text(r,w/2-160,h/2-22,2,game->finished()?"FIRST FLOOR TEST CLEAR":game->player().life==Life::Retired?"CHARACTER RETIRED":"DEFEATED - PRESS R",accent);
                text(r,w/2-160,h/2+5,1,"ESC TO RETURN TO TITLE",white);
            }
            SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_NONE);
        }
    }
};
void pushKey(SDL_Scancode key,bool down){SDL_Event e{};e.type=down?SDL_KEYDOWN:SDL_KEYUP;e.key.keysym.scancode=key;e.key.state=down?SDL_PRESSED:SDL_RELEASED;SDL_PushEvent(&e);}
}
int main(int argc,char** argv){
    bool smoke=false;std::string shot;
    for(int i=1;i<argc;i++){std::string a=argv[i];if(a=="--smoke")smoke=true;else if(a=="--screenshot"&&i+1<argc)shot=argv[++i];else{std::cerr<<"Unknown argument\n";return 2;}}
    if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_EVENTS)!=0){std::cerr<<SDL_GetError()<<"\n";return 1;}
    SDL_Window* w=SDL_CreateWindow("Project: Aincrad",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,960,600,SDL_WINDOW_RESIZABLE);
    if(!w){std::cerr<<SDL_GetError()<<"\n";SDL_Quit();return 1;}
    SDL_SetWindowMinimumSize(w,640,420);
    SDL_Renderer* r=SDL_CreateRenderer(w,-1,SDL_RENDERER_ACCELERATED|SDL_RENDERER_PRESENTVSYNC);
    if(!r)r=SDL_CreateRenderer(w,-1,SDL_RENDERER_SOFTWARE);
    if(!r){std::cerr<<SDL_GetError()<<"\n";SDL_DestroyWindow(w);SDL_Quit();return 1;}
    App app;SimulationClock clock;auto old=std::chrono::steady_clock::now();int frame=0;bool saved=shot.empty();
    while(app.running){
        if(smoke){if(frame==0){for(auto key:{SDL_SCANCODE_DOWN,SDL_SCANCODE_DOWN,SDL_SCANCODE_P,SDL_SCANCODE_RETURN,SDL_SCANCODE_UP,SDL_SCANCODE_UP}){pushKey(key,true);pushKey(key,false);}}if(frame==2)pushKey(SDL_SCANCODE_RETURN,true);if(frame==3)pushKey(SDL_SCANCODE_RETURN,false);if(frame==4)pushKey(SDL_SCANCODE_W,true);if(frame==64){pushKey(SDL_SCANCODE_W,false);pushKey(SDL_SCANCODE_SPACE,true);}}
        SDL_Event event;while(SDL_PollEvent(&event))app.event(event);
        auto now=std::chrono::steady_clock::now();auto elapsed=std::chrono::duration_cast<std::chrono::nanoseconds>(now-old).count();old=now;
        const auto ticks=smoke?1:clock.advance(std::uint64_t(std::max<std::int64_t>(0,elapsed)));
        for(unsigned i=0;i<ticks;i++)app.step(1.f/60.f);
        int width,height;SDL_GetRendererOutputSize(r,&width,&height);app.draw(r,width,height);
        if(!shot.empty()&&(smoke?frame==65:frame==0)){
            SDL_Surface* s=SDL_CreateRGBSurfaceWithFormat(0,width,height,32,SDL_PIXELFORMAT_ARGB8888);
            if(s){saved=SDL_RenderReadPixels(r,nullptr,s->format->format,s->pixels,s->pitch)==0&&SDL_SaveBMP(s,shot.c_str())==0;SDL_FreeSurface(s);}
        }
        SDL_RenderPresent(r);
        if(smoke&&frame==0&&app.game){std::cerr<<"Offline menu launched a network session unexpectedly\n";SDL_DestroyRenderer(r);SDL_DestroyWindow(w);SDL_Quit();return 1;}
        if(smoke&&frame>=155) {
            bool ok=app.privatePerm&&!app.perm&&app.selection==0&&app.game&&app.game->position().z>4.f&&app.game->position().z<4.4f&&saved&&app.game->defeats()>0;
            std::cout<<(ok?"SDL title -> solo selection -> third-person movement/render/combat: PASS":"SDL smoke test failed")<<"\n";
            SDL_DestroyRenderer(r);SDL_DestroyWindow(w);SDL_Quit();return ok?0:1;
        }
        ++frame;
        if(!smoke) SDL_Delay(1);
    }
    SDL_DestroyRenderer(r);SDL_DestroyWindow(w);SDL_Quit();return 0;
}
