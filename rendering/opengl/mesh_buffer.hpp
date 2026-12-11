#pragma once
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <vector>
namespace aetherion::gl {
// Context must be current and outlive all buffers. Render-thread ownership only.
struct MeshApi {
    void (*gen_arrays)(int,unsigned*); void (*bind_array)(unsigned);
    void (*gen_buffers)(int,unsigned*); void (*bind_buffer)(unsigned,unsigned);
    void (*buffer_data)(unsigned,std::ptrdiff_t,const void*,unsigned);
    void (*attrib)(unsigned,int,unsigned,unsigned char,int,const void*);
    void (*enable_attrib)(unsigned); void (*draw)(unsigned,int,unsigned,const void*);
    unsigned (*error)(); void (*delete_buffers)(int,const unsigned*); void (*delete_arrays)(int,const unsigned*);
};
class MeshBuffer {
    MeshApi api_; unsigned vao_{}, buffers_[2]{}; int count_{};
    void release() noexcept {if(buffers_[0]||buffers_[1])api_.delete_buffers(2,buffers_);if(vao_)api_.delete_arrays(1,&vao_);}
public:
    MeshBuffer(MeshApi api,const std::vector<float>& vertices,const std::vector<unsigned>& indices):api_(api){
        if(vertices.empty()||vertices.size()%10||indices.empty()||indices.size()%3||indices.size()>static_cast<size_t>(std::numeric_limits<int>::max())||vertices.size()>static_cast<size_t>(std::numeric_limits<std::ptrdiff_t>::max())/sizeof(float)||indices.size()>static_cast<size_t>(std::numeric_limits<std::ptrdiff_t>::max())/sizeof(unsigned))throw std::invalid_argument("invalid mesh size");
        for(auto index:indices)if(index>=vertices.size()/10)throw std::invalid_argument("invalid mesh index");
        count_=static_cast<int>(indices.size());
        try{api_.gen_arrays(1,&vao_);api_.bind_array(vao_);api_.gen_buffers(2,buffers_);
            api_.bind_buffer(0x8892,buffers_[0]);api_.buffer_data(0x8892,static_cast<std::ptrdiff_t>(vertices.size()*sizeof(float)),vertices.data(),0x88E4);
            api_.bind_buffer(0x8893,buffers_[1]);api_.buffer_data(0x8893,static_cast<std::ptrdiff_t>(indices.size()*sizeof(unsigned)),indices.data(),0x88E4);
            // Position, normal, material, UV and authored-UV flag.
            constexpr int sizes[]={3,3,1,3};constexpr size_t offsets[]={0,3,6,7};
            for(unsigned attribute=0;attribute<4;++attribute){api_.attrib(attribute,sizes[attribute],0x1406,0,10*sizeof(float),reinterpret_cast<const void*>(offsets[attribute]*sizeof(float)));api_.enable_attrib(attribute);}
            if(!vao_||!buffers_[0]||!buffers_[1]||api_.error())throw std::runtime_error("GL mesh upload failed");
        }catch(...){release();throw;}
    }
    ~MeshBuffer(){release();} MeshBuffer(const MeshBuffer&)=delete; MeshBuffer& operator=(const MeshBuffer&)=delete;
    void draw() const {api_.bind_array(vao_);api_.draw(4,count_,0x1405,nullptr);}
    size_t triangles()const{return static_cast<size_t>(count_)/3;}
};
}
