#include"app.hpp"
#include<iostream>
#include<memory>
#include<GLFW/glfw3.h>
#include<string>
#include<array>

void App::UpdateUniformBuffer(float deltaTime){
    m_camera->ProcessInput(m_glfw_window.get(),deltaTime);
    VkExtent2D extent=m_swapchain->getExtent();
    float aspectRatio=static_cast<float>(extent.width)/static_cast<float>(extent.height);
    UniformBufferObject ubo{};
    ubo.camera_pos=glm::vec4(m_camera->getPosition(),1.0f);
    ubo.blinn_phongColor=m_blinn_phong_lightColor;
    ubo.dirlightColor=m_directionLightColor;
    ubo.blinn_phongPosition=m_blinn_phong_lightPos;
    ubo.dirlightDirection=glm::normalize(m_directionLightDirection);
    ubo.view=m_camera->getViewMatrice();
    ubo.projection=m_camera->getProjectionMatrice(aspectRatio);
    ubo.MainCameraSpace=ubo.projection*ubo.view; //here the order is ext importent as we first perform view then projection for each of the vertices

    m_uniform_buffer->Upload(ubo);

}

void App::RecordCubeSecondaryBuffer(VkCommandBuffer cubeBuffer,const VkCommandBufferInheritanceInfo& inheritanceInfo){
    //commands to record in the command buffer->'cubeBuffer' to the worker thread 1
    // the below commands are for the rendering the 3d cube with textures

    VkCommandBufferBeginInfo beginInfo{};
    beginInfo.sType=VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    beginInfo.flags=VK_COMMAND_BUFFER_USAGE_RENDER_PASS_CONTINUE_BIT; //this tells the gpu that this command buffer executes under the renderpass
    beginInfo.pInheritanceInfo=&inheritanceInfo; //VkCommandBufferInheritanceInfo tells the gpu that this buffer must execute under which renderpass

    vkBeginCommandBuffer(cubeBuffer,&beginInfo);

    std::array<VkDescriptorSet,3>descriptorSets={cube_descriptor_set->get(),uniform_buffer_set->get(),skybox_descriptor_set->get()};
    //bind the descriptor set
    vkCmdBindDescriptorSets(cubeBuffer,VK_PIPELINE_BIND_POINT_GRAPHICS,m_pipeline_layout->get(),0,static_cast<uint32_t>(descriptorSets.size()),descriptorSets.data(),0,nullptr);
    PushConstantObject cubeScene{};
    cubeScene.model=glm::mat4(1.0f); //load the model with the 0,0,0 as the center
    vkCmdPushConstants(cubeBuffer,m_pipeline_layout->get(),VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,0,sizeof(PushConstantObject),&cubeScene);
    //binding the index and vertex buffers
    VkBuffer vertexBuffers[]={m_cube_Vertex_Buffer->getVertexBuffer()};
    VkDeviceSize vertex_offsets[]={0};
    vkCmdBindVertexBuffers(cubeBuffer,0,1,vertexBuffers,vertex_offsets);
    vkCmdBindIndexBuffer(cubeBuffer,m_cube_Index_Buffer->getIndexBuffer(),0,VK_INDEX_TYPE_UINT32);
    vkCmdBindPipeline(cubeBuffer,VK_PIPELINE_BIND_POINT_GRAPHICS,cube_pipeline->get());
    vkCmdDrawIndexed(cubeBuffer,m_cube_Index_Buffer->getIndex_Count(),1,0,0,0);
    
    vkEndCommandBuffer(cubeBuffer);

}
void App::RecordSkyboxSecondaryBuffer(VkCommandBuffer skyboxBuffer,const VkCommandBufferInheritanceInfo& inheritanceInfo){
    //commands to record in the command buffer->"skyboxBuffer" to the worker thread 2
    //the below commands are for the rendering the 3d skybox with the teextures
    VkCommandBufferBeginInfo beginInfo{};
    beginInfo.sType=VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;

    beginInfo.flags=VK_COMMAND_BUFFER_USAGE_RENDER_PASS_CONTINUE_BIT;
    beginInfo.pInheritanceInfo=&inheritanceInfo;
    vkBeginCommandBuffer(skyboxBuffer,&beginInfo);
//note i didn't used push constant->mode->{1.0f} here beacuse the skybox is to be rendered with the camera as the center
    std::array<VkDescriptorSet,3>descriptorSets={cube_descriptor_set->get(),uniform_buffer_set->get(),skybox_descriptor_set->get()};
    vkCmdBindDescriptorSets(skyboxBuffer,VK_PIPELINE_BIND_POINT_GRAPHICS,m_pipeline_layout->get(),0,static_cast<uint32_t>(descriptorSets.size()),descriptorSets.data(),0,nullptr);
    //since the skybox and the cube mesh uses the same vertex and index buffer
    VkBuffer vertexBuffers[]={m_cube_Vertex_Buffer->getVertexBuffer()};
    VkDeviceSize vertex_offsets[]={0};
    vkCmdBindVertexBuffers(skyboxBuffer,0,1,vertexBuffers,vertex_offsets);
    vkCmdBindIndexBuffer(skyboxBuffer,m_cube_Index_Buffer->getIndexBuffer(),0,VK_INDEX_TYPE_UINT32);
    vkCmdBindPipeline(skyboxBuffer,VK_PIPELINE_BIND_POINT_GRAPHICS,skybox_pipeline->get());
    vkCmdDrawIndexed(skyboxBuffer,m_cube_Index_Buffer->getIndex_Count(),1,0,0,0);
    
    vkEndCommandBuffer(skyboxBuffer);


}
        //2d ui command buffer recording
void App::RecordRectUiSecondaryBuffer(VkCommandBuffer uiBuffer,const VkCommandBufferInheritanceInfo& inheritanceInfo){
    VkCommandBufferBeginInfo beginInfo{};
    beginInfo.sType=VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    beginInfo.flags=VK_COMMAND_BUFFER_USAGE_RENDER_PASS_CONTINUE_BIT;
    beginInfo.pInheritanceInfo=&inheritanceInfo;

    vkBeginCommandBuffer(uiBuffer,&beginInfo);
    vkCmdBindPipeline(uiBuffer,VK_PIPELINE_BIND_POINT_GRAPHICS,rect_ui_pipeline->get());
    //no need of any descriptor sets here
    m_app2d_layer->Draw2D(m_pipeline_layout->get(),uiBuffer);
    vkEndCommandBuffer(uiBuffer);

}


//--------------------buffer recording for the enemy model------------
void App::RecordEnemySecondaryCommandBuffer(VkCommandBuffer enemyBuffer,const VkCommandBufferInheritanceInfo& inheritanceInfo){
    VkCommandBufferBeginInfo beginInfo{};
    beginInfo.sType=VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    beginInfo.flags=VK_COMMAND_BUFFER_USAGE_RENDER_PASS_CONTINUE_BIT; 
    beginInfo.pInheritanceInfo=&inheritanceInfo;

    vkBeginCommandBuffer(enemyBuffer,&beginInfo);
    vkCmdBindPipeline(enemyBuffer,VK_PIPELINE_BIND_POINT_GRAPHICS,enemy_pipeline->get());

    std::array<VkDescriptorSet,3>descriptorSets={cube_descriptor_set->get(),uniform_buffer_set->get(),skybox_descriptor_set->get()};
    vkCmdBindDescriptorSets(enemyBuffer,VK_PIPELINE_BIND_POINT_GRAPHICS,m_pipeline_layout->get(),0,static_cast<uint32_t>(descriptorSets.size()),descriptorSets.data(),0,nullptr);

    //specifying the enemy model's position --?by now the ubo's view,projection matrices turned the 3d model into a 2d picture
    glm::mat4 worldPosition=glm::translate(glm::mat4{1.0f},glm::vec3(5.0f,2.0f,-3.4f));
    enemy_model->Draw(enemyBuffer,m_pipeline_layout->get(),worldPosition);



    //drawing the model second time at a differetn pisition in the scene

    glm::mat4 secondPosition=glm::translate(glm::mat4{1.0f},glm::vec3(-3.0f,0.0f,0.0f));
    enemy_model->Draw(enemyBuffer,m_pipeline_layout->get(),secondPosition);

    vkEndCommandBuffer(enemyBuffer);

}
//-------------------------------------------------------------------


//---------------------buffer recording for the backrooms model----------------

void App::RecordBackroomsSecondaryCommandBuffer(VkCommandBuffer backroomsBuffer,const VkCommandBufferInheritanceInfo& inheritanceInfo){
    VkCommandBufferBeginInfo beginInfo{};
    beginInfo.sType=VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    beginInfo.flags=VK_COMMAND_BUFFER_USAGE_RENDER_PASS_CONTINUE_BIT; 
    beginInfo.pInheritanceInfo=&inheritanceInfo;

    vkBeginCommandBuffer(backroomsBuffer,&beginInfo);
    vkCmdBindPipeline(backroomsBuffer,VK_PIPELINE_BIND_POINT_GRAPHICS,backrooms_pipeline->get());

    std::array<VkDescriptorSet,3>descriptorSets={cube_descriptor_set->get(),uniform_buffer_set->get(),skybox_descriptor_set->get()};
    vkCmdBindDescriptorSets(backroomsBuffer,VK_PIPELINE_BIND_POINT_GRAPHICS,m_pipeline_layout->get(),0,static_cast<uint32_t>(descriptorSets.size()),descriptorSets.data(),0,nullptr);

    //specifying the enemy model's position --?by now the ubo's view,projection matrices turned the 3d model into a 2d picture
    glm::mat4 worldPosition=glm::translate(glm::mat4{1.0f},glm::vec3(8.0f,4.0f,-8.4f));
    backrooms_enviroment->Draw(backroomsBuffer,m_pipeline_layout->get(),worldPosition);

    vkEndCommandBuffer(backroomsBuffer);

}

//---------------------------------------------------------------------------

//--------------------buffer recording for the sponza model------------

void App::RecordSponzaSecondaryCommandBuffer(VkCommandBuffer sponzaBuffer,const VkCommandBufferInheritanceInfo& inheritanceInfo){

    VkCommandBufferBeginInfo beginInfo{};
    beginInfo.sType=VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    beginInfo.flags=VK_COMMAND_BUFFER_USAGE_RENDER_PASS_CONTINUE_BIT; 
    beginInfo.pInheritanceInfo=&inheritanceInfo;

    vkBeginCommandBuffer(sponzaBuffer,&beginInfo);
    vkCmdBindPipeline(sponzaBuffer,VK_PIPELINE_BIND_POINT_GRAPHICS,sponza_pipeline->get());

    std::array<VkDescriptorSet,3>descriptorSets={cube_descriptor_set->get(),uniform_buffer_set->get(),skybox_descriptor_set->get()};
    vkCmdBindDescriptorSets(sponzaBuffer,VK_PIPELINE_BIND_POINT_GRAPHICS,m_pipeline_layout->get(),0,static_cast<uint32_t>(descriptorSets.size()),descriptorSets.data(),0,nullptr);

    //specifying the enemy model's position --?by now the ubo's view,projection matrices turned the 3d model into a 2d picture
    glm::mat4 worldPosition=glm::translate(glm::mat4{1.0f},glm::vec3(8.0f,0.0f,-7.4f));
    sponza->Draw(sponzaBuffer,m_pipeline_layout->get(),worldPosition);

    vkEndCommandBuffer(sponzaBuffer);
}


//-----------------------------------------------------------------------------


//------------------------buffer recording for the fps shooter model--------------
void App::RecordFpsSecondaryCommandBuffer(VkCommandBuffer fpsBuffer,const VkCommandBufferInheritanceInfo& inheritanceInfo){
    VkCommandBufferBeginInfo beginInfo{};
    beginInfo.sType=VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    beginInfo.flags=VK_COMMAND_BUFFER_USAGE_RENDER_PASS_CONTINUE_BIT; 
    beginInfo.pInheritanceInfo=&inheritanceInfo;

    vkBeginCommandBuffer(fpsBuffer,&beginInfo);
    vkCmdBindPipeline(fpsBuffer,VK_PIPELINE_BIND_POINT_GRAPHICS,fps_pipeline->get());

    std::array<VkDescriptorSet,3>descriptorSets={cube_descriptor_set->get(),uniform_buffer_set->get(),skybox_descriptor_set->get()};
    vkCmdBindDescriptorSets(fpsBuffer,VK_PIPELINE_BIND_POINT_GRAPHICS,m_pipeline_layout->get(),0,static_cast<uint32_t>(descriptorSets.size()),descriptorSets.data(),0,nullptr);

    //specifying the enemy model's position --?by now the ubo's view,projection matrices turned the 3d model into a 2d picture
    glm::mat4 worldPosition=glm::translate(glm::mat4{1.0f},glm::vec3(9.0f,11.0f,-8.4f));
    fps_model->Draw(fpsBuffer,m_pipeline_layout->get(),worldPosition);

    vkEndCommandBuffer(fpsBuffer);

}

//-----------------------------------------------------------------------------

//------------------------buffer recording for the damaged helmet model---------------

void App::RecordDamagedHelmet(VkCommandBuffer helmetBuffer,const VkCommandBufferInheritanceInfo& inheritanceInfo){
    VkCommandBufferBeginInfo beginInfo{};
    beginInfo.sType=VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    beginInfo.flags=VK_COMMAND_BUFFER_USAGE_RENDER_PASS_CONTINUE_BIT; 
    beginInfo.pInheritanceInfo=&inheritanceInfo;

    vkBeginCommandBuffer(helmetBuffer,&beginInfo);
    vkCmdBindPipeline(helmetBuffer,VK_PIPELINE_BIND_POINT_GRAPHICS,damaged_helmet_pipeline->get());

    std::array<VkDescriptorSet,3>descriptorSets={cube_descriptor_set->get(),uniform_buffer_set->get(),skybox_descriptor_set->get()};
    vkCmdBindDescriptorSets(helmetBuffer,VK_PIPELINE_BIND_POINT_GRAPHICS,m_pipeline_layout->get(),0,static_cast<uint32_t>(descriptorSets.size()),descriptorSets.data(),0,nullptr);

    //specifying the enemy model's position --?by now the ubo's view,projection matrices turned the 3d model into a 2d picture
    glm::mat4 worldPosition=glm::translate(glm::mat4{1.0f},glm::vec3(12.0f,5.0f,-6.4f));
    damaged_helmet->Draw(helmetBuffer,m_pipeline_layout->get(),worldPosition);

    vkEndCommandBuffer(helmetBuffer);

}
//----------------------------------------------------------------------------------


//-----------------------Buffer recording on the worker thread for the Kimera car model--------------------

void App::RecordKimeraSecondaryCommandBuffer(VkCommandBuffer kimeraBuffer,const VkCommandBufferInheritanceInfo& inheritanceInfo){
    VkCommandBufferBeginInfo beginInfo{};
    beginInfo.sType=VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    beginInfo.flags=VK_COMMAND_BUFFER_USAGE_RENDER_PASS_CONTINUE_BIT;
    beginInfo.pInheritanceInfo=&inheritanceInfo;
    
    vkBeginCommandBuffer(kimeraBuffer,&beginInfo);
    vkCmdBindPipeline(kimeraBuffer,VK_PIPELINE_BIND_POINT_GRAPHICS,kimera_model_pipeline->get());

    std::array<VkDescriptorSet,3>descriptorSets={cube_descriptor_set->get(),uniform_buffer_set->get(),skybox_descriptor_set->get()};
    vkCmdBindDescriptorSets(kimeraBuffer,VK_PIPELINE_BIND_POINT_GRAPHICS,m_pipeline_layout->get(),0,static_cast<uint32_t>(descriptorSets.size()),descriptorSets.data(),0,nullptr);

    //model's position in the world
    glm::mat4 worldPosition=glm::translate(glm::mat4{1.0f},glm::vec3(8.0f,0.0f,-7.4f));
    worldPosition=glm::scale(worldPosition,glm::vec3(100.0f));
    kimera_model->Draw(kimeraBuffer,m_pipeline_layout->get(),worldPosition);
    vkEndCommandBuffer(kimeraBuffer);
}





//--------------------------------------------------------------------------------------------------------




                        //main Thread buffer Recording                
void App::RecordCommandBuffer(VkCommandBuffer buffer,uint32_t imageIndex){

//all these below will go into a single command buffer for one complete frame    

    VkCommandBufferBeginInfo beginInfo{};
    beginInfo.sType=VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    if(vkBeginCommandBuffer(buffer,&beginInfo)!=VK_SUCCESS){
        throw std::runtime_error("unable to start recording on the swapchin related command buffers");
    }

    std::array<VkClearValue,2>imageClearValues{};
    imageClearValues[0].color={{0.04f,0.03f,0.02f,1.0f}};  //color image of the framebuffer
    imageClearValues[1].depthStencil={1.0f,0};             //depth image of the framebuffer
     
    //recording the commands to begin renderpass operations
    VkRenderPassBeginInfo renderInfo{};
    renderInfo.sType=VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
    renderInfo.renderPass=m_renderPass->get();
    renderInfo.framebuffer=m_frambuffer_handle->get()[imageIndex];
    renderInfo.renderArea.offset={0,0};
    renderInfo.renderArea.extent=m_swapchain->getExtent();
    renderInfo.clearValueCount=static_cast<uint32_t>(imageClearValues.size());
    renderInfo.pClearValues=imageClearValues.data();

    //in this main renderpass where the cpu threads will beign writting on to the secondary command buffers
    //and execution of all the buffers is after it is submitted to the queue in the DrawFrame() function
    vkCmdBeginRenderPass(buffer,&renderInfo,VK_SUBPASS_CONTENTS_SECONDARY_COMMAND_BUFFERS);
    //creating the vkCommandBufferInheritanceInfo struct that tells the secondary command buffers where the main renderpass is
    VkCommandBufferInheritanceInfo inheritanceInfo{};
    inheritanceInfo.sType=VK_STRUCTURE_TYPE_COMMAND_BUFFER_INHERITANCE_INFO;
    inheritanceInfo.renderPass=m_renderPass->get();
    inheritanceInfo.subpass=0; //start from the very first mentioned subpass
    inheritanceInfo.framebuffer=m_frambuffer_handle->get()[imageIndex];


    //getting the handles to the secondary command buffers
    VkCommandBuffer cubeBuffer_= m_cube_secondary_cmdbuffer_handle->getBuffer()[current_frame];
    VkCommandBuffer skyboxBuffer_=m_skybox_secondary_cmdbuffer_handle->getBuffer()[current_frame];
    VkCommandBuffer Rectui_buffer=m_ui_secondary_cmdbuffer_handle->getBuffer()[current_frame];
    VkCommandBuffer enemy_buffer=m_enemy_model_secondary_cmdbuffer_handle->getBuffer()[current_frame];
    VkCommandBuffer helmet_buffer=damaged_helmet_buffer_handle->getBuffer()[current_frame];
    VkCommandBuffer fps_buffer=m_fps_secondary_cmdbuffer_handle->getBuffer()[current_frame];
    VkCommandBuffer sponza_buffer=sponza_command_buffer_handle->getBuffer()[current_frame];
    VkCommandBuffer backrooms_buffer= m_backrooms_secondary_cmdbuffer_handle->getBuffer()[current_frame];
    VkCommandBuffer kimera_record_bufer=kimera_model_Secondarybuffer_handle->getBuffer()[current_frame];



    //reset any prev commands on those buffers
    vkResetCommandBuffer(cubeBuffer_,0);
    vkResetCommandBuffer(skyboxBuffer_,0);
    vkResetCommandBuffer(Rectui_buffer,0);
    vkResetCommandBuffer(enemy_buffer,0);
    vkResetCommandBuffer(helmet_buffer,0);
    vkResetCommandBuffer(fps_buffer,0);
    vkResetCommandBuffer(sponza_buffer,0);
    vkResetCommandBuffer(backrooms_buffer,0);
    vkResetCommandBuffer(kimera_record_bufer,0);


    //start writting on thsoe  command buffers
    std::future cube_return=std::async(std::launch::async,&App::RecordCubeSecondaryBuffer,this,cubeBuffer_,inheritanceInfo);
    std::future skybox_return=std::async(std::launch::async,&App::RecordSkyboxSecondaryBuffer,this,skyboxBuffer_,inheritanceInfo);
    std::future rect_ui_return=std::async(std::launch::async,&App::RecordRectUiSecondaryBuffer,this,Rectui_buffer,inheritanceInfo);
    std::future enemy_model_recording=std::async(std::launch::async,&App::RecordEnemySecondaryCommandBuffer,this,enemy_buffer,inheritanceInfo);
    std::future fps_model_recording=std::async(std::launch::async,&App::RecordFpsSecondaryCommandBuffer,this,fps_buffer,inheritanceInfo);
    std::future backrooms_model_recording=std::async(std::launch::async,&App::RecordBackroomsSecondaryCommandBuffer,this,backrooms_buffer,inheritanceInfo);
    std::future sponza_model_recording=std::async(std::launch::async,&App::RecordSponzaSecondaryCommandBuffer,this,sponza_buffer,inheritanceInfo);
    std::future helmet_model_recording=std::async(std::launch::async,&App::RecordDamagedHelmet,this,helmet_buffer,inheritanceInfo);
    std::future kimera_model_recording=std::async(std::launch::async,&App::RecordKimeraSecondaryCommandBuffer,this,kimera_record_bufer,inheritanceInfo);

    //wait for the cpu to finish writting commands on these two buffers
    cube_return.get();
    skybox_return.get();
    rect_ui_return.get();
    enemy_model_recording.get();
    fps_model_recording.get();
    backrooms_model_recording.get();
    sponza_model_recording.get();
    helmet_model_recording.get();   
    kimera_model_recording.get(); 

    //execute all the secondary command buffers inside this main command buffer by the main thread
    std::array<VkCommandBuffer,9>secondary_buffers={cubeBuffer_,skyboxBuffer_,Rectui_buffer,enemy_buffer,helmet_buffer,fps_buffer,sponza_buffer,backrooms_buffer,kimera_record_bufer};
    vkCmdExecuteCommands(buffer,static_cast<uint32_t>(secondary_buffers.size()),secondary_buffers.data());

    vkCmdEndRenderPass(buffer);

    vkEndCommandBuffer(buffer);
/*  -----------------------------old single threaded code--version_one---------------------------------------
    //binding these below descriptor sets
    std::array<VkDescriptorSet,3>descriptorSets={ //--------------------->set orders
        cube_descriptor_set->get(),uniform_buffer_set->get(),skybox_descriptor_set->get()
    };
    //binding the escriptor sets  ----------->set orders
    vkCmdBindDescriptorSets(buffer,VK_PIPELINE_BIND_POINT_GRAPHICS,m_pipeline_layout->get(),0,static_cast<uint32_t>(descriptorSets.size()),descriptorSets.data(),0,nullptr);

    //bind the push constants to the gpu registers
    pushConstant.model={1.0f};  //meaning the models will be loaded at the 0,0,0
    vkCmdPushConstants(buffer,m_pipeline_layout->get(),VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,0,sizeof(PushConstantObject),&pushConstant);
    //binding the index and vertex buffers
    VkBuffer vertexBuffer[]={m_cube_Vertex_Buffer->getVertexBuffer()};
    VkDeviceSize offset[]={0};
    vkCmdBindVertexBuffers(buffer,0,1,vertexBuffer,offset); //vulkan expects here a pointer to an array
    vkCmdBindIndexBuffer(buffer,m_cube_Index_Buffer->getIndexBuffer(),0,VK_INDEX_TYPE_UINT32);


    //binding the pipelines
    //bind the cube pipeline and ask the gpu to draw it
    vkCmdBindPipeline(buffer,VK_PIPELINE_BIND_POINT_GRAPHICS,cube_pipeline->get());
    vkCmdDrawIndexed(buffer,m_cube_Index_Buffer->getIndex_Count(),1,0,0,0);


    //bind the skybox pipleine and draw it
    vkCmdBindPipeline(buffer,VK_PIPELINE_BIND_POINT_GRAPHICS,skybox_pipeline->get());
    vkCmdDrawIndexed(buffer,m_cube_Index_Buffer->getIndex_Count(),1,0,0,0);

    vkCmdEndRenderPass(buffer);

    vkEndCommandBuffer(buffer); //we can alos use the stdexcept here
*/
}

void App::DrawFrame(){ 
    VkFence inFlightFence=m_sync_objects->getcpuGpuFence(current_frame);
    vkWaitForFences(m_logical_device->get(),1,&inFlightFence,VK_TRUE,UINT64_MAX);
    vkResetFences(m_logical_device->get(),1,&inFlightFence);

    uint32_t imageIndex=0;
    vkAcquireNextImageKHR(m_logical_device->get(),m_swapchain->get(),UINT64_MAX,m_sync_objects->getImageAvailableSemaphore(current_frame),VK_NULL_HANDLE,&imageIndex); //acquire the availabe swapchain image]
    vkResetCommandBuffer(m_command_handle->getBuffer()[current_frame],0);

    RecordCommandBuffer(m_command_handle->getBuffer()[current_frame],imageIndex);


    //now after recording on the beffer we will need to send this to the queue submit
    //after aubmiting to the gpu
    //for that we need to synchronise the gpu taskflow directing the gpu when to render as when image is available to when presentation engine
    //rendering it to the screen to obtain the image back
    VkSemaphore waitSemaphores[]={m_sync_objects->getImageAvailableSemaphore(current_frame)}; //this semaphore flags ok if the image is finished rendering of the current frame
    VkPipelineStageFlags waitStages[]={VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT}; //meaning the gou must finish any fragment shader's color writting before any other taks to proceed
    VkSemaphore signalSemaphore[]={m_sync_objects->getImageRenderedFinishedSemaphore(current_frame)}; //this signals the cpu that the gpu has finished rendering onto this image 

    VkSubmitInfo submitInfo{};
    submitInfo.sType=VK_STRUCTURE_TYPE_SUBMIT_INFO;
    submitInfo.waitSemaphoreCount= 1;
    submitInfo.pWaitSemaphores=waitSemaphores;
    submitInfo.pWaitDstStageMask=waitStages;
    submitInfo.commandBufferCount=1;
    VkCommandBuffer cmdBuffer=m_command_handle->getBuffer()[current_frame]; //this is to prevent assing temporary variable to the pCommandBuffers
    submitInfo.pCommandBuffers=&cmdBuffer;
    submitInfo.signalSemaphoreCount=1;
    submitInfo.pSignalSemaphores=signalSemaphore;

    if(vkQueueSubmit(m_logical_device->getQueue(),1,&submitInfo,inFlightFence)!=VK_SUCCESS){
        throw std::runtime_error("the buffer coudn't be submitted to the queue");
    }

    //from the queue after proceesing by gpu then to the presentation engine
    VkSwapchainKHR swapchain[]={m_swapchain->get()};

    VkPresentInfoKHR presentInfo{};
    presentInfo.sType=VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
    presentInfo.waitSemaphoreCount=1;
    presentInfo.pWaitSemaphores=signalSemaphore;
    presentInfo.swapchainCount=1;
    presentInfo.pSwapchains=swapchain;
    presentInfo.pImageIndices=&imageIndex;

    vkQueuePresentKHR(m_logical_device->getQueue(),&presentInfo);


    //updating the frame no
    current_frame=(current_frame+1)%MAX_FRAMES_IN_FLIGHT;

}




App::App(){
    m_vulkan_instance=std::make_unique<VulkanInstance>("Kitten_Engine");
    m_window_surface=std::make_unique<WindowSurface>(m_glfw_window.get(),m_vulkan_instance->get());
    m_physical_Device=std::make_unique<PhysicalDevice>(m_vulkan_instance->get(),m_window_surface->get());
    m_logical_device=std::make_unique<LogicalDevice>(m_physical_Device->get(),m_window_surface->get());
    m_swapchain=std::make_unique<Swapchain>(m_logical_device->get(),m_physical_Device->get(),m_window_surface->get(),m_glfw_window.get());
    m_swapchainImageView=std::make_unique<SwapchainImageView>(m_logical_device->get(),m_swapchain->get(),m_swapchain->getFormat());
    m_depthResource=std::make_unique<DepthResource>(m_physical_Device->get(),m_logical_device->get(),m_swapchain->getExtent(),VK_FORMAT_D32_SFLOAT);
    //m_depthResource contains the both view and image(above)
    m_renderPass=std::make_unique<RenderPass>(m_swapchain->getFormat(),m_depthResource->getFormat(),m_logical_device->get());
    m_frambuffer_handle=std::make_unique<FrameBuffer>(m_logical_device->get(),m_swapchainImageView->get(),m_depthResource->getImageView(),m_renderPass->get(),m_swapchain->getExtent());
    m_command_handle=std::make_unique<CommandBuffer>(m_logical_device->get(),m_logical_device->getQueueIndex(),MAX_FRAMES_IN_FLIGHT); //main thread command handle and pool
    m_cube_secondary_cmdbuffer_handle=std::make_unique<CommandBuffer>(m_logical_device->get(),m_logical_device->getQueueIndex(),MAX_FRAMES_IN_FLIGHT); //worker thread 1 command handle and pool
    m_skybox_secondary_cmdbuffer_handle=std::make_unique<CommandBuffer>(m_logical_device->get(),m_logical_device->getQueueIndex(),MAX_FRAMES_IN_FLIGHT); //worker thread 2 command handle and pool
    m_enemy_model_secondary_cmdbuffer_handle=std::make_unique<CommandBuffer>(m_logical_device->get(),m_logical_device->getQueueIndex(),MAX_FRAMES_IN_FLIGHT);
    m_backrooms_secondary_cmdbuffer_handle=std::make_unique<CommandBuffer>(m_logical_device->get(),m_logical_device->getQueueIndex(),MAX_FRAMES_IN_FLIGHT);
    sponza_command_buffer_handle=std::make_unique<CommandBuffer>(m_logical_device->get(),m_logical_device->getQueueIndex(),MAX_FRAMES_IN_FLIGHT);
    damaged_helmet_buffer_handle=std::make_unique<CommandBuffer>(m_logical_device->get(),m_logical_device->getQueueIndex(),MAX_FRAMES_IN_FLIGHT);
    m_fps_secondary_cmdbuffer_handle=std::make_unique<CommandBuffer>(m_logical_device->get(),m_logical_device->getQueueIndex(),MAX_FRAMES_IN_FLIGHT);
    kimera_model_Secondarybuffer_handle=std::make_unique<CommandBuffer>(m_logical_device->get(),m_logical_device->getQueueIndex(),MAX_FRAMES_IN_FLIGHT);
    m_ui_secondary_cmdbuffer_handle=std::make_unique<CommandBuffer>(m_logical_device->get(),m_logical_device->getQueueIndex(),MAX_FRAMES_IN_FLIGHT);
    m_sync_objects=std::make_unique<SyncObjects>(MAX_FRAMES_IN_FLIGHT,m_logical_device->get());
    m_Descriptor_Pool=std::make_unique<DescriptorPool>(m_logical_device->get());
    m_texture_sampler=std::make_unique<TextureSampler>(m_logical_device->get(),Sampler::Repeat);
    m_uniform_buffer=std::make_unique<UniformBuffer>(m_logical_device->get(),m_physical_Device->get());
    m_image_and_view_maker=std::make_unique<CreateImage>(); //to be used each time tansition operations to be done on the memory
    m_camera=std::make_unique<Camera>(glm::vec3{0.0f,1.4f,3.0f});  //so that the cubes doesn't render covering the camera
    //--------------cube-------------------------------
   
    m_cube_Vertex_Buffer=std::make_unique<VertexBuffer>(m_physical_Device->get(),m_logical_device->get(),CubeMeshData::getCubeVertices());
    m_cube_Index_Buffer=std::make_unique<IndexBuffer>(m_logical_device->get(),m_physical_Device->get(),CubeMeshData::getIndices());
    
    //forming the imageviews and putting data in memeory
    for(const std::string& path: cubeTexturesPath){
        LoadedImage rawImage=ImageLoader::loadTexture(path);
        VkDeviceSize imageSize=static_cast<VkDeviceSize>(rawImage.width*rawImage.height*4);

        //now we need to copy this image to the stagging buffer
        StaggingBuffer stagging_buffer(m_logical_device->get(),m_physical_Device->get(),rawImage.pixels,imageSize);

        std::unique_ptr<Texture_Image> texture=std::make_unique<Texture_Image>(m_logical_device->get(),m_physical_Device->get(),static_cast<uint32_t>(rawImage.width),static_cast<uint32_t>(rawImage.height),VK_FORMAT_R8G8B8A8_SRGB);

        m_image_and_view_maker->UploadFromBuffer(texture->get_image(),*m_command_handle,m_logical_device->getQueue(),stagging_buffer.getBuffer(),*texture);
        m_cube_textures_imageViews.push_back(texture->get_image_view());

        m_cube_textures.push_back(std::move(texture));
        
    }
    
    //now form the descriptor sets

    std::vector<VkDescriptorSetLayoutBinding>m_cube_descriptor_layout_Bindings;
    m_cube_descriptor_layout_Bindings.resize(1);
    m_cube_descriptor_layout_Bindings[0].binding=0;
    m_cube_descriptor_layout_Bindings[0].descriptorType=VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    m_cube_descriptor_layout_Bindings[0].descriptorCount=6;
    m_cube_descriptor_layout_Bindings[0].stageFlags=VK_SHADER_STAGE_FRAGMENT_BIT;
    m_cube_descriptor_layout_Bindings[0].pImmutableSamplers=nullptr;
    

    cube_texture_layout=std::make_unique<DescriptorSetLayout>(m_logical_device->get(),m_cube_descriptor_layout_Bindings);
    cube_descriptor_set=std::make_unique<DescriptorSet>(m_logical_device->get(),cube_texture_layout->get(),m_Descriptor_Pool->get());
    //now fill the set wtih the descriptors
    m_cube_texture_descriptor=std::make_unique<cubeTextureDescriptor>();

    m_cube_texture_descriptor->createTextureDescriptor(m_logical_device->get(),cube_descriptor_set->get(),m_texture_sampler->get(),m_cube_textures_imageViews);

    activeLayouts.push_back(cube_texture_layout->get());

    //----------------------cube---------------------------
    //---------uniformBufferDescriptor---------------------

    uniform_buffer_bindings.resize(1);
    uniform_buffer_bindings[0].binding=0;
    uniform_buffer_bindings[0].descriptorType=VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    uniform_buffer_bindings[0].descriptorCount=1;
    uniform_buffer_bindings[0].stageFlags=VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
    uniform_buffer_bindings[0].pImmutableSamplers=nullptr;

    uniform_descriptor_set_layout=std::make_unique<DescriptorSetLayout>(m_logical_device->get(),uniform_buffer_bindings);
    uniform_buffer_set=std::make_unique<DescriptorSet>(m_logical_device->get(),uniform_descriptor_set_layout->get(),m_Descriptor_Pool->get());

    //fill the set with the descriptors
    uniform_descriptor_creator=std::make_unique<UniformBufferDescriptor>();
    uniform_descriptor_creator->CreateUniformBufferDescriptor(m_logical_device->get(),uniform_buffer_set->get(),m_uniform_buffer->get());
    activeLayouts.push_back(uniform_descriptor_set_layout->get());

    //--------------uniformBufferDescriptor---------------------------------------

    //------skybox descriptor set creating-----------------------
    
     skybox_texture_sampler=std::make_unique<TextureSampler>(m_logical_device->get(),Sampler::ClampToEdge);

     for(const std::string& path: skyBoxTexturePath){
        LoadedImage rawImage=ImageLoader::loadTexture(path);
        VkDeviceSize size=static_cast<VkDeviceSize>(rawImage.width*rawImage.height*4);  //since stb_image gives four floats per pixel
        StaggingBuffer m_staggingBuffer(m_logical_device->get(),m_physical_Device->get(),rawImage.pixels,size);
        std::unique_ptr<Texture_Image> texture=std::make_unique<Texture_Image>(m_logical_device->get(),m_physical_Device->get(),static_cast<uint32_t>(rawImage.width),static_cast<uint32_t>(rawImage.height),VK_FORMAT_R8G8B8A8_SRGB);
        m_image_and_view_maker->UploadFromBuffer(texture->get_image(),*m_command_handle,m_logical_device->getQueue(),m_staggingBuffer.getBuffer(),*texture);
        skybox_texture_image_views.push_back(texture->get_image_view());
        skybox_texture_images.push_back(std::move(texture));
    }


    skybox_layout_bindings.resize(1); //single binding will hold 6 descriptors ,each descriptor holding the VkImageView of each texture image
    skybox_layout_bindings[0].binding=0;
    skybox_layout_bindings[0].descriptorType=VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    skybox_layout_bindings[0].descriptorCount=6;
    skybox_layout_bindings[0].stageFlags=VK_SHADER_STAGE_FRAGMENT_BIT;
    skybox_layout_bindings[0].pImmutableSamplers=nullptr;


    skybox_descriptorSet_layout=std::make_unique<DescriptorSetLayout>(m_logical_device->get(),skybox_layout_bindings);
    skybox_descriptor_set=std::make_unique<DescriptorSet>(m_logical_device->get(),skybox_descriptorSet_layout->get(),m_Descriptor_Pool->get());

    skybox_descriptor_creator=std::make_unique<SkyBoxDescriptor>();
    skybox_descriptor_creator->CreateSkyBoxDescriptor(m_logical_device->get(),skybox_texture_sampler->get(),skybox_texture_image_views,skybox_descriptor_set->get());
    activeLayouts.push_back(skybox_descriptorSet_layout->get());
    //------skyBox descriptor set creating------------------------>

    //---------------gltf models binding Descriptor-----------------------------------------------
    std::vector<VkDescriptorSetLayoutBinding>gltf_model_layout_binding(3);
    for(uint32_t binding=0;binding<3;++binding){
        gltf_model_layout_binding[binding].binding=binding;
        gltf_model_layout_binding[binding].descriptorType=VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        gltf_model_layout_binding[binding].descriptorCount=1;
        gltf_model_layout_binding[binding].stageFlags=VK_SHADER_STAGE_FRAGMENT_BIT; //since textures only

        gltf_model_layout_binding[binding].pImmutableSamplers=nullptr;

    }

            //now making the gltf model descritpor set layout

    gltf_models_set_layout=std::make_unique<DescriptorSetLayout>(m_logical_device->get(),gltf_model_layout_binding);
    //making the descriptor set holding the textures of the gltf models at set 3
    activeLayouts.push_back(gltf_models_set_layout->get());


    //---------------------------------------------------------------------------------------------


    //------------------------

    //---------pipeline layout-----
    m_pipeline_layout=std::make_unique<PipelineLayout>(m_logical_device->get(),activeLayouts); //set0-->Basic_Descriptor_Set
    //--------pipleine layout-------------------
    //-------graphics pipelines-----------------------------
    cube_pipeline=std::make_unique<GraphicsPipeline>(m_logical_device->get(),m_renderPass->get(),m_pipeline_layout->get(),m_swapchain->getExtent(),"base.vert.spv","base.frag.spv",false);

    skybox_pipeline=std::make_unique<GraphicsPipeline>(m_logical_device->get(),m_renderPass->get(),m_pipeline_layout->get(),m_swapchain->getExtent(),"skybox.vert.spv","skybox.frag.spv",true);
    enemy_pipeline=std::make_unique<GraphicsPipeline>(m_logical_device->get(),m_renderPass->get(),m_pipeline_layout->get(),m_swapchain->getExtent(),"enemy_model.vert.spv","enemy_model.frag.spv",false);
    fps_pipeline=std::make_unique<GraphicsPipeline>(m_logical_device->get(),m_renderPass->get(),m_pipeline_layout->get(),m_swapchain->getExtent(),"fps_model.vert.spv","fps_model.frag.spv",false);
    backrooms_pipeline=std::make_unique<GraphicsPipeline>(m_logical_device->get(),m_renderPass->get(),m_pipeline_layout->get(),m_swapchain->getExtent(),"backrooms.vert.spv","backrooms.frag.spv",false);
    sponza_pipeline=std::make_unique<GraphicsPipeline>(m_logical_device->get(),m_renderPass->get(),m_pipeline_layout->get(),m_swapchain->getExtent(),"sponza.vert.spv","sponza.frag.spv",false);
    damaged_helmet_pipeline=std::make_unique<GraphicsPipeline>(m_logical_device->get(),m_renderPass->get(),m_pipeline_layout->get(),m_swapchain->getExtent(),"damaged_helmet.vert.spv","damaged_helmet.frag.spv",false);
    kimera_model_pipeline=std::make_unique<GraphicsPipeline>(m_logical_device->get(),m_renderPass->get(),m_pipeline_layout->get(),m_swapchain->getExtent(),"kimera_model.vert.spv","kimera_model.frag.spv",false);
    rect_ui_pipeline=std::make_unique<GraphicsPipeline>(m_logical_device->get(),m_renderPass->get(),m_pipeline_layout->get(),m_swapchain->getExtent(),"2dui.vert.spv","2dui.frag.spv",false);
    //-------------------------------------------------------------

    //---------------getting the seperate command handles for each model and erc---------------------
    m_command_handle->allocateCommandBuffers(MAX_FRAMES_IN_FLIGHT);  //main thread command buffers
    m_cube_secondary_cmdbuffer_handle->allocateSecondaryCommandBuffers(MAX_FRAMES_IN_FLIGHT); //worker thread 1 buffers
    m_skybox_secondary_cmdbuffer_handle->allocateSecondaryCommandBuffers(MAX_FRAMES_IN_FLIGHT); //worker thread 2 buffers
    m_ui_secondary_cmdbuffer_handle->allocateSecondaryCommandBuffers(MAX_FRAMES_IN_FLIGHT); //worker thread 3's buffer
    m_enemy_model_secondary_cmdbuffer_handle->allocateSecondaryCommandBuffers(MAX_FRAMES_IN_FLIGHT);
    m_backrooms_secondary_cmdbuffer_handle->allocateSecondaryCommandBuffers(MAX_FRAMES_IN_FLIGHT);
    sponza_command_buffer_handle->allocateSecondaryCommandBuffers(MAX_FRAMES_IN_FLIGHT);
    damaged_helmet_buffer_handle->allocateSecondaryCommandBuffers(MAX_FRAMES_IN_FLIGHT);
    m_fps_secondary_cmdbuffer_handle->allocateSecondaryCommandBuffers(MAX_FRAMES_IN_FLIGHT);
    kimera_model_Secondarybuffer_handle->allocateSecondaryCommandBuffers(MAX_FRAMES_IN_FLIGHT);
    //------------now loading all the gltfmodels vertices(into GPU),indices(into GPU),textures(into VRAM) and descriptors->into their sets-------------


                //------------------------enemy model----------------------------------------

    enemy_model=std::make_unique<GltfModel>(m_logical_device->get(),m_physical_Device->get(),"./Resources/enemy_model/scene.gltf", *m_enemy_model_secondary_cmdbuffer_handle,m_logical_device->getQueue(),m_Descriptor_Pool->get(),gltf_models_set_layout->get(), m_texture_sampler->get());
    //---------------------------------------------------------------------------

                    //------------------------fps model------------------------------------
    fps_model=std::make_unique<GltfModel>(m_logical_device->get(),m_physical_Device->get(),"./Resources/fps_shooter/scene.gltf",*m_fps_secondary_cmdbuffer_handle,m_logical_device->getQueue(),m_Descriptor_Pool->get(),gltf_models_set_layout->get(), m_texture_sampler->get());

    //---------------------------------------------------------------------

                    //--------------------------backrooms enviroment---------------------
    backrooms_enviroment=std::make_unique<GltfModel>(m_logical_device->get(),m_physical_Device->get(),"./Resources/backrooms_enviroment/scene.gltf", *m_backrooms_secondary_cmdbuffer_handle,m_logical_device->getQueue(),m_Descriptor_Pool->get(),gltf_models_set_layout->get(), m_texture_sampler->get());

    //-------------------------------------------------------------------

                  //---sponza model--------------------------------------------
    sponza=std::make_unique<GltfModel>(m_logical_device->get(),m_physical_Device->get(),"./Resources/sponza_palace/scene.gltf",*sponza_command_buffer_handle,m_logical_device->getQueue(),m_Descriptor_Pool->get(),gltf_models_set_layout->get(), m_texture_sampler->get());

    //--------------------------------------------------------------------------------------------------
    
                //---------Damaged_helmet model------------------------------------------------
    damaged_helmet=std::make_unique<GltfModel>(m_logical_device->get(),m_physical_Device->get(),"./Resources/damaged_helmet/scene.gltf",*damaged_helmet_buffer_handle,m_logical_device->getQueue(),m_Descriptor_Pool->get(),gltf_models_set_layout->get(), m_texture_sampler->get());
    //--------------------------------------------------------------------------------------

    //----------------------------------------------------------------------------------------
                //---------kimera model-----------------------------------------------
    kimera_model=std::make_unique<GltfModel>(m_logical_device->get(),m_physical_Device->get(),"./Resources/2022_kimera_evo37/scene.gltf",*kimera_model_Secondarybuffer_handle,m_logical_device->getQueue(),m_Descriptor_Pool->get(),gltf_models_set_layout->get(),m_texture_sampler->get());

    //------------------------------------------------------------------------------

    //------------2d layer-----------------------------------------------
    m_app2d_layer=std::make_unique<App2DLayer>(m_logical_device->get(),m_physical_Device->get());
    //----------------------------------------------------------------------------------------------------------------------------


}

App::~App(){
    if(m_logical_device){
        vkDeviceWaitIdle(m_logical_device->get()); //wait for other resources to finsih deallocation before deallocating the logical device
    }
    
}


void App::Run(){
    //std::cout<<"engine initiated"<<std::endl;
    float lastFrameTime=static_cast<float>(glfwGetTime());    
    while(!m_glfw_window.ShouldCloseWindow()){
        m_glfw_window.pollEvents();

        float currentFrameTime=static_cast<float>(glfwGetTime());
        float delta_Time=currentFrameTime-lastFrameTime;
        lastFrameTime=currentFrameTime;
        UpdateUniformBuffer(delta_Time);  //the unoform buffer in the gpu is now updated with the updated projection and view matric for this frame and now we need to multiply each of the model's vertices with these 
        DrawFrame();
    } 
    vkDeviceWaitIdle(m_logical_device->get());
}