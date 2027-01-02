#include "../client/mesh.hpp"
#include "../client/human_head_asset.hpp"
#include "../client/human_hair.hpp"
#include <algorithm>
#include <chrono>
#include <iomanip>
#include <iostream>
using namespace aincrad_render;
struct LocalPart{
    std::size_t vertices{};
    std::vector<std::array<unsigned,3>> faces;
};
// Representative authored profile grid forms: fitted limbs and hips
// (five rings), armor bands/belt (four), tusks (six), torso and head
// (seven), boar body (eight). Low/High and ridge sector counts match
// the actual ModelBuilder grid. This isolates index emission, not
// the position/normal generation or entire frame.
bool profileGridBenchmark(){
    constexpr unsigned repeats=1000,blocks=12;
    for(bool high:{false,true}){
        struct Grid{unsigned count,sectors;std::array<bool,8> active;};
        std::vector<Grid> grids;
        for(unsigned n:{5u,5u,5u,5u,4u,6u,7u,8u,4u,7u}){
            const unsigned sectors=high?(n==4||n==7?12u:10u):6u;
            Grid g{n,sectors,{}};for(unsigned i=1;i+1<n;i++)g.active[i]=true;
            grids.push_back(g);
        }
        IndexedMesh ref,bulk;std::size_t span=0,indices=0;
        for(const auto& g:grids){
            span+=g.count*(g.sectors+1);
            for(unsigned i=0;i+1<g.count;i++)
                indices+=(unsigned(g.active[i])+unsigned(g.active[i+1]))*g.sectors*3;
        }
        for(auto* mesh:{&ref,&bulk}){mesh->vertices.resize(span+4096);mesh->indices.reserve(indices);}
        const auto build=[&](IndexedMesh& mesh,bool modern,std::size_t base){
            mesh.indices.clear();
            for(const auto& g:grids){
                const unsigned stride=g.sectors+1;
                if(modern)mesh.appendProfileFaces(base,g.count,g.sectors,g.active);
                else for(unsigned i=0;i+1<g.count;i++)for(unsigned j=0;j<g.sectors;j++){
                    const unsigned a=i*stride+j,b=a+1,d=a+stride,c=d+1;
                    if(g.active[i])mesh.face(base,{a,b,c});
                    if(g.active[i+1])mesh.face(base,{a,c,d});
                }
                base+=g.count*stride;
            }
        };
        for(std::size_t base:{0u,128u,4096u}){
            build(ref,false,base);build(bulk,true,base);
            if(ref.indices!=bulk.indices||ref.indices.size()!=indices)return false;
        }
        std::array<std::vector<double>,2> samples;
        std::array<std::uint64_t,2> digest{};
        for(unsigned b=0;b<blocks;b++){
            const std::array<bool,4> phases=b%2?std::array<bool,4>{true,false,false,true}:std::array<bool,4>{false,true,true,false};
            for(bool modern:phases){
                auto& mesh=modern?bulk:ref;build(mesh,modern,0);
                double ns=0;
                for(unsigned i=0;i<repeats;i++){
                    const auto base=(i*31u)%4096;
                    const auto begin=std::chrono::steady_clock::now();
                    build(mesh,modern,base);
                    const auto end=std::chrono::steady_clock::now();
                    ns+=std::chrono::duration<double,std::nano>(end-begin).count();
                    digest[modern?1:0]+=mesh.indices[(i*37u)%indices];
                }
                samples[modern?1:0].push_back(ns/(1000.*repeats));
            }
        }
        if(digest[0]!=digest[1])return false;
        std::cout<<std::fixed<<std::setprecision(3)<<"Profile grids "<<(high?"High":"Low")<<": "
            <<grids.size()<<" profiles, "<<span<<" vertices, "<<indices<<" indices; ";
        for(unsigned i=0;i<2;i++){
            auto& v=samples[i];std::sort(v.begin(),v.end());
            std::cout<<(i?"batch":"reference")<<" median "<<(v[v.size()/2-1]+v[v.size()/2])*.5
                <<" us, range "<<v.front()<<".."<<v.back()<<"; ";
        }
        std::cout<<"digest "<<digest[0]<<" (matched)\n";
    }
    return true;
}
int main(int argc,char** argv){
    if(argc!=3){std::cerr<<"Usage: actor_face_benchmark full.human compact.human\n";return 2;}
    for(int tier=1;tier<=2;tier++){
        const auto asset=human_head::load(argv[tier]);
        if(!asset)return 1;
        std::vector<LocalPart> parts;
        std::size_t verts=0,count=0;
        for(unsigned k=0;k<asset->parts.size();k++){
            const auto& part=asset->parts[k];
            const auto layered=k==1?human_head::layeredHair(part):std::nullopt;
            const auto& local=layered?*layered:part;
            LocalPart item;item.vertices=local.vertices.size();
            for(std::size_t i=0;i<local.indices.size();i+=3)
                item.faces.push_back({local.indices[i],local.indices[i+1],local.indices[i+2]});
            verts+=item.vertices;count+=item.faces.size()*3;
            parts.push_back(std::move(item));
        }
        IndexedMesh old,modern;
        for(auto* mesh:{&old,&modern}){
            mesh->vertices.resize(verts+4096);mesh->indices.reserve(count);
        }
        const auto render=[&](IndexedMesh& mesh,bool bulk,std::size_t offset){
            mesh.indices.clear();
            for(const auto& part:parts){
                if(bulk)mesh.appendFaces(offset,part.faces);
                else for(const auto& face:part.faces)mesh.face(offset,face);
                offset+=part.vertices;
            }
        };
        for(std::size_t offset:{0u,512u,4096u}){
            render(old,false,offset);render(modern,true,offset);
            if(old.indices!=modern.indices||!old.valid()||!modern.valid())return 1;
        }
        // ABBA/BAAB counterbalance with warmed capacity, actual topology
        // and changing valid base. Observe output outside each timed draw.
        constexpr unsigned repeats=1000,blocks=12;
        std::array<std::vector<double>,2> samples;
        std::array<std::uint64_t,2> digest{};
        for(unsigned b=0;b<blocks;b++){
            std::array<bool,4> phases=b%2?std::array<bool,4>{true,false,false,true}:std::array<bool,4>{false,true,true,false};
            for(bool bulk:phases){
                auto& mesh=bulk?modern:old;
                render(mesh,bulk,0);
                double ns=0;
                for(unsigned i=0;i<repeats;i++){
                    const std::size_t off=(i*31u)%4096;
                    const auto start=std::chrono::steady_clock::now();
                    render(mesh,bulk,off);
                    const auto end=std::chrono::steady_clock::now();
                    ns+=std::chrono::duration<double,std::nano>(end-start).count();
                    digest[bulk?1:0]+=mesh.indices[(i*37u)%count];
                }
                samples[bulk?1:0].push_back(ns/(repeats*1000.));
            }
        }
        if(digest[0]!=digest[1])return 1;
        std::cout<<std::fixed<<std::setprecision(3)<<"Actual "<<(tier==1?"full":"compact")
            <<" head topology: "<<verts<<" vertices, "<<count<<" indices; exact order and offsets. ";
        for(unsigned mode=0;mode<2;mode++){
            auto v=samples[mode];std::sort(v.begin(),v.end());
            const double median=(v[v.size()/2-1]+v[v.size()/2])*.5;
            std::cout<<(mode?"bulk":"reference")<<" median "<<median<<" us, range "<<v.front()<<".."<<v.back()<<"; ";
        }
        std::cout<<"digest "<<digest[0]<<" (matched)\n";
    }
    return profileGridBenchmark()?0:1;
}
