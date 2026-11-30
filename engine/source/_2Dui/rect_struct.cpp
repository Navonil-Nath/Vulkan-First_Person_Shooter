#include"rect_struct.hpp"


#include<glm/gtc/matrix_transform.hpp>

RectStructure::~RectStructure()=default;

RectStructure::RectStructure(VkDevice device,VkPhysicalDevice physical_device):m_device(device),m_physical_device(physical_device){

    rect_vertex_buffer=std::make_unique<VertexBuffer>(m_physical_device,m_device,vertices);

    rect_index_buffer=std::make_unique<IndexBuffer>(m_device,m_physical_device,indices);
}

const std::vector<Vertex> RectStructure::vertices={
    {{-0.5f,  0.5f, 0.0f}, {0.0f, 0.0f, 1.0f}, {0.0f, 0.0f}, 0.0f}, //bertex 0
    {{-0.5f, -0.5f, 0.0f}, {0.0f, 0.0f, 1.0f}, {0.0f, 0.0f}, 0.0f}, //vertex 1
    {{ 0.5f, -0.5f, 0.0f}, {0.0f, 0.0f, 1.0f}, {0.0f, 0.0f}, 0.0f}, //vertex 2
    {{ 0.5f,  0.5f, 0.0f}, {0.0f, 0.0f, 1.0f}, {0.0f, 0.0f}, 0.0f} //vertex 3
};

//normal should be always facing the camera

const std::vector<uint32_t> RectStructure::indices={
    0,1,2,  //triangle 1 
    2,3,0  //triangle 2
};     //rectangle


void RectStructure::DrawRect(VkCommandBuffer Rect_draw_buffer,VkPipelineLayout pipeline_layout){
//this draw command shall be called by the draw command of the secondary command buffer of the 2d ui

    VkBuffer vertex_buffer[]={rect_vertex_buffer->getVertexBuffer()};
    VkDeviceSize offsets[]={0};

    vkCmdBindVertexBuffers(Rect_draw_buffer,0,1,vertex_buffer,offsets);
    vkCmdBindIndexBuffer(Rect_draw_buffer,rect_index_buffer->getIndexBuffer(),0,VK_INDEX_TYPE_UINT32);
    //now we need to scale the rectanfle to a desirable size on the screen
    float width=0.18f;
    float length=0.3f;
    pc.model=glm::scale(glm::mat4(1.0f),glm::vec3(width,length,1.0f));

    //now to place the rectangle to the appropiate position on the screen

    float centerX=0.0f;
    float centerY=0.6f;
    pc.model=glm::translate(pc.model,glm::vec3(centerX,centerY,0.0f));

    pc.baseColorFactor=color_one;

    vkCmdPushConstants(Rect_draw_buffer,pipeline_layout,VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,0,sizeof(PushConstantObject),&pc);
    vkCmdDrawIndexed(Rect_draw_buffer,rect_index_buffer->getIndex_Count(),1,0,0,0);
    
    
}

//------other draw commands for the other rectangle of other sizes and location on screen----------------


//--------------------------------------------------------------------------------------------------------



