#include <algorithm>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include <map>

namespace fs = std::filesystem;

struct V {
    float x,y,z;
};

struct Character {
    std::string name;
    float coat[4];
    float armour[4];
    float hair[4];
    float accent[4];
    float height;
    bool weapon;
};

struct Mesh {
    std::vector<float> positions;
    std::vector<float> normals;
    std::vector<uint32_t> indices;
};

static Mesh mesh;

static V sub(V a,V b) {
    return {a.x-b.x,a.y-b.y,a.z-b.z};
}

static V cross(V a,V b) {
    return {
        a.y*b.z-a.z*b.y,
        a.z*b.x-a.x*b.z,
        a.x*b.y-a.y*b.x
    };
}

static V normalize(V v) {
    float n=std::sqrt(v.x*v.x+v.y*v.y+v.z*v.z);
    if(n<0.00001f) return {0,1,0};
    return {v.x/n,v.y/n,v.z/n};
}

static void triangle(V a,V b,V c) {
    V n=normalize(cross(sub(b,a),sub(c,a)));
    V points[]={a,b,c};

    for(V p:points) {
        mesh.positions.insert(mesh.positions.end(),{p.x,p.y,p.z});
        mesh.normals.insert(mesh.normals.end(),{n.x,n.y,n.z});
        mesh.indices.push_back(
            static_cast<uint32_t>(mesh.indices.size())
        );
    }
}

static void box(float x,float y,float z,
                float w,float h,float d) {
    V p[8]={
        {x-w/2,y,z-d/2},{x+w/2,y,z-d/2},
        {x+w/2,y+h,z-d/2},{x-w/2,y+h,z-d/2},
        {x-w/2,y,z+d/2},{x+w/2,y,z+d/2},
        {x+w/2,y+h,z+d/2},{x-w/2,y+h,z+d/2}
    };

    const int faces[][4]={
        {0,1,2,3},{5,4,7,6},{4,0,3,7},
        {1,5,6,2},{3,2,6,7},{4,5,1,0}
    };

    for(auto& f:faces) {
        triangle(p[f[0]],p[f[1]],p[f[2]]);
        triangle(p[f[0]],p[f[2]],p[f[3]]);
    }
}

static void cylinder(float x,float y,float z,
                     float r,float h,int sides=12) {
    constexpr float PI=3.14159265358979323846f;

    for(int i=0;i<sides;i++) {
        float a=2*PI*i/sides;
        float b=2*PI*(i+1)/sides;

        V a0={x+std::cos(a)*r,y,z+std::sin(a)*r};
        V b0={x+std::cos(b)*r,y,z+std::sin(b)*r};
        V a1={a0.x,y+h,a0.z};
        V b1={b0.x,y+h,b0.z};

        triangle(a0,b0,b1);
        triangle(a0,b1,a1);
        triangle({x,y,z},b0,a0);
        triangle({x,y+h,z},a1,b1);
    }
}

static void octahedron(float x,float y,float z,
                       float r,float h) {
    V top={x,y+h,z},bottom={x,y-h,z};
    V p[]={
        {x+r,y,z},{x,y,z+r},
        {x-r,y,z},{x,y,z-r}
    };

    for(int i=0;i<4;i++) {
        int j=(i+1)%4;
        triangle(top,p[i],p[j]);
        triangle(bottom,p[j],p[i]);
    }
}

static void limb(float x,float y,float z,
                 float length,float radius) {
    cylinder(x,y,z,radius,length,10);
}

static void buildCharacter(const Character& c) {
    mesh={};

    // Boots.
    box(-0.20f,0.05f,0.12f,0.28f,0.17f,0.48f);
    box( 0.20f,0.05f,0.12f,0.28f,0.17f,0.48f);

    // Legs and trousers.
    box(-0.20f,0.20f,0,0.25f,0.66f,0.30f);
    box( 0.20f,0.20f,0,0.25f,0.66f,0.30f);

    // Main coat and tunic.
    box(0,0.87f,0,0.91f,0.91f,0.47f);

    // Belt.
    box(0,1.01f,-0.01f,0.94f,0.10f,0.51f);

    // Chest armour.
    box(0,1.35f,0,0.91f,0.55f,0.51f);

    // Shoulders.
    box(-0.56f,1.48f,0,0.28f,0.27f,0.38f);
    box( 0.56f,1.48f,0,0.28f,0.27f,0.38f);

    // Arms and gloves.
    limb(-0.60f,0.80f,0,0.67f,0.115f);
    limb( 0.60f,0.80f,0,0.67f,0.115f);
    cylinder(-0.60f,0.69f,0,0.12f,0.16f);
    cylinder( 0.60f,0.69f,0,0.12f,0.16f);

    // Neck.
    cylinder(0,1.72f,0,0.13f,0.19f);

    // Head.
    octahedron(0,2.03f,0,0.25f,0.31f);

    // Hair.
    octahedron(0,2.26f,-0.02f,0.26f,0.13f);

    // Cape.
    box(0,0.93f,-0.30f,0.70f,0.93f,0.09f);

    // Shoulder insignia.
    octahedron(0.56f,1.62f,0.20f,0.10f,0.13f);

    // Weapon: sword and hilt.
    if(c.weapon) {
        cylinder(0.78f,0.60f,0,0.035f,0.68f,8);
        box(0.78f,0.56f,0,0.25f,0.07f,0.08f);
        octahedron(0.78f,1.40f,0,0.07f,0.09f);
    }

    // Character-specific height variation.
    if(c.height!=1.0f) {
        for(size_t i=0;i<mesh.positions.size();i+=3) {
            mesh.positions[i+1]*=c.height;
        }
    }
}

static std::string jsonEscape(const std::string& s) {
    std::string out;
    for(char c:s) {
        if(c=='"' || c=='\\') out+='\\';
        if(c=='\n') out+="\\n";
        else out+=c;
    }
    return out;
}

static bool writeGLB(const Character& c,const fs::path& path) {
    std::vector<uint8_t> bin;

    auto append=[&](const void* p,size_t n) {
        auto b=static_cast<const uint8_t*>(p);
        bin.insert(bin.end(),b,b+n);
    };

    auto align=[&]() {
        while(bin.size()%4) bin.push_back(0);
    };

    size_t posOffset=bin.size();
    append(mesh.positions.data(),mesh.positions.size()*sizeof(float));
    align();

    size_t normalOffset=bin.size();
    append(mesh.normals.data(),mesh.normals.size()*sizeof(float));
    align();

    size_t indexOffset=bin.size();
    append(mesh.indices.data(),mesh.indices.size()*sizeof(uint32_t));
    align();

    float minX=1e9f,minY=1e9f,minZ=1e9f;
    float maxX=-1e9f,maxY=-1e9f,maxZ=-1e9f;

    for(size_t i=0;i<mesh.positions.size();i+=3) {
        minX=std::min(minX,mesh.positions[i]);
        minY=std::min(minY,mesh.positions[i+1]);
        minZ=std::min(minZ,mesh.positions[i+2]);
        maxX=std::max(maxX,mesh.positions[i]);
        maxY=std::max(maxY,mesh.positions[i+1]);
        maxZ=std::max(maxZ,mesh.positions[i+2]);
    }

    std::ostringstream j;
    j << "{\"asset\":{\"version\":\"2.0\",\"generator\":\"GAMBIT Gen A\"},"
      << "\"scene\":0,\"scenes\":[{\"nodes\":[0]}],"
      << "\"nodes\":[{\"name\":\"" << jsonEscape(c.name)
      << "\",\"mesh\":0}],"
      << "\"meshes\":[{\"name\":\"" << jsonEscape(c.name)
      << "\",\"primitives\":[{\"attributes\":{\"POSITION\":0,"
      << "\"NORMAL\":1},\"indices\":2,\"material\":0}]}],"
      << "\"materials\":[{\"name\":\"CharacterMaterial\","
      << "\"pbrMetallicRoughness\":{\"baseColorFactor\":["
      << c.coat[0] << "," << c.coat[1] << "," << c.coat[2]
      << ",1],\"metallicFactor\":0.35,\"roughnessFactor\":0.55}}],"
      << "\"buffers\":[{\"byteLength\":" << bin.size() << "}],"
      << "\"bufferViews\":["
      << "{\"buffer\":0,\"byteOffset\":" << posOffset
      << ",\"byteLength\":" << mesh.positions.size()*4
      << ",\"target\":34962},"
      << "{\"buffer\":0,\"byteOffset\":" << normalOffset
      << ",\"byteLength\":" << mesh.normals.size()*4
      << ",\"target\":34962},"
      << "{\"buffer\":0,\"byteOffset\":" << indexOffset
      << ",\"byteLength\":" << mesh.indices.size()*4
      << ",\"target\":34963}],"
      << "\"accessors\":["
      << "{\"bufferView\":0,\"componentType\":5126,\"count\":"
      << mesh.positions.size()/3
      << ",\"type\":\"VEC3\",\"min\":["
      << minX << "," << minY << "," << minZ
      << "],\"max\":[" << maxX << "," << maxY << "," << maxZ << "]},"
      << "{\"bufferView\":1,\"componentType\":5126,\"count\":"
      << mesh.normals.size()/3 << ",\"type\":\"VEC3\"},"
      << "{\"bufferView\":2,\"componentType\":5125,\"count\":"
      << mesh.indices.size() << ",\"type\":\"SCALAR\"}]}";

    std::string json=j.str();
    while(json.size()%4) json+=' ';

    std::ofstream out(path,std::ios::binary);
    if(!out) return false;

    uint32_t magic=0x46546C67;
    uint32_t version=2;
    uint32_t total=12+8+static_cast<uint32_t>(json.size())
                     +8+static_cast<uint32_t>(bin.size());
    uint32_t jsonLength=static_cast<uint32_t>(json.size());
    uint32_t jsonType=0x4E4F534A;
    uint32_t binLength=static_cast<uint32_t>(bin.size());
    uint32_t binType=0x004E4942;

    out.write(reinterpret_cast<char*>(&magic),4);
    out.write(reinterpret_cast<char*>(&version),4);
    out.write(reinterpret_cast<char*>(&total),4);
    out.write(reinterpret_cast<char*>(&jsonLength),4);
    out.write(reinterpret_cast<char*>(&jsonType),4);
    out.write(json.data(),json.size());
    out.write(reinterpret_cast<char*>(&binLength),4);
    out.write(reinterpret_cast<char*>(&binType),4);
    out.write(reinterpret_cast<char*>(bin.data()),bin.size());

    return static_cast<bool>(out);
}


static bool writeGmesh(const Character& c, const fs::path& path) {
    if (mesh.positions.empty() || mesh.positions.size() % 3 != 0)
        return false;

    const uint32_t version = 1;
    const uint32_t vertexCount =
        static_cast<uint32_t>(mesh.positions.size() / 3);

    float bounds[6] = {
        1e9f, 1e9f, 1e9f,
        -1e9f, -1e9f, -1e9f
    };

    for (size_t i = 0; i < mesh.positions.size(); i += 3) {
        float x = mesh.positions[i];
        float y = mesh.positions[i + 1];
        float z = mesh.positions[i + 2];

        bounds[0] = std::min(bounds[0], x);
        bounds[1] = std::min(bounds[1], y);
        bounds[2] = std::min(bounds[2], z);
        bounds[3] = std::max(bounds[3], x);
        bounds[4] = std::max(bounds[4], y);
        bounds[5] = std::max(bounds[5], z);
    }

    std::ofstream out(path, std::ios::binary);
    if (!out) return false;

    const char magic[4] = {'G','M','B','T'};

    out.write(magic, 4);
    out.write(reinterpret_cast<const char*>(&version), 4);
    out.write(reinterpret_cast<const char*>(&vertexCount), 4);
    out.write(reinterpret_cast<const char*>(bounds), sizeof(bounds));

    // Renderer vertex layout: x, y, z, r, g, b.
    for (size_t i = 0; i < mesh.positions.size(); i += 3) {
        float vertex[6] = {
            mesh.positions[i],
            mesh.positions[i + 1],
            mesh.positions[i + 2],
            c.coat[0],
            c.coat[1],
            c.coat[2]
        };

        out.write(reinterpret_cast<const char*>(vertex), sizeof(vertex));
    }

    return static_cast<bool>(out);
}

int main(int argc,char** argv) {
    const fs::path output="Assets/Generated/Characters";
    fs::create_directories(output);
    fs::create_directories("Assets/Models/converted");

    const Character characters[]={
        {"GAMBIT_Protagonist",{.08f,.12f,.34f,1},{.55f,.58f,.63f,1},{.12f,.07f,.04f,1},{.88f,.65f,.20f,1},.94f,true},
        {"Royal_Guard",{.12f,.16f,.28f,1},{.55f,.58f,.63f,1},{.10f,.06f,.03f,1},{.85f,.65f,.20f,1},1.05f,true},
        {"Royal_Councillor",{.30f,.12f,.38f,1},{.70f,.62f,.43f,1},{.18f,.10f,.06f,1},{.90f,.75f,.34f,1},.98f,false},
        {"Royal_Messenger",{.10f,.30f,.42f,1},{.35f,.38f,.42f,1},{.16f,.08f,.04f,1},{.92f,.72f,.22f,1},.96f,false},
        {"Scholar_Oren",{.32f,.25f,.17f,1},{.45f,.42f,.35f,1},{.24f,.16f,.09f,1},{.65f,.55f,.36f,1},.92f,false},
        {"Village_Elder",{.35f,.27f,.17f,1},{.42f,.39f,.33f,1},{.55f,.52f,.45f,1},{.75f,.65f,.43f,1},.90f,false},
        {"Village_Merchant",{.22f,.34f,.19f,1},{.45f,.42f,.30f,1},{.20f,.11f,.06f,1},{.85f,.70f,.35f,1},.98f,false},
        {"Blacksmith",{.24f,.20f,.17f,1},{.36f,.38f,.40f,1},{.12f,.08f,.05f,1},{.90f,.40f,.12f,1},1.04f,false},
        {"Healer",{.18f,.38f,.32f,1},{.65f,.68f,.57f,1},{.25f,.17f,.12f,1},{.75f,.85f,.65f,1},.96f,false},
        {"Royal_Knight",{.20f,.24f,.34f,1},{.72f,.74f,.77f,1},{.10f,.07f,.05f,1},{.85f,.67f,.22f,1},1.08f,true},
        {"Forest_Ranger",{.14f,.25f,.14f,1},{.36f,.40f,.29f,1},{.18f,.12f,.07f,1},{.48f,.65f,.28f,1},1.00f,true},
        {"Travelling_Merchant",{.42f,.23f,.12f,1},{.55f,.44f,.29f,1},{.20f,.12f,.07f,1},{.90f,.72f,.30f,1},.97f,false},
        {"Tavern_Keeper",{.38f,.19f,.10f,1},{.45f,.36f,.25f,1},{.20f,.13f,.08f,1},{.80f,.58f,.30f,1},1.02f,false},
        {"Frontier_Captain",{.28f,.20f,.14f,1},{.48f,.47f,.42f,1},{.16f,.10f,.05f,1},{.75f,.35f,.18f,1},1.07f,true},
        {"Ruins_Guardian",{.18f,.13f,.28f,1},{.40f,.43f,.49f,1},{.06f,.05f,.10f,1},{.15f,.70f,.95f,1},1.15f,true},
        {"Bandit_Leader",{.30f,.10f,.12f,1},{.37f,.31f,.29f,1},{.12f,.06f,.04f,1},{.70f,.18f,.14f,1},1.04f,true},
        {"Noble_Lady",{.40f,.12f,.28f,1},{.70f,.58f,.48f,1},{.28f,.14f,.08f,1},{.95f,.72f,.32f,1},.96f,false}
    };

    int count=0;

    for(const Character& c:characters) {
        buildCharacter(c);

        fs::path file=output/(c.name+".glb");

        fs::path nativeFile =
            fs::path("Assets/Models/converted") / (c.name + ".gmesh");

        if(!writeGLB(c,file) || !writeGmesh(c,nativeFile)) {
            std::cerr << "Failed to export " << c.name << "\n";
            return 1;
        }

        // The shared C++ renderer uses player.gmesh for the protagonist.
        if(c.name == "GAMBIT_Protagonist") {
            fs::path playerFile =
                "Assets/Models/converted/player.gmesh";

            if(!writeGmesh(c,playerFile)) {
                std::cerr << "Failed to export playable protagonist.\n";
                return 1;
            }
        }

        std::cout << "[Gen A] GLB: " << file
                  << " | GMBT: " << nativeFile << "\n";
        ++count;
    }

    std::cout << "\nGen A generated " << count
              << " character GLB assets.\n";

    return count==17 ? 0 : 1;
}
