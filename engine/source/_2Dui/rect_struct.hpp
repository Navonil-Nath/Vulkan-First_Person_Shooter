#ifndef RECTANGLE_STRUCTURE
#define RECTANGLE_STRUCTURE
#include"vertex.hpp"
#include"Vertexbuffer.hpp"
#include"Indexbuffer.hpp"
#include<vector>
#include<memory>
#include<glm/glm.hpp>
#include"pushConstant.hpp"

class RectStructure{
    public:
    static const std::vector<Vertex> vertices;
    std::unique_ptr<VertexBuffer> rect_vertex_buffer;
    std::unique_ptr<IndexBuffer> rect_index_buffer;
    static const std::vector<uint32_t> indices;
    PushConstantObject pc{};

    glm::vec4 color_one={
        0.5f,0.3f,0.4f,1.0f
    }; 
    
    RectStructure(VkDevice device,VkPhysicalDevice physical_device);
    ~RectStructure();

    void DrawRect(VkCommandBuffer Rect_draw_buffer,VkPipelineLayout pipeline_layout);
    
    private:

    VkDevice m_device{VK_NULL_HANDLE};
    VkPhysicalDevice m_physical_device{VK_NULL_HANDLE};

};

#endif