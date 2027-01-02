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
}
