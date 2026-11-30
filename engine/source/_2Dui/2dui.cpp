#include"2dui.hpp"

App2DLayer::App2DLayer(VkDevice device,VkPhysicalDevice physical_device):m_device(device),m_physical_device(physical_device){
    m_rect_structure=std::make_unique<RectStructure>(m_device,m_physical_device);
}
App2DLayer::~App2DLayer()=default;

void App2DLayer::Draw2D(VkPipelineLayout pipeline_layout,VkCommandBuffer rect_cmd_buffer){
    m_rect_structure->DrawRect(rect_cmd_buffer,pipeline_layout); //calling the rectangle drawing command-->these commands are to be recorded on the command buffer 
}