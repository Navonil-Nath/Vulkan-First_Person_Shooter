#ifndef TWO_D_UI_CLASS
#define TWO_D_UI_CLASS

#include<vulkan/vulkan.h>
#include<memory>
#include"rect_struct.hpp"



class App2DLayer{
    public:
    App2DLayer(VkDevice device,VkPhysicalDevice physical_device);
    ~App2DLayer();  

    
    void Draw2D(VkPipelineLayout pipeline_layout,VkCommandBuffer rect_cmd_buffer);

    private:

    VkDevice m_device{VK_NULL_HANDLE};
    VkPhysicalDevice m_physical_device{VK_NULL_HANDLE};
    std::unique_ptr<RectStructure>m_rect_structure;


};


#endif