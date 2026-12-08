#ifndef APP_CLASS
#define APP_CLASS
#include<iostream>
#include<stdexcept>
#include"AppTestRunner.hpp"
#include"glfw_window.hpp"
#include<memory>
#include"instance.hpp"
#include"window_surface.hpp"
#include"AppTestRunner.hpp"
#include"glfw_window.hpp"
#include"swapchainSupport.hpp"
#include"physicalDevice.hpp"
#include"logical_device.hpp"
#include"swapchain.hpp"
#include"swapchainImageView.hpp"
#include"depth_image.hpp"
#include"renderpass.hpp"
#include"framebuffer.hpp"
#include"command.hpp"
#include"sync.hpp"
#include"vertex.hpp"
#include"shaderModule.hpp"
#include"DescriptorSetLayout.hpp"
#include"Indexbuffer.hpp"
#include"pushConstant.hpp"
#include"Stagingbuffer.hpp"
#include"UniformBuffer.hpp"
#include"Vertexbuffer.hpp"
#include"pipelineLayout.hpp"
#include"graphicsPipeline.hpp"
#include"DescriptorPool.hpp"
#include"TextureSampler.hpp"
#include"DescriptorSet.hpp"
#include"DescriptorSetLayout.hpp"
#include"cubeTextureDescriptor.hpp"
#include"GLTF_TextureDescriptor.hpp"
#include"shadowMapDescriptor.hpp"
#include"skyboxDescriptor.hpp"
#include"uniformBufferDescriptor.hpp"
#include"reflectioncubemapDescriptor.hpp"
#include"TextureImages.hpp"
#include"makeimages_and_views.hpp"
#include"imageLoader.hpp"
#include"cubeMeshData.hpp"
#include"camera.hpp"
#include"graphicsPipeline.hpp"
#include<future>//we will use the future c++ library to assign tasks to the worker threads
#include"modelLoader.hpp"
#include"2dui.hpp"
#include"rect_struct.hpp"





class AppTestRunner;

class App{
    public:
    friend class AppTestRunner;
    int WIDTH=900;
    int HEIGHT=900;
    int MAX_FRAMES_IN_FLIGHT=3;
    App();
    ~App();

    App(const App&)=delete;
    App& operator=(const App&)=delete;

    

    void Run();
    private:
    //for the loading models-----
        size_t outstride{0};
        size_t default_stride;
    
        Window m_glfw_window{WIDTH,HEIGHT,"fps Window"};
        std::unique_ptr<VulkanInstance>m_vulkan_instance;
        std::unique_ptr<WindowSurface>m_window_surface;
        std::unique_ptr<PhysicalDevice>m_physical_Device;
        std::unique_ptr<LogicalDevice>m_logical_device;
        std::unique_ptr<Swapchain>m_swapchain;
        std::unique_ptr<SwapchainImageView>m_swapchainImageView;
        std::unique_ptr<DepthResource>m_depthResource;
        std::unique_ptr<RenderPass>m_renderPass;
        std::unique_ptr<FrameBuffer>m_frambuffer_handle;
        std::unique_ptr<CommandBuffer>m_command_handle;  //--->main thread buffer handle
        std::unique_ptr<CommandBuffer>m_cube_secondary_cmdbuffer_handle; //will be rocorded by the worker thread for the cubebuffer and textures and draw
        std::unique_ptr<CommandBuffer>m_skybox_secondary_cmdbuffer_handle; //will be recorded by the worker thread for the skyboxbuffer and textures and draw
        std::unique_ptr<CommandBuffer>m_enemy_model_secondary_cmdbuffer_handle;
        std::unique_ptr<CommandBuffer>m_backrooms_secondary_cmdbuffer_handle;
        std::unique_ptr<CommandBuffer>m_fps_secondary_cmdbuffer_handle;
        std::unique_ptr<CommandBuffer>sponza_command_buffer_handle;
        std::unique_ptr<CommandBuffer>damaged_helmet_buffer_handle;
        std::unique_ptr<CommandBuffer>kimera_model_Secondarybuffer_handle;
        std::unique_ptr<CommandBuffer>m_ui_secondary_cmdbuffer_handle;//this is the command buffer on which to be rocorded for the ui
        std::unique_ptr<SyncObjects>m_sync_objects;
        std::unique_ptr<Camera>m_camera;
        glm::vec4 m_blinn_phong_lightPos{8.0f,2.45f,-7.4f,1.0f}; //w=1.0f means it is a 3d point w=0.0f means it is just a direction vector
        glm::vec4 m_blinn_phong_lightColor{1.0f,0.95f,0.85f,1.0f}; //warm white light
        glm::vec4 m_directionLightColor{1.0f,0.98f,0.92f,1.0f};//warm sunlight
        glm::vec4 m_directionLightDirection{0.9f,-1.0f,-0.35f,0.0f}; //tilted downwards
        void UpdateUniformBuffer(float deltaTime);
        //------------------------
        //std::unique_ptr<Texture_Image>image //to be declared once evry texture image
        //------------------------
        //-----------global resources------------------------------------------------
        std::unique_ptr<PipelineLayout>m_pipeline_layout;
        std::unique_ptr<GraphicsPipeline>cube_pipeline;
        std::unique_ptr<GraphicsPipeline>skybox_pipeline;
        std::unique_ptr<GraphicsPipeline>rect_ui_pipeline; //2d onscreen draw
        std::vector<VkDescriptorSetLayout>activeLayouts; 
        PushConstantObject pushConstant;
        std::unique_ptr<DescriptorPool>m_Descriptor_Pool;
        std::unique_ptr<TextureSampler>m_texture_sampler; 
        std::unique_ptr<UniformBuffer>m_uniform_buffer;
        std::unique_ptr<CreateImage>m_image_and_view_maker;
        uint32_t current_frame=0;
        void RecordCommandBuffer(VkCommandBuffer buffer,uint32_t imageIndex); //this is where we will record per frame commands (MAIN THREAD)
        void RecordCubeSecondaryBuffer(VkCommandBuffer cubeBuffer,const VkCommandBufferInheritanceInfo& inheritanceInfo);
        void RecordSkyboxSecondaryBuffer(VkCommandBuffer skyboxBuffer,const VkCommandBufferInheritanceInfo& inheritanceInfo);  
        void RecordRectUiSecondaryBuffer(VkCommandBuffer uiBuffer,const VkCommandBufferInheritanceInfo& inheritanceInfo);  
        void RecordEnemySecondaryCommandBuffer(VkCommandBuffer enemyBuffer,const VkCommandBufferInheritanceInfo& inheritanceInfo); 
        void RecordBackroomsSecondaryCommandBuffer(VkCommandBuffer backroomsBuffer,const VkCommandBufferInheritanceInfo& inheritanceInfo);  
        void RecordFpsSecondaryCommandBuffer(VkCommandBuffer fpsBuffer,const VkCommandBufferInheritanceInfo& inheritanceInfo);
        void RecordSponzaSecondaryCommandBuffer(VkCommandBuffer sponzaBuffer,const VkCommandBufferInheritanceInfo& inheritanceInfo);
        void RecordDamagedHelmet(VkCommandBuffer helmetBuffer,const VkCommandBufferInheritanceInfo& inheritanceInfo);
        void RecordKimeraSecondaryCommandBuffer(VkCommandBuffer kimeraBuffer,const VkCommandBufferInheritanceInfo& insheritanceInfo);
        void DrawFrame();

        //-----------------------------------------------

        //-------cube ---------------------------------
        std::vector<std::unique_ptr<Texture_Image>>m_cube_textures;
        std::vector<VkImageView>m_cube_textures_imageViews;
        std::unique_ptr<DescriptorSet>cube_descriptor_set;
        const std::vector<std::string>cubeTexturesPath={
            "./Resources/cube_textures/face_one.png",
            "./Resources/cube_textures/face_two.png",
            "./Resources/cube_textures/face_three.png",
            "./Resources/cube_textures/face_four.png",
            "./Resources/cube_textures/face_five.png",
            "./Resources/cube_textures/face_six.png"

        };

        std::unique_ptr<DescriptorSetLayout>cube_texture_layout;

        std::unique_ptr<cubeTextureDescriptor>m_cube_texture_descriptor;

        std::unique_ptr<VertexBuffer>m_cube_Vertex_Buffer; 
        std::unique_ptr<IndexBuffer>m_cube_Index_Buffer;

        //----------------cube-------------------------------
              
        //----------------uniformbuffer descriptor--------------
        std::unique_ptr<DescriptorSet>uniform_buffer_set;
        std::unique_ptr<DescriptorSetLayout>uniform_descriptor_set_layout;
        std::unique_ptr<UniformBufferDescriptor>uniform_descriptor_creator;

        std::vector<VkDescriptorSetLayoutBinding>uniform_buffer_bindings;
        

        //----------------uniformBuffer Descriptor----------------

        //----------------Skybox Descriptors----------------------
        const std::vector<std::string>skyBoxTexturePath={
            //made to match the order in the cubemash data indices of the faces
            "./Resources/easy_cubemap/pz.png",
            "./resources/easy_cubemap/nz.png",
            "./Resources/easy_cubemap/nx.png",
            "./Resources/easy_cubemap/px.png",
            "./Resources/easy_cubemap/py.png",
            "./Resources/easy_cubemap/ny.png"
        };
        std::unique_ptr<TextureSampler>  skybox_texture_sampler;
        std::vector<std::unique_ptr<Texture_Image>> skybox_texture_images;
        std::vector<VkImageView>skybox_texture_image_views;
        std::unique_ptr<DescriptorSetLayout>  skybox_descriptorSet_layout;
        std::unique_ptr<DescriptorSet> skybox_descriptor_set;
        std::unique_ptr<SkyBoxDescriptor> skybox_descriptor_creator;
        std::vector<VkDescriptorSetLayoutBinding> skybox_layout_bindings;
        

        //----------------SkyBox descriptors----------------------------------------


        //-----------------gltf models Descriptor Layout--------------------------------------
        std::unique_ptr<DescriptorSetLayout>gltf_models_set_layout;        
        //-------------------------------------------------------------------------------------
        
        //-----------------enemy model---------------------------------------------
        std::unique_ptr<GltfModel>enemy_model;
        std::unique_ptr<GraphicsPipeline>enemy_pipeline;
        //-------------------------------------------------------------------------

        //------------------fps modeel--------------------------------------------
        std::unique_ptr<GltfModel>fps_model;
        std::unique_ptr<GraphicsPipeline>fps_pipeline;
        //------------------------------------------------------------------------

        //--------------------backrooms model-------------------------------------
        std::unique_ptr<GltfModel>backrooms_enviroment;
        std::unique_ptr<GraphicsPipeline>backrooms_pipeline;
        //------------------------------------------------------------------------

        //-----------sponza-------------------------------------------------------
        std::unique_ptr<GltfModel>sponza;
        std::unique_ptr<GraphicsPipeline>sponza_pipeline;
        //------------------------------------------------------------------------

        //------------Damaged Helmet---------------------------------------------
        std::unique_ptr<GltfModel>damaged_helmet;
        std::unique_ptr<GraphicsPipeline>damaged_helmet_pipeline;
        //----------------------------------------------------------------------

        //------------Kimera model----------------------------------------------
        std::unique_ptr<GltfModel>kimera_model;
        std::unique_ptr<GraphicsPipeline>kimera_model_pipeline;
        //----------------------------------------------------------------------

        //---------2D layer -uis--------------------------------------------------------
        std::unique_ptr<App2DLayer>m_app2d_layer; //this shall draw all the 2d objects on the screen
        //---------------------------------------------------------------------------
        

};

#endif

/*

now we have initilised the descriptor sets contains uniform buffer,skybox vkImage,the different textures of a cube-->at the set "baseDescriptor_Set"
and the normal map,shadow map,base/diffuse map at the set -->"materialPropDescriptor_Set"
and the reflection cubemap to hold the reflection image on the surface of a object at the set -->"reflectionCubeMap_Descriptor_Set"

*/