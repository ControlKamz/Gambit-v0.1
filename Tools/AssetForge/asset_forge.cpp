#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

struct V {
    float x,y,z;
    V operator-(const V& b) const { return {x-b.x,y-b.y,z-b.z}; }
    V operator+(const V& b) const { return {x+b.x,y+b.y,z+b.z}; }
    V operator*(float s) const { return {x*s,y*s,z*s}; }
};

static V cross(V a,V b) {
    return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};
}
static V norm(V a) {
    float n=std::sqrt(a.x*a.x+a.y*a.y+a.z*a.z);
    return n>0.00001f ? a*(1.0f/n) : V{0,1,0};
}
static float pi=3.14159265358979323846f;

struct Bucket {
    std::vector<float> p,n;
    std::vector<uint32_t> idx;
    float color[4];
};

static std::map<std::string,Bucket> geometry;

static void triangle(const std::string& name,
                     const float* color,V a,V b,V c) {
    auto& g=geometry[name];
    std::copy(color,color+4,g.color);
    V normal=norm(cross(b-a,c-a));
    V points[3]={a,b,c};
    for(V v:points) {
        g.p.insert(g.p.end(),{v.x,v.y,v.z});
        g.n.insert(g.n.end(),{normal.x,normal.y,normal.z});
        g.idx.push_back((uint32_t)g.idx.size());
    }
}

static void quad(const std::string& m,const float* c,
                 V a,V b,V d,V e) {
    triangle(m,c,a,b,d);
    triangle(m,c,a,d,e);
}

static void box(const std::string& m,const float* c,
                float x,float y,float z,
                float w,float h,float d) {
    float X=x+w/2, L=x-w/2;
    float Y=y+h, B=y;
    float Z=z+d/2, F=z-d/2;
    V a{L,B,F},b{X,B,F},cc{X,Y,F},dd{L,Y,F};
    V e{L,B,Z},f{X,B,Z},g{X,Y,Z},hh{L,Y,Z};
    quad(m,c,a,b,cc,dd);
    quad(m,c,f,e,hh,g);
    quad(m,c,e,a,dd,hh);
    quad(m,c,b,f,g,cc);
    quad(m,c,dd,cc,g,hh);
    quad(m,c,e,f,b,a);
}

static void cylinder(const std::string& m,const float* c,
                     float x,float y,float z,
                     float r1,float r2,float h,int sides=12) {
    for(int i=0;i<sides;i++) {
        float a=2*pi*i/sides,b=2*pi*(i+1)/sides;
        V p1{x+std::cos(a)*r1,y,z+std::sin(a)*r1};
        V p2{x+std::cos(b)*r1,y,z+std::sin(b)*r1};
        V p3{x+std::cos(b)*r2,y+h,z+std::sin(b)*r2};
        V p4{x+std::cos(a)*r2,y+h,z+std::sin(a)*r2};
        quad(m,c,p1,p2,p3,p4);
        triangle(m,c,{x,y,z},p2,p1);
        triangle(m,c,{x,y+h,z},p4,p3);
    }
}

static void octahedron(const std::string& m,const float* c,
                       float x,float y,float z,float r,float h) {
    V top{x,y+h,z},bottom{x,y-h,z};
    V p[4]={{x+r,y,z},{x,y,z+r},{x-r,y,z},{x,y,z-r}};
    for(int i=0;i<4;i++) {
        int j=(i+1)%4;
        triangle(m,c,top,p[i],p[j]);
        triangle(m,c,bottom,p[j],p[i]);
    }
}

static float heightAt(float x,float z) {
    auto hill=[](float x,float z,float cx,float cz,float r,float h) {
        float dx=x-cx,dz=z-cz;
        return h*std::exp(-(dx*dx+dz*dz)/(r*r));
    };
    return hill(x,z,-150,-120,95,65)
         + hill(x,z,155,120,110,78)
         + hill(x,z,-170,170,75,38)
         + 3.0f*std::sin(x*.018f)*std::cos(z*.021f)
         + 1.5f*std::sin(z*.035f);
}

static void terrain() {
    const int N=100;
    const float step=500.0f/N;
    for(int iz=0;iz<N;iz++) for(int ix=0;ix<N;ix++) {
        float x=-250+ix*step,z=-250+iz*step;
        V a{x,heightAt(x,z),z};
        V b{x+step,heightAt(x+step,z),z};
        V c{x+step,heightAt(x+step,z+step),z+step};
        V d{x,heightAt(x,z+step),z+step};
        const float green[]={.24f,.34f,.19f,1};
        quad("Terrain",green,a,b,c,d);
    }
}

static void tree(float x,float z) {
    float y=heightAt(x,z);
    const float wood[]={.25f,.13f,.065f,1};
    const float leaves[]={.10f,.29f,.13f,1};
    cylinder("Wood",wood,x,y,z,.65f,.42f,7,8);
    cylinder("Foliage",leaves,x,y+4,z,3.8f,.1f,8,9);
    cylinder("Foliage",leaves,x,y+7,z,2.8f,.05f,7,9);
}

static void house(float x,float z,float scale=1) {
    float y=heightAt(x,z);
    const float wood[]={.34f,.20f,.10f,1};
    const float stone[]={.43f,.43f,.39f,1};
    const float roof[]={.20f,.12f,.13f,1};
    box("Timber",wood,x,y,z,9*scale,6*scale,8*scale);
    box("Stone",stone,x,y,z,9.5f*scale,1*scale,8.5f*scale);
    box("Roof",roof,x,y+6*scale,z,11*scale,2*scale,10*scale);
    box("Wood",wood,x,y+2*scale,z-4.1f*scale,
        1.4f*scale,3*scale,.2f);
}

static void tower(float x,float z,float radius,float h) {
    float y=heightAt(x,z);
    const float stone[]={.48f,.47f,.42f,1};
    const float roof[]={.17f,.12f,.19f,1};
    cylinder("Castle Stone",stone,x,y,z,radius,radius,h,16);
    cylinder("Castle Roof",roof,x,y+h,z,radius*1.25f,.05f,h*.38f,16);
}

static void crystal(float x,float z,int type) {
    static const float colors[17][4]={
        {.58f,.22f,.83f,1},{.90f,.08f,.10f,1},
        {.10f,.30f,.95f,1},{.08f,.72f,.30f,1},
        {.95f,.66f,.12f,1},{.10f,.75f,.82f,1},
        {.16f,.14f,.20f,1},{.95f,.55f,.70f,1},
        {.95f,.55f,.12f,1},{.22f,.48f,.23f,1},
        {.68f,.75f,.88f,1},{.98f,.45f,.12f,1},
        {.23f,.08f,.43f,1},{.55f,.85f,.98f,1},
        {.20f,.65f,.95f,1},{.60f,.12f,.18f,1},
        {.95f,.85f,.55f,1}
    };
    float y=heightAt(x,z);
    std::string name="Crystal_"+std::to_string(type+1);
    octahedron(name,colors[type],x,y,z,1.3f,3.8f);
    octahedron(name,colors[type],x+1.5f,y,z+.6f,.8f,2.4f);
}

static void buildWorld() {
    terrain();

    const float stone[]={.48f,.46f,.40f,1};
    const float dark[]={.19f,.20f,.22f,1};
    const float metal[]={.30f,.36f,.40f,1};
    const float gold[]={.85f,.61f,.19f,1};
    const float glow[]={.12f,.65f,.95f,1};
    const float timber[]={.32f,.19f,.09f,1};

    // Royal capital and fortified castle.
    box("Castle Stone",stone,0,heightAt(0,0),0,65,16,55);
    box("Castle Stone",stone,0,heightAt(0,0)+16,0,30,27,28);
    box("Castle Metal",metal,0,heightAt(0,0)+44,0,3,4,3);
    tower(-31,-26,5,25);
    tower(31,-26,5,25);
    tower(-31,26,5,25);
    tower(31,26,5,25);
    box("Castle Stone",stone,0,heightAt(0,0)+10,-29,55,15,5);
    box("Castle Stone",stone,0,heightAt(0,0)+10,29,55,15,5);
    box("Crystal Technology",glow,0,heightAt(0,0)+30,0,5,5,5);
    box("Gold",gold,0,heightAt(0,0)+20,-15,8,2,2);

    // Four settlements.
    for(int i=0;i<4;i++) {
        float cx=(i%2==0?-105:105),cz=(i<2?-90:100);
        for(int j=0;j<9;j++) {
            house(cx+(j%3)*15,cz+(j/3)*15,.85f);
        }
    }

    // Forest belts.
    for(int i=0;i<150;i++) {
        float x=-220+(i*47%440);
        float z=-220+(i*83%440);
        if(std::abs(x)<65 && std::abs(z)<60) continue;
        tree(x,z);
    }

    // Ancient ruins.
    for(int i=0;i<12;i++) {
        float a=i*2*pi/12;
        float x=-160+std::cos(a)*18;
        float z=145+std::sin(a)*18;
        cylinder("Ancient Stone",stone,x,heightAt(x,z),z,2,1.8f,9,8);
    }
    box("Ancient Stone",stone,-160,heightAt(-160,145)+8,145,38,2,5);

    // Steel forge and machinery.
    float fx=110,fz=-150,fy=heightAt(fx,fz);
    box("Forge Stone",stone,fx,fy,fz,34,10,27);
    box("Forge Metal",metal,fx,fy+10,fz,22,2,19);
    for(int i=0;i<3;i++) {
        cylinder("Forge Metal",metal,fx-10+i*10,fy+12,fz-8,
                 2,1.5f,17,12);
    }
    box("Forge Fire",glow,fx,fy+4,fz-14,5,4,1);
    box("Forge Metal",metal,fx+22,fy+2,fz,5,5,5);

    // Crystal mine entrance, supports and rails.
    float mx=-115,mz=-155,my=heightAt(mx,mz);
    box("Mine Stone",dark,mx,my+3,mz,18,9,13);
    box("Mine Timber",timber,mx,my+8,mz,20,1,15);
    for(int i=0;i<6;i++) {
        box("Mine Timber",timber,mx-8+i*3,my,mz-5, .7f,8,.7f);
    }
    box("Mine Metal",metal,mx,my+1,mz+8,1,1,28);
    box("Mine Metal",metal,mx+3,my+1,mz+8,1,1,28);

    // Seventeen crystal varieties.
    for(int i=0;i<17;i++) {
        crystal(mx-12+(i%6)*4,mz+20+(i/6)*5,i);
    }

    // Crystal-powered pylons around the kingdom.
    for(int i=0;i<8;i++) {
        float a=i*2*pi/8;
        float x=std::cos(a)*95,z=std::sin(a)*95;
        cylinder("Crystal Technology",glow,x,heightAt(x,z),z,1.2f,.8f,12,8);
    }

    // Bridges and watchtowers.
    for(int i=0;i<5;i++) {
        box("Bridge Stone",stone,-55+i*27,heightAt(-55+i*27,65)+1,65,22,2,7);
    }
    tower(205,0,4,18);
    tower(-205,0,4,18);
}

static void appendBytes(std::vector<uint8_t>& out,const void* p,size_t n) {
    const auto* b=static_cast<const uint8_t*>(p);
    out.insert(out.end(),b,b+n);
}
static void align4(std::vector<uint8_t>& b) {
    while(b.size()%4) b.push_back(0);
}
static void u32(std::vector<uint8_t>& b,uint32_t v) {
    appendBytes(b,&v,4);
}

static bool exportGLB(const std::string& path) {
    std::vector<uint8_t> bin;
    std::ostringstream views,accessors,meshes,nodes,materials;
    int view=0,accessor=0,mesh=0;
    bool first=true;

    for(const auto& item:geometry) {
        const auto& name=item.first;
        const auto& g=item.second;
        if(g.p.empty()) continue;
        if(!first) { views<<","; accessors<<","; meshes<<","; nodes<<","; materials<<","; }
        first=false;

        size_t pOffset=bin.size();
        appendBytes(bin,g.p.data(),g.p.size()*sizeof(float));
        align4(bin);
        size_t pLength=bin.size()-pOffset;
        views<<"{\"buffer\":0,\"byteOffset\":"<<pOffset
             <<",\"byteLength\":"<<pLength<<",\"target\":34962},";
        int pView=view++;

        size_t nOffset=bin.size();
        appendBytes(bin,g.n.data(),g.n.size()*sizeof(float));
        align4(bin);
        size_t nLength=bin.size()-nOffset;
        views<<"{\"buffer\":0,\"byteOffset\":"<<nOffset
             <<",\"byteLength\":"<<nLength<<",\"target\":34962},";
        int nView=view++;

        size_t iOffset=bin.size();
        appendBytes(bin,g.idx.data(),g.idx.size()*sizeof(uint32_t));
        align4(bin);
        size_t iLength=bin.size()-iOffset;
        views<<"{\"buffer\":0,\"byteOffset\":"<<iOffset
             <<",\"byteLength\":"<<iLength<<",\"target\":34963}";
        int iView=view++;

        float mn[3]={g.p[0],g.p[1],g.p[2]},mx[3]={g.p[0],g.p[1],g.p[2]};
        for(size_t i=0;i<g.p.size();i+=3) for(int k=0;k<3;k++) {
            mn[k]=std::min(mn[k],g.p[i+k]);
            mx[k]=std::max(mx[k],g.p[i+k]);
        }

        accessors<<"{\"bufferView\":"<<pView
                 <<",\"componentType\":5126,\"count\":"<<g.p.size()/3
                 <<",\"type\":\"VEC3\",\"min\":["<<mn[0]<<","<<mn[1]<<","<<mn[2]
                 <<"],\"max\":["<<mx[0]<<","<<mx[1]<<","<<mx[2]<<"]},";
        int pAcc=accessor++;
        accessors<<"{\"bufferView\":"<<nView
                 <<",\"componentType\":5126,\"count\":"<<g.n.size()/3
                 <<",\"type\":\"VEC3\"},";
        int nAcc=accessor++;
        accessors<<"{\"bufferView\":"<<iView
                 <<",\"componentType\":5125,\"count\":"<<g.idx.size()
                 <<",\"type\":\"SCALAR\"}";
        int iAcc=accessor++;

        int mat=mesh;
        materials<<"{\"name\":\""<<name
                 <<"\",\"pbrMetallicRoughness\":{\"baseColorFactor\":["
                 <<g.color[0]<<","<<g.color[1]<<","<<g.color[2]<<","<<g.color[3]
                 <<"],\"metallicFactor\":"
                 <<((name.find("Metal")!=std::string::npos ||
                     name.find("Forge")!=std::string::npos)?0.75:0.05)
                 <<",\"roughnessFactor\":0.72}}";

        meshes<<"{\"name\":\""<<name<<"\",\"primitives\":[{\"attributes\":{"
              <<"\"POSITION\":"<<pAcc<<",\"NORMAL\":"<<nAcc
              <<"},\"indices\":"<<iAcc<<",\"material\":"<<mat<<"}]}";
        nodes<<"{\"name\":\""<<name<<"\",\"mesh\":"<<mesh<<"}";
        mesh++;
    }

    std::string v=views.str(),a=accessors.str();
    if(!v.empty() && v.back()==',') v.pop_back();
    if(!a.empty() && a.back()==',') a.pop_back();

    std::ostringstream json;
    json<<"{\"asset\":{\"version\":\"2.0\",\"generator\":\"GAMBIT Asset Forge C++\"},"
        <<"\"scene\":0,\"scenes\":[{\"nodes\":[";
    for(int i=0;i<mesh;i++) { if(i) json<<","; json<<i; }
    json<<"]}],\"nodes\":["<<nodes.str()<<"],\"meshes\":["<<meshes.str()
        <<"],\"materials\":["<<materials.str()<<"],\"bufferViews\":["
        <<v<<"],\"accessors\":["<<a<<"],\"buffers\":[{\"byteLength\":"
        <<bin.size()<<"}]}";

    std::string js=json.str();
    while(js.size()%4) js.push_back(' ');
    align4(bin);

    std::vector<uint8_t> file;
    u32(file,0x46546C67);
    u32(file,2);
    u32(file,(uint32_t)(12+8+js.size()+8+bin.size()));
    u32(file,(uint32_t)js.size());
    u32(file,0x4E4F534A);
    appendBytes(file,js.data(),js.size());
    u32(file,(uint32_t)bin.size());
    u32(file,0x004E4942);
    appendBytes(file,bin.data(),bin.size());

    std::filesystem::create_directories(
        std::filesystem::path(path).parent_path().empty()
        ? "." : std::filesystem::path(path).parent_path());

    std::ofstream out(path,std::ios::binary);
    if(!out) return false;
    out.write(reinterpret_cast<const char*>(file.data()),file.size());
    return out.good();
}

int main(int argc,char** argv) {
    std::string output="Assets/Generated/Eldoria_AssetForge.glb";
    for(int i=1;i<argc;i++) {
        std::string arg=argv[i];
        if(arg=="--output" && i+1<argc) output=argv[++i];
        else if(arg=="--help") {
            std::cout<<"GAMBIT Asset Forge\n"
                     <<"Usage: asset_forge [--output file.glb]\n";
            return 0;
        }
    }

    std::cout<<"GAMBIT ASSET FORGE - C++ WORLD GENERATOR\n";
    std::cout<<"Generating new Eldoria world geometry...\n";
    buildWorld();

    size_t triangles=0;
    for(const auto& g:geometry) triangles+=g.second.idx.size()/3;

    std::cout<<"Material groups: "<<geometry.size()<<"\n";
    std::cout<<"Triangles: "<<triangles<<"\n";
    std::cout<<"Exporting GLB 2.0...\n";

    if(!exportGLB(output)) {
        std::cerr<<"ERROR: Could not write "<<output<<"\n";
        return 1;
    }
    std::cout<<"SUCCESS: "<<output<<"\n";
    std::cout<<"This is a static procedural prototype; no rigging or 4K textures yet.\n";
    return 0;
}
